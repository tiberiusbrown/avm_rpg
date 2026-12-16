#pragma once

#include "dialog.h"
#include "enemy_spawn.h"
#include "madness.h"
#include "mechanisms.h"

namespace madness {
inline constexpr BattleEncounter PROGMEM RATS = battle_encounter(
    BATTLEFIELDS_DUNGEON, ENEMY_GIANT_RAT, ENEMY_GIANT_RAT, ENEMY_GIANT_RAT, ENEMY_GIANT_RAT);
inline constexpr BattleEncounter PROGMEM LOOSE =
    battle_encounter(BATTLEFIELDS_DUNGEON, ENEMY_GHOST, ENEMY_ZOMBIE, ENEMY_GIANT_SPIDER);
inline constexpr BattleEncounter PROGMEM FIRST =
    battle_encounter(BATTLEFIELDS_DUNGEON, ENEMY_MUSHROOM, ENEMY_BRUTE, ENEMY_GIANT_BAT);
inline constexpr BattleEncounter PROGMEM SECOND =
    battle_encounter(BATTLEFIELDS_DUNGEON, ENEMY_FLOATING_EYE, ENEMY_SNAKE, ENEMY_GIANT_BEETLE);
inline constexpr BattleEncounter PROGMEM WIZARD =
    battle_encounter(BATTLEFIELDS_DUNGEON, ENEMY_MALREC);
inline constexpr BattleEncounter PROGMEM DRAGON =
    battle_encounter(BATTLEFIELDS_RITUAL, ENEMY_DRAGON);

struct Banquet : EnemyHooks {
    static bool available() {
        return open();
    }

    static void after_victory() {
        dialog::madness::cleared();
    }
};

struct Cells : EnemyHooks {
    static bool available() {
        return game.get_flag(FLAG_BANQUET_CLEAR);
    }

    static void after_victory() {
        dialog::madness::missing();
    }
};

struct Summons : EnemyHooks {
    static constexpr bool actorless = true;

    static bool available() {
        return false;
    }

    static void after_victory() {
        won();
    }
};
} // namespace madness

using VenlorEnemies =
    TypeList<EnemySpawn<positions::BanquetRats, &madness::RATS, 16, ENEMY_WANDER, SPEED_NORMAL, 0,
                        RESPAWN_NEVER, madness::Banquet>,
             EnemySpawn<positions::LooseMonsters, &madness::LOOSE, 27, ENEMY_WANDER, SPEED_NORMAL,
                        0, RESPAWN_NEVER, madness::Cells>,
             EnemySpawn<positions::FirstSummons, &madness::FIRST, 28, ENEMY_WANDER, SPEED_NORMAL, 0,
                        RESPAWN_NEVER, madness::Summons>,
             EnemySpawn<positions::SecondSummons, &madness::SECOND, 29, ENEMY_WANDER, SPEED_NORMAL,
                        0, RESPAWN_NEVER, madness::Summons>,
             EnemySpawn<positions::WizardDuel, &madness::WIZARD, 31, ENEMY_WANDER, SPEED_NORMAL, 0,
                        RESPAWN_NEVER, madness::Summons>,
             EnemySpawn<positions::LastDragon, &madness::DRAGON, 38, ENEMY_WANDER, SPEED_NORMAL, 0,
                        RESPAWN_NEVER, madness::Summons>>;

