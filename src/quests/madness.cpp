#include "quests/madness.h"

#include "chunk.h"
#include "npc.h"
#include "sfx.h"
#include "tile_ids.h"

namespace madness {

RPG_NOINLINE static bool rotate(FLAG idol) {
    game.flags.write_bits(idol, 2, (game.flags.read_bits(idol, 2) + 1) & 3);
    sfx_play(SFX_SCRAPE_OPEN);
    return aligned(idol);
}

RPG_NOINLINE void turn(FLAG idol) {
    if(!rotate(idol))
        return;
    if(open()) {
        sfx_play(SFX_DOOR_UNLOCK);
        dialog::madness::opened();
    } else {
        dialog::madness::aligned();
    }
}

RPG_NOINLINE void treasure() {
    if(game.get_flag(FLAG_ROYAL_CHEST)) {
        dialog_show(dialog::madness::empty());
        return;
    }
    game.set_flag(FLAG_ROYAL_CHEST);
    if(game.gold < UINT16_MAX)
        ++game.gold;
    sfx_play(SFX_CHEST_OPEN);
    dialog::madness::treasure();
}

RPG_NOINLINE void won() {
    quest_select(QUEST_MADNESS);
    if(game.get_flag(FLAG_DRAGON_BEATEN)) {
        npc_leave_scene(NPC_HOODED_FIGURE);
        dialog::madness::victory();
    } else if(game.get_flag(FLAG_MALREC_BEATEN))
        dialog::madness::fallen();
    else
        dialog::madness::pause();
}

RPG_NOINLINE void erase_circle() {
    constexpr auto center = positions::RitualCircle;
    for(uint8_t y = center.y - 2; y <= center.y + 2; ++y)
        for(uint8_t x = center.x - 3; x <= center.x + 3; ++x)
            set_tile({center.area, x, y},
                     x == center.x ? DUNGEON_TILE_FLOOR_CRACKED : DUNGEON_TILE_FLOOR_A);
}

RPG_NOINLINE void circle() {
    quest_select(QUEST_MADNESS);
    if(!game.get_flag(FLAG_DRAGON_BEATEN)) {
        game.set_flag(FLAG_CUTSCENE_PENDING);
        return;
    }
    game.set_flag(FLAG_CIRCLE_BROKEN);
    erase_circle();
    sfx_play(SFX_GUARDIAN_CRUMBLE);
    dialog::madness::quiet();
    if(dialog::madness::sentence() == dialog::madness::SENTENCE::ABBEY) {
        game.set_flag(FLAG_ABBEY_CUSTODY);
        dialog::madness::abbey();
    } else {
        dialog::madness::prison();
    }
}

RPG_NOINLINE void visit() {
    if(game.get_flag(FLAG_ABBEY_CUSTODY))
        dialog::madness::chores();
    else
        dialog::madness::complaint();
}

RPG_NOINLINE void home() {
    if(game.get_flag(FLAG_PIE)) {
        dialog::madness::after();
        return;
    }
    dialog::madness::pie();
    game.set_flag(FLAG_PIE);
    quest_award_reward(QUEST_MADNESS, 100, 0);
}

} // namespace madness
