#include "cutscenes.h"

#include "cutscene.h"
#include "dialog.h"
#include "logic/story.h"
#include "map_positions.h"
#include "npc.h"
#include "sfx.h"

// The Unbeatable Sir Bertram (quests/unbeatable.h). Six scenes: Sir Bertram fights a mop at the inn
// until the news comes; how he really fared at the tarn, the tor, or the crag, which nobody tells;
// Linnet on the shore; the Beast, which knocks him out of his coat; the plaque; and the mop again,
// which is him this time.

namespace {

constexpr uint8_t ALDEN = 0, BERTRAM = 1, LINNET = 2, MOP = 3, GRETA = 4, CROWD = 5, PELL = 7;
constexpr uint8_t BEAST = 3, OTHER_BEAST = 4, COAT = 6, PLAQUE = 7, LID = 8;
constexpr uint8_t ALDEN_ROW = 0, PELL_ROW = 1, GUEST_ROW = 8, OTHER_GUEST_ROW = 10, GRETA_ROW = 14,
                  WOLF_ROW = 17, SPIDER_ROW = 19, SLIME_ROW = 22, BRUTE_ROW = 25,
                  MANTICORE_ROW = 44;
constexpr uint8_t FLAT = cutscene_static_row(NPC_STATIC_BERTRAM_FLAT),
                  BOOTS = cutscene_static_row(NPC_STATIC_BERTRAM_BOOTS),
                  PARCEL = cutscene_static_row(NPC_STATIC_BERTRAM_PARCEL),
                  MOP_UP = cutscene_static_row(NPC_STATIC_MOP),
                  MOP_FLAT = cutscene_static_row(NPC_STATIC_MOP_DOWN),
                  TORN_COAT = cutscene_static_row(NPC_STATIC_TORN_COAT),
                  POT_LID = cutscene_static_row(NPC_STATIC_POT_LID),
                  BRASS_PLAQUE = cutscene_static_row(NPC_STATIC_PLAQUE);

constexpr TilePos from(TilePos origin, int8_t dx, int8_t dy) {
    return {origin.area, (uint8_t)(origin.x + dx), (uint8_t)(origin.y + dy)};
}

// The lobby, counted from the middle of its floor, three tiles west of the table.
constexpr TilePos in_lobby(int8_t dx, int8_t dy) {
    return from(positions::BertramTable, (int8_t)(dx - 3), dy);
}

constexpr TilePos in_den(int8_t dx, int8_t dy) {
    return from(positions::StrandStage, dx, dy);
}

constexpr TilePos on_shore(int8_t dx, int8_t dy) {
    return from(positions::StrandCaveEntrance, dx, dy);
}

RPG_NOINLINE bool step(uint8_t actor, TilePos to, DIRECTION then, uint8_t pace = 2) {
    cutscene_walk(actor, to, pace);
    sfx_play(SFX_STEP);
    if(!cutscene_wait_actors())
        return false;
    cutscene_face(actor, then);
    return true;
}

RPG_NOINLINE void slide(uint8_t actor, TilePos to) {
    cutscene_walk(actor, to, 1, CUTSCENE_WALK_SLIDE);
}

RPG_NOINLINE bool hit(TilePos at, SFX sound, uint8_t frames) {
    sfx_play(sound);
    cutscene_effect(0, CUTSCENE_EFFECT_BURST, at);
    return cutscene_wait(frames);
}

RPG_NOINLINE bool close(uint8_t frames) {
    return cutscene_wait(frames) && cutscene_fade_out(6);
}

// Greta behind her counter, and two guests who have heard it before.
RPG_NOINLINE void fill_lobby() {
    cutscene_set_scene(in_lobby(0, 0));
    cutscene_place(GRETA, GRETA_ROW, positions::GretaPost, EAST);
    cutscene_place(CROWD, GUEST_ROW, in_lobby(-1, -1), SOUTH);
    cutscene_place(CROWD + 1, OTHER_GUEST_ROW, in_lobby(2, -1), SOUTH);
    cutscene_place(MOP, MOP_UP, in_lobby(1, 0), SOUTH);
    cutscene_place(BERTRAM, BERTRAM_ROW, in_lobby(0, 0), EAST);
}

// He runs at the mop, and the mop goes down.
RPG_NOINLINE bool fell_mop() {
    cutscene_walk(BERTRAM, in_lobby(-1, 0), 2, CUTSCENE_WALK_SLIDE);
    if(!cutscene_wait_actors() || !cutscene_wait(10))
        return false;
    cutscene_walk(BERTRAM, in_lobby(0, 0), 1);
    if(!cutscene_wait_actors())
        return false;
    cutscene_place(MOP, MOP_FLAT, in_lobby(1, 0), SOUTH);
    return hit(in_lobby(1, 0), SFX_CLASH, 30);
}

// Counted from the middle of the site's floor. The scenes below ask for each cell as they need it,
// because a position kept across a wait costs stack beneath every frame that the wait draws.
RPG_NOINLINE TilePos at_site(int8_t dx, int8_t dy) {
    if(game.area == AREA_TARN_CAVE)
        return from({positions::TarnSlimes.area, positions::TarnSlimes.x, positions::TarnSlimes.y},
                    dx, dy);
    if(game.area == AREA_TOR_CAVE)
        return from({positions::TorBrute.area, positions::TorBrute.x, positions::TorBrute.y}, dx,
                    dy);
    return from({positions::CragSpiders.area, positions::CragSpiders.x, positions::CragSpiders.y},
                dx, dy);
}

// The column of the way in, which is where they come from and leave by.
RPG_NOINLINE TilePos way_in(int8_t dy) {
    return at_site(game.area == AREA_CRAG_CAVE, dy);
}

RPG_NOINLINE uint8_t sites_cleared() {
    uint8_t cleared = 0;
    for(uint8_t site = 0; site < 3; ++site)
        cleared += bertram_site_cleared(site);
    return cleared;
}

// The blow that would have finished him goes into the coat, whose seams burst one after another. It
// lies beside him then, for her to mend.
RPG_NOINLINE bool coat_tears() {
    cutscene_place(BERTRAM, FLAT, at_site(0, 0), SOUTH);
    for(uint8_t i = 0; i < 3; ++i)
        if(!hit(at_site(0, 0), SFX_ARROW_HIT, 14))
            return false;
    cutscene_place(COAT, TORN_COAT, at_site(1, 0), SOUTH);
    return cutscene_wait(40);
}

// The ceiling lands on him, and only his boots stick out.
RPG_NOINLINE bool fall_at_tarn() {
    cutscene_place(BEAST, SLIME_ROW, at_site(0, -1), SOUTH, CUTSCENE_ARRIVE_BLINK);
    if(!cutscene_wait(CUTSCENE_ARRIVAL_FRAMES))
        return false;
    sfx_play(SFX_FALL);
    slide(BEAST, at_site(0, 0));
    if(!cutscene_wait_actors())
        return false;
    cutscene_place(BERTRAM, BOOTS, at_site(0, 1), SOUTH);
    if(!hit(at_site(0, 0), SFX_SMASH, 50))
        return false;
    cutscene_walk(BEAST, at_site(4, 0), 3, CUTSCENE_WALK_LEAVE);
    if(!cutscene_wait_actors())
        return false;
    return cutscene_wait(20);
}

// The brute throws him at the rock, and the rock gives him back.
RPG_NOINLINE bool fall_at_tor() {
    cutscene_place(BEAST, BRUTE_ROW, at_site(2, 0), WEST);
    if(!cutscene_wait(20) || !step(BEAST, at_site(1, 0), WEST, 1))
        return false;
    for(uint8_t i = 0; i < 2; ++i) {
        if(!hit(at_site(0, 0), SFX_STRIKE, 4))
            return false;
        cutscene_face(BERTRAM, EAST);
        slide(BERTRAM, at_site(-3, 0));
        if(!cutscene_wait_actors() || !hit(at_site(-3, 0), SFX_SMASH, 6))
            return false;
        slide(BERTRAM, at_site(0, 0));
        if(!cutscene_wait_actors())
            return false;
    }
    cutscene_place(BERTRAM, FLAT, at_site(0, 0), SOUTH);
    if(!hit(at_site(0, 0), SFX_SMASH, 40))
        return false;
    cutscene_walk(BEAST, at_site(5, 0), 3, CUTSCENE_WALK_LEAVE);
    return cutscene_wait_actors() && cutscene_wait(20);
}

// Two spiders put him away for later.
RPG_NOINLINE bool fall_at_crag() {
    cutscene_place(BEAST, SPIDER_ROW, at_site(-3, 0), EAST);
    cutscene_place(OTHER_BEAST, SPIDER_ROW, at_site(3, 0), WEST);
    if(!cutscene_wait(20))
        return false;
    cutscene_walk(BEAST, at_site(-1, 0), 1);
    cutscene_walk(OTHER_BEAST, at_site(1, 0), 1);
    if(!cutscene_wait_actors())
        return false;
    sfx_play(SFX_SWEEP);
    cutscene_effect(0, CUTSCENE_EFFECT_SWIRL, at_site(0, 0), 60);
    if(!cutscene_wait(40))
        return false;
    cutscene_place(BERTRAM, PARCEL, at_site(0, 0), SOUTH);
    if(!cutscene_wait(50))
        return false;
    cutscene_walk(BEAST, at_site(-5, 0), 3, CUTSCENE_WALK_LEAVE);
    cutscene_walk(OTHER_BEAST, at_site(5, 0), 3, CUTSCENE_WALK_LEAVE);
    return cutscene_wait_actors() && cutscene_wait(20);
}

// His piece of gear, and his own version of what happened here.
RPG_NOINLINE bool fall_told() {
    cutscene_set_scene(at_site(0, 0));
    cutscene_place(ALDEN, ALDEN_ROW, at_site(0, 0), SOUTH);
    if(!cutscene_fade_in(5))
        return false;
    sfx_play(SFX_CHEST_OPEN);
    dialog_show(game.area == AREA_TARN_CAVE  ? dialog::unbeatable::helmet()
                : game.area == AREA_TOR_CAVE ? dialog::unbeatable::shield()
                                             : dialog::unbeatable::sword());
    cutscene_place(BERTRAM, BERTRAM_ROW, way_in(4), NORTH);
    if(!step(BERTRAM, way_in(1), NORTH, 1) || !step(BERTRAM, at_site(0, 1), NORTH, 1))
        return false;
    if(game.area == AREA_TARN_CAVE)
        dialog::unbeatable::scene_tarn();
    else if(game.area == AREA_TOR_CAVE)
        dialog::unbeatable::scene_tor();
    else
        dialog::unbeatable::scene_crag();
    return cutscene_fade_out(8);
}

// A flashback, to how it was.
RPG_NOINLINE bool fall_shown() {
    if(!cutscene_caption(dialog::unbeatable::caption_fall()))
        return false;
    cutscene_set_scene(at_site(0, 0));
    cutscene_place(BERTRAM, BERTRAM_ROW, at_site(0, 1), NORTH);
    if(!cutscene_fade_in(8) || !step(BERTRAM, at_site(0, 0), SOUTH) || !cutscene_wait(30))
        return false;
    if(game.area == AREA_TARN_CAVE)
        return fall_at_tarn();
    if(game.area == AREA_TOR_CAVE)
        return fall_at_tor();
    return fall_at_crag();
}

// Somebody in gray comes in after every fall, and goes to the coat. What she does shows a little
// more each time, in whatever order the sites are found: something flashes in her hand, then she
// takes the coat and drags him off, and then it is a needle.
RPG_NOINLINE bool gray_figure() {
    cutscene_place(LINNET, LINNET_HOOD_ROW, way_in(4), NORTH);
    if(!step(LINNET, way_in(1), NORTH) || !step(LINNET, at_site(0, 1), NORTH))
        return false;
    if(game.area == AREA_CRAG_CAVE) {
        sfx_play(SFX_SWEEP);
        if(!cutscene_wait(16) || !coat_tears())
            return false;
    }
    return cutscene_wait(24) && step(LINNET, at_site(1, 1), NORTH) && cutscene_wait(16);
}

// He looks round for the monster, finds none, and draws his conclusion.
RPG_NOINLINE bool wins() {
    cutscene_face(BERTRAM, WEST);
    if(!cutscene_wait(24))
        return false;
    cutscene_face(BERTRAM, EAST);
    if(!cutscene_wait(24))
        return false;
    cutscene_face(BERTRAM, SOUTH);
    sfx_play(SFX_VICTORY);
    if(game.area == AREA_TARN_CAVE)
        dialog::unbeatable::scene_woke_tarn();
    else if(game.area == AREA_TOR_CAVE)
        dialog::unbeatable::scene_woke_tor();
    else
        dialog::unbeatable::scene_woke_crag();
    return cutscene_wait(20);
}

// He wakes in his mended coat, back where he fell, with nobody about: she puts him where he will not
// wonder.
RPG_NOINLINE bool wakes() {
    if(!cutscene_fade_out(6))
        return false;
    cutscene_set_scene(at_site(0, 0));
    cutscene_place(BERTRAM, FLAT, at_site(0, 0), SOUTH);
    if(!cutscene_fade_in(6) || !cutscene_wait(40))
        return false;
    cutscene_place(BERTRAM, BERTRAM_ROW, at_site(0, 0), SOUTH);
    return cutscene_wait(20) && wins();
}

RPG_NOINLINE bool gray_mending() {
    // Stitch by stitch, and then she sees that he is waking.
    for(uint8_t i = 0; i < 3; ++i) {
        sfx_play(SFX_PLATE_UP);
        if(!cutscene_wait(24))
            return false;
    }
    // The coat is whole, and it goes back on him.
    cutscene_remove(COAT);
    sfx_play(SFX_SWEEP);
    if(!cutscene_wait(30) || !step(LINNET, at_site(2, 1), WEST, 1) || !cutscene_wait(20))
        return false;
    // She is gone before he is on his feet.
    cutscene_walk(LINNET, way_in(4), 2, CUTSCENE_WALK_LEAVE);
    if(!cutscene_wait_actors() || !cutscene_wait(20))
        return false;
    cutscene_place(BERTRAM, BERTRAM_ROW, at_site(0, 0), SOUTH);
    return cutscene_wait(20) && wins();
}

RPG_NOINLINE bool gray_work() {
    if(sites_cleared() == 2) {
        // The coat first, and then him, by the boots, and round the corner.
        cutscene_remove(COAT);
        sfx_play(SFX_SWEEP);
        slide(BERTRAM, way_in(0));
        if(!step(LINNET, way_in(1), NORTH) || !cutscene_wait_actors() || !cutscene_wait(24))
            return false;
        sfx_play(SFX_SCRAPE_OPEN);
        cutscene_walk(BERTRAM, way_in(4), 3, CUTSCENE_WALK_SLIDE);
        cutscene_walk(LINNET, way_in(5), 3, CUTSCENE_WALK_SLIDE);
        return cutscene_wait(100);
    }
    sfx_play(SFX_CRYSTAL_CHIME);
    cutscene_effect(1, CUTSCENE_EFFECT_CASCADE, at_site(1, 0), sites_cleared() == 1 ? 20 : 120);
    if(sites_cleared() == 1)
        return cutscene_wait(16);
    return cutscene_wait(40) && gray_mending();
}

// She stands outside as well, and steps back out of sight.
RPG_NOINLINE bool gray_outside() {
    TilePos at;
    int8_t away = -6, row = 1;
    if(game.area == AREA_TARN_CAVE)
        at = {positions::TarnCaveEntrance.area, positions::TarnCaveEntrance.x,
              positions::TarnCaveEntrance.y};
    else if(game.area == AREA_TOR_CAVE) {
        // The river runs west of this one.
        at = {positions::TorCaveEntrance.area, positions::TorCaveEntrance.x,
              positions::TorCaveEntrance.y};
        away = 5;
        row = 2;
    } else {
        at = {positions::CragCaveEntrance.area, positions::CragCaveEntrance.x,
              positions::CragCaveEntrance.y};
    }
    if(!cutscene_fade_out(4))
        return false;
    cutscene_set_scene(at);
    cutscene_place(LINNET, LINNET_HOOD_ROW, from(at, -1, row), NORTH);
    if(!cutscene_fade_in(5) || !cutscene_wait(40))
        return false;
    cutscene_walk(LINNET, from(at, away, row), 2, CUTSCENE_WALK_LEAVE);
    return cutscene_wait(60);
}

} // namespace

