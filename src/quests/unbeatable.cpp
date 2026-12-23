#include "quests/unbeatable.h"

#include "dialog.h"
#include "encounter.h"
#include "equipment.h"
#include "logic/story.h"
#include "map_positions.h"
#include "sfx.h"
#include <string.h>

static constexpr uint8_t BERTRAM_EXPERIENCE = 40, BERTRAM_GOLD = 60;

// Whatever tells the traveler of Sir Bertram first starts the quest.
RPG_NOINLINE static void begin() {
    if(!game.get_flag(FLAG_BERTRAM_STARTED))
        quest_start(QUEST_UNBEATABLE);
}

// Each says it once, at the end of whatever else there is to say. Bram waits until the traveler may
// leave the village.
RPG_NOINLINE void bertram_rumor(NPC_ID id) {
    if(game.get_flag(FLAG_BERTRAM_STARTED))
        return;
    if(id == NPC_LINUS)
        dialog::unbeatable::linus();
    else if(id == NPC_DUNN)
        dialog::unbeatable::dunn();
    else if(game.get_flag(FLAG_TROUBLE_REPORTED))
        dialog::unbeatable::bram();
    else
        return;
    begin();
}

// Greta knows where her guest has gone, once he has all his gear and nobody has looked for him.
RPG_NOINLINE void bertram_greta_talk() {
    if(!game.get_flag(FLAG_BERTRAM_STARTED))
        dialog::unbeatable::greta_mop();
    else if(bertram_gear_found() && !game.get_flag(FLAG_BERTRAM_THREAD))
        dialog::unbeatable::greta_waiting();
}

RPG_NOINLINE void bertram_ballad() {
    dialog_show(dialog::unbeatable::ballad_title());
    dialog_show(dialog::unbeatable::ballad_tarn());
    dialog_show(dialog::unbeatable::ballad_tor());
    dialog_show(dialog::unbeatable::ballad_crag());
    if(game.get_flag(FLAG_BERTRAM_REPORTED)) {
        dialog_show(dialog::unbeatable::ballad_last());
        return;
    }
    dialog_show(dialog::unbeatable::ballad_torn());
    begin();
}

// The plaques at the three caves, in the order of the boards. Someone corrects them all in the end.
RPG_NOINLINE void bertram_plaque(uint8_t site) {
    bool const after = game.get_flag(FLAG_BERTRAM_REPORTED);
    if(site == 0)
        dialog_show(after ? dialog::unbeatable::plaque_tarn_after()
                          : dialog::unbeatable::plaque_tarn());
    else if(site == 1)
        dialog_show(after ? dialog::unbeatable::plaque_tor_after()
                          : dialog::unbeatable::plaque_tor());
    else
        dialog_show(after ? dialog::unbeatable::plaque_crag_after()
                          : dialog::unbeatable::plaque_crag());
    begin();
}

// His story and the true version of it are scenes. In between he is out, and after both he sews.
RPG_NOINLINE void bertram_talk() {
    if(game.get_flag(FLAG_BERTRAM_REPORTED))
        dialog::unbeatable::table_bertram();
    else
        game.set_flag(FLAG_CUTSCENE_PENDING);
}

RPG_NOINLINE void bertram_linnet_talk() {
    if(game.get_flag(FLAG_BERTRAM_REPORTED))
        dialog::unbeatable::table_linnet();
    else
        game.set_flag(FLAG_CUTSCENE_PENDING);
}

RPG_NOINLINE void bertram_tale_played() {
    begin();
    game.set_flag(FLAG_BERTRAM_HIRED);
}

// The end of a fight goes straight on into its scene, from the black of the battle.
RPG_NOINLINE void bertram_fight_won() {
    game.set_flag(FLAG_CUTSCENE_PENDING);
}

RPG_NOINLINE void bertram_basket() {
    if(!bertram_gear_found())
        return;
    if(game.get_flag(FLAG_BERTRAM_REPORTED)) {
        dialog_show(dialog::unbeatable::basket_after());
        return;
    }
    dialog_show(dialog::unbeatable::basket());
    game.set_flag(FLAG_BERTRAM_THREAD);
}

// The pieces of the thread, from the inn's door to the shore, and then the cave.
struct ThreadPiece {
    uint8_t x, y;
};

template <TilePos... POS> struct Thread {
    static_assert(((POS.area == AREA_OUTDOOR) && ...));
    static constexpr ThreadPiece PROGMEM PIECES[] = {{POS.x, POS.y}...};
};

using RedThread = Thread<positions::ThreadInn, positions::ThreadWestStreet, positions::ThreadWestCorner, positions::ThreadCastleCorner, positions::ThreadCastleWall, positions::ThreadVeteran, positions::ThreadHesper, positions::ThreadNorthStreet, positions::ThreadChandler, positions::ThreadGate, positions::ThreadFence, positions::ThreadMeadow, positions::ThreadOrchard, positions::ThreadSouthRoad, positions::ThreadLake, positions::ThreadBridge, positions::ThreadNorthBank, positions::ThreadRidge, positions::ThreadRoad, positions::ThreadBend, positions::ThreadRiverside, positions::ThreadCoast, positions::ThreadShore, positions::StrandCaveEntrance>;

// The thread itself says where to go next: the marker is on the piece after the nearest one.
RPG_NOINLINE bool bertram_thread_marker(uint8_t area, TilePos& out) {
    constexpr uint8_t COUNT = sizeof(RedThread::PIECES) / sizeof(ThreadPiece);
    if(area != AREA_OUTDOOR)
        return false;
    ThreadPiece pieces[COUNT];
    memcpy_P(pieces, RedThread::PIECES, sizeof(pieces));
    uint8_t next = 0;
    if(game.area == AREA_OUTDOOR) {
        uint8_t const x = (uint8_t)((game.player.x + FOOT_CENTER_X) >> TILE_SHIFT),
                      y = (uint8_t)((game.player.y + FOOT_CENTER_Y) >> TILE_SHIFT);
        uint8_t nearest = UINT8_MAX;
        for(uint8_t i = 0; i < COUNT - 1; ++i) {
            uint8_t const dx = pieces[i].x > x ? pieces[i].x - x : x - pieces[i].x,
                          dy = pieces[i].y > y ? pieces[i].y - y : y - pieces[i].y;
            if((uint8_t)(dx + dy) < nearest) {
                nearest = (uint8_t)(dx + dy);
                next = (uint8_t)(i + 1);
            }
        }
    }
    out = {AREA_OUTDOOR, pieces[next].x, pieces[next].y};
    return true;
}

RPG_NOINLINE void bertram_truth_played() {
    game.set_flag(FLAG_BERTRAM_REPORTED);
    equipment_acquire(ITEM_HEROS_COAT);
    sfx_play(SFX_CHEST_OPEN);
    dialog_show(dialog::unbeatable::heros_coat());
    quest_award_reward(QUEST_UNBEATABLE, BERTRAM_EXPERIENCE, BERTRAM_GOLD);
    story_show_rewards();
}
