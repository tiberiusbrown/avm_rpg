// A balance simulator for encounters. It plays one encounter many times with the rules of the game:
// the enemies choose with the game's own search, and the party with a far deeper one, as a person
// who plans ahead would. tools/simulate_balance.py runs it for every class pair of the traveler.
//
// Usage:
//   rpg_balance_sim --enemies golem --member alden:level=3:items=hunters_blade+leather_jerkin
//                   [--member garrick:level=1] [--member isolde:level=1] [--member tessa:level=1]
//                   [--member cuthbert:level=1] [--member maud:level=1] [--member eliza:level=1]
//                   [--member brenna:level=1]
//                   [--member tamsin:level=1] [--member matthias:level=1] [--member voss:level=1]
//                   [--fields grove+meadow+riverbank] [--games 20] [--nodes 60000]
//                   [--pairs 0-49] [--seed 1000]
//                   [--then stone_giant+giant_bat ...] [--between potion+draught:0+tea:1]
//
// A member may start a fight with a drink drunk: alden:level=5:drink=draught+tea starts at the
// ceiling above the maximum (three HP, one AP). Each --then adds a fight that follows the last
// with the party as it stands, and the game's own recovery and experience between them. --between
// lists the supplies used before each of those fights, in order: potion, elixir, revive, ether,
// draught and tea, each with an optional member index (draught:1), or else the member who needs
// it most. The chain is won only when every fight is. This is how the two drinks are compared with
// the supplies that cost the same.
//
// The traveler's class pair is movement * 10 + attack in the simulator's original class order.
// Each pair prints one line:
// "movement attack wins games perks", where perks are the movement ranks of each member in the
// best way of spending the choices that their levels earn. Only the wins of that way are shown.
#include "battle.h"
#include "battle_ai.h"
#include "equipment.h"

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>

