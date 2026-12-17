#include "encounter.h"
#include "companions.h"

#include "logic/enemy_catalog.h"

namespace {
NPC_ID pending_enemy;
NPC_ID active_enemy;
bool remember_due;

// The curse that lets the world remember its dead ends with Malrec: after his fall nothing returns.
bool remembering() {
    return !game.get_flag(FLAG_MALREC_BEATEN);
}

bool defeated_respawnable() {
    for(unsigned i = 0; i < ENEMY_SPAWN_COUNT; ++i)
        if(AuthoredEnemies::remembers[i] && game.get_flag(enemy_defeated_flag_at(i)))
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
    if(remembering()) {
        remember_due = !game.remember_timer && defeated_respawnable();
    } else {
        game.remember_timer = 0;
        remember_due = false;
    }
}

bool encounter_save_valid() {
    for(unsigned i = ENEMY_SPAWN_COUNT; i < ENEMY_DEFEAT_CAPACITY; ++i)
        if(game.get_flag(enemy_defeated_flag_at(i)))
            return false;

    return game.remember_timer <= REMEMBER_DELAY_FRAMES &&
           (!game.remember_timer || defeated_respawnable());
}

bool remember_tick() {
    if(game.remember_timer && !--game.remember_timer)
        remember_due = defeated_respawnable();
    return remember_due;
}

void remember_reset() {
    game.remember_timer = 0;
    for(unsigned i = 0; i < ENEMY_SPAWN_COUNT; ++i)
        if(AuthoredEnemies::remembers[i])
            game.clear_flag(enemy_defeated_flag_at(i));
    remember_due = false;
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
    if(!remembering()) {
        game.remember_timer = 0;
        remember_due = false;
    } else if(AuthoredEnemies::remembers[id - NPC_ENEMY_FIRST]) {
        game.remember_timer = REMEMBER_DELAY_FRAMES;
        remember_due = false;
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
