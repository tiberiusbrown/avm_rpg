#include "rpg.h"
#include "chunk.h"
#include "dialog.h"
#include "encounter.h"
#include "equipment.h"
#include "logic/enemy_catalog.h"
#include "logic/laser_vault.h"
#include "logic/lights_out_cave.h"
#include "logic/handlers.h"
#include "logic/npc_logic.h"
#include "logic/story.h"
#include "map_positions.h"
#include "music_catalog.h"
#include "npc.h"
#include "overlay.h"
#include "pause_menu.h"
#include "quest.h"
#include "runtime_workspace.h"
#include "sfx.h"
#include "story_stub.h"
#include "tile_ids.h"
#include "world_assets.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Where the Light Ends is the song of the opening cutscene, and no area plays it.
static_assert(area_music(AREA_OUTDOOR) != MUSIC_CREEPY &&
              area_music(AREA_VILLAGE_INTERIORS) != MUSIC_CREEPY && MUSIC_DEFAULT != MUSIC_CREEPY);

static unsigned checks;
#define CHECK(value)                                                                               \
    do {                                                                                           \
        ++checks;                                                                                  \
        if(!(value)) {                                                                             \
            fprintf(stderr, "FAIL %s:%d %s\n", __FILE__, __LINE__, #value);                        \
            exit(1);                                                                               \
        }                                                                                          \
    } while(0)

// The spoken lines of the story so far, with their speakers.
struct Line {
    NPC_ID speaker;
    char const* words;
};

// Room for a beat of any reasonable length twice over.
static Line lines[256];
static unsigned line_count;
static bool answer_yes;

static bool record(NPC_ID speaker, char const* words) {
    CHECK(line_count < sizeof(lines) / sizeof(*lines));
    lines[line_count++] = {speaker, words};
    return true;
}

bool dialog_show(char const PROGMEM* words) {
    return record(NPC_NONE, words);
}

bool dialog_show(NPC_ID id, char const PROGMEM* words) {
    return record(id, words);
}

bool dialog_ask(char const PROGMEM* question) {
    record(NPC_NONE, question);
    return answer_yes;
}

bool dialog_ask(NPC_ID id, char const PROGMEM* question) {
    record(id, question);
    return answer_yes;
}

static bool said(unsigned index, NPC_ID speaker, char const* start) {
    return index < line_count && lines[index].speaker == speaker &&
           !strncmp(lines[index].words, start, strlen(start));
}

// Whether the lines so far are exactly these beats of the dialog scripts, in order. The beats
// speak again into the same log, so the check holds however the scripts word them.
template <class... Beats> static bool spoke(Beats... beats) {
    unsigned const told = line_count;
    (static_cast<void>(beats()), ...);
    bool same = told && line_count == 2 * told;
    for(unsigned i = 0; same && i < told; ++i)
        same = lines[told + i].speaker == lines[i].speaker &&
               !strcmp(lines[told + i].words, lines[i].words);
    line_count = told;
    return same;
}

// Quest panels, as the exploration screen takes them after each frame.
static unsigned notices;
static QUEST_ID last_started, last_completed;
static uint8_t last_experience, last_gold;

static void frame() {
    game_update(0);
    QuestNotice notice;
    while(quest_take_notice(notice)) {
        ++notices;
        if(notice.started) {
            last_started = notice.quest;
        } else {
            last_completed = notice.quest;
            last_experience = notice.experience;
            last_gold = notice.gold;
        }
    }
    quest_take_level_ups();
}

static void quiet_frames(unsigned count) {
    line_count = 0;
    while(count--)
        frame();
}

static void stand(TilePos cell, DIRECTION facing = SOUTH) {
    world_enter(cell.area, (uint16_t)(cell.x * TILE), (uint16_t)(cell.y * TILE), facing);
}

static void talk(NPC_ID id) {
    line_count = 0;
    npc_talk(id);
    frame();
}

static TilePos tile(uint8_t area, uint8_t x, uint8_t y) {
    return {area, x, y};
}

// Loads the live game as a save would be loaded, and prepares its scene. Every slot comes back as
// it was saved; only the terrain under it is due for a new check.
static void reload() {
    NpcPool saved = game.npcs;
    CHECK(save_restore());
    for(unsigned i = 0; i < NPC_CAPACITY; ++i) {
        Npc expected = saved.actors[i];
        expected.policy_pending &= (uint8_t)~NPC_FLAG_CLEAR;
        CHECK(!memcmp(&game.npcs.actors[i], &expected, sizeof(Npc)));
    }
    update_visible_world(0, false);
}

static void way_home() {
    story_stub_reset(BATTLE_VICTORY);
    game_new();
    line_count = 0;
    // A new game opens with its cutscene, which is due until the first frame of exploration.
    CHECK(story_cutscene_due() == CUTSCENE_OPENING);
    // The story opens beside the nap spot with only the Alden line, and the story menus locked.
    CHECK(game.area == AREA_OUTDOOR && game.player.facing == SOUTH);
    CHECK(game.player_is_in_region(positions::NapAreaRegion));
    CHECK(story_locked_menu_items() ==
          (1u << PAUSE_PARTY | 1u << PAUSE_SUPPLIES | 1u << PAUSE_JOURNAL));
    frame();
    CHECK(spoke(dialog::go_home::waking));
    CHECK(story_cutscene_due() == CUTSCENE_NONE);
    quiet_frames(5);
    CHECK(!line_count && quest_status(QUEST_GO_HOME) == QUEST_NOT_STARTED);

    // Wandering away starts Go Home, and its panel comes before the Journal hint.
    stand(tile(AREA_OUTDOOR, 12, 15));
    line_count = 0;
    frame();
    CHECK(spoke(dialog::go_home::which_way));
    CHECK(quest_status(QUEST_GO_HOME) == QUEST_ACTIVE && quest_selected() == QUEST_GO_HOME);
    CHECK(!game.get_flag(FLAG_MENU_JOURNAL) && notices == 1);
    CHECK(last_started == QUEST_GO_HOME);
    line_count = 0;
    frame();
    CHECK(spoke(dialog::go_home::journal_hint));
    CHECK(game.get_flag(FLAG_MENU_JOURNAL));
    CHECK(story_locked_menu_items() == (1u << PAUSE_PARTY | 1u << PAUSE_SUPPLIES));
    CHECK(!strcmp(quest_objective(QUEST_GO_HOME), "Leave the clearing"));

    // Nothing is said while the boulders are still out of view.
    stand(tile(AREA_OUTDOOR, positions::GateMouth.x - 5, positions::GateMouth.y));
    quiet_frames(3);
    CHECK(!line_count && !game.get_flag(FLAG_BOULDERS_NOTICED));

    // The blocked way out is noticed once.
    stand(positions::GateMouth);
    line_count = 0;
    frame();
    CHECK(spoke(dialog::go_home::boulders));
    CHECK(!strcmp(quest_objective(QUEST_GO_HOME), "Push the boulders aside"));
    quiet_frames(5);
    CHECK(!line_count);

    stand(tile(AREA_OUTDOOR, 30, 14));
    frame();
    CHECK(game.get_flag(FLAG_LEFT_CLEARING));
    CHECK(!strcmp(quest_objective(QUEST_GO_HOME), "Go to your home"));
    CHECK(save_valid());

    // Stepping inside completes the quest with a little experience, and Eliza is waiting.
    uint8_t experience = game.party.members[0].experience;
    stand(positions::AldenExit);
    game.player.y = (uint16_t)(game.player.y - TILE);
    line_count = 0;
    frame();
    CHECK(quest_status(QUEST_GO_HOME) == QUEST_COMPLETED);
    CHECK(last_completed == QUEST_GO_HOME);
    CHECK(last_experience == 3 && game.party.members[0].experience == experience + 3);
    frame();
    CHECK(spoke(dialog::giant_rat::greeting));
    CHECK(npc_find(NPC_ELIZA) && npc_location(NPC_ELIZA) == positions::ElizaAtAlden);
    CHECK(save_valid());
}

static void giant_rat() {
    // Refusing leaves the quest unstarted; she asks again.
    answer_yes = false;
    talk(NPC_ELIZA);
    CHECK(spoke(dialog::giant_rat::plea, dialog::giant_rat::refusal));
    CHECK(quest_status(QUEST_GIANT_RAT) == QUEST_NOT_STARTED && !npc_find(NPC_GIANT_RAT));
    answer_yes = true;
    talk(NPC_ELIZA);
    CHECK(spoke(dialog::giant_rat::plea, dialog::giant_rat::thanks));
    CHECK(quest_status(QUEST_GIANT_RAT) == QUEST_ACTIVE && quest_selected() == QUEST_GIANT_RAT);
    CHECK(last_started == QUEST_GIANT_RAT);
    CHECK(!strcmp(quest_objective(QUEST_GIANT_RAT), "Go to Eliza's home"));
    talk(NPC_ELIZA);
    CHECK(spoke(dialog::giant_rat::waiting));

    // The rat holds still in the bedroom until Alden comes close and has chosen how to fight.
    stand(tile(AREA_VILLAGE_INTERIORS, 26, 5), EAST);
    CHECK(npc_find(NPC_GIANT_RAT));
    quiet_frames(100);
    CHECK(!line_count && !story_class_choice_due());
    Npc* rat = npc_find(NPC_GIANT_RAT);
    CHECK(rat->actor.x == positions::RatNest.x * TILE &&
          rat->actor.y == positions::RatNest.y * TILE);
    stand(tile(AREA_VILLAGE_INTERIORS, 29, 5), EAST);
    line_count = 0;
    frame();
    CHECK(spoke(dialog::giant_rat::sighting));
    CHECK(story_class_choice_due() && story_stub_battles() == 0);

    story_choose_classes(MOVEMENT_LEAP, ATTACK_SHOOT);
    CHECK(!story_class_choice_due());
    CHECK(game.party.members[0].movement_class == MOVEMENT_LEAP &&
          game.party.members[0].attack_class == ATTACK_SHOOT);
    line_count = 0;
    frame();
    CHECK(spoke(dialog::giant_rat::party_hint));
    CHECK(story_locked_menu_items() == 1u << PAUSE_SUPPLIES);

    // A save taken during the chase resumes it from where the rat stood.
    for(unsigned i = 0; i < 100 && npc_find(NPC_GIANT_RAT)->behavior != NPC_CHASE; ++i)
        frame();
    CHECK(npc_find(NPC_GIANT_RAT)->behavior == NPC_CHASE);
    Game chase = game;
    game_new();
    game = chase;
    reload();
    CHECK(npc_find(NPC_GIANT_RAT) && npc_find(NPC_GIANT_RAT)->behavior == NPC_CHASE);

    // The rat now chases, and its battle ends the hunt.
    for(unsigned i = 0; i < 200 && !story_stub_battles(); ++i) {
        frame();
        CHECK(encounter_run());
    }
    CHECK(story_stub_battles() == 1 && game.get_flag(FLAG_RAT_DEFEATED));
    CHECK(!npc_find(NPC_GIANT_RAT));
    CHECK(!strcmp(quest_objective(QUEST_GIANT_RAT), "Go back to Eliza"));
    CHECK(save_valid());

    uint16_t gold = game.gold;
    stand({positions::ElizaAtAlden.area, positions::ElizaAtAlden.x,
           (uint8_t)(positions::ElizaAtAlden.y + 1)},
          NORTH);
    talk(NPC_ELIZA);
    CHECK(spoke(dialog::giant_rat::report));
    CHECK(quest_status(QUEST_GIANT_RAT) == QUEST_COMPLETED);
    CHECK(last_completed == QUEST_GIANT_RAT);
    CHECK(last_experience == 5 && last_gold == 10 && game.gold == gold + 10);
    CHECK(npc_location(NPC_ELIZA) == positions::ElizaGarden);
    talk(NPC_ELIZA);
    CHECK(!line_count);
    CHECK(save_valid() && save_restore());
}

// A static NPC blocks the player with its whole 16x16 square, like a character that never yields:
// a step into it is refused, and a player whom it already overlaps may walk out.
static void object_blocks_player() {
    constexpr uint16_t X = 160, Y = 160;
    // Far from the object, and overlapping it.
    constexpr PixelPos PLAYERS[] = {{0, 0}, {X - 4, Y - 8}};
    game = {};
    Npc& n = game.npcs.actors[0];
    n.id = NPC_BOULDER_A;
    n.policy_pending = NPC_FLAG_STATIC | NPC_FLAG_IMMOVABLE;
    n.actor.x = X;
    n.actor.y = Y;
    auto reaches = [&](unsigned x, unsigned y) {
        for(unsigned fy = FOOT_TOP; fy <= FOOT_BOTTOM; ++fy)
            for(unsigned fx = FOOT_LEFT; fx <= FOOT_RIGHT; ++fx)
                if(x + fx - X < TILE && y + fy - Y < TILE)
                    return true;
        return false;
    };
    for(PixelPos player : PLAYERS) {
        game.player.x = player.x;
        game.player.y = player.y;
        for(unsigned y = Y - 24; y <= Y + 24; ++y)
            for(unsigned x = X - 24; x <= X + 24; ++x)
                if(npc_player_clear((uint16_t)x, (uint16_t)y, EAST, false) !=
                   (!reaches(x, y) || reaches(player.x, player.y)))
                    CHECK(!"an object blocks the wrong positions");
    }
    ++checks;
}

// A push consults only terrain and other static NPCs, and an object moves through whatever is in
// its way. So no character or enemy has a site in a chunk with a static NPC's site, which a push
// never leaves.
template <size_t... I> static void objects_stand_apart(std::index_sequence<I...>) {
    struct Site {
        TilePos at;
        bool object;
    };

    Site sites[64] = {};
    unsigned count = 0;
    auto add = [&](NPC_ID id, auto const& locations) {
        bool object = npc_definition(id)->body == NPC_BODY_STATIC;
        for(TilePos at : locations)
            if(at != NO_LOCATION) {
                CHECK(count < 64);
                sites[count++] = {at, object};
            }
    };
    (add((NPC_ID)(I + 1), LocationPolicy<(NPC_ID)(I + 1)>::locations), ...);
    for(unsigned i = 0; i < ENEMY_SPAWN_COUNT; ++i) {
        CHECK(count < 64);
        sites[count++] = {AuthoredEnemies::positions[i], false};
    }
    unsigned objects = 0;
    for(unsigned i = 0; i < count; ++i) {
        if(!sites[i].object)
            continue;
        ++objects;
        TilePos const object = sites[i].at;
        for(unsigned j = 0; j < count; ++j) {
            TilePos const other = sites[j].at;
            CHECK(sites[j].object || other.area != object.area ||
                  other.x / CHUNK_WIDTH != object.x / CHUNK_WIDTH ||
                  other.y / CHUNK_HEIGHT != object.y / CHUNK_HEIGHT);
        }
    }
    CHECK(objects);
}

static constexpr NPC_ID BOULDERS[] = {NPC_BOULDER_A, NPC_BOULDER_B, NPC_BOULDER_C, NPC_BOULDER_D};
static constexpr TilePos HOMES[] = {positions::BoulderA, positions::BoulderB, positions::BoulderC,
                                    positions::BoulderD};

static bool at_tile(Npc const* n, uint8_t x, uint8_t y) {
    return n && n->actor.x == x * TILE && n->actor.y == y * TILE;
}

static unsigned boulders_present() {
    unsigned count = 0;
    for(NPC_ID id : BOULDERS)
        count += npc_find(id) != nullptr;
    return count;
}

// Moves the player without a scene change, so casting and retirement follow the camera.
static void shift_player(uint8_t tx) {
    game.player.x = (uint16_t)(tx * TILE);
    update_visible_world(0, false);
}

static void boulders() {
    game_new();
    uint8_t const row = positions::GateMouth.y;
    stand(tile(AREA_OUTDOOR, 22, row), EAST);
    CHECK(boulders_present() == 4);
    for(unsigned i = 0; i < 4; ++i)
        CHECK(at_tile(npc_find(BOULDERS[i]), HOMES[i].x, HOMES[i].y));

    // A boulder rolls one tile, holding both tiles while it slides. A blocked push is refused.
    sfx_stub_reset();
    game.player.facing = EAST;
    story_push_boulder(NPC_BOULDER_B);
    CHECK(sfx_stub_count() == 1 && sfx_stub_record(0).effect == SFX_ERROR);
    CHECK(npc_push(NPC_BOULDER_B, WEST, positions::BoulderGateRegion));
    // The player collides with a sliding boulder where it is.
    CHECK(!npc_player_clear(25 * TILE, row * TILE, EAST, false));
    CHECK(!npc_push(NPC_BOULDER_B, WEST, positions::BoulderGateRegion));
    for(unsigned i = 0; i < TILE + 2; ++i)
        frame();
    CHECK(at_tile(npc_find(NPC_BOULDER_B), 24, row));
    CHECK(npc_find(NPC_BOULDER_B)->behavior == NPC_STAND);

    // The chunk of its site holds a boulder, whatever bounds a push allows.
    CHECK(positions::GateMouth.x / CHUNK_WIDTH != HOMES[1].x / CHUNK_WIDTH);
    constexpr TileRegion WIDE{{AREA_OUTDOOR, 16, 8}, 16, 12};
    CHECK(!npc_push(NPC_BOULDER_B, WEST, WIDE));

    // While the cache reaches their chunk, every boulder keeps its slot and place, in view or not.
    shift_player(19);
    CHECK(cache.origin_tx + CACHE_WIDTH - 1 == 24);
    CHECK(boulders_present() == 4 && at_tile(npc_find(NPC_BOULDER_B), 24, row));
    CHECK(at_tile(npc_find(NPC_BOULDER_A), HOMES[0].x, HOMES[0].y));

    // Once it leaves the chunk, they retire together and take no slots.
    shift_player(17);
    CHECK(!boulders_present() && !game.npcs.actors[0].id);

    // Walking back casts each at its site, never in view: the opening arrangement again.
    bool present[4] = {};
    for(uint16_t x = 17 * TILE; x <= 22 * TILE; ++x) {
        game.player.x = x;
        update_visible_world(0, false);
        for(unsigned i = 0; i < 4; ++i)
            if(Npc* n = npc_find(BOULDERS[i]); n && !present[i]) {
                present[i] = true;
                CHECK(!npc_visible(n->actor.x, n->actor.y));
            }
    }
    CHECK(boulders_present() == 4);
    for(unsigned i = 0; i < 4; ++i)
        CHECK(at_tile(npc_find(BOULDERS[i]), HOMES[i].x, HOMES[i].y));

    // A save holds the pool. A load finds each boulder where it was, a sliding one still on its
    // way, and leaves the player standing where another began.
    stand(tile(AREA_OUTDOOR, 22, row), EAST);
    CHECK(npc_push(NPC_BOULDER_B, WEST, positions::BoulderGateRegion));
    for(unsigned i = 0; i < TILE + 2; ++i)
        frame();
    shift_player(HOMES[1].x);
    CHECK(npc_push(NPC_BOULDER_D, WEST, positions::BoulderGateRegion));
    for(unsigned i = 0; i < TILE / 2; ++i)
        frame();
    Game saved = game;
    CHECK(npc_find(NPC_BOULDER_D)->behavior == NPC_TARGET);
    game_new();
    game = saved;
    reload();
    CHECK(game.player.x == HOMES[1].x * TILE && game.player.y == row * TILE);
    CHECK(boulders_present() == 4 && at_tile(npc_find(NPC_BOULDER_B), 24, row));
    CHECK(npc_find(NPC_BOULDER_D)->actor.x == HOMES[3].x * TILE - TILE / 2);
    for(unsigned i = 0; i < TILE; ++i)
        frame();
    CHECK(at_tile(npc_find(NPC_BOULDER_D), HOMES[3].x - 1, HOMES[3].y));
    CHECK(npc_find(NPC_BOULDER_D)->behavior == NPC_STAND);
    CHECK(at_tile(npc_find(NPC_BOULDER_A), HOMES[0].x, HOMES[0].y));
    CHECK(at_tile(npc_find(NPC_BOULDER_C), HOMES[2].x, HOMES[2].y));
}

// A game past the opening lines, so that only the village answers.
static void settled_game() {
    game_new();
    game.set_flag(FLAG_INTRO_SHOWN);
    game.set_flag(FLAG_HOME_STARTED);
    game.set_flag(FLAG_MENU_JOURNAL);
}

// Activating a door enters its house, and walking onto the exit returns to the door.
static void houses() {
    settled_game();
    for(auto const& link : handler_impl::HOUSE_LINKS) {
        stand({link.door.area, link.door.x, (uint8_t)(link.door.y + 1)}, NORTH);
        frame();
        CHECK(game.area == AREA_OUTDOOR && game.can_interact);
        sfx_stub_reset();
        game_update(0, BTN_A);
        CHECK(game.area == AREA_VILLAGE_INTERIORS);
        CHECK(sfx_stub_count() && sfx_stub_record(0).effect == SFX_DOOR_OPEN);
        CHECK(game.player.x == link.exit.x * TILE && game.player.y == (link.exit.y - 1) * TILE);
        CHECK(game.player_is_in_region(link.rooms) &&
              player_terrain_clear(game.player.x, game.player.y));
        for(unsigned i = 0; i < 2 * TILE && game.area == AREA_VILLAGE_INTERIORS; ++i)
            game_update(BTN_DOWN);
        CHECK(game.area == AREA_OUTDOOR && game.player.x == link.door.x * TILE &&
              game.player.y == (link.door.y + 1) * TILE && game.player.facing == SOUTH);
    }
}

// In a room, an objective elsewhere points to that room's own way out, whichever rooms were
// searched before, and outdoors the arrow points at the objective.
static void ways_out() {
    settled_game();
    CHECK(quest_select(QUEST_GO_HOME));
    TilePos objective{}, marker{};
    CHECK(quest_map_marker(AREA_OUTDOOR, objective));
    auto stand_in = [](TilePos tile) {
        CHECK(world_place(tile.area, (uint16_t)(tile.x * TILE), (uint16_t)(tile.y * TILE), SOUTH));
    };
    auto leads_out = [&](TileRegion rooms, TilePos way_out) {
        TilePos const corners[] = {rooms.origin,
                                   {rooms.origin.area, (uint8_t)(rooms.origin.x + rooms.width - 1),
                                    (uint8_t)(rooms.origin.y + rooms.height - 1)}};
        for(TilePos corner : corners) {
            stand_in(corner);
            CHECK(quest_exploration_marker(marker) && marker == way_out);
        }
    };
    for(unsigned pass = 0; pass < 2; ++pass) {
        for(auto const& link : handler_impl::HOUSE_LINKS)
            leads_out(link.rooms, link.exit);
        stand_in(positions::PlayerStart);
        CHECK(quest_exploration_marker(marker) && marker == objective);
        for(auto const& link : handler_impl::CAVE_LINKS)
            leads_out(link.rooms, link.exit);
        for(auto const& link : handler_impl::DUNGEON_LINKS)
            leads_out(link.rooms, link.exit);
        // A battle or a cutscene overwrites the room range that the workspace keeps.
        memset(&runtime_workspace, 0xA5, sizeof(runtime_workspace));
        quest_resume_after_battle();
        world_reclaim_workspace();
    }
}

// Bram turns the traveler back, who has something to add once the rat is gone.
static void bram() {
    settled_game();
    talk(NPC_BRAM);
    CHECK(spoke(dialog::bram::blocked));
    game.set_flag(FLAG_RAT_DEFEATED);
    talk(NPC_BRAM);
    CHECK(spoke(dialog::bram::blocked, dialog::bram::rat_reply));
}

// Walks the player a pixel a frame to a tile, east or west first, and lets one more frame see the
// arrival.
static void walk_to(uint8_t tx, uint8_t ty) {
    uint16_t const x = (uint16_t)(tx * TILE), y = (uint16_t)(ty * TILE);
    for(unsigned i = 0; i < 512 && (game.player.x != x || game.player.y != y); ++i)
        game_update(game.player.x < x   ? BTN_RIGHT
                    : game.player.x > x ? BTN_LEFT
                    : game.player.y < y ? BTN_DOWN
                                        : BTN_UP);
    CHECK(game.player.x == x && game.player.y == y);
    frame();
}

// Walks north until the passage at the end of the way takes the player to another area.
static void climb() {
    uint8_t const from = game.area;
    for(unsigned i = 0; i < 3 * TILE && game.area == from; ++i)
        game_update(BTN_UP);
    CHECK(game.area != from);
}

static constexpr TileRegion BOARD = positions::LightsOutCavePlatesRegion;

static TilePos plate(uint8_t index) {
    return {BOARD.origin.area, (uint8_t)(BOARD.origin.x + index % 3),
            (uint8_t)(BOARD.origin.y + index / 3)};
}

static uint16_t plates_down() {
    return game.transient_bits.read_bits(0, LIGHTS_OUT_PLATE_COUNT);
}

// Whether the board shows exactly the plates of `down` lowered.
static bool board_shows(uint16_t down) {
    for(uint8_t i = 0; i < LIGHTS_OUT_PLATE_COUNT; ++i)
        if(cached_tile(plate(i)) !=
           ((down >> i) & 1 ? CAVE_TILE_PRESSURE_PLATE_DOWN : CAVE_TILE_PRESSURE_PLATE))
            return false;
    return true;
}

// The cave under the northern clearing: the boulder, the passage, the walked Lights Out board and
// the chest behind its gate.
static void lights_out_cave() {
    static_assert(lights_out_toggles(0) == 0x00B && lights_out_toggles(4) == 0x0BA &&
                  lights_out_toggles(5) == 0x134);
    static_assert(area_music(AREA_VILLAGE_CAVES) == MUSIC_CAVE);
    constexpr TilePos mouth = positions::LightsOutCaveEntrance,
                      aside = positions::LightsOutCaveBoulderAside,
                      ladder = positions::LightsOutCaveLadder, gate = positions::LightsOutCaveGate,
                      chest = positions::LightsOutCaveChest;
    constexpr TilePos below{mouth.area, mouth.x, (uint8_t)(mouth.y + 1)};
    // The floor north, south and west of the board.
    uint8_t const left = BOARD.origin.x, top = BOARD.origin.y;
    uint8_t const north = (uint8_t)(top - 1), south = (uint8_t)(top + 3),
                  middle = (uint8_t)(top + 1), west = (uint8_t)(left - 1);

    // The boulder stands on the hole and bars the way.
    settled_game();
    CHECK(quest_select(QUEST_GO_HOME));
    stand(below, NORTH);
    CHECK(at_tile(npc_find(NPC_LIGHTS_OUT_CAVE_BOULDER), mouth.x, mouth.y));
    CHECK(cached_tile(mouth) == TILE_HOLE_LADDER);
    for(unsigned i = 0; i < 2 * TILE; ++i)
        game_update(BTN_UP);
    CHECK(game.area == AREA_OUTDOOR && !game.get_flag(FLAG_LIGHTS_OUT_CAVE_OPENED));

    // One push rolls it to the back of the niche and opens the hole for good.
    sfx_stub_reset();
    game_update(0, BTN_A);
    CHECK(game.get_flag(FLAG_LIGHTS_OUT_CAVE_OPENED));
    CHECK(sfx_stub_count() == 1 && sfx_stub_record(0).effect == SFX_BOULDER_ROLL);
    for(unsigned i = 0; i < TILE + 2; ++i)
        frame();
    CHECK(at_tile(npc_find(NPC_LIGHTS_OUT_CAVE_BOULDER), aside.x, aside.y));
    // Cast again, it belongs there.
    stand(below, NORTH);
    CHECK(at_tile(npc_find(NPC_LIGHTS_OUT_CAVE_BOULDER), aside.x, aside.y));
    CHECK(save_valid());

    // The hole leads to the foot of the ladder, where an objective outside points back up.
    climb();
    CHECK(game.area == AREA_VILLAGE_CAVES && game.player.facing == SOUTH);
    CHECK(game.player.x == ladder.x * TILE && game.player.y == (ladder.y + 1) * TILE);
    TilePos marker{};
    CHECK(quest_exploration_marker(marker) && marker == ladder);
    CHECK(!plates_down() && board_shows(0) && !player_terrain_clear(gate.x * TILE, gate.y * TILE));

    // A step onto a plate toggles it and its neighbors, once however long the traveler stays.
    walk_to(left, north);
    sfx_stub_reset();
    walk_to(left, top);
    CHECK(plates_down() == lights_out_toggles(0) && board_shows(plates_down()));
    CHECK(sfx_stub_count() == 1 && sfx_stub_record(0).effect == SFX_PLATE_DOWN);
    quiet_frames(5);
    CHECK(plates_down() == lights_out_toggles(0) && sfx_stub_count() == 1);
    walk_to(left, north);
    sfx_stub_reset();
    walk_to(left, top);
    CHECK(!plates_down() && board_shows(0));
    CHECK(sfx_stub_count() == 1 && sfx_stub_record(0).effect == SFX_PLATE_UP);
    walk_to(left, north);

    // Walking out the way one came leaves only the farthest plate's step.
    walk_to(west, north);
    walk_to(west, middle);
    walk_to((uint8_t)(left + 1), middle);
    walk_to(west, middle);
    CHECK(plates_down() == lights_out_toggles(4));

    // A save keeps the visit's plates, and a load resumes them.
    Game saved = game;
    game_new();
    CHECK(!plates_down());
    game = saved;
    reload();
    CHECK(game.area == AREA_VILLAGE_CAVES && plates_down() == lights_out_toggles(4));
    CHECK(board_shows(plates_down()));

    // Leaving clears them, only once the outgoing world has faded from view.
    walk_to(west, north);
    climb();
    CHECK(game.area == AREA_OUTDOOR && game.player.facing == SOUTH);
    CHECK(game.player.x == below.x * TILE && game.player.y == below.y * TILE);
    CHECK(story_stub_faded_bits() == (uint8_t)lights_out_toggles(4));
    for(uint8_t i = 0; i < sizeof(TransientBits); ++i)
        CHECK(!game.transient_bits.read_byte(i));
    CHECK(at_tile(npc_find(NPC_LIGHTS_OUT_CAVE_BOULDER), aside.x, aside.y));
    climb();
    CHECK(game.area == AREA_VILLAGE_CAVES && board_shows(0));

    // Every corner, then the center, which is walked to and from over the plate west of it.
    walk_to(left, north);
    walk_to(left, top);
    walk_to(left, north);
    walk_to((uint8_t)(left + 2), north);
    walk_to((uint8_t)(left + 2), top);
    walk_to((uint8_t)(left + 2), north);
    walk_to(west, north);
    walk_to(west, south);
    walk_to(left, south);
    walk_to(left, (uint8_t)(top + 2));
    walk_to(left, south);
    walk_to((uint8_t)(left + 2), south);
    walk_to((uint8_t)(left + 2), (uint8_t)(top + 2));
    walk_to((uint8_t)(left + 2), south);
    walk_to(west, south);
    walk_to(west, middle);
    walk_to((uint8_t)(left + 1), middle);
    CHECK(!game.get_flag(FLAG_LIGHTS_OUT_CAVE_SOLVED));
    sfx_stub_reset();
    walk_to(left, middle);
    CHECK(game.get_flag(FLAG_LIGHTS_OUT_CAVE_SOLVED));
    CHECK(sfx_stub_count() == 1 && sfx_stub_record(0).effect == SFX_PLATE_DOWN &&
          sfx_stub_record(0).then == SFX_GRIND_OPEN);
    CHECK(board_shows(0x1FF) && cached_tile(gate) == CAVE_TILE_GATE_SIDE_OPEN);

    // A solved board takes no more steps, and the way east is open.
    sfx_stub_reset();
    walk_to(west, middle);
    uint16_t const locked = plates_down();
    walk_to((uint8_t)(chest.x - 1), chest.y);
    CHECK(plates_down() == locked && board_shows(0x1FF) && !sfx_stub_count());

    // The chest pays once.
    uint16_t const gold = game.gold;
    CHECK(!equipment_owned(ITEM_LEATHER_JERKIN));
    line_count = 0;
    game_update(0, BTN_A);
    CHECK(line_count == 1 && said(0, NPC_NONE, "You found 20 G"));
    CHECK(game.gold == gold + 20 && equipment_owned(ITEM_LEATHER_JERKIN));
    CHECK(game.get_flag(FLAG_LIGHTS_OUT_CAVE_LOOTED));
    frame();
    CHECK(cached_tile(chest) == CAVE_TILE_CHEST_OPEN);
    line_count = 0;
    game_update(0, BTN_A);
    CHECK(line_count == 1 && said(0, NPC_NONE, "The chest is empty."));
    CHECK(game.gold == gold + 20 && save_valid());

    // Every later visit finds the board solved, with the gate and the chest open.
    walk_to(west, middle);
    walk_to(west, north);
    climb();
    climb();
    CHECK(game.area == AREA_VILLAGE_CAVES && board_shows(0x1FF));
    CHECK(cached_tile(gate) == CAVE_TILE_GATE_SIDE_OPEN &&
          cached_tile(chest) == CAVE_TILE_CHEST_OPEN);
    walk_to(west, middle);
    walk_to((uint8_t)(left + 1), middle);
    CHECK(!plates_down() && board_shows(0x1FF));
}

// A piece of the beam: its tile in the vault and the overlay frame there.
struct BeamPiece {
    uint8_t x, y, frame;
};

static constexpr TilePos VAULT_MINE = positions::LaserVaultEntrance;
static constexpr TilePos VAULT_MOUTH{VAULT_MINE.area, VAULT_MINE.x, (uint8_t)(VAULT_MINE.y + 1)};

// Puts the player on a tile of the vault between two frames, which keeps the visit's mirrors.
static void look_from(uint8_t tx, uint8_t ty) {
    game.player = {(uint16_t)(tx * TILE), (uint16_t)(ty * TILE), SOUTH, 0};
    game_update(0);
}

// Whether the overlay shows exactly these pieces of the whole room: every one of them, and nothing
// else, seen from places whose views together cover the room. The player returns afterwards.
template <unsigned N> static bool vault_shows(BeamPiece const (&pieces)[N]) {
    Actor const back = game.player;
    bool seen[N] = {};
    for(TilePos from : {TilePos{0, 3, 2}, TilePos{0, 12, 2}, TilePos{0, 3, 5}, TilePos{0, 12, 5}}) {
        look_from(from.x, from.y);
        bool holds = false;
        for(uint8_t row = 0; row < VIEW_SPAN_HEIGHT; ++row) {
            for(uint8_t column = 0; column < VIEW_SPAN_WIDTH; ++column) {
                uint8_t const x = (uint8_t)((camera.x >> TILE_SHIFT) + column),
                              y = (uint8_t)((camera.y >> TILE_SHIFT) + row);
                uint8_t wanted = OVERLAY_EMPTY;
                for(unsigned i = 0; i < N; ++i) {
                    if(pieces[i].x == x && pieces[i].y == y) {
                        wanted = pieces[i].frame;
                        seen[i] = true;
                    }
                }
                if(tile_overlay.frames[row * VIEW_SPAN_WIDTH + column] != wanted)
                    return false;
                holds = holds || wanted != OVERLAY_EMPTY;
            }
        }
        // A view that shows no piece leaves the layer undrawn, and one that shows some lays it
        // over the view.
        if(tile_overlay.used != holds || (holds && (tile_overlay.left != camera.x >> TILE_SHIFT ||
                                                    tile_overlay.top != camera.y >> TILE_SHIFT)))
            return false;
    }
    game.player = back;
    game_update(0);
    for(bool piece : seen)
        if(!piece)
            return false;
    return true;
}

// The beam as the map rests: east to the fixed mirror, up to the second turning mirror and east
// into the wall beside the gate.
static constexpr BeamPiece BEAM_RESTING[] = {
    {1, 5, OVERLAY_BEAM_NODE_EAST},   {2, 5, OVERLAY_BEAM_HORIZONTAL},
    {3, 5, OVERLAY_BEAM_HORIZONTAL},  {4, 5, OVERLAY_BEAM_HORIZONTAL},
    {5, 5, OVERLAY_BEAM_HORIZONTAL},  {6, 5, OVERLAY_BEAM_HORIZONTAL},
    {7, 5, OVERLAY_BEAM_HORIZONTAL},  {8, 5, OVERLAY_BEAM_HORIZONTAL},
    {9, 5, OVERLAY_BEAM_HORIZONTAL},  {10, 5, OVERLAY_BEAM_NORTH_WEST},
    {10, 4, OVERLAY_BEAM_VERTICAL},   {10, 3, OVERLAY_BEAM_SOUTH_EAST},
    {11, 3, OVERLAY_BEAM_HORIZONTAL}, {12, 3, OVERLAY_BEAM_HORIZONTAL},
    {13, 3, OVERLAY_BEAM_HORIZONTAL}, {14, 3, OVERLAY_BEAM_HORIZONTAL},
    {15, 3, OVERLAY_BEAM_IMPACT_WEST}};
// With the first mirror turned, off the beam, only its turned face is drawn too.
static constexpr BeamPiece BEAM_A_TURNED[] = {
    {1, 5, OVERLAY_BEAM_NODE_EAST},    {2, 5, OVERLAY_BEAM_HORIZONTAL},
    {3, 5, OVERLAY_BEAM_HORIZONTAL},   {4, 5, OVERLAY_BEAM_HORIZONTAL},
    {5, 5, OVERLAY_BEAM_HORIZONTAL},   {6, 5, OVERLAY_BEAM_HORIZONTAL},
    {7, 5, OVERLAY_BEAM_HORIZONTAL},   {8, 5, OVERLAY_BEAM_HORIZONTAL},
    {9, 5, OVERLAY_BEAM_HORIZONTAL},   {10, 5, OVERLAY_BEAM_NORTH_WEST},
    {10, 4, OVERLAY_BEAM_VERTICAL},    {10, 3, OVERLAY_BEAM_SOUTH_EAST},
    {11, 3, OVERLAY_BEAM_HORIZONTAL},  {12, 3, OVERLAY_BEAM_HORIZONTAL},
    {13, 3, OVERLAY_BEAM_HORIZONTAL},  {14, 3, OVERLAY_BEAM_HORIZONTAL},
    {15, 3, OVERLAY_BEAM_IMPACT_WEST}, {3, 6, OVERLAY_MIRROR_BACKSLASH}};
// With the second mirror turned: west to the fourth, and north into the wall.
static constexpr BeamPiece BEAM_B_TURNED[] = {
    {1, 5, OVERLAY_BEAM_NODE_EAST},  {2, 5, OVERLAY_BEAM_HORIZONTAL},
    {3, 5, OVERLAY_BEAM_HORIZONTAL}, {4, 5, OVERLAY_BEAM_HORIZONTAL},
    {5, 5, OVERLAY_BEAM_HORIZONTAL}, {6, 5, OVERLAY_BEAM_HORIZONTAL},
    {7, 5, OVERLAY_BEAM_HORIZONTAL}, {8, 5, OVERLAY_BEAM_HORIZONTAL},
    {9, 5, OVERLAY_BEAM_HORIZONTAL}, {10, 5, OVERLAY_BEAM_NORTH_WEST},
    {10, 4, OVERLAY_BEAM_VERTICAL},  {10, 3, OVERLAY_MIRROR_BACKSLASH_SOUTH_WEST},
    {9, 3, OVERLAY_BEAM_HORIZONTAL}, {8, 3, OVERLAY_BEAM_HORIZONTAL},
    {7, 3, OVERLAY_BEAM_HORIZONTAL}, {6, 3, OVERLAY_BEAM_HORIZONTAL},
    {5, 3, OVERLAY_BEAM_HORIZONTAL}, {4, 3, OVERLAY_BEAM_HORIZONTAL},
    {3, 3, OVERLAY_BEAM_NORTH_EAST}, {3, 2, OVERLAY_BEAM_VERTICAL},
    {3, 1, OVERLAY_BEAM_VERTICAL},   {3, 0, OVERLAY_BEAM_IMPACT_SOUTH}};
// Solved: round through the fourth and first mirrors, across the first run, to the third mirror,
// which rests as it must, and north into the crystal.
static constexpr BeamPiece BEAM_SOLVED[] = {{1, 5, OVERLAY_BEAM_NODE_EAST},
                                            {2, 5, OVERLAY_BEAM_HORIZONTAL},
                                            {3, 5, OVERLAY_BEAM_CROSS},
                                            {4, 5, OVERLAY_BEAM_HORIZONTAL},
                                            {5, 5, OVERLAY_BEAM_HORIZONTAL},
                                            {6, 5, OVERLAY_BEAM_HORIZONTAL},
                                            {7, 5, OVERLAY_BEAM_HORIZONTAL},
                                            {8, 5, OVERLAY_BEAM_HORIZONTAL},
                                            {9, 5, OVERLAY_BEAM_HORIZONTAL},
                                            {10, 5, OVERLAY_BEAM_NORTH_WEST},
                                            {10, 4, OVERLAY_BEAM_VERTICAL},
                                            {10, 3, OVERLAY_MIRROR_BACKSLASH_SOUTH_WEST},
                                            {9, 3, OVERLAY_BEAM_HORIZONTAL},
                                            {8, 3, OVERLAY_BEAM_HORIZONTAL},
                                            {7, 3, OVERLAY_BEAM_HORIZONTAL},
                                            {6, 3, OVERLAY_BEAM_HORIZONTAL},
                                            {5, 3, OVERLAY_BEAM_HORIZONTAL},
                                            {4, 3, OVERLAY_BEAM_HORIZONTAL},
                                            {3, 3, OVERLAY_MIRROR_SLASH_SOUTH_EAST},
                                            {3, 4, OVERLAY_BEAM_VERTICAL},
                                            {3, 6, OVERLAY_MIRROR_BACKSLASH_NORTH_EAST},
                                            {4, 6, OVERLAY_BEAM_HORIZONTAL},
                                            {5, 6, OVERLAY_BEAM_HORIZONTAL},
                                            {6, 6, OVERLAY_BEAM_HORIZONTAL},
                                            {7, 6, OVERLAY_BEAM_HORIZONTAL},
                                            {8, 6, OVERLAY_BEAM_HORIZONTAL},
                                            {9, 6, OVERLAY_BEAM_HORIZONTAL},
                                            {10, 6, OVERLAY_BEAM_HORIZONTAL},
                                            {11, 6, OVERLAY_BEAM_NORTH_WEST},
                                            {11, 5, OVERLAY_BEAM_VERTICAL},
                                            {11, 4, OVERLAY_BEAM_VERTICAL},
                                            {11, 3, OVERLAY_BEAM_VERTICAL},
                                            {11, 2, OVERLAY_RECEPTOR_SOUTH}};
// The turns that solve the vault from rest.
static constexpr uint8_t VAULT_SOLUTION = 0b1011;

static uint8_t mirrors_turned() {
    return (uint8_t)game.transient_bits.read_bits(0, LASER_VAULT_TURNING_COUNT);
}

// In through the mine door and up to the middle of the room, from where every mirror is walked to.
static void enter_vault() {
    stand(VAULT_MOUTH, NORTH);
    climb();
    CHECK(game.area == AREA_VILLAGE_DUNGEONS);
    walk_to(9, 6);
    walk_to(9, 4);
}

// Out the way one came, from the middle of the room.
static void leave_vault() {
    walk_to(9, 8);
    for(unsigned i = 0; i < 4 * TILE && game.area == AREA_VILLAGE_DUNGEONS; ++i)
        game_update(BTN_DOWN);
    CHECK(game.area == AREA_OUTDOOR);
}

// Walks from the middle of the room to a turning mirror, faces it, presses A and walks back.
static void turn_mirror(uint8_t mirror) {
    // For each mirror: a waypoint, the tile beside the mirror and the way to face it.
    constexpr struct {
        uint8_t via_x, via_y, x, y;
        DIRECTION facing;
    } SPOTS[LASER_VAULT_TURNING_COUNT] = {
        {9, 6, 4, 6, WEST}, {9, 4, 9, 3, EAST}, {12, 4, 12, 6, WEST}, {9, 3, 4, 3, WEST}};

    auto const& spot = SPOTS[mirror];
    walk_to(spot.via_x, spot.via_y);
    walk_to(spot.x, spot.y);
    game.player.facing = spot.facing;
    game_update(0, BTN_A);
    walk_to(spot.via_x, spot.via_y);
    walk_to(9, 4);
}

// The laser vault behind the mine door: the beam as the mirrors lead it across the room, its four
// turning mirrors, the gate that the receptor opens and the chest behind it.
static void laser_vault() {
    static_assert(area_music(AREA_VILLAGE_DUNGEONS) == MUSIC_CAVE);
    constexpr TilePos exit_tile = positions::LaserVaultExit, gate = positions::LaserVaultGate,
                      chest = positions::LaserVaultChest;

    // The southern clearing is open, and its mine door leads to the antechamber.
    settled_game();
    CHECK(quest_select(QUEST_GO_HOME));
    stand(VAULT_MOUTH, NORTH);
    CHECK(!tile_overlay.used);
    climb();
    CHECK(game.area == AREA_VILLAGE_DUNGEONS && game.player.facing == NORTH);
    CHECK(game.player.x == exit_tile.x * TILE && game.player.y == (exit_tile.y - 1) * TILE);
    TilePos marker{};
    CHECK(quest_exploration_marker(marker) && marker == exit_tile);
    // No part of the resting beam is in view from the doorway, so the overlay holds nothing.
    CHECK(!tile_overlay.used);
    // The plaque hints, and the fixed mirror says why it stays.
    walk_to(8, 8);
    game.player.facing = NORTH;
    line_count = 0;
    game_update(0, BTN_A);
    CHECK(line_count == 1 && said(0, NPC_NONE, "Turn the mirrors"));
    walk_to(9, 8);
    walk_to(9, 5);
    game.player.facing = EAST;
    line_count = 0;
    game_update(0, BTN_A);
    CHECK(line_count == 1 && said(0, NPC_NONE, "This mirror is set fast"));
    CHECK(!mirrors_turned());
    walk_to(9, 4);

    // The map's tiles show the mirrors at rest, and the beam spans the room.
    CHECK(vault_shows(BEAM_RESTING));
    CHECK(cached_tile(positions::LaserVaultMirrorB) == DUNGEON_TILE_MIRROR_SLASH);
    look_from(12, 2);
    CHECK(cached_tile(gate) == DUNGEON_TILE_GATE_SIDE &&
          !player_terrain_clear(gate.x * TILE, gate.y * TILE));
    look_from(9, 4);

    // A turn moves the beam at once, and another turn takes it back. No tile changes.
    sfx_stub_reset();
    turn_mirror(1);
    CHECK(mirrors_turned() == 0b0010 && vault_shows(BEAM_B_TURNED));
    CHECK(sfx_stub_count() == 1 && sfx_stub_record(0).effect == SFX_LEVER_ON);
    CHECK(cached_tile(positions::LaserVaultMirrorB) == DUNGEON_TILE_MIRROR_SLASH);
    sfx_stub_reset();
    turn_mirror(1);
    CHECK(!mirrors_turned() && vault_shows(BEAM_RESTING));
    CHECK(sfx_stub_count() == 1 && sfx_stub_record(0).effect == SFX_LEVER_OFF);

    // A save keeps the visit's mirrors, and a load shows the beam that they make.
    turn_mirror(0);
    CHECK(mirrors_turned() == 0b0001 && vault_shows(BEAM_A_TURNED));
    Game saved = game;
    game_new();
    CHECK(!tile_overlay.used);
    game = saved;
    reload();
    CHECK(game.area == AREA_VILLAGE_DUNGEONS && mirrors_turned() == 0b0001);
    CHECK(vault_shows(BEAM_A_TURNED));

    // Leaving puts the mirrors back at rest: no visit can spoil the next one.
    walk_to(9, 4);
    leave_vault();
    CHECK(!mirrors_turned() && !tile_overlay.used);
    CHECK(game.player.x == VAULT_MOUTH.x * TILE && game.player.y == VAULT_MOUTH.y * TILE &&
          game.player.facing == SOUTH);

    // Only one arrangement solves the vault, and from every other one the turns that differ from it
    // still do. The turns that the solution does not share come first, which reaches each
    // arrangement without passing through the solution.
    for(uint8_t arrangement = 0; arrangement < 1 << LASER_VAULT_TURNING_COUNT; ++arrangement) {
        settled_game();
        enter_vault();
        for(bool shared : {false, true})
            for(uint8_t i = 0; i < LASER_VAULT_TURNING_COUNT; ++i)
                if((arrangement >> i & 1) && (bool)(VAULT_SOLUTION >> i & 1) == shared)
                    turn_mirror(i);
        CHECK(mirrors_turned() == arrangement);
        CHECK(game.get_flag(FLAG_LASER_VAULT_SOLVED) == (arrangement == VAULT_SOLUTION));
        for(uint8_t i = 0; i < LASER_VAULT_TURNING_COUNT; ++i)
            if((arrangement ^ VAULT_SOLUTION) >> i & 1)
                if(!game.get_flag(FLAG_LASER_VAULT_SOLVED))
                    turn_mirror(i);
        CHECK(game.get_flag(FLAG_LASER_VAULT_SOLVED) && mirrors_turned() == VAULT_SOLUTION);
    }

    // Following the light: each turn along the beam leads it on, and the last lights the crystal,
    // which is heard to wake and then the gate to grind open.
    settled_game();
    enter_vault();
    turn_mirror(1);
    turn_mirror(3);
    sfx_stub_reset();
    turn_mirror(0);
    CHECK(game.get_flag(FLAG_LASER_VAULT_SOLVED));
    CHECK(sfx_stub_count() == 1 && sfx_stub_record(0).effect == SFX_ORB_LIGHT &&
          sfx_stub_record(0).then == SFX_GRIND_OPEN);
    CHECK(vault_shows(BEAM_SOLVED) && save_valid());
    look_from(12, 2);
    CHECK(cached_tile(gate) == DUNGEON_TILE_GATE_SIDE_OPEN);
    look_from(9, 4);

    // A solved vault's mirrors take no more turns.
    sfx_stub_reset();
    for(uint8_t i = 0; i < LASER_VAULT_TURNING_COUNT; ++i) {
        turn_mirror(i);
        CHECK(!game.can_interact);
    }
    CHECK(mirrors_turned() == VAULT_SOLUTION && vault_shows(BEAM_SOLVED) && !sfx_stub_count());

    // The way east is open, and the chest pays once.
    walk_to(12, 4);
    walk_to(12, 2);
    walk_to((uint8_t)(chest.x - 1), chest.y);
    uint16_t const gold = game.gold;
    CHECK(!equipment_owned(ITEM_MOON_SHARD));
    game.player.facing = EAST;
    line_count = 0;
    game_update(0, BTN_A);
    CHECK(line_count == 1 && said(0, NPC_NONE, "You found 25 G"));
    CHECK(game.gold == gold + 25 && equipment_owned(ITEM_MOON_SHARD));
    CHECK(game.get_flag(FLAG_LASER_VAULT_LOOTED));
    line_count = 0;
    game_update(0, BTN_A);
    CHECK(line_count == 1 && said(0, NPC_NONE, "The chest is empty."));
    CHECK(game.gold == gold + 25 && cached_tile(chest) == DUNGEON_TILE_CHEST_OPEN);

    // Every later visit finds the beam in the crystal, with the gate and the chest open, though the
    // visit's bits start clear.
    walk_to(12, 2);
    walk_to(12, 4);
    walk_to(9, 4);
    leave_vault();
    enter_vault();
    CHECK(!mirrors_turned() && vault_shows(BEAM_SOLVED));
    walk_to(12, 4);
    walk_to(12, 2);
    CHECK(cached_tile(gate) == DUNGEON_TILE_GATE_SIDE_OPEN &&
          cached_tile(chest) == DUNGEON_TILE_CHEST_OPEN);
    saved = game;
    game_new();
    game = saved;
    reload();
    CHECK(vault_shows(BEAM_SOLVED) && cached_tile(gate) == DUNGEON_TILE_GATE_SIDE_OPEN);
}

// Signs name their buildings, and the other doors only answer.
static void signs() {
    constexpr struct {
        TilePos cell;
        char const* words;
    } MESSAGES[] = {
        {positions::AldenSign, "Alden's home."},
        {positions::ElizaSign, "Eliza's home."},
        {positions::BramSign, "Bram's home."},
        {positions::ShopSign, "Shop."},
        {positions::InnSign, "Inn."},
        {positions::NorthHouseSign, "A house."},
        {positions::SouthHouseSign, "A house."},
        {positions::BarnSign, "A storehouse."},
        {positions::BramDoor, "The door is locked."},
        {positions::NorthHouseDoor, "No one answers."},
        {positions::SouthHouseDoor, "No one answers."},
        {positions::BarnDoor, "No one answers."},
    };

    settled_game();
    for(auto const& message : MESSAGES) {
        stand({message.cell.area, message.cell.x, (uint8_t)(message.cell.y + 1)}, NORTH);
        quiet_frames(1);
        CHECK(game.can_interact);
        line_count = 0;
        game_update(0, BTN_A);
        CHECK(line_count == 1 && said(0, NPC_NONE, message.words));
        CHECK(game.area == AREA_OUTDOOR);
    }
}

int main() {
    object_blocks_player();
    objects_stand_apart(std::make_index_sequence<NPC_ID_LIMIT - 1>{});
    way_home();
    giant_rat();
    boulders();
    houses();
    ways_out();
    bram();
    lights_out_cave();
    laser_vault();
    signs();
    printf("PASS story: %u checks\n", checks);
}