namespace {

// Keep simulator pair numbers stable for replaying earlier studies.
constexpr MOVEMENT_CLASS SIM_MOVEMENTS[] = {
    MOVEMENT_STEP, MOVEMENT_LEAP, MOVEMENT_CHARGE, MOVEMENT_VAULT, MOVEMENT_GLIDE,
};
constexpr ATTACK_CLASS SIM_ATTACKS[] = {
    ATTACK_STRIKE, ATTACK_SHOOT, ATTACK_REACH, ATTACK_IMPACT, ATTACK_REND,
    ATTACK_ARC, ATTACK_DRAIN, ATTACK_RECOIL, ATTACK_FLANK, ATTACK_BLAST,
};
static_assert(std::size(SIM_MOVEMENTS) == MOVEMENT_CLASS_COUNT);
static_assert(std::size(SIM_ATTACKS) == ATTACK_CLASS_COUNT);

constexpr char const* ENEMY_NAMES[] = {
    "wolf",        "brute",        "giant_bat", "giant_spider", "skeleton",       "floating_eye",
    "giant_rat",   "giant_beetle", "snake",     "slime",        "zombie",         "goblin",
    "ghost",       "mushroom",     "golem",     "manticore",    "veteran",        "king_slime",
    "stone_giant", "malrec",       "dragon",    "gargoyle",     "dire_manticore", "dread_gargoyle",
    "sentinel",    "wraith",       "seer",      "showman",      "osbert",
};
static_assert(sizeof(ENEMY_NAMES) / sizeof(*ENEMY_NAMES) == ENEMY_COUNT, "name every enemy");

constexpr char const* FIELD_NAMES[] = {
    "grove",       "meadow",       "riverbank",   "mine_gallery", "mine_crossing", "mine_chamber",
    "vault_hall",  "vault_crypt",  "vault_court", "tavern",       "store",         "hall",
    "woodland_path", "quarry", "ruined_wall", "cave_rockfall", "mine_tracks", "crystal_pool",
    "vault_passage", "vault_shrine", "vault_tombs", "dining_room", "kitchen", "library", "village_bridge", "ritual",
};
static_assert(sizeof(FIELD_NAMES) / sizeof(*FIELD_NAMES) == BATTLEFIELD_COUNT, "name every field");

constexpr char const* ITEM_NAMES[] = {
    "firststrike_sword", "hunters_blade",      "needle_spear",   "cracked_saber",
    "brass_knuckle",     "stonebreaker",       "wolf_fang",      "thorn_pike",
    "pathfinders_knife", "woodcut_axe",        "mud_sling",      "barn_fork",
    "guard_vest",        "leather_jerkin",     "oak_shield",     "reed_armor",
    "river_cloak",       "ash_cloak",          "scout_sandals",  "soft_bandages",
    "padded_shawl",      "lead_boots",         "turnshoe",       "hopper_vest",
    "moon_shard",        "survivors_ribbon",   "ferry_bead",     "thorn_ring",
    "grave_token",       "sluice_tally",       "shared_cup",     "lantern_wick",
    "tessas_rosette",    "split_button",       "iron_fang",      "duelists_rapier",
    "jagged_halberd",    "vanguard_lance",     "mercy_blade",    "cleaver_axe",
    "siege_hammer",      "crag_bow",           "sparring_mace",  "winch_hook",
    "rage_axe",          "travelers_boots",    "guardian_crest", "iron_mail",
    "hare_boots",        "thornmail",          "moonweave_robe", "wallguard_armor",
    "tether_belt",       "field_robe",         "riveted_apron",  "dawn_pendant",
    "vital_pendant",     "balanced_hourglass", "lunar_dial",     "siphon_tooth",
    "ram_horn",          "pack_totem",         "hermits_coin",   "hearth_ember",
    "heros_coat",        "showmans_hat",       "burglars_cloak",
};
static_assert(sizeof(ITEM_NAMES) / sizeof(*ITEM_NAMES) == ITEM_DEFINED_COUNT, "name every item");

struct Member {
    bool traveler = false;
    NPC_ID companion = NPC_GARRICK; // who joins, for a member who is not the traveler
    // For a companion with no saved record (Eliza, Brenna, Tamsin, Matthias and Voss), the classes
    // that they join with. A recruit with a record is hired by party_recruit.
    bool fixed = false;
    MOVEMENT_CLASS movement = MOVEMENT_STEP;
    ATTACK_CLASS attack = ATTACK_STRIKE;
    int level = 1;
    std::vector<int> items;
    bool draught = false, tea = false; // The drinks drunk before the first fight.
};

struct Setup {
    BattleEncounter encounter{};
    std::vector<BattleEncounter> later; // The fights that follow, on the same fields.
    std::vector<std::string> between;   // The supplies used before each of them.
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

constexpr int CHOICE_CAPACITY = 3 * BATTLE_ACTION_CAPACITY + 1;
constexpr uint8_t WITHOUT_FOCAL_STARTER = 3, WITHOUT_FOCAL_SIGNATURE = 4;
constexpr unsigned TRACE_PERKS = 1, TRACE_ABILITIES = 2;

// How the party judges a position that its search does not play out. A person plays in more than
// one way, so each class pair is played in every style, and the best one counts.
enum STYLE { STYLE_AS_THE_ENEMY, STYLE_BALANCED, STYLE_BOLD, STYLE_COUNT };

struct Search {
    uint32_t nodes = 0, budget = 0;
    STYLE style = STYLE_BALANCED;
    uint8_t specials = BATTLE_SIGNATURE;

