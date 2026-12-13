#include "quests/rubbings.h"

#include "dialog.h"
#include "quests/fallen_brother.h"
#include "logic/story.h"
#include "logic/village_services.h"
#include "npc.h"
#include "quests/reader_of_marks.h"
#include "sfx.h"

static constexpr uint8_t RUBBINGS_EXPERIENCE = 30, RUBBINGS_GOLD = 60;

// Edda gives the paper and charcoal to a traveler who will copy the marks.
static inline void offer_the_kit() {
    if(dialog::rubbings::offer()) {
        dialog::rubbings::accept();
        quest_start(QUEST_RUBBINGS);
        quest_select(QUEST_RUBBINGS);
    } else {
        dialog::rubbings::decline();
    }
}

RPG_NOINLINE static void talk_to_edda() {
    if(game.get_flag(FLAG_RUBBINGS_SHOWN)) {
        dialog::rubbings::farewell();
    } else if(!game.get_flag(FLAG_RUBBINGS_STARTED)) {
        offer_the_kit();
    } else if(rubbings_all_copied()) {
        dialog::rubbings::reading();
        game.set_flag(FLAG_RUBBINGS_SHOWN);
    } else {
        dialog::rubbings::waiting();
    }
}

// Anselm reads the copies Edda sent. The quest ends with his reward, and he asks for quiet; the
// scene that follows (CUTSCENE_COPIES_TAKEN) has him carry the copies to the abbot.
RPG_NOINLINE static void anselm_reads() {
    dialog::rubbings::anselm_reads();
    game.set_flag(FLAG_RUBBINGS_REPORTED);
    dialog::rubbings::anselm_asks();
    quest_award_reward(QUEST_RUBBINGS, RUBBINGS_EXPERIENCE, RUBBINGS_GOLD);
    story_show_rewards();
    dialog::rubbings::anselm_thanks();
    // He takes the copies to the abbot, and the traveler sees him go.
    game.set_flag(FLAG_CUTSCENE_PENDING);
}

RPG_NOINLINE bool rubbings_talk(NPC_ID id) {
    if(id == NPC_EDDA) {
        // The first word with Edda ends the search for someone who can read the marks, and she
        // goes on to the paper and charcoal in the same conversation.
        reader_of_marks_met_edda();
        if(game.get_flag(FLAG_FALLEN_REPORTED))
            dialog::fallen_brother::archive();
        else
            talk_to_edda();
        return true;
    }
    if(id == NPC_ANSELM && game.get_flag(FLAG_RUBBINGS_SHOWN)) {
        if(game.get_flag(FLAG_FALLEN_NOTEBOOK))
            fallen_anselm();
        else if(game.get_flag(FLAG_RUBBINGS_REPORTED))
            dialog::rubbings::anselm_after();
        else
            anselm_reads();
        return true;
    }
    return false;
}

// The mark that the traveler stands on or beside is the nearest of the four, which are far apart.
RPG_NOINLINE uint8_t rubbings_site_here() {
    uint8_t x = (uint8_t)((game.player.x + FOOT_CENTER_X) >> TILE_SHIFT),
            y = (uint8_t)((game.player.y + FOOT_CENTER_Y) >> TILE_SHIFT);
    uint8_t nearest = RUBBING_EAST;
    uint16_t nearest_distance = UINT16_MAX;
    for(uint8_t site = 0; site < RUBBING_SITES; ++site) {
        TilePos mark = rubbing_mark(site);
        uint16_t distance = (uint16_t)((x > mark.x ? x - mark.x : mark.x - x) +
                                       (y > mark.y ? y - mark.y : mark.y - y));
        if(distance < nearest_distance) {
            nearest = site;
            nearest_distance = distance;
        }
    }
    return nearest;
}

// The copy is made in the scene; the paper keeps it. A scene that was skipped is made as well.
RPG_NOINLINE void rubbings_copied_here() {
    game.set_flag((FLAG)(FLAG_RUBBED_EAST + rubbings_site_here()));
}