bool cutscene_bertram_tale() {
    cutscene_leave_player(in_lobby(-3, 2), NORTH);
    fill_lobby();
    cutscene_place(ALDEN, ALDEN_ROW, in_lobby(-1, 1), EAST);
    if(!cutscene_fade_in(5) || !cutscene_wait(16))
        return false;
    dialog::unbeatable::scene_tale();
    if(!fell_mop())
        return false;
    dialog::unbeatable::scene_tale_struck();
    sfx_play(SFX_VICTORY);
    if(!cutscene_wait(40))
        return false;

    // Pell comes in out of breath, and everybody looks at Sir Bertram.
    sfx_play(SFX_DOOR_OPEN);
    cutscene_place(PELL, PELL_ROW, positions::StonehavenInnExit, NORTH);
    if(!step(PELL, in_lobby(0, 2), NORTH, 1))
        return false;
    dialog::unbeatable::scene_tale_pell();
    cutscene_face(ALDEN, EAST);
    cutscene_face(CROWD, EAST);
    cutscene_face(CROWD + 1, WEST);
    cutscene_face(BERTRAM, SOUTH);
    if(!cutscene_wait(50))
        return false;

    // The inn empties, and he turns up behind the counter.
    cutscene_walk(CROWD, in_lobby(-7, -1), 1, CUTSCENE_WALK_LEAVE);
    cutscene_walk(CROWD + 1, in_lobby(7, -1), 1, CUTSCENE_WALK_LEAVE);
    cutscene_walk(PELL, positions::StonehavenInnExit, 1, CUTSCENE_WALK_LEAVE);
    cutscene_pan(in_lobby(-2, 0), 40);
    if(!step(BERTRAM, in_lobby(-3, 0), SOUTH, 2))
        return false;
    cutscene_remove(MOP);
    if(!step(ALDEN, in_lobby(-1, 2), WEST) || !step(ALDEN, in_lobby(-3, 2), NORTH))
        return false;
    dialog::unbeatable::scene_tale_counter();
    if(!step(BERTRAM, in_lobby(0, 0), SOUTH))
        return false;
    cutscene_walk(BERTRAM, positions::StonehavenInnExit, 2, CUTSCENE_WALK_LEAVE);
    if(!cutscene_wait_actors())
        return false;
    sfx_play(SFX_DOOR_CLOSE);
    return close(16);
}

