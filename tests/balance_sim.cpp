// A balance simulator for encounters. It plays one encounter many times with the rules of the game:
// the enemies choose with the game's own search, and the party with a far deeper one, as a person
// who plans ahead would. tools/simulate_balance.py runs it for every class pair of the traveler.
//
// Usage:
//   rpg_balance_sim --enemies golem --member alden:level=3:items=hunters_blade+leather_jerkin
//                   [--member garrick:level=1] [--fields grove+meadow+riverbank] [--games 20]
//                   [--nodes 60000] [--pairs 0-49] [--seed 1000]
//
// The traveler's class pair is movement * 10 + attack. Each pair prints one line:
// "movement attack wins games perks", where perks are the movement ranks of each member in the
// best way of spending the choices that their levels earn. Only the wins of that way are shown.
#include "battle.h"
#include "battle_ai.h"
#include "equipment.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace {

constexpr char const* ENEMY_NAMES[] = {
    "wolf",  "brute", "giant_bat",    "giant_spider", "skeleton", "floating_eye",
    "giant_rat", "giant_beetle", "snake", "slime",    "zombie",   "goblin",
    "ghost", "mushroom", "golem", "hooded_cultist",
};
static_assert(sizeof(ENEMY_NAMES) / sizeof(*ENEMY_NAMES) == ENEMY_COUNT, "name every enemy");

constexpr char const* FIELD_NAMES[] = {
    "grove",       "meadow",       "riverbank",   "mine_gallery", "mine_crossing", "mine_chamber",
    "vault_hall",  "vault_crypt",  "vault_court", "tavern",       "store",         "hall",
};
static_assert(sizeof(FIELD_NAMES) / sizeof(*FIELD_NAMES) == BATTLEFIELD_COUNT, "name every field");

constexpr char const* ITEM_NAMES[] = {
    "firststrike_sword", "hunters_blade",    "needle_spear",   "cracked_saber",
    "brass_knuckle",     "stonebreaker",     "wolf_fang",      "thorn_pike",
    "pathfinders_knife", "woodcut_axe",      "mud_sling",      "barn_fork",
    "guard_vest",        "leather_jerkin",   "oak_shield",     "reed_armor",
    "river_cloak",       "ash_cloak",        "scout_sandals",  "soft_bandages",
    "padded_shawl",      "lead_boots",       "turnshoe",       "hopper_vest",
    "moon_shard",        "survivors_ribbon", "ferry_bead",     "thorn_ring",
    "grave_token",       "sluice_tally",     "shared_cup",     "lantern_wick",
    "tessas_rosette",    "split_button",
};
static_assert(sizeof(ITEM_NAMES) / sizeof(*ITEM_NAMES) == ITEM_DEFINED_COUNT, "name every item");

struct Member {
    bool traveler = false;
    int level = 1;
    std::vector<int> items;
};

struct Setup {
    BattleEncounter encounter{};
    std::vector<Member> members;
    int games = 20;
    uint32_t nodes = 60000;
    uint32_t seed = 1000;
};

[[noreturn]] void fail(std::string const& what) {
    fprintf(stderr, "rpg_balance_sim: %s\n", what.c_str());
    exit(2);
}

template <size_t N> int named(char const* const (&names)[N], std::string const& name) {
    for(size_t i = 0; i < N; ++i)
        if(name == names[i])
            return (int)i;
    fail("unknown name: " + name);
}

std::vector<std::string> split(std::string const& text, char separator) {
    std::vector<std::string> parts;
    size_t start = 0;
    for(size_t at; (at = text.find(separator, start)) != std::string::npos; start = at + 1)
        parts.push_back(text.substr(start, at - start));
    parts.push_back(text.substr(start));
    return parts;
}

// ---- The player's search --------------------------------------------------------------------

struct Choice {
    BattleAction action;
    BATTLE_ATTACK_CHOICE kind;
};

constexpr int CHOICE_CAPACITY = 3 * BATTLE_ACTION_CAPACITY;

// How the party judges a position that its search does not play out. A person plays in more than
// one way, so each class pair is played in every style, and the best one counts.
enum STYLE { STYLE_AS_THE_ENEMY, STYLE_BALANCED, STYLE_BOLD, STYLE_COUNT };

struct Search {
    uint32_t nodes = 0, budget = 0;
    STYLE style = STYLE_BALANCED;

