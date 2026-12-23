#include "quests/madness.h"

#include "chunk.h"
#include "companions.h"
#include "logic/story.h"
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
    if(familiar_malrec_talk()) {
        if(game.get_flag(FLAG_FAMILIAR_REPORTED))
            rose_rumor(NPC_HOODED_FIGURE);
        return;
    }
    if(game.get_flag(FLAG_ABBEY_CUSTODY))
        dialog::madness::chores();
    else
        dialog::madness::complaint();
}

// What Eliza has heard of Malrec, and of the bridge that the traveler came home by.
RPG_NOINLINE static void news() {
    if(game.get_flag(FLAG_ABBEY_CUSTODY))
        dialog::homecoming::abbey_news();
    else
        dialog::homecoming::keep_news();
    if(game.get_flag(FLAG_BRIDGE_BUILT))
        dialog::homecoming::bridge_built_news();
    else
        dialog::homecoming::bridge_open_news();
}

// Each companion who came home with the traveler has a word, and a few care how Malrec was kept
// or whether the bridge is built. Alden and at most three companions fill the party.
RPG_NOINLINE static void companion_word(NPC_ID id) {
    bool const abbey = game.get_flag(FLAG_ABBEY_CUSTODY);
    switch(id) {
        case NPC_GARRICK:
            dialog::homecoming::garrick();
            break;
        case NPC_BRENNA:
            dialog::homecoming::brenna();
            break;
        case NPC_JORY:
            dialog::homecoming::jory();
            break;
        case NPC_MATTHIAS:
            if(abbey)
                dialog::homecoming::matthias_abbey();
            else
                dialog::homecoming::matthias_keep();
            break;
        case NPC_TAMSIN:
            if(game.get_flag(FLAG_BRIDGE_BUILT))
                dialog::homecoming::tamsin_built();
            else
                dialog::homecoming::tamsin_open();
            break;
        case NPC_VOSS:
            dialog::homecoming::voss();
            break;
        case NPC_ISOLDE:
            dialog::homecoming::isolde();
            break;
        case NPC_TESSA:
            dialog::homecoming::tessa();
            break;
        case NPC_CUTHBERT:
            if(abbey)
                dialog::homecoming::cuthbert_abbey();
            else
                dialog::homecoming::cuthbert_keep();
            break;
        case NPC_MAUD:
            dialog::homecoming::maud();
            break;
        default:
            break;
    }
}

RPG_NOINLINE static void companions_react() {
    for(uint8_t index = 0; index < companion_count(); ++index)
        companion_word(companion_id(index));
}

RPG_NOINLINE void home() {
    if(game.get_flag(FLAG_PIE)) {
        if(!familiar_eliza_talk())
            dialog::madness::after();
        return;
    }
    dialog::madness::pie();
    game.set_flag(FLAG_PIE);
    quest_award_reward(QUEST_MADNESS, 100, 0);
    // The news of the road home, and then the party's reactions, close the story's last beat.
    news();
    companions_react();
}

} // namespace madness