// He tells it, and then the cave shows it.
bool cutscene_bertram_fall() {
    cutscene_leave_player(at_site(0, 0), SOUTH);
    if(!fall_told() || !fall_shown())
        return false;
    // The spiders wrapped it up with him.
    if(game.area != AREA_CRAG_CAVE && !coat_tears())
        return false;
    if(!gray_figure() || !gray_work())
        return false;
    if(sites_cleared() < 3 && (!wakes() || !gray_outside()))
        return false;
    return cutscene_fade_out(6);
}

// She waits beside the way down, with her hood up until she has seen who it is.
bool cutscene_bertram_lunch() {
    TilePos const came{positions::StrandCaveEntrance.area,
                       (uint8_t)((game.player.x + FOOT_CENTER_X) >> TILE_SHIFT),
                       (uint8_t)((game.player.y + FOOT_CENTER_Y) >> TILE_SHIFT)};
    cutscene_leave_player(on_shore(1, 1), WEST);
    cutscene_set_scene(on_shore(0, 0));
    cutscene_place(LINNET, LINNET_HOOD_ROW, on_shore(0, 1), SOUTH);
    cutscene_place(ALDEN, ALDEN_ROW, came, SOUTH);
    if(!cutscene_fade_in(5) || !cutscene_wait(16) || !step(ALDEN, on_shore(1, 1), WEST))
        return false;
    cutscene_face(LINNET, EAST);
    if(!cutscene_wait(30))
        return false;
    cutscene_place(LINNET, LINNET_ROW, on_shore(0, 1), EAST, CUTSCENE_ARRIVE_BLINK);
    if(!cutscene_wait(CUTSCENE_ARRIVAL_FRAMES + 20))
        return false;
    dialog::unbeatable::scene_lunch();
    dialog::unbeatable::scene_lunch_brother();
    cutscene_walk(LINNET, on_shore(0, 0), 2, CUTSCENE_WALK_LEAVE);
    return cutscene_wait_actors() && close(24);
}