    bool spent() const {
        return nodes > budget;
    }
};

int list_choices(BattleState const& state, Choice* out) {
    uint8_t packed[BATTLE_ACTION_CAPACITY], attacks = 0;
    uint8_t count = battle_actions(state, packed, attacks);
    int n = 0;
    for(uint8_t i = 0; i < count; ++i) {
        BattleAction action = battle_unpack(packed[i]);
        if(state.turn == BATTLE_ENEMY) {
            // An enemy always spends the AP that it can, so it has one choice for each action.
            out[n++] = {action, battle_enemy_attack_choice(state, action)};
            continue;
        }
        if(i < attacks) {
            if(battle_special_legal(state, action, BATTLE_SIGNATURE))
                out[n++] = {action, BATTLE_SIGNATURE};
            if(battle_special_legal(state, action, BATTLE_STARTER))
                out[n++] = {action, BATTLE_STARTER};
        }
        out[n++] = {action, BATTLE_NORMAL};
    }
    // Passing is a real choice: every voluntary move and pass costs HP.
    out[n++] = {{BATTLE_NO_UNIT, 0}, BATTLE_NORMAL};
    return n;
}

void apply(BattleState& state, Choice choice) {
    if(choice.kind != BATTLE_NORMAL)
        battle_apply_special(state, choice.action, choice.kind);
    else
        battle_apply(state, choice.action);
}

// A position's worth to the side to act. The game's evaluation is the enemy's own. It values what a
// party could still do with its equipment, so a search that uses it hoards one-time bonuses. The
// other styles weigh hit points, the party's AP, and how far its units are from striking.
int evaluate(Search const& search, BattleState const& state, int ply) {
    if(search.style == STYLE_AS_THE_ENEMY)
        return battle_score(state, state.turn, (uint8_t)ply);
    int const enemy_weight = search.style == STYLE_BOLD ? 30 : 14;
    int score = 0;
    for(uint8_t i = 0; i < state.unit_count; ++i) {
        BattleUnit const& unit = state.units[i];
        if(!unit.hp)
            continue;
        if(unit.team == BATTLE_ENEMY) {
            score -= enemy_weight * unit.hp + 20;
            continue;
        }
        score += 10 * unit.hp + 20 + 12 * battle_ap(unit);
        int gap = 16;
        for(uint8_t j = 0; j < state.unit_count; ++j) {
            BattleUnit const& other = state.units[j];
            if(!other.hp || other.team != BATTLE_ENEMY)
                continue;
            int dx = abs((int)battle_column(unit.cell) - (int)battle_column(other.cell));
            int dy = abs((int)battle_row(unit.cell) - (int)battle_row(other.cell));
            gap = std::min(gap, (int)battle_attack_gap(unit.id, (uint8_t)dx, (uint8_t)dy));
        }
        score -= 2 * gap;
    }
    return state.turn == BATTLE_PARTY ? score : -score;
}

int negamax(Search& search, BattleState const& state, int depth, int alpha, int beta, int ply);

// The party's AP is kept in the saved party, not in the battle state, so a search that tries a
// special must give it back.
struct PartyPoints {
    uint8_t ap[PARTY_CAPACITY];

    PartyPoints() {
        for(uint8_t i = 0; i < PARTY_CAPACITY; ++i)
            ap[i] = game.party.members[i].ap;
    }

    ~PartyPoints() {
        for(uint8_t i = 0; i < PARTY_CAPACITY; ++i)
            game.party.members[i].ap = ap[i];
    }
};

// The score of a choice for the side that makes it.
int score_choice(Search& search, BattleState const& state, Choice choice, int depth, int alpha,
                 int beta, int ply) {
    PartyPoints const restore;
    BattleState next = state;
    apply(next, choice);
    ++search.nodes;
    // A battle-ending action leaves the turn where it was, so the result names the winner.
    if(next.ended) {
        bool won = (next.result == BATTLE_VICTORY) == (state.turn == BATTLE_PARTY);
        return won ? BATTLE_SCORE_WIN - ply : ply - BATTLE_SCORE_WIN;
    }
    if(next.turn == state.turn)
        return negamax(search, next, depth - 1, alpha, beta, ply + 1);
    return -negamax(search, next, depth - 1, -beta, -alpha, ply + 1);
}

