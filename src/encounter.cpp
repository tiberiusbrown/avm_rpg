#include "encounter.h"
#include "companions.h"

#include "logic/enemy_catalog.h"

namespace {
NPC_ID pending_enemy;
NPC_ID active_enemy;
bool practice_due;

// Malrec's practice sessions summon the beaten creatures again, and end with his fall.
bool practicing() {
    return !game.get_flag(FLAG_MALREC_BEATEN);
}

// The wilderness's defeat bits are one run (FLAG_WILD_FIRST), read and cleared sixteen at a time:
// a call to get_flag costs about 1,400 cycles on the guest, and 51 of them were a quarter of the
// load of a save. `wild_summoned_word` holds the bits of the spawns that he summons again.
constexpr uint16_t wild_summoned_word(unsigned word) {
    uint16_t bits = 0;
    for(unsigned bit = 0; bit < 16; ++bit) {
        unsigned const index = ENEMY_WILD_FIRST + word * 16 + bit;
        if(index < ENEMY_SPAWN_COUNT && AuthoredEnemies::resummoned[index])
            bits |= (uint16_t)(1u << bit);
    }
    return bits;
}

// A catalog of fewer spawns, a test fixture's, has no wilderness, and its first run is the plain
// loop.
constexpr unsigned PLAIN_SPAWNS =
    ENEMY_SPAWN_COUNT < ENEMY_WILD_FIRST ? ENEMY_SPAWN_COUNT : ENEMY_WILD_FIRST;
constexpr unsigned WILD_WORDS = (ENEMY_DEFEAT_WILD_COUNT + 15) / 16;

// Out of line: inside the exploration loop it would add to every battle's stack.
RPG_NOINLINE bool defeated_respawnable() {
    for(unsigned i = 0; i < PLAIN_SPAWNS; ++i)
        if(AuthoredEnemies::resummoned[i] && game.get_flag(enemy_defeated_flag_at(i)))
            return true;
    for(unsigned word = 0; word < WILD_WORDS; ++word)
        if(game.flags.read_bits(FLAG_WILD_FIRST + word * 16, 16) & wild_summoned_word(word))
            return true;
    return false;
}

template <typename> struct EncounterHooks;

template <typename... Spawns, std::size_t... I>
struct EncounterHooks<TypeList<EnemySite<Spawns, I>...>> {
    static BattleEncounter const PROGMEM* before(NPC_ID id) {
        BattleEncounter const PROGMEM* battle = nullptr;
        (void)((id == EnemySite<Spawns, I>::id && (battle = Spawns::prepare_battle(), true)) || ...);
        return battle;
    }

    static void victory(NPC_ID id) {
        (void)((id == EnemySite<Spawns, I>::id && (Spawns::hooks::victory(), true)) || ...);
    }

    static void after(NPC_ID id) {
        (void)((id == EnemySite<Spawns, I>::id && (Spawns::hooks::after_victory(), true)) || ...);
    }

    static void lost(NPC_ID id) {
        (void)((id == EnemySite<Spawns, I>::id && (Spawns::hooks::after_loss(), true)) || ...);
    }

    static bool actorless(NPC_ID id) {
        return ((Spawns::hooks::actorless && id == EnemySite<Spawns, I>::id) || ...);
    }
};

using Hooks = EncounterHooks<AuthoredEnemies::sites>;

// Whether an enemy is there to be fought: its actor stands in this area, or it has none to stand.
bool present(NPC_ID id) {
    return Hooks::actorless(id) || (npc_find(id) && npc_location(id).area == game.area);
}
} // namespace

EnemyPursuit enemy_pursuit(NPC_ID id) {
    auto const& rules = AuthoredEnemies::pursuit[id - NPC_ENEMY_FIRST];
    return {rules.detect, rules.disengage, rules.leash};
}

void encounter_contact(NPC_ID id) {
#if !defined(RPG_ENEMY_CATALOG_HEADER) && !defined(RPG_DISABLE_ENEMY_SPAWNS)
    // Even at contact distance the bedroom rat waits for the Party tutorial.
    if(id == NPC_GIANT_RAT && !game.get_flag(FLAG_MENU_PARTY))
        return;
#endif
    if(npc_is_enemy(id) && (!pending_enemy || id < pending_enemy))
        pending_enemy = id;
}