bool cutscene_bertram_verse() {
    cutscene_leave_player(in_den(-3, 1), EAST);
    cutscene_set_scene(in_den(0, 0));
    cutscene_place(PLAQUE, BRASS_PLAQUE, positions::StrandPlaque, SOUTH);
    cutscene_place(ALDEN, ALDEN_ROW, in_den(-3, 1), EAST);
    cutscene_place(BERTRAM, BERTRAM_ROW, in_den(-2, 0), EAST);
    if(!cutscene_fade_in(5) || !step(BERTRAM, in_den(-1, 0), EAST))
        return false;
    sfx_play(SFX_RUMBLE);
    cutscene_place(BEAST, MANTICORE_ROW, in_den(3, -1), WEST, CUTSCENE_ARRIVE_SMOKE);
    if(!cutscene_wait(CUTSCENE_ARRIVAL_FRAMES))
        return false;
    dialog::unbeatable::scene_verse();
    if(!step(BEAST, in_den(0, 0), WEST, 1))
        return false;

    // The blow that would have finished him. The seams go one after another, and the coat falls.
    slide(BERTRAM, in_den(-3, 0));
    if(!hit(in_den(-1, 0), SFX_STRIKE, 20) || !cutscene_wait_actors())
        return false;
    cutscene_place(BERTRAM, FLAT, in_den(-3, 0), SOUTH);
    for(uint8_t i = 0; i < 3; ++i)
        if(!hit(in_den(-3, 0), SFX_ARROW_HIT, 14))
            return false;
    cutscene_place(COAT, TORN_COAT, in_den(-2, 0), SOUTH);
    if(!cutscene_wait(50))
        return false;
    cutscene_place(BERTRAM, BERTRAM_SHIRT_ROW, in_den(-3, 0), EAST);
    if(!cutscene_wait(30) || !step(BEAST, in_den(-1, 0), WEST, 3))
        return false;

    // The paw goes back for another, and a pot lid comes down on the other end.
    cutscene_place(LINNET, LINNET_ROW, in_den(1, 2), NORTH);
    if(!step(LINNET, in_den(1, 0), WEST, 1))
        return false;
    cutscene_place(LID, POT_LID, in_den(0, 0), SOUTH);
    if(!hit(in_den(0, 0), SFX_CLASH, 30))
        return false;
    cutscene_remove(LID);
    cutscene_face(BEAST, EAST);
    dialog::unbeatable::scene_verse_clang();

    // He has looked at the coat, and goes past it.
    cutscene_face(ALDEN, NORTH);
    if(!cutscene_wait(20) || !step(BERTRAM, in_den(-3, -1), EAST) ||
       !step(BERTRAM, in_den(0, -1), SOUTH) || !step(BERTRAM, in_den(0, 0), WEST))
        return false;
    dialog::unbeatable::scene_verse_stand();
    cutscene_place(OTHER_BEAST, WOLF_ROW, in_den(-1, -1), SOUTH, CUTSCENE_ARRIVE_SMOKE);
    sfx_play(SFX_BITE);
    if(!step(ALDEN, in_den(-2, 1), EAST, 1))
        return false;
    return cutscene_wait(CUTSCENE_ARRIVAL_FRAMES) && close(8);
}