int negamax(Search& search, BattleState const& state, int depth, int alpha, int beta, int ply) {
    if(depth <= 0)
        return evaluate(search, state, ply);
    Choice choices[CHOICE_CAPACITY];
    int const count = list_choices(state, choices);
    int best = -BATTLE_SCORE_WIN - 1;
    for(int i = 0; i < count && !search.spent(); ++i) {
        int score = score_choice(search, state, choices[i], depth, alpha, beta, ply);
        best = std::max(best, score);
        alpha = std::max(alpha, score);
        if(alpha >= beta)
            break;
    }
    return best;
}

// Iterative deepening within the node budget. The result is that of the deepest finished depth.
Choice player_choice(BattleState const& state, uint32_t budget, STYLE style) {
    Choice choices[CHOICE_CAPACITY];
    int const count = list_choices(state, choices);
    Choice best = choices[count - 1];
    Search search{0, budget, style};
    for(int depth = 1; depth <= 16; ++depth) {
        int alpha = -BATTLE_SCORE_WIN - 1, pick = 0;
        for(int i = 0; i < count && !search.spent(); ++i) {
            int score = score_choice(search, state, choices[i], depth, alpha,
                                     BATTLE_SCORE_WIN + 1, 0);
            if(score > alpha) {
                alpha = score;
                pick = i;
            }
        }
        if(search.spent())
            break;
        best = choices[pick];
        // The next depth tries this choice first.
        std::rotate(choices, choices + pick, choices + pick + 1);
        if(alpha > BATTLE_SCORE_WIN - 100 || alpha < 100 - BATTLE_SCORE_WIN)
            break;
    }
    return best;
}

// The player arranges the formation before the first turn: every way of placing the party on its
// starting cells, judged by a shallow search.
void arrange(BattleState& state, STYLE style) {
    auto const area = BATTLEFIELDS[state.field].party_area;
    BattleState best = state;
    int best_score = -BATTLE_SCORE_WIN - 1;
    for(uint8_t unit = 0; unit < state.unit_count; ++unit) {
        if(state.units[unit].team != BATTLE_PARTY)
            continue;
        BattleState const base = best;
        best_score = -BATTLE_SCORE_WIN - 1;
        for(int y = area.y; y < area.y + area.height; ++y)
            for(int x = area.x; x < area.x + area.width; ++x) {
                uint8_t cell = battle_cell((uint8_t)x, (uint8_t)y);
                if(battle_blocked(base.field, cell))
                    continue;
                BattleState trial = base;
                uint8_t there = battle_unit_at(trial, cell);
                if(there != BATTLE_NO_UNIT && there != unit)
                    trial.units[there].cell = trial.units[unit].cell;
                trial.units[unit].cell = cell;
                Search search{0, 2000000, style};
                int score = negamax(search, trial, 4, -BATTLE_SCORE_WIN - 1, BATTLE_SCORE_WIN + 1, 0);
                if(score > best_score) {
                    best_score = score;
                    best = trial;
                }
            }
    }
    state = best;
}

// ---- Playing --------------------------------------------------------------------------------

void prepare_party(Setup const& setup, int pair, std::vector<int> const& movement_ranks) {
    memset(&game, 0, sizeof(game));
    for(size_t i = 0; i < setup.members.size(); ++i) {
        Member const& wanted = setup.members[i];
        if(wanted.traveler) {
            game.party.members[0] =
                party_new_member(NPC_ALDEN, (MOVEMENT_CLASS)(pair / ATTACK_CLASS_COUNT),
                                 (ATTACK_CLASS)(pair % ATTACK_CLASS_COUNT));
            game.party.count = 1;
        } else if(!party_recruit(NPC_GARRICK)) {
            fail("cannot recruit the companion");
        }
        PartyMember& member = game.party.members[i];
        member.level = (uint8_t)wanted.level;
        int const choices = wanted.level / 2;
        member.perk_ranks = (uint8_t)(movement_ranks[i] | (choices - movement_ranks[i]) << 3);
        for(int item : wanted.items) {
            game.flags.set_flag((FLAG)(FLAG_ITEM_FIRST + item));
            if(!equipment_equip((uint8_t)i, (ITEM_ID)item))
                fail(std::string("cannot equip ") + ITEM_NAMES[item]);
        }
        member.hp = party_max_hp(member);
        member.ap = party_max_ap(member);
    }
}

