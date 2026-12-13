#include "quests/shorter_road.h"

#include "chunk.h"
#include "logic/story.h"
#include "sfx.h"

namespace bridge {

RPG_NOINLINE static void enlist(bool first) {
    if(game.party.count >= PARTY_CAPACITY) {
        dialog::shorter_road::full();
    } else if(first ? dialog::shorter_road::recruit() : dialog::shorter_road::again()) {
        dialog::shorter_road::join();
        party_recruit(NPC_TAMSIN);
    } else {
        dialog::shorter_road::stay();
    }
}

RPG_NOINLINE static void accept() {
    game.set_flag(FLAG_BRIDGE_ACCEPTED);
    quest_select(QUEST_SHORTER_ROAD);
    if(game.get_flag(BEETLES)) {
        dialog::shorter_road::early();
        dialog::shorter_road::instructions();
    } else {
        dialog::shorter_road::bugs();
    }
}

RPG_NOINLINE static void row(bool west) {
    sfx_play(SFX_WATER_SPLASH);
    if(west) {
        game.clear_flag(FLAG_PUNT_RETURN);
        teleport_player<positions::WestLanding>(NORTH);
    } else {
        // The work boat can always return a volunteer who arrived from the village bank.
        game.set_flag(FLAG_PUNT_RETURN);
        teleport_player<positions::EastLanding>(EAST);
    }
}

RPG_NOINLINE void tamsin() {
    if(open()) {
        enlist(false);
    } else if(length() == 3) {
        game.clear_flag(FLAG_PUNT_RETURN);
        game.set_flag(FLAG_BRIDGE_BUILT);
        quest_award_reward(QUEST_SHORTER_ROAD, 30, 60);
        quest_select(game.get_flag(FLAG_EDDA_PLAN) ? QUEST_MADNESS
                     : game.get_flag(FLAG_BRAM_WARNED) ? QUEST_LAST_CROSSING
                     : game.get_flag(FLAG_MINE_STAIR) ? QUEST_HOLLOW_MOUNTAIN
                                                      : QUEST_FIFTH_SEAL);
        story_show_rewards();
        enlist(true);
    } else if(!game.get_flag(FLAG_BRIDGE_ACCEPTED)) {
        if(dialog::shorter_road::offer_job())
            accept();
        else
            dialog::shorter_road::decline();
    } else if(aligned()) {
        if(dialog::shorter_road::ride()) {
            if(!game.get_flag(FLAG_HAULING_LINE)) {
                dialog::shorter_road::punt();
                game.set_flag(FLAG_HAULING_LINE);
            }
            row(true);
        } else {
            dialog::shorter_road::wait();
        }
    } else {
        if(game.get_flag(BEETLES))
            dialog::shorter_road::instructions();
        else
            dialog::shorter_road::bugs();
        if(game.get_flag(FLAG_PUNT_RETURN) && dialog::shorter_road::return_west())
            row(true);
    }
}

RPG_NOINLINE void bell() {
    sfx_play(SFX_CRYSTAL_CHIME);
    if(length() == 3) {
        dialog_show(dialog::shorter_road::across());
        return;
    }
    if(!game.get_flag(FLAG_BRIDGE_ACCEPTED)) {
        if(!dialog::shorter_road::bell()) {
            dialog::shorter_road::decline();
            return;
        }
        accept();
    } else if(!dialog::shorter_road::return_east()) {
        dialog::shorter_road::wait();
        return;
    }
    row(false);
}

RPG_NOINLINE void roll(bool north) {
    if(!game.get_flag(FLAG_BRIDGE_ACCEPTED)) {
        dialog_show(dialog::shorter_road::plans());
    } else if(!game.get_flag(BEETLES)) {
        dialog::shorter_road::bugs();
    } else if(game.player.facing != (north ? SOUTH : NORTH)) {
        dialog::shorter_road::wrong();
    } else {
        uint8_t const next = pushes(north) + 1;
        game.flags.write_bits(north ? FLAG_NORTH_RUNNER : FLAG_SOUTH_RUNNER, 2, next);
        sfx_play(SFX_BOULDER_ROLL);
        if(aligned())
            dialog::shorter_road::second();
        else if(next == 2)
            dialog::shorter_road::first();
    }
}

RPG_NOINLINE void reset() {
    if(game.get_flag(FLAG_HAULING_LINE)) {
        dialog_show(dialog::shorter_road::fixed());
        return;
    }
    game.flags.write_bits(FLAG_NORTH_RUNNER, 4, 0);
    sfx_play(SFX_LEVER_OFF);
    dialog_show(dialog::shorter_road::reset());
}

RPG_NOINLINE void loop() {
    if(!game.get_flag(FLAG_HAULING_LINE)) {
        dialog_show(dialog::shorter_road::bare());
        return;
    }
    game.set_flag(FLAG_LINE_LOOPED);
    sfx_play(SFX_LEVER_ON);
    dialog_show(dialog::shorter_road::loop());
}

RPG_NOINLINE void haul() {
    if(!game.get_flag(FLAG_LINE_LOOPED)) {
        dialog_show(dialog::shorter_road::loose());
        return;
    }
    if(length() == 3)
        return;
    uint8_t const next = length() + 1;
    game.flags.write_bits(FLAG_DECK_LENGTH, 2, next);
    sfx_play(SFX_BOULDER_ROLL);
    if(next == 3) {
        dialog::shorter_road::last();
        teleport_player<positions::WestLanding>(EAST);
        game.set_flag(FLAG_CUTSCENE_PENDING);
    } else {
        dialog_show(next == 1 ? dialog::shorter_road::one() : dialog::shorter_road::two());
    }
}

} // namespace bridge