bool cutscene_bertram_story() {
    cutscene_leave_player(in_den(0, 0), EAST);
    cutscene_set_scene(in_den(0, 0));
    cutscene_place(PLAQUE, BRASS_PLAQUE, positions::StrandPlaque, SOUTH);
    cutscene_place(COAT, TORN_COAT, in_den(-3, 0), SOUTH);
    cutscene_place(ALDEN, ALDEN_ROW, in_den(0, 0), WEST);
    cutscene_place(LINNET, LINNET_ROW, in_den(-2, 0), EAST);
    cutscene_place(BERTRAM, BERTRAM_SHIRT_ROW, in_den(2, 1), NORTH);
    if(!cutscene_fade_in(5) || !cutscene_wait(24))
        return false;

    // It gets up once more, behind him.
    sfx_play(SFX_RUMBLE);
    cutscene_place(BEAST, MANTICORE_ROW, in_den(1, 0), WEST, CUTSCENE_ARRIVE_SMOKE);
    if(!cutscene_wait(CUTSCENE_ARRIVAL_FRAMES))
        return false;
    dialog::unbeatable::scene_story();
    cutscene_face(ALDEN, EAST);

    // Sir Bertram takes hold of the nearest thing, which is set in the ground.
    sfx_play(SFX_STONE_CRACK);
    cutscene_walk(PLAQUE, in_den(2, 0), 1, CUTSCENE_WALK_SLIDE);
    if(!cutscene_wait(20))
        return false;
    cutscene_walk(PLAQUE, in_den(1, 0), 1, CUTSCENE_WALK_SLIDE);
    if(!cutscene_wait_actors() || !hit(in_den(1, 0), SFX_CLASH, 10))
        return false;
    sfx_play(SFX_FALL);
    cutscene_walk(BEAST, in_den(1, -3), 1, CUTSCENE_WALK_LEAVE | CUTSCENE_WALK_SLIDE);
    if(!cutscene_wait_actors() || !cutscene_wait(70))
        return false;
    if(!step(BERTRAM, in_den(1, 1), NORTH))
        return false;
    dialog::unbeatable::scene_story_read();
    if(!cutscene_wait(20))
        return false;
    cutscene_place(BERTRAM, FLAT, in_den(1, 1), SOUTH);
    return hit(in_den(1, 1), SFX_SMASH, 10) && close(50);
}