bool encounter_pending() {
    return pending_enemy != NPC_NONE;
}

NPC_ID encounter_active_enemy() {
    return active_enemy;
}

void encounter_restore() {
    pending_enemy = NPC_NONE;
    active_enemy = NPC_NONE;
    if(practicing()) {
        practice_due = !game.practice_timer && defeated_respawnable();
    } else {
        game.practice_timer = 0;
        practice_due = false;
    }
}

bool encounter_save_valid() {
    for(unsigned i = ENEMY_SPAWN_COUNT; i < ENEMY_DEFEAT_CAPACITY; ++i)
        if(game.get_flag(enemy_defeated_flag_at(i)))
            return false;

    return game.practice_timer <= PRACTICE_DELAY_FRAMES &&
           (!game.practice_timer || defeated_respawnable());
}

bool practice_tick() {
    if(game.practice_timer && !--game.practice_timer)
        practice_due = defeated_respawnable();
    return practice_due;
}

void practice_reset() {
    game.practice_timer = 0;
    for(unsigned i = 0; i < PLAIN_SPAWNS; ++i)
        if(AuthoredEnemies::resummoned[i])
            game.clear_flag(enemy_defeated_flag_at(i));
    for(unsigned word = 0; word < WILD_WORDS; ++word) {
        uint16_t const first = FLAG_WILD_FIRST + word * 16;
        game.flags.write_bits(first, 16,
                              game.flags.read_bits(first, 16) & ~wild_summoned_word(word));
    }
    practice_due = false;
}

void defeat_reset() {
    shop_requested = 0;
    encounter_restore();
}

// Keep the victory work out of the battle search's stack and read the identity back from
// the active encounter once the battle screen has returned.
RPG_NOINLINE static void finish_victory() {
    NPC_ID const id = active_enemy;
    game.set_flag(enemy_defeated_flag(id));
    if(!practicing()) {
        game.practice_timer = 0;
        practice_due = false;
    } else if(AuthoredEnemies::resummoned[id - NPC_ENEMY_FIRST]) {
        game.practice_timer = PRACTICE_DELAY_FRAMES;
        practice_due = false;
    }
    npc_retire_enemy(id);
    Hooks::victory(id);
    world_reclaim_workspace();
    companions_regroup();
    // A victory that asks for a scene, or for another battle, goes on from black.
    if(!game.get_flag(FLAG_CUTSCENE_PENDING) && !pending_enemy)
        fade_world_in();
    Hooks::after(id);
    active_enemy = NPC_NONE;
}

// A duel lost is no defeat: nobody falls, and the duel may be fought again.
RPG_NOINLINE static void finish_duel_loss() {
    NPC_ID const id = active_enemy;
    world_reclaim_workspace();
    companions_regroup();
    fade_world_in();
    Hooks::lost(id);
    active_enemy = NPC_NONE;
}

// What follows a battle. A victory, and a duel lost, go on in the world; a defeat of the party ends
// the game, and so does leaving to Load or New Game.
RPG_NOINLINE static PLAY_EXIT finish_battle(PLAY_EXIT exit) {
    if(exit == PLAY_CONTINUE) {
        finish_victory();
    } else if(exit == PLAY_DUEL_LOST) {
        finish_duel_loss();
        return PLAY_CONTINUE;
    } else if(exit == PLAY_GAME_OVER) {
        defeat_reset();
    }
    return exit;
}

RPG_NOINLINE PLAY_EXIT encounter_run() {
    NPC_ID id = pending_enemy;
    pending_enemy = NPC_NONE;
    if(!id || !present(id))
        return PLAY_CONTINUE;

    auto battle = Hooks::before(id);
    dialog_close();
    if(!battle) {
        npc_retire_enemy(id);
        return PLAY_CONTINUE;
    }
    if(!present(id))
        return PLAY_CONTINUE;
    if(!battle_encounter_valid(battle)) {
        npc_retire_enemy(id);
        return PLAY_CONTINUE;
    }

    active_enemy = id;
    return finish_battle(battle_show(battle));
}