bool play(Setup const& setup, int pair, std::vector<int> const& movement_ranks, STYLE style,
          int number) {
    prepare_party(setup, pair, movement_ranks);
    game.rng = (uint16_t)(((setup.seed + (uint32_t)number) * 2654435761u) >> 8) | 1;
    BattleState state;
    battle_begin(state, &setup.encounter);
    arrange(state, style);
    while(!state.ended) {
        if(!battle_can_act(state)) {
            battle_pass(state);
        } else if(state.turn == BATTLE_PARTY) {
            apply(state, player_choice(state, setup.nodes, style));
        } else {
            battle_simulate_action(state, battle_enemy_action(state));
        }
    }
    return state.result == BATTLE_VICTORY;
}

Member parse_member(std::string const& text) {
    auto const parts = split(text, ':');
    Member member;
    if(parts[0] == "alden")
        member.traveler = true;
    else if(parts[0] != "garrick")
        fail("a member is alden or garrick");
    for(size_t i = 1; i < parts.size(); ++i) {
        auto const field = split(parts[i], '=');
        if(field.size() != 2)
            fail("a member setting is name=value: " + parts[i]);
        if(field[0] == "level")
            member.level = std::stoi(field[1]);
        else if(field[0] == "items")
            for(auto const& item : split(field[1], '+'))
                member.items.push_back(named(ITEM_NAMES, item));
        else
            fail("unknown member setting: " + field[0]);
    }
    if(member.level < 1 || member.level > PARTY_MAX_LEVEL)
        fail("level out of range");
    return member;
}

} // namespace

int main(int argc, char** argv) {
    Setup setup;
    setup.encounter.fields = BATTLEFIELDS_WORLD;
    int first = 0, last = (int)MOVEMENT_CLASS_COUNT * (int)ATTACK_CLASS_COUNT - 1;
    for(int i = 1; i < argc; i += 2) {
        if(i + 1 >= argc)
            fail("every option takes a value");
        std::string const option = argv[i], value = argv[i + 1];
        if(option == "--enemies") {
            for(auto const& name : split(value, '+')) {
                if(setup.encounter.enemy_count == BATTLE_SIDE_CAPACITY)
                    fail("too many enemies");
                setup.encounter.enemies[setup.encounter.enemy_count++] =
                    (uint8_t)named(ENEMY_NAMES, name);
            }
        } else if(option == "--fields") {
            setup.encounter.fields = 0;
            for(auto const& name : split(value, '+'))
                setup.encounter.fields |= battlefield_bit((uint8_t)named(FIELD_NAMES, name));
        } else if(option == "--member") {
            setup.members.push_back(parse_member(value));
        } else if(option == "--games") {
            setup.games = std::stoi(value);
        } else if(option == "--nodes") {
            setup.nodes = (uint32_t)std::stoul(value);
        } else if(option == "--seed") {
            setup.seed = (uint32_t)std::stoul(value);
        } else if(option == "--pairs") {
            auto const range = split(value, '-');
            first = std::stoi(range.front());
            last = std::stoi(range.back());
        } else {
            fail("unknown option: " + option);
        }
    }
    if(!setup.encounter.enemy_count || setup.members.empty() || !setup.members[0].traveler)
        fail("give --enemies, and --member alden first");

    for(int pair = first; pair <= last; ++pair) {
        // Try every way of spending each member's perk choices in every style, and report the
        // best.
        std::vector<int> ranks(setup.members.size(), 0), best_ranks = ranks;
        int best = -1;
        for(;;) {
            for(int style = 0; style < STYLE_COUNT && best < setup.games; ++style) {
                int wins = 0;
                for(int number = 0; number < setup.games; ++number)
                    wins += play(setup, pair, ranks, (STYLE)style, number);
                if(wins > best) {
                    best = wins;
                    best_ranks = ranks;
                }
            }
            size_t at = 0;
            while(at < ranks.size() &&
                  ranks[at] == std::min(setup.members[at].level / 2, (int)PERK_TRACK_RANKS))
                ranks[at++] = 0;
            if(at == ranks.size() || best == setup.games)
                break;
            ++ranks[at];
        }
        printf("%d %d %d %d ", pair / ATTACK_CLASS_COUNT, pair % ATTACK_CLASS_COUNT, best,
               setup.games);
        for(size_t i = 0; i < best_ranks.size(); ++i)
            printf("%s%d", i ? "," : "", best_ranks[i]);
        printf("\n");
        fflush(stdout);
    }
}