// The mop is Sir Bertram this time, and spends the story on the floor.
bool cutscene_bertram_truth() {
    cutscene_leave_player(from(positions::BertramTable, 1, -1), SOUTH);
    fill_lobby();
    cutscene_place(BERTRAM, BERTRAM_SHIRT_ROW, in_lobby(0, 0), EAST);
    cutscene_place(LINNET, LINNET_ROW, in_lobby(1, 1), WEST);
    cutscene_place(ALDEN, ALDEN_ROW, in_lobby(-1, 1), EAST);
    if(!cutscene_fade_in(5) || !cutscene_wait(16) || !fell_mop())
        return false;
    dialog::unbeatable::scene_truth();
    for(uint8_t i = 0; i < 2; ++i) {
        cutscene_place(MOP, MOP_UP, in_lobby(1, 0), SOUTH);
        sfx_play(SFX_PLATE_UP);
        if(!cutscene_wait(20))
            return false;
        cutscene_place(MOP, MOP_FLAT, in_lobby(1, 0), SOUTH);
        if(!hit(in_lobby(1, 0), SFX_CLASH, 24))
            return false;
    }
    cutscene_face(BERTRAM, SOUTH);
    dialog::unbeatable::scene_truth_bow();
    if(!step(LINNET, in_lobby(0, 1), NORTH) || !cutscene_wait(16))
        return false;
    cutscene_face(LINNET, SOUTH);
    sfx_play(SFX_VICTORY);
    if(!cutscene_wait(70))
        return false;

    // The two of them take the table, and she has something for the traveler there.
    cutscene_remove(MOP);
    cutscene_pan(from(positions::BertramTable, 1, 0), 40);
    cutscene_walk(CROWD, in_lobby(-7, -1), 2, CUTSCENE_WALK_LEAVE);
    if(!step(LINNET, in_lobby(2, 1), NORTH))
        return false;
    cutscene_walk(LINNET, positions::LinnetTable, 2, CUTSCENE_WALK_DOWN_FIRST);
    if(!cutscene_wait(40) || !step(BERTRAM, positions::BertramTable, SOUTH))
        return false;
    cutscene_remove(CROWD + 1);
    if(!step(ALDEN, in_lobby(-1, -1), EAST) ||
       !step(ALDEN, from(positions::BertramTable, 1, -1), SOUTH))
        return false;
    cutscene_face(LINNET, WEST);
    dialog::unbeatable::scene_truth_coat();
    cutscene_face(LINNET, SOUTH);
    return close(16);
}