namespace handler_impl {

template <TilePos POS> void private_drawing(Dialog<POS>) {
    if(player_just_interacted<POS>()) {
        dialog_show(dialog::madness::drawing());
        if(party_contains(NPC_MATTHIAS))
            dialog::madness::wings();
    }
}

template <> struct AreaPassages<AREA_VENLOR> {
    static constexpr Passage TABLE[] = {{positions::VenlorDoor, positions::VenlorExit, -1}};
};

template <> struct AreaPassages<AREA_RITUAL> {
    static constexpr Passage TABLE[] = {{positions::RitualDoor, positions::RitualExit, -1}};
};

template <> inline constexpr TilePos AREA_EXIT<AREA_VENLOR> = positions::VenlorExit;
template <> inline constexpr TilePos AREA_EXIT<AREA_RITUAL> = positions::RitualExit;

template <TilePos POS> void venlor_door(Gameplay<POS>) {
    if(game.get_flag(FLAG_EDDA_PLAN) && player_just_interacted<POS>()) {
        sfx_play(SFX_DOOR_UNLOCK);
        game.set_flag(FLAG_VENLOR_OPEN);
        teleport_player<positions::VenlorSpawn>(NORTH);
    }
}

template <TilePos POS> void venlor_door(Dialog<POS>) {
    if(!game.get_flag(FLAG_EDDA_PLAN) && player_just_interacted<POS>())
        dialog_show(game.get_flag(FLAG_VENLOR_KEY) ? dialog::madness::wait()
                                                   : dialog::madness::locked());
}

template <TilePos POS> void turn_idol(Dialog<POS>) {
    constexpr auto idol = POS == positions::WestIdol   ? FLAG_WEST_IDOL
                          : POS == positions::EastIdol ? FLAG_EAST_IDOL
                                                       : FLAG_SOUTH_IDOL;
    if(!madness::aligned(idol) && player_just_interacted<POS>())
        madness::turn(idol);
}

template <TilePos POS> void hall_gate(Tiles<POS>) {
    if(madness::open())
        set_tile<POS>(DUNGEON_TILE_ARCHWAY);
}

template <TilePos POS> void cell_gate(Tiles<POS>) {
    if(game.get_flag(FLAG_BANQUET_CLEAR))
        set_tile<POS>(DUNGEON_TILE_ARCHWAY);
}

template <TilePos POS> void cell_gate(Dialog<POS>) {
    if(!game.get_flag(FLAG_BANQUET_CLEAR) && player_just_interacted<POS>())
        dialog_show(dialog::madness::shut());
}

template <TilePos POS> void royal_chest(Dialog<POS>) {
    if(player_just_interacted<POS>())
        madness::treasure();
}

template <TilePos POS> void royal_chest(Tiles<POS>) {
    if(game.get_flag(FLAG_ROYAL_CHEST))
        set_tile<POS>(DUNGEON_TILE_CHEST_OPEN);
}

template <TilePos POS> void ritual_door(Tiles<POS>) {
    if(!game.get_flag(FLAG_CELLS_CLEAR))
        set_tile<POS>(DUNGEON_TILE_PORTCULLIS);
}

template <TilePos POS> void ritual_door(Gameplay<POS> tag) {
    if(game.get_flag(FLAG_CELLS_CLEAR))
        take_passage(tag);
}

template <TilePos POS> void final_circle(Dialog<POS>) {
    if(game.get_flag(FLAG_CELLS_CLEAR) && !game.get_flag(FLAG_CIRCLE_BROKEN) &&
       player_just_interacted<POS>())
        madness::circle();
}

template <TilePos POS> void final_circle(Tiles<POS>) {
    if(game.get_flag(FLAG_CIRCLE_BROKEN))
        madness::erase_circle();
}

template <TilePos POS> void malrec_bars(Dialog<POS>) {
    if(game.get_flag(FLAG_CIRCLE_BROKEN) && !game.get_flag(FLAG_ABBEY_CUSTODY) &&
       player_just_interacted<POS>())
        madness::visit();
}

template <TilePos POS> void soles_board(Tiles<POS>) {
    if(game.get_flag(FLAG_CIRCLE_BROKEN) && game.get_flag(FLAG_BRIDGE_BUILT))
        set_tile<POS>(TILE_SIGN);
}

template <TilePos POS> void soles_board(Dialog<POS>) {
    if(game.get_flag(FLAG_CIRCLE_BROKEN) && game.get_flag(FLAG_BRIDGE_BUILT) &&
       player_just_interacted<POS>())
        dialog_show(dialog::madness::board());
}

template <TilePos POS> void venlor_notice(Dialog<POS>) {
    if(player_just_interacted<POS>())
        dialog_show(dialog::madness::sign());
}

template <TilePos POS> void royal_plaque(Dialog<POS>) {
    if(player_just_interacted<POS>())
        dialog_show(dialog::madness::plaque());
}

template <TilePos POS> void autobiography(Dialog<POS>) {
    if(player_just_interacted<POS>())
        dialog_show(dialog::madness::book());
}

template <TilePos POS> void dragon_label(Dialog<POS>) {
    if(player_just_interacted<POS>())
        dialog_show(dialog::madness::label());
}

template <TilePos POS> void cell_label(Dialog<POS>) {
    if(player_just_interacted<POS>())
        dialog_show(dialog::madness::animals());
}
} // namespace handler_impl
