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
    quest_announce_start(QUEST_FALLEN_BROTHER);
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

bool rubbing_available(uint8_t site) {
    return game.area == AREA_OUTDOOR && game.get_flag(FLAG_RUBBINGS_STARTED) && !rubbed(site) &&
           !(site == RUBBING_RUINS && game.get_flag(FLAG_GARRICK_AT_RUINS) &&
             !game.get_flag(FLAG_RUINS_SEEN) && npc_find(NPC_GARRICK));
}

bool rubbing_eligible(uint8_t site) {
    return rubbing_available(site) && (site == RUBBING_EAST || rubbing_ready(site)) &&
           game.player_is_in_region({rubbing_mark(site), 2, 2});
}

RPG_NOINLINE uint8_t rubbings_site_here() {
    for(uint8_t site = 0; site < RUBBING_SITES; ++site)
        if(rubbing_eligible(site))
            return site;
    return RUBBING_SITES;
}

RPG_NOINLINE void rubbings_copied_here() {
    uint8_t site = rubbings_site_here();
    if(site < RUBBING_SITES)
        game.set_flag((FLAG)(FLAG_RUBBED_EAST + site));
}

// Local guidance takes priority. Far away the map points to the first
// unfinished task, while the Journal still names all four places.
static uint8_t target(bool local_only) {
    uint8_t first = RUBBING_SITES;
    for(uint8_t site = 0; site < RUBBING_SITES; ++site) {
        if(rubbed(site))
            continue;
        if(first == RUBBING_SITES)
            first = site;
        TilePos mark = rubbing_mark(site);
        bool wide = site < RUBBING_QUARRY;
        TileRegion box{{mark.area, (uint8_t)(mark.x - (wide ? 4 : 3)), (uint8_t)(mark.y - 3)},
                       (uint8_t)(site == RUBBING_EAST ? 10
                                 : wide               ? 8
                                                      : 9),
                       (uint8_t)(wide ? 8 : 7)};
        if(game.player_is_in_region(box))
            return site;
    }
    return local_only ? (uint8_t)RUBBING_SITES : first;
}

char const PROGMEM* Quest<QUEST_RUBBINGS>::objective() {
    if(status() != QUEST_ACTIVE)
        return nullptr;
    if(game.get_flag(FLAG_RUBBINGS_SHOWN))
        return dialog::rubbings::objective_anselm();
    if(rubbings_all_copied())
        return dialog::rubbings::objective_edda();
    switch(target(true)) {
        case RUBBING_EAST:
            return dialog::rubbings::survey();
        case RUBBING_OAK:
            return rubbing_ready(RUBBING_OAK) ? dialog::rubbings::copy_oak()
                                              : dialog::rubbings::trace_oak();
        case RUBBING_QUARRY:
            return rubbing_ready(RUBBING_QUARRY) ? dialog::rubbings::copy_quarry()
                                                 : dialog::rubbings::divert();
        case RUBBING_RUINS:
            return rubbing_ready(RUBBING_RUINS) ? dialog::rubbings::copy_ruins()
                                                : dialog::rubbings::push();
        default:
            return dialog::rubbings::objective_copy();
    }
}

bool Quest<QUEST_RUBBINGS>::marker(uint8_t area, TilePos& out) {
    using namespace positions;
    if(game.get_flag(FLAG_RUBBINGS_SHOWN))
        return quest_fixed_marker<ScriptoriumDoor>(area, out) ||
               quest_actor_marker<AnselmDesk>(NPC_ANSELM, area, out);
    uint8_t site = target(false);
    if(site == RUBBING_SITES)
        return quest_fixed_marker<ArchiveDoor>(area, out) ||
               quest_actor_marker<EddaTable>(NPC_EDDA, area, out);
    if(area != AREA_OUTDOOR)
        return false;
    if(rubbing_ready(site))
        out = rubbing_mark(site);
    else if(site == RUBBING_EAST)
        return quest_fixed_marker<MeadowSurvey>(area, out);
    else if(site == RUBBING_OAK)
        return quest_fixed_marker<OakOldCut>(area, out);
    else if(site == RUBBING_QUARRY)
        return quest_fixed_marker<QuarryBrake>(area, out);
    else
        out = {RuinsMark.area, RuinsMark.x + 1, RuinsMark.y};
    return true;
}