    bool spent() const {
        return nodes > budget;
    }
};

int list_choices(BattleState const& state, Choice* out, uint8_t specials) {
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
            bool focal = state.units[action.unit_index].id == battle_party_id(0);
            if(specials >= BATTLE_SIGNATURE &&
               !(focal && specials == WITHOUT_FOCAL_SIGNATURE) &&
               battle_special_legal(state, action, BATTLE_SIGNATURE))
                out[n++] = {action, BATTLE_SIGNATURE};
            if(specials >= BATTLE_STARTER && !(focal && specials == WITHOUT_FOCAL_STARTER) &&
               battle_special_legal(state, action, BATTLE_STARTER))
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
    int const count = list_choices(state, choices, search.specials);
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
struct AbilityTurns {
    unsigned eligible = 0, in_range = 0;
};

AbilityTurns focal_abilities(BattleState const& state, Choice const* choices, int count) {
    AbilityTurns turns;
    auto& ap = game.party.members[0].ap;
    uint8_t existing = ap;
    ap = party_max_ap(game.party.members[0]);
    for(int i = 0; i < count; ++i) {
        auto const& choice = choices[i];
        uint8_t unit = choice.action.unit_index;
        if(unit == BATTLE_NO_UNIT || state.units[unit].id != battle_party_id(0))
            continue;
        turns.eligible |= 1u << choice.kind;
        if(choice.kind == BATTLE_NORMAL &&
           battle_unit_at(state, choice.action.destination) != BATTLE_NO_UNIT) {
            if(battle_special_legal(state, choice.action, BATTLE_STARTER))
                turns.in_range |= 1u << BATTLE_STARTER;
            if(battle_special_legal(state, choice.action, BATTLE_SIGNATURE))
                turns.in_range |= 1u << BATTLE_SIGNATURE;
        }
    }
    ap = existing;
    return turns;
}

Choice player_choice(BattleState const& state, uint32_t budget, STYLE style,
                     uint8_t specials = BATTLE_SIGNATURE, int max_depth = 16,
                     unsigned* opportunities = nullptr, AbilityTurns* focal = nullptr) {
    Choice choices[CHOICE_CAPACITY];
    int const count = list_choices(state, choices, specials);
    if(opportunities)
        for(int i = 0; i < count; ++i)
            *opportunities |= 1u << choices[i].kind;
    if(focal)
        *focal = focal_abilities(state, choices, count);
    Choice best = choices[count - 1];
    Search search{0, budget, style, specials};
    for(int depth = 1; depth <= max_depth; ++depth) {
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
void arrange(BattleState& state, STYLE style, uint8_t specials = BATTLE_SIGNATURE,
             int depth = 4) {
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
                Search search{0, 2000000, style, specials};
                int score = negamax(search, trial, depth, -BATTLE_SCORE_WIN - 1, BATTLE_SCORE_WIN + 1, 0);
                if(score > best_score) {
                    best_score = score;
                    best = trial;
                }
            }
    }
    state = best;
}

// ---- Playing --------------------------------------------------------------------------------

void equip(uint8_t slot, int item) {
    equipment_acquire((ITEM_ID)item);
    if(!equipment_equip(slot, (ITEM_ID)item))
        fail(std::string("cannot equip ") + ITEM_NAMES[item]);
}

void prepare_party(Setup const& setup, int pair, std::vector<int> const& movement_ranks) {
    memset(&game, 0, sizeof(game));
    for(size_t i = 0; i < setup.members.size(); ++i) {
        Member const& wanted = setup.members[i];
        if(wanted.traveler) {
            game.party.members[0] =
                party_new_member(NPC_ALDEN, SIM_MOVEMENTS[pair / ATTACK_CLASS_COUNT],
                                 SIM_ATTACKS[pair % ATTACK_CLASS_COUNT]);
            game.party.count = 1;
        } else if(wanted.fixed) {
            game.party.members[i] =
                party_new_member(wanted.companion, wanted.movement, wanted.attack);
            game.party.count = (uint8_t)(i + 1);
        } else {
            // Isolde offers once the wagon is home and Garrick is, Tessa once the orchard is
            // clear, Cuthbert once the honor guard is beaten, and Maud once the armor is.
            game.set_flag(FLAG_MOON_REPORTED);
            game.set_flag(FLAG_WATCHMAN_REPORTED);
            game.set_flag(FLAG_BRIAR_CLEAR);
            game.set_flag(FLAG_BELL_CLEAR);
            game.set_flag(FLAG_KNIGHT_REPORTED);
            if(!party_recruit(wanted.companion))
                fail("cannot recruit the companion");
        }
        PartyMember& member = game.party.members[i];
        member.level = (uint8_t)wanted.level;
        int const choices = wanted.level / 2;
        member.perk_ranks = (uint8_t)(movement_ranks[i] | (choices - movement_ranks[i]) << 3);
        if(!party_progress_valid(member))
            fail("invalid progression");
        for(int item : wanted.items)
            equip((uint8_t)i, item);
        member.hp = party_max_hp(member);
        member.ap = party_max_ap(member);
        // The drinks come last, after the equipment that sets the maximum.
        if(wanted.draught)
            member.hp = party_hp_ceiling(member);
        if(wanted.tea)
            member.ap = party_ap_ceiling(member);
    }
}

constexpr char const* SUPPLY_NAMES[] = {"potion", "elixir", "revive", "ether", "draught", "tea"};
static_assert(sizeof(SUPPLY_NAMES) / sizeof(*SUPPLY_NAMES) == SUPPLY_COUNT, "name every supply");

// Uses one supply as a careful player would between fights, from a stack that holds it. A supply
// with nobody to help is left in the pack, which is what a player would do.
void use_supply(std::string const& entry) {
    auto const parts = split(entry, ':');
    auto const id = (SUPPLY_ID)named(SUPPLY_NAMES, parts[0]);
    uint8_t target = SUPPLY_NO_TARGET;
    if(parts.size() > 1) {
        target = (uint8_t)std::stoi(parts[1]);
    } else if(id != SUPPLY_ELIXIR) {
        int best = -1;
        for(uint8_t i = 0; i < game.party.count; ++i) {
            PartyMember const& member = game.party.members[i];
            // Potions go to the member who is furthest from full, an Ether to the one with the
            // most AP missing, and a Revive to the first who has fallen.
            int need = 0;
            if(id == SUPPLY_POTION && member.hp && member.hp < party_max_hp(member))
                need = 1 + 100 * (party_max_hp(member) - member.hp) / party_max_hp(member);
            else if(id == SUPPLY_REVIVE && !member.hp)
                need = 1;
            else if(id == SUPPLY_ETHER && member.ap < party_max_ap(member))
                need = 1 + party_max_ap(member) - member.ap;
            else if(id == SUPPLY_FORTIFYING || id == SUPPLY_CLEARBELL)
                need = i == 0;
            if(need > best) {
                best = need;
                target = i;
            }
        }
    }
    game.supplies.quantity[id] = 1;
    supply_use(game.supplies, game.party, id, target);
}

bool play(Setup const& setup, int pair, std::vector<int> const& movement_ranks, STYLE style,
          int number) {
    prepare_party(setup, pair, movement_ranks);
    game.rng = (uint16_t)(((setup.seed + (uint32_t)number) * 2654435761u) >> 8) | 1;
    for(size_t fight = 0; fight <= setup.later.size(); ++fight) {
        if(fight)
            for(auto const& entry : setup.between)
                use_supply(entry);
        BattleState state;
        battle_begin(state, fight ? &setup.later[fight - 1] : &setup.encounter);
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
        if(state.result != BATTLE_VICTORY)
            return false;
        // The party carries what it has left into the next fight, with the recovery and the
        // experience that a victory gives.
        battle_finish(state);
    }
    return true;
}

struct StudyMember {
    int pair, level, movement_rank, attack_rank;
    std::array<int, SLOT_COUNT> items;
};

struct StudyBattle {
    uint32_t id, seed, nodes;
    int field, party_size, enemy_size, party_hp, enemy_hp, ap, style, specials, depth, formation;
    unsigned telemetry;
    std::array<StudyMember, PARTY_CAPACITY> members;
    std::array<int, BATTLE_SIDE_CAPACITY> enemies;
};

int scaled_hp(int hp, int percent) {
    return std::max(1, (hp * percent + 50) / 100);
}

void deploy(StudyBattle const& trial, BattleState& state) {
    static constexpr NPC_ID identities[] = {NPC_ALDEN, NPC_GARRICK, NPC_ELIZA, NPC_BRAM};
    game = {};
    game.party.count = (uint8_t)trial.party_size;
    game.rng = (uint16_t)((trial.seed * 2654435761u) >> 8) | 1;
    for(int i = 0; i < trial.party_size; ++i) {
        auto const& spec = trial.members[i];
        auto& member = game.party.members[i];
        if(spec.pair < 0 || spec.pair >= BATTLE_RULE_COUNT ||
           spec.level < 1 || spec.level > PARTY_MAX_LEVEL ||
           spec.movement_rank < 0 || spec.movement_rank > PERK_TRACK_RANKS ||
           spec.attack_rank < 0 || spec.attack_rank > PERK_TRACK_RANKS)
            fail("class study member out of range");
        member = party_new_member(identities[i], SIM_MOVEMENTS[spec.pair / ATTACK_CLASS_COUNT],
                                  SIM_ATTACKS[spec.pair % ATTACK_CLASS_COUNT]);
        member.level = (uint8_t)spec.level;
        member.perk_ranks = (uint8_t)(spec.movement_rank | (spec.attack_rank << 3));
        if(!party_progress_valid(member))
            fail("class study perk ranks exceed the level budget");
        for(int item : spec.items) {
            if(item < -1 || item >= ITEM_DEFINED_COUNT)
                fail("class study item out of range");
            if(item >= 0)
                equip((uint8_t)i, item);
        }
        member.hp = (uint8_t)scaled_hp(party_max_hp(member), trial.party_hp);
        int maximum = party_max_ap(member);
        member.ap = (uint8_t)(trial.ap < 0 ? maximum : std::min(trial.ap, maximum));
    }
    BattleEncounter encounter{battlefield_bit((uint8_t)trial.field), (uint8_t)trial.enemy_size, {}};
    for(int i = 0; i < trial.enemy_size; ++i) {
        if(trial.enemies[i] < 0 || trial.enemies[i] >= ENEMY_COUNT)
            fail("class study enemy out of range");
        encounter.enemies[i] = (uint8_t)trial.enemies[i];
    }
    encounter.ambush = encounter.enemies[0] == ENEMY_OSBERT;
    battle_begin(state, &encounter);
    if(state.ended)
        fail("invalid class study encounter");
    for(uint8_t i = 0; i < state.unit_count; ++i)
        if(state.units[i].team == BATTLE_ENEMY)
            state.units[i].hp = (uint8_t)scaled_hp(state.units[i].hp, trial.enemy_hp);
    if(trial.formation) {
        // Ablations start from the same formation as the complete build.
        uint8_t specials = trial.specials > BATTLE_SIGNATURE ? BATTLE_SIGNATURE
                                                            : (uint8_t)trial.specials;
        arrange(state, (STYLE)trial.style, specials, trial.formation);
    }
}

struct StudyMetrics {
    int party_damage = 0, starter_turns = 0, signature_turns = 0, starters = 0, signatures = 0;
    int attacks = 0, engagements = 0, perk_moves = 0, perk_attacks = 0;
    std::array<int, PARTY_CAPACITY> actions{};
};

struct AbilityMetrics {
    unsigned starter_in_range = 0, starter_eligible = 0, starter_used = 0;
    unsigned signature_in_range = 0, signature_eligible = 0, signature_used = 0;

    void record(BattleState const& state, AbilityTurns turns, Choice choice) {
        starter_in_range += (turns.in_range & (1u << BATTLE_STARTER)) != 0;
        signature_in_range += (turns.in_range & (1u << BATTLE_SIGNATURE)) != 0;
        starter_eligible += (turns.eligible & (1u << BATTLE_STARTER)) != 0;
        signature_eligible += (turns.eligible & (1u << BATTLE_SIGNATURE)) != 0;
        uint8_t unit = choice.action.unit_index;
        if(unit != BATTLE_NO_UNIT && state.units[unit].id == battle_party_id(0)) {
            starter_used += choice.kind == BATTLE_STARTER;
            signature_used += choice.kind == BATTLE_SIGNATURE;
        }
    }
};

int team_hp(BattleState const& state, BATTLE_TEAM team) {
    int hp = 0;
    for(uint8_t i = 0; i < state.unit_count; ++i)
        if(state.units[i].team == team)
            hp += state.units[i].hp;
    return hp;
}

int party_ap() {
    int ap = 0;
    for(uint8_t i = 0; i < game.party.count; ++i)
        ap += game.party.members[i].ap;
    return ap;
}

bool perk_changed_action(BattleState const& before, BattleState const& after, Choice choice) {
    if(choice.action.unit_index != BATTLE_NO_UNIT &&
       !(choice.kind == BATTLE_NORMAL ? battle_legal(before, choice.action)
                                      : battle_special_legal(before, choice.action, choice.kind)))
        return true;
    BattleState replay = before;
    apply(replay, choice);
    for(uint8_t i = 0; i < after.unit_count; ++i) {
        auto const& actual = after.units[i];
        auto const& without = replay.units[i];
        if(actual.cell != without.cell || actual.hp != without.hp || actual.ap != without.ap)
            return true;
    }
    return false;
}

// Compare the chosen action at successive ranks. This counts direct effects of perks, including
// passive defenses on enemy turns. Win-rate ablations also capture changes in what the AI chose.
void trace_perks(BattleState const& before, BattleState const& after,
                 std::array<uint8_t, PARTY_CAPACITY> const& before_ap,
                 Choice choice, StudyMetrics& metrics) {
    PartyPoints const restore;
    for(uint8_t slot = 0; slot < game.party.count; ++slot) {
        auto& member = game.party.members[slot];
        uint8_t ranks = member.perk_ranks;
        auto changed = [&](uint8_t decrement) {
            for(uint8_t i = 0; i < game.party.count; ++i)
                game.party.members[i].ap = before_ap[i];
            member.perk_ranks = (uint8_t)(ranks - decrement);
            bool effect = perk_changed_action(before, after, choice);
            member.perk_ranks = ranks;
            return effect;
        };
        if(party_movement_perk_rank(member))
            metrics.perk_moves += changed(1);
        if(party_attack_perk_rank(member))
            metrics.perk_attacks += changed(8);
        member.perk_ranks = ranks;
    }
}

void study_play(StudyBattle const& trial) {
    BattleState state;
    deploy(trial, state);
    StudyMetrics metrics;
    AbilityMetrics abilities;
    int initial_hp = team_hp(state, BATTLE_PARTY), initial_ap = party_ap();
    while(!state.ended && state.activations < 256) {
        Choice choice{{BATTLE_NO_UNIT, 0}, BATTLE_NORMAL};
        if(state.turn == BATTLE_PARTY) {
            unsigned opportunities = 0;
            AbilityTurns focal;
            choice = player_choice(state, trial.nodes, (STYLE)trial.style,
                                   (uint8_t)trial.specials, trial.depth, &opportunities,
                                   trial.telemetry & TRACE_ABILITIES ? &focal : nullptr);
            if(trial.telemetry & TRACE_ABILITIES)
                abilities.record(state, focal, choice);
            metrics.starter_turns += (opportunities & (1u << BATTLE_STARTER)) != 0;
            metrics.signature_turns += (opportunities & (1u << BATTLE_SIGNATURE)) != 0;
            metrics.starters += choice.kind == BATTLE_STARTER;
            metrics.signatures += choice.kind == BATTLE_SIGNATURE;
        } else {
            choice.action = battle_enemy_action(state);
            choice.kind = battle_enemy_attack_choice(state, choice.action);
        }

        BattleState before = state;
        // Preserve the AP before the real action for the rank comparisons, then retain its
        // actual cost once the comparison is finished.
        std::array<uint8_t, PARTY_CAPACITY> before_ap{};
        if(trial.telemetry & TRACE_PERKS)
            for(uint8_t slot = 0; slot < game.party.count; ++slot)
                before_ap[slot] = game.party.members[slot].ap;
        apply(state, choice);
        if(trial.telemetry & TRACE_PERKS)
            trace_perks(before, state, before_ap, choice, metrics);

        if(before.turn == BATTLE_PARTY && choice.action.unit_index != BATTLE_NO_UNIT) {
            auto const& actor = before.units[choice.action.unit_index];
            ++metrics.actions[actor.id & ~BATTLE_PARTY_SOURCE];
            bool attack = battle_unit_at(before, choice.action.destination) != BATTLE_NO_UNIT;
            int dealt = team_hp(before, BATTLE_ENEMY) - team_hp(state, BATTLE_ENEMY);
            metrics.party_damage += dealt;
            metrics.attacks += attack;
            metrics.engagements += !attack && dealt > 0;
        }
    }
    printf("%u %u %d %u %d %d %d %u %d %d %d %d %d %d %d %d %d %d %d %d %d %d", trial.id,
           trial.seed, state.ended && state.result == BATTLE_VICTORY, (unsigned)state.activations,
           initial_hp, team_hp(state, BATTLE_PARTY), team_hp(state, BATTLE_ENEMY),
           (unsigned)battle_living(state, BATTLE_PARTY), initial_ap - party_ap(), metrics.party_damage,
           metrics.attacks, metrics.engagements, metrics.starter_turns, metrics.signature_turns,
           metrics.starters, metrics.signatures, metrics.perk_moves, metrics.perk_attacks,
           metrics.actions[0], metrics.actions[1], metrics.actions[2], metrics.actions[3]);
    if(trial.telemetry & TRACE_ABILITIES)
        printf(" %u %u %u %u %u %u", abilities.starter_in_range, abilities.starter_eligible,
               abilities.starter_used, abilities.signature_in_range, abilities.signature_eligible,
               abilities.signature_used);
    putchar('\n');
    if(!state.ended)
        fail("unfinished class study battle");
}

void study() {
    StudyBattle trial{};
    while(std::cin >> trial.id) {
        if(!(std::cin >> trial.seed >> trial.field >> trial.party_size >> trial.enemy_size >>
             trial.party_hp >> trial.enemy_hp >> trial.ap >> trial.style >> trial.specials >>
             trial.depth >> trial.formation >> trial.nodes >> trial.telemetry) ||
           trial.field < 0 || trial.field >= BATTLEFIELD_COUNT ||
           trial.party_size <= 0 || trial.party_size > PARTY_CAPACITY ||
           trial.enemy_size <= 0 || trial.enemy_size > BATTLE_SIDE_CAPACITY ||
           trial.party_hp < 1 || trial.party_hp > 100 || trial.enemy_hp < 1 || trial.enemy_hp > 100 ||
           trial.ap < -1 || trial.ap > 5 || trial.style < 0 || trial.style >= STYLE_COUNT ||
           trial.specials < BATTLE_NORMAL || trial.specials > WITHOUT_FOCAL_SIGNATURE ||
           trial.depth < 1 || trial.depth > 16 || trial.formation < 0 || trial.formation > 4 ||
           !trial.nodes || trial.telemetry > (TRACE_PERKS | TRACE_ABILITIES))
            fail("invalid class study input");
        for(int i = 0; i < trial.enemy_size; ++i)
            if(!(std::cin >> trial.enemies[i]))
                fail("missing class study opponent");
        for(int i = 0; i < trial.party_size; ++i) {
            auto& member = trial.members[i];
            if(!(std::cin >> member.pair >> member.level >> member.movement_rank >> member.attack_rank))
                fail("incomplete class study member");
            for(auto& item : member.items)
                if(!(std::cin >> item))
                    fail("missing class study equipment slot");
        }
        study_play(trial);
    }
    if(!std::cin.eof())
        fail("invalid class study row");
}

Member parse_member(std::string const& text) {
    auto const parts = split(text, ':');
    Member member;
    if(parts[0] == "alden")
        member.traveler = true;
    else if(parts[0] == "isolde")
        member.companion = NPC_ISOLDE;
    else if(parts[0] == "tessa")
        member.companion = NPC_TESSA;
    else if(parts[0] == "cuthbert")
        member.companion = NPC_CUTHBERT;
    else if(parts[0] == "maud")
        member.companion = NPC_MAUD;
    else if(parts[0] == "eliza")
        member = Member{false, NPC_ELIZA, true, MOVEMENT_STEP, ATTACK_SHOOT};
    else if(parts[0] == "brenna")
        member = Member{false, NPC_BRENNA, true, MOVEMENT_VAULT, ATTACK_IMPACT};
    else if(parts[0] == "tamsin")
        member = Member{false, NPC_TAMSIN, true, MOVEMENT_VAULT, ATTACK_ARC};
    else if(parts[0] == "matthias")
        member = Member{false, NPC_MATTHIAS, true, MOVEMENT_STEP, ATTACK_BLAST};
    else if(parts[0] == "voss")
        member = Member{false, NPC_VOSS, true, MOVEMENT_GLIDE, ATTACK_RECOIL};
    else if(parts[0] != "garrick")
        fail("a member is alden, garrick, isolde, tessa, cuthbert, maud, eliza, brenna, tamsin, "
             "matthias or voss");
    for(size_t i = 1; i < parts.size(); ++i) {
        auto const field = split(parts[i], '=');
        if(field.size() != 2)
            fail("a member setting is name=value: " + parts[i]);
        if(field[0] == "level")
            member.level = std::stoi(field[1]);
        else if(field[0] == "items")
            for(auto const& item : split(field[1], '+'))
                member.items.push_back(named(ITEM_NAMES, item));
        else if(field[0] == "drink")
            for(auto const& drink : split(field[1], '+')) {
                if(drink != "draught" && drink != "tea")
                    fail("a drink is draught or tea: " + drink);
                (drink == "draught" ? member.draught : member.tea) = true;
            }
        else
            fail("unknown member setting: " + field[0]);
    }
    if(member.level < 1 || member.level > PARTY_MAX_LEVEL)
        fail("level out of range");
    return member;
}

} // namespace

int main(int argc, char** argv) {
    if(argc == 2 && !std::strcmp(argv[1], "--study")) {
        study();
        return 0;
    }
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
            // He never fights any other way.
            setup.encounter.ambush = setup.encounter.enemies[0] == ENEMY_OSBERT;
        } else if(option == "--then") {
            BattleEncounter next{};
            for(auto const& name : split(value, '+')) {
                if(next.enemy_count == BATTLE_SIDE_CAPACITY)
                    fail("too many enemies");
                next.enemies[next.enemy_count++] = (uint8_t)named(ENEMY_NAMES, name);
            }
            setup.later.push_back(next);
        } else if(option == "--between") {
            setup.between = split(value, '+');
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
    for(auto& next : setup.later)
        next.fields = setup.encounter.fields;
    if(!setup.encounter.enemy_count || setup.members.empty() || !setup.members[0].traveler)
        fail("give --enemies, and --member alden first");
    if(setup.members.size() > PARTY_CAPACITY || setup.games < 1 || !setup.nodes ||
       first < 0 || first > last || last >= BATTLE_RULE_COUNT)
        fail("invalid encounter sweep");
    std::vector<int> minimum_ranks;
    for(auto const& member : setup.members)
        minimum_ranks.push_back(std::max(0, member.level / 2 - (int)PERK_TRACK_RANKS));

    for(int pair = first; pair <= last; ++pair) {
        // Try every way of spending each member's perk choices in every style, and report the
        // best.
        std::vector<int> ranks = minimum_ranks, best_ranks = ranks;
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
                  ranks[at] == std::min(setup.members[at].level / 2, (int)PERK_TRACK_RANKS)) {
                ranks[at] = minimum_ranks[at];
                ++at;
            }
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
