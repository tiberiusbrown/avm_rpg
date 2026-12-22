#include "encounter.h"
#include "rpg.h"
#include "equipment.h"
#include "chunk.h"
#include "world_assets.h"
#include "cast.h"
#include "npc.h"
#include "story_stub.h"
#include "logic/enemy_catalog.h"
#include "logic/obstacle_clock.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <initializer_list>

static unsigned checks;
#define CHECK(value)                                                                               \
    do {                                                                                           \
        ++checks;                                                                                  \
        if(!(value)) {                                                                             \
            fprintf(stderr, "FAIL %s:%d %s\n", __FILE__, __LINE__, #value);                        \
            exit(1);                                                                               \
        }                                                                                          \
    } while(0)

bool dialog_show(char const PROGMEM* text) {
    story_stub_record_dialog(text);
    CHECK(chunk_trace_count[STAGE_TILES] > 0);
    return true;
}

bool dialog_show(NPC_ID id, char const PROGMEM* words) {
    (void)id;
    return dialog_show(words);
}

static bool answer = true;
static unsigned questions;

bool dialog_ask(char const PROGMEM* question) {
    ++questions;
    dialog_show(question);
    return answer;
}

bool dialog_ask(NPC_ID id, char const PROGMEM* question) {
    (void)id;
    return dialog_ask(question);
}

static void animate() {
    for(uint8_t row = 0; row < ACTOR_ROW_COUNT; ++row) {
        for(DIRECTION dir = NORTH; dir <= WEST; dir = (DIRECTION)(dir + 1)) {
            Actor actor{0, 0, dir, 0};
            for(uint16_t ticks = 0; ticks < 64; ++ticks) {
                CHECK(actor_frame(actor, row, ticks) == row * 12 + dir * 3);
                actor.walking = 1;
                uint8_t expected[] = {0, 1, 0, 2};
                CHECK(actor_frame(actor, row, ticks) ==
                      row * 12 + dir * 3 + expected[(ticks / WALK_POSE_TICKS) & 3]);
                actor.walking = 0;
            }
        }
    }
}

static void movement() {
    game_new();
    uint16_t const start_x = sites::PLAYER_START.x * TILE;
    uint16_t const start_y = sites::PLAYER_START.y * TILE;
    CHECK(game.player.x == start_x && game.player.y == start_y && game.player.facing == SOUTH);
    game_update(BTN_RIGHT);
    CHECK(game.player.x == start_x + PLAYER_PIXELS_PER_FRAME && game.player.walking);
    game_update(BTN_LEFT);
    CHECK(game.player.x == start_x && game.player.facing == WEST);
    game_update(BTN_UP | BTN_DOWN | BTN_RIGHT);
    CHECK(game.player.x == start_x + PLAYER_PIXELS_PER_FRAME);
    game_update(BTN_UP | BTN_DOWN | BTN_LEFT | BTN_RIGHT);
    CHECK(!game.player.walking);
    game_new();
    CHECK(actor_move(&game.player, NORTH, 8)); // Feet can approach the solid sign.
    CHECK(game.player.y == start_y - 8);
    CHECK(!actor_move(&game.player, NORTH, 1) && !game.player.walking);
    world_enter(AREA_OUTDOOR, start_x, start_y, WEST);
    npc_reset();
    // Walk west until the tree line stops the player, whatever the walking speed.
    for(unsigned i = 0; i < 1000; ++i)
        game_update(BTN_LEFT);
    CHECK(game.player.x < start_x && player_terrain_clear(game.player.x, game.player.y));
    CHECK(!game.dimensions.pixel_bounds(65535, 0));
    CHECK(!terrain_clear(0, 0) && !terrain_clear(65535, 65535));

    game_new();
    Game first = game;
    for(unsigned i = 0; i < 500; ++i)
        game_update(i % 40 < 20 ? BTN_RIGHT : BTN_LEFT);
    Game expected = game;
    game = first;
    for(unsigned i = 0; i < 500; ++i)
        game_update(i % 40 < 20 ? BTN_RIGHT : BTN_LEFT);
    CHECK(!memcmp(&game, &expected, sizeof(Game)));
}

constexpr NPC_ID WOLF = (NPC_ID)NPC_ENEMY_FIRST;
constexpr NPC_ID SCOUT = (NPC_ID)(NPC_ENEMY_FIRST + 1);
constexpr NPC_ID GUARD = (NPC_ID)(NPC_ENEMY_FIRST + 2);

using OrdinaryWolf = EnemySpawn<sites::GROVE_WOLF, &BATTLE_GROVE_WOLVES, 16>;
using ConfiguredWolf =
    EnemySpawn<sites::GROVE_WOLF, &BATTLE_GROVE_WOLVES, 16, ENEMY_WANDER, SPEED_FAST, 0,
               RESPAWN_NEVER, EnemyHooks, EnemySettings{.facing = EAST, .priority = 7}>;
static_assert(NPC_ENEMY_END == NPC_ENEMY_FIRST + ENEMY_SPAWN_COUNT);
static_assert(enemy_defeated_flag(WOLF) == FLAG_ENEMY_FIRST);
static_assert(!unique_enemy_positions<OrdinaryWolf, ConfiguredWolf>());
static_assert(unique_enemy_positions<OrdinaryWolf>());
static_assert(OrdinaryWolf::definition.period == 2 && !OrdinaryWolf::definition.talkable);
static_assert(OrdinaryWolf::definition.behavior == NPC_WANDER &&
              OrdinaryWolf::definition.priority == 2 && OrdinaryWolf::respawn == RESPAWN_SUMMONED);
static_assert(ConfiguredWolf::definition.period == 1 && ConfiguredWolf::definition.priority == 7 &&
              ConfiguredWolf::definition.facing == EAST && ConfiguredWolf::respawn == RESPAWN_NEVER);
static_assert(PATROL_AREA<FIXTURE_PATROL> == sites::GUARD.area);

struct ConditionalWolfHooks : EnemyHooks {
    static bool available() {
        return game.get_flag(TEST_FLAG_C);
    }

    static BattleEncounter const* select_battle(BattleEncounter const* original) {
        return game.get_flag(TEST_FLAG_C) ? &BATTLE_MINE_SCOUTS : original;
    }
};

using ConditionalWolf = EnemySpawn<sites::GROVE_WOLF, &BATTLE_GROVE_WOLVES, 17, ENEMY_WANDER,
                                   SPEED_NORMAL, 0, RESPAWN_SUMMONED, ConditionalWolfHooks>;
struct CancelBattleHooks : EnemyHooks {
    static bool before_battle() {
        return false;
    }
};

using CancelingWolf = EnemySpawn<sites::GROVE_WOLF, &BATTLE_GROVE_WOLVES, 17, ENEMY_WANDER,
                                 SPEED_NORMAL, 0, RESPAWN_SUMMONED, CancelBattleHooks>;
using ConditionalCatalog = EnemyCatalog<std::index_sequence<0>, TypeList<ConditionalWolf>>;

static void enter_enemy_site(TilePos site, uint8_t east) {
    world_enter(site.area, site.x * TILE + east, site.y * TILE, WEST);
}

static void hostile_patrol_unloads() {
    game_new();
    constexpr TilePos home = sites::GUARD;
    constexpr TilePos distant = sites::FAR_ROOM;
    static_assert(home.area == distant.area);

    for(NPC_BEHAVIOR behavior : {NPC_ROUTE, NPC_TARGET}) {
        enter_enemy_site(home, FOOT_WIDTH);
        auto* guard = npc_find(GUARD);
        CHECK(guard);
        guard->behavior = behavior;
        guard->waypoint = 1;
        guard->state = NPC_BACKWARD;
        update_visible_world(0, false);
        CHECK(npc_find(GUARD) && npc_find(GUARD)->behavior == behavior);

        game.player = {distant.x * TILE, distant.y * TILE, NORTH, 0};
        update_visible_world(0, false);
        CHECK(npc_location(GUARD) == home && !npc_find(GUARD));
        CHECK(game.npcs.actors[0].id == NPC_NONE);

        // Approach from the north until the spawn is cached just below the camera.
        game.player = {home.x * TILE, (home.y - 3) * TILE, SOUTH, 0};
        update_visible_world(0, false);
        guard = npc_find(GUARD);
        CHECK(guard && guard->behavior == NPC_ROUTE && guard->route == FIXTURE_PATROL);
        CHECK(guard->actor.x == home.x * TILE && guard->actor.y == home.y * TILE);
        CHECK(guard->waypoint == 0 && guard->state == NPC_ROUTE_PENDING);
    }
}

// A hostile actor within a tile of the player along both axes starts a battle without touching,
// and one a pixel farther along either axis does not.
static void contact_range() {
    static_assert(ENEMY_CONTACT_RANGE == TILE);
    game_new();
    story_stub_reset(BATTLE_DEFEAT);
    constexpr int OFFSETS[] = {-TILE - 1, -TILE, 0, TILE, TILE + 1};
    for(int dx : OFFSETS)
        for(int dy : OFFSETS) {
            enter_enemy_site(sites::GROVE_WOLF, 3 * TILE);
            auto* wolf = npc_find(WOLF);
            CHECK(wolf);
            wolf->timer = 20; // It waits where it is put.
            wolf->actor.x = (uint16_t)(game.player.x + dx);
            wolf->actor.y = (uint16_t)(game.player.y + dy);
            unsigned const before = story_stub_battles();
            game.ticks = 1;
            npc_update();
            bool const inside = dx >= -TILE && dx <= TILE && dy >= -TILE && dy <= TILE;
            // Contact starts the battle, and the stub ends it in defeat.
            CHECK(encounter_run() == (inside ? PLAY_GAME_OVER : PLAY_CONTINUE));
            CHECK(story_stub_battles() == before + inside);
        }
}

static void enemy_encounters() {
    game_new();
    story_stub_reset(BATTLE_VICTORY);
    CHECK(CancelingWolf::prepare_battle() == nullptr);
    CHECK(ConditionalCatalog::location(WOLF) == NO_LOCATION);
    CHECK(ConditionalWolf::prepare_battle() == &BATTLE_GROVE_WOLVES);
    game.set_flag(TEST_FLAG_C);
    CHECK(ConditionalCatalog::location(WOLF) == sites::GROVE_WOLF);
    CHECK(ConditionalWolf::prepare_battle() == &BATTLE_MINE_SCOUTS);
    game.clear_flag(TEST_FLAG_C);
    CHECK(!party_add(party_new_member(WOLF, MOVEMENT_STEP, ATTACK_STRIKE)));
    CHECK(!npc_definition(WOLF)->talkable && npc_definition(WOLF)->sprite_row == 17);
    CHECK(npc_definition(SCOUT)->period == 1 && npc_definition(SCOUT)->behavior == NPC_CHASE);
    CHECK(npc_definition(GUARD)->route == FIXTURE_PATROL);
    CHECK(battle_encounter_valid(&BATTLE_GROVE_WOLVES));
    CHECK(battle_encounter_valid(&BATTLE_MINE_SCOUTS));
    CHECK(battle_encounter_valid(&BATTLE_VAULT_GUARDS));
    CHECK(!battle_encounter_valid(nullptr));

    enter_enemy_site(sites::GROVE_WOLF, 0);
    CHECK(!npc_find(WOLF)); // Scene entry still excludes the player's feet.
    enter_enemy_site(sites::GROVE_WOLF, FOOT_WIDTH);
    auto* wolf = npc_find(WOLF);
    CHECK(wolf && npc_location(WOLF) == sites::GROVE_WOLF);
    wolf->timer = 10;
    CHECK(!npc_player_clear(game.player.x - 1, game.player.y, WEST, false));
    CHECK(encounter_run() == PLAY_CONTINUE && story_stub_battles() == 0);
    CHECK(!actor_move(&game.player, WEST, 1));
    CHECK(!wolf->push && !(wolf->state & NPC_YIELDING));
    CHECK(story_stub_battles() == 0);
    CHECK(encounter_run() == PLAY_CONTINUE);
    CHECK(story_stub_battles() == 1 && story_stub_event(0).encounter == &BATTLE_GROVE_WOLVES);
    CHECK(game.get_flag(enemy_defeated_flag(WOLF)) && !npc_find(WOLF));
    CHECK(game.practice_timer == PRACTICE_DELAY_FRAMES && save_valid());
    for(uint8_t i = 0; i < 20; ++i)
        CHECK(!practice_tick());
    CHECK(game.practice_timer == PRACTICE_DELAY_FRAMES - 20);

    // Even ticks move a normal wanderer, odd ticks keep its position.
    game.clear_flag(enemy_defeated_flag(WOLF));
    enter_enemy_site(sites::GROVE_WOLF, TILE);
    wolf = npc_find(WOLF);
    CHECK(wolf);
    wolf->state = NPC_WALK_PHASE;
    wolf->actor.facing = WEST;
    wolf->timer = 20;
    uint16_t wolf_x = wolf->actor.x;
    game.ticks = 1;
    npc_update();
    CHECK(wolf->actor.x == wolf_x);
    game.ticks = 2;
    npc_update();
    CHECK(wolf->actor.x == wolf_x - 1);
    for(unsigned i = 0; i < 360; ++i) {
        ++game.ticks;
        npc_update();
        CHECK(wolf->actor.x >= wolf_x - TILE && wolf->actor.x <= wolf_x + TILE);
        CHECK(wolf->actor.y >= sites::GROVE_WOLF.y * TILE - TILE &&
              wolf->actor.y <= sites::GROVE_WOLF.y * TILE + TILE);
    }
    game.set_flag(enemy_defeated_flag(WOLF));

    // A fast scout moves every frame and changes direction when the player moves.
    enter_enemy_site(sites::SCOUT, 20);
    auto* scout = npc_find(SCOUT);
    CHECK(scout);
    uint16_t x = scout->actor.x, y = scout->actor.y;
    game.ticks = 1;
    npc_update();
    CHECK(scout->behavior == NPC_CHASE && scout->actor.x == x + 1);
    game.player = {scout->actor.x, (uint16_t)(y + 16), NORTH, 0};
    npc_update();
    CHECK(scout->actor.y == y + 1);
    game.player.x = x + 81;
    npc_update();
    CHECK(scout->behavior == NPC_RETURN);

    // Enemy-initiated contact cannot overlap the player or enter battle inside npc_update.
    enter_enemy_site(sites::SCOUT, FOOT_WIDTH);
    scout = npc_find(SCOUT);
    CHECK(scout);
    npc_update();
    CHECK(!npc_overlap(game.player.x, game.player.y, scout->actor.x, scout->actor.y));
    CHECK(story_stub_battles() == 1);
    CHECK(encounter_run() == PLAY_CONTINUE);
    CHECK(story_stub_battles() == 2 && story_stub_event(1).encounter == &BATTLE_MINE_SCOUTS);
    CHECK(game.get_flag(enemy_defeated_flag(SCOUT)) && !npc_find(SCOUT));
    CHECK(game.practice_timer == PRACTICE_DELAY_FRAMES);

    enter_enemy_site(sites::GUARD, FOOT_WIDTH);
    auto* guard = npc_find(GUARD);
    CHECK(guard);
    game.player.y += TILE;
    uint16_t guard_x = guard->actor.x;
    for(unsigned i = 0; i < 160 && !(guard->state & NPC_BACKWARD); ++i) {
        ++game.ticks;
        npc_update();
    }
    CHECK(guard->actor.x > guard_x && (guard->state & NPC_BACKWARD));
    enter_enemy_site(sites::GUARD, FOOT_WIDTH);
    guard = npc_find(GUARD);
    CHECK(guard && guard->behavior == NPC_ROUTE);
    uint16_t timer = game.practice_timer;
    uint16_t gold = game.gold;
    answer = false;
    unsigned before_questions = questions;
    CHECK(!actor_move(&game.player, WEST, 1));
    story_stub_set_result(BATTLE_DEFEAT);
    CHECK(encounter_run() == PLAY_GAME_OVER);
    CHECK(!game.get_flag(enemy_defeated_flag(GUARD)) && game.gold == gold &&
          game.practice_timer == timer);
    CHECK(story_stub_count() == 4 && story_stub_battles() == 3);
    CHECK(strstr(story_stub_event(2).text, "turns toward"));
    CHECK(story_stub_event(3).encounter == &BATTLE_VAULT_GUARDS);
    CHECK(questions == before_questions);
    answer = true;
    CHECK(encounter_run() == PLAY_CONTINUE && story_stub_battles() == 3);

    story_stub_set_result(BATTLE_VICTORY);
    enter_enemy_site(sites::GUARD, FOOT_WIDTH);
    CHECK(npc_find(GUARD) && !actor_move(&game.player, WEST, 1));
    CHECK(encounter_run() == PLAY_CONTINUE);
    CHECK(story_stub_battles() == 4 && story_stub_count() == 7);
    CHECK(strstr(story_stub_event(6).text, "falls still"));
    CHECK(game.get_flag(enemy_defeated_flag(GUARD)) && !npc_find(GUARD));
    CHECK(game.practice_timer == timer);

    enter_enemy_site(sites::GROVE_WOLF, FOOT_WIDTH);
    CHECK(!npc_find(WOLF));
    game.set_flag(TEST_FLAG_C);
    CHECK(save_restore() && game.practice_timer == timer);
    update_visible_world(0, false);
    CHECK(!npc_find(WOLF));
    for(uint16_t i = 1; i < timer; ++i)
        CHECK(!practice_tick());
    CHECK(practice_tick() && game.practice_timer == 0);
    CHECK(save_restore() && practice_tick()); // An event due at save remains due after load.
    update_visible_world(0, false);
    practice_reset();
    CHECK(!practice_tick() && game.get_flag(TEST_FLAG_C));
    CHECK(!game.get_flag(enemy_defeated_flag(WOLF)) && !game.get_flag(enemy_defeated_flag(SCOUT)));
    CHECK(game.get_flag(enemy_defeated_flag(GUARD)));
    game_update(0);
    CHECK(!npc_find(WOLF)); // A cleared flag cannot cast into the protected camera.
    enter_enemy_site(sites::GROVE_WOLF, FOOT_WIDTH);
    CHECK(npc_find(WOLF));
    game.practice_timer = PRACTICE_DELAY_FRAMES + 1;
    CHECK(!save_valid());
    game.practice_timer = 1;
    CHECK(!save_valid()); // A positive countdown requires a defeated respawnable enemy.
    game.practice_timer = 0;
    CHECK(save_valid());
    if constexpr(ENEMY_SPAWN_COUNT < ENEMY_DEFEAT_CAPACITY) {
        FLAG unused = enemy_defeated_flag_at(ENEMY_SPAWN_COUNT);
        game.set_flag(unused);
        CHECK(!save_valid());
        game.clear_flag(unused);
        CHECK(save_valid());
    }
}

static void exploration() {
    game_new();
    ExploredChunks initial = game.explored;
    auto expect_chunks = [](std::initializer_list<uint16_t> chunks) {
        ExploredChunks expected{};
        for(uint16_t chunk : chunks)
            expected.set_flag(chunk);
        CHECK(!memcmp(&game.explored, &expected, sizeof(expected)));
    };

    // Probes off the map at the northeast and southeast corners must not wrap.
    uint8_t const width = game.dimensions.width_tiles, height = game.dimensions.height_tiles;
    if(height % EXPLORE_CHUNK_HEIGHT == 0) {
        uint16_t const east = (width - 1) * TILE;
        game.explored.reset();
        world_enter(AREA_OUTDOOR, east, 0, NORTH);
        expect_chunks({explore_chunk_index(EXPLORE_COLUMNS - 1, 0)});

        game.explored.reset();
        world_enter(AREA_OUTDOOR, east, (height - 1) * TILE, SOUTH);
        expect_chunks({explore_chunk_index(EXPLORE_COLUMNS - 1, height / EXPLORE_CHUNK_HEIGHT - 1)});
    }

    // On open grass, cross the eastern reveal threshold while staying in the
    // same chunk. Both diagonals across the east border reveal a new chunk.
    if(EXPLORE_COLUMNS > 2 && height >= 2 * EXPLORE_CHUNK_HEIGHT) {
        constexpr uint8_t EAST_COLUMN = EXPLORE_COLUMNS - 1;
        constexpr int16_t WIDTH = EXPLORE_CHUNK_WIDTH * TILE;
        constexpr int16_t HEIGHT = EXPLORE_CHUNK_HEIGHT * TILE;
        uint16_t const x = EAST_COLUMN * WIDTH - WIDTH / 2 - FOOT_CENTER_X - 1;
        uint16_t const y = HEIGHT - FOOT_CENTER_Y - 1;
        auto chunk = [](uint8_t column, uint8_t row) {
            return explore_chunk_index(EAST_COLUMN - column, row);
        };

        game.explored.reset();
        world_enter(AREA_OUTDOOR, x, y, EAST);
        expect_chunks({chunk(2, 0), chunk(1, 0), chunk(2, 1), chunk(1, 1)});
        game_update(BTN_RIGHT);
        CHECK(game.player.x == x + 1 && game.player.y == y);
        expect_chunks({chunk(2, 0), chunk(1, 0), chunk(0, 0),
                       chunk(2, 1), chunk(1, 1), chunk(0, 1)});
    }

    ExploredChunks visited = game.explored;
    world_enter(AREA_VILLAGE_INTERIORS, TILE, TILE, SOUTH);
    CHECK(!memcmp(&game.explored, &visited, sizeof(visited)));
    Game saved = game;
    game_new();
    CHECK(!memcmp(&game.explored, &initial, sizeof(initial)));
    game = saved;
    CHECK(save_restore());
    CHECK(!memcmp(&game.explored, &visited, sizeof(visited)));
}

static void saves() {
    game_new();
    // A new game has no supplies.
    for(uint8_t quantity : game.supplies.quantity)
        CHECK(!quantity);
    game.supplies = {{0, 9, 6, 15}};
    game.gold = 37;
    game.set_flag(FLAG_RESERVED);
    Game saved = game;
    CHECK(save_valid());
    CHECK(!memcmp(&game, &saved, sizeof(Game)));

    auto reject = [] {
        Game before = game;
        CHECK(!save_valid());
        CHECK(!save_restore());
        CHECK(!memcmp(&game, &before, sizeof(Game)));
    };
    for(uint8_t version = 0; version < SAVE_VERSION; ++version) {
        game.save_version = version;
        reject();
    }
    game.save_version = SAVE_VERSION + 1;
    reject();
    game = saved;
    game.area = 255;
    reject();
    game = saved;
    game.player.x = 65535;
    reject();
    game = saved;
    game.player.y = 65535;
    reject();
    game = saved;
    game.player.facing = STILL;
    reject();
    for(uint8_t i = 0; i < SUPPLY_COUNT; ++i) {
        game = saved;
        game.supplies.quantity[i] = supply_limit((SUPPLY_ID)i) + 1;
        reject();
        // A full stack is a valid save, and a drink stack holds two.
        game = saved;
        game.supplies.quantity[i] = supply_limit((SUPPLY_ID)i);
        CHECK(save_valid());
    }
    // A hero may carry three HP and one AP above the maximum, and no more.
    game = saved;
    game.party.members[0].hp = party_hp_ceiling(game.party.members[0]);
    game.party.members[0].ap = party_ap_ceiling(game.party.members[0]);
    CHECK(save_valid());
    game.party.members[0].hp = party_max_hp(game.party.members[0]) + PARTY_HP_MARGIN + 1;
    reject();
    game = saved;
    game.party.members[0].ap = party_max_ap(game.party.members[0]) + PARTY_AP_MARGIN + 1;
    reject();
    game = saved;
    game.party.count = 0;
    reject();
    game = saved;
    game.party.count = PARTY_CAPACITY + 1;
    reject();
    game = saved;
    game.party.members[0].movement_class = MOVEMENT_CLASS_COUNT;
    reject();
    game = saved;
    game.party.members[0].attack_class = ATTACK_CLASS_COUNT;
    reject();
    game = saved;
    game.party.members[0].id = NPC_VILLAGER;
    reject();
    game = saved;
    game.party.members[0].id = NPC_NONE;
    reject();
    game = saved;
    game.party.count = 2;
    game.party.members[1] = game.party.members[0];
    reject();
    game.party.members[1].id = NPC_NONE;
    reject();
    game = saved;
    game.level = 0;
    reject();
    game = saved;
    game.rng = 0;
    reject();
    // The bits of the last flag byte past the final flag must be clear, when it has any.
    if constexpr(FLAG_COUNT % 8 != 0) {
        game = saved;
        game.flags.bytes[WorldFlags::BYTE_COUNT - 1] |= 0x80;
        reject();
    }
    game = saved;
    game.options.music = 31;
    reject();
    game = saved;
    game.options.sfx = 31;
    reject();

    game.options = {4, 8, 1};
    game_new();
    CHECK(game.options.music == 4 && game.options.sfx == 8 && game.options.disabled);
    game = saved; // AVM load replaces this live object directly, without a staging buffer.
    game.ticks = 100;
    game.player.walking = 1;
    CHECK(save_restore());
    CHECK(game.gold == 37 && game.get_flag(FLAG_RESERVED));
    CHECK(!memcmp(&game.supplies, &saved.supplies, sizeof(Supplies)));
    CHECK(game.ticks == 100 && !game.player.walking);
    CHECK(game.flags.get_flag(TEST_FLAG_A) == saved.flags.get_flag(TEST_FLAG_A));
    update_visible_world(0, false);
    CHECK(game.dimensions.width_tiles == OUTDOOR_WIDTH);
    CHECK(cached_tile(sites::SIGN) == TILE_SIGN);
}

// Every uncovered view must fit the original cache, including pixel phases and map edges.
static void dialog_camera_bounds() {
    game_new();
    for(uint8_t height_tiles : {uint8_t(1), uint8_t(3), uint8_t(4), uint8_t(7), uint8_t(248)}) {
        game.dimensions.height_tiles = height_tiles;
        for(uint16_t y = 0; y <= (height_tiles - 1) * TILE; ++y) {
            game.player.y = y;
            camera = game_camera();
            uint8_t origin = (uint8_t)(camera.y >> TILE_SHIFT);
            if(origin >= CACHE_MARGIN)
                origin -= CACHE_MARGIN;
            Game before = game;
            uint16_t previous_y = camera.y;
            for(uint8_t covered = 0; covered <= 32; ++covered) {
                uint8_t height = 64 - covered;
                Camera view = game_camera(height);
                CHECK(view.x == camera.x);
                CHECK(view.y >= previous_y);
                CHECK(view.y >= camera.y);
                CHECK(view.y + height <= camera.y + 64);
                CHECK((view.y >> TILE_SHIFT) >= origin);
                CHECK(((view.y + height - 1) >> TILE_SHIFT) < origin + CACHE_HEIGHT);
                int16_t centered = (int16_t)y - ((int16_t)height - TILE) / 2;
                int16_t maximum = (int16_t)height_tiles * TILE - height;
                if(centered >= 0 && centered <= maximum)
                    CHECK(view.y == centered);
                previous_y = view.y;
            }
            CHECK(!memcmp(&before, &game, sizeof(Game)));
        }
    }
    game_new();
}

// Maximum HP and AP come from each member's identity and classes, so no member stores them.
static void party_statistics() {
    game_new();
    PartyMember traveler = game.party.members[0];
    CHECK(traveler.hp == 12 && party_max_hp(traveler) == 12);
    CHECK(traveler.ap == 4 && party_max_ap(traveler) == 4);

    PartyMember rowan = party_new_member(NPC_ARCHER, MOVEMENT_STEP, ATTACK_SHOOT);
    CHECK(rowan.hp == 12 && party_max_hp(rowan) == 12);
    CHECK(rowan.ap == 4 && party_max_ap(rowan) == 4);
    CHECK(rowan.movement_class == MOVEMENT_STEP && rowan.attack_class == ATTACK_SHOOT);
    CHECK(party_max_hp({0, 0, MOVEMENT_LEAP, ATTACK_REND, NPC_VILLAGER, 1, 0}) == 12);

    // HP or AP more than the margin above the member's maximum is rejected, and the party does
    // not change.
    Party before = game.party;
    CHECK(!party_add({16, 4, MOVEMENT_STEP, ATTACK_STRIKE, NPC_VILLAGER, 1, 0}));
    CHECK(!party_add({12, 6, MOVEMENT_STEP, ATTACK_STRIKE, NPC_VILLAGER, 1, 0}));
    CHECK(!memcmp(&before, &game.party, sizeof(Party)));
    CHECK(save_valid());
    // The margin itself is a valid member: three HP and one AP above the maximum.
    CHECK(party_add({15, 5, MOVEMENT_STEP, ATTACK_STRIKE, NPC_VILLAGER, 1, 0}));
    CHECK(game.party.members[game.party.count - 1].hp == 15 && save_valid());
}

// Experience is per level and resets at each level-up. Completed levels are processed at once.
static void party_progression() {
    game_new();
    PartyMember member = party_new_member(NPC_ARCHER, MOVEMENT_STEP, ATTACK_SHOOT);
    CHECK(member.level == 1 && member.experience == 0);
    CHECK(party_experience_needed(1) == 10 && party_experience_needed(9) == 50);
    CHECK(party_victory_experience(member) == 2);

    // Odd-level rewards: maximum HP rises at levels 3 and 7, from every member's base of 12.
    PartyMember traveler_at = {12, 4, MOVEMENT_STEP, ATTACK_STRIKE, NPC_ALDEN, 1, 0};
    uint8_t max_hp[PARTY_MAX_LEVEL] = {12, 12, 14, 14, 14, 14, 16, 16, 16, 16};
    // Normal-attack bonuses arrive at levels 5 and 9.
    uint8_t attack[PARTY_MAX_LEVEL] = {0, 0, 0, 0, 1, 1, 1, 1, 2, 2};
    for(uint8_t level = 1; level <= PARTY_MAX_LEVEL; ++level) {
        traveler_at.level = level;
        member.level = level;
        CHECK(party_max_hp(traveler_at) == max_hp[level - 1]);
        CHECK(party_max_hp(member) == max_hp[level - 1]);
        CHECK(party_attack_bonus(member) == attack[level - 1]);
    }
    member.level = 1;

    CHECK(party_gain_experience(member, 8) == 0 && member.level == 1 && member.experience == 8);
    CHECK(party_gain_experience(member, 2) == 1 && member.level == 2 && member.experience == 0);
    CHECK(party_gain_experience(member, 30) == 1 && member.level == 3 && member.experience == 15);
    // The 115 total covers levels 3 through 6 (20 + 25 + 30 + 35); the remaining 5 is short of 40.
    CHECK(party_gain_experience(member, 100) == 4 && member.level == 7 && member.experience == 5);

    // Level 10 is the cap: the level-9 surplus is kept only until the cap, then discarded.
    member.level = 9;
    member.experience = 0;
    CHECK(party_gain_experience(member, 60) == 1 && member.level == PARTY_MAX_LEVEL);
    CHECK(member.experience == 0 && party_progress_valid(member));
    CHECK(party_gain_experience(member, 5) == 0 && member.level == PARTY_MAX_LEVEL &&
          member.experience == 0);

    CHECK(party_progress_valid(party_new_member(NPC_ARCHER, MOVEMENT_STEP, ATTACK_SHOOT)));
    CHECK(!party_progress_valid({12, 4, MOVEMENT_STEP, ATTACK_SHOOT, NPC_ARCHER, 0, 0}));
    CHECK(!party_progress_valid({12, 4, MOVEMENT_STEP, ATTACK_SHOOT, NPC_ARCHER, 11, 0}));
    CHECK(!party_progress_valid({12, 4, MOVEMENT_STEP, ATTACK_SHOOT, NPC_ARCHER, 1, 10}));
    CHECK(!party_progress_valid({12, 4, MOVEMENT_STEP, ATTACK_SHOOT, NPC_ARCHER, 10, 1}));

    // Recruits join at level 1, and a malformed level leaves the party unchanged.
    Party before = game.party;
    CHECK(!party_add({12, 4, MOVEMENT_STEP, ATTACK_SHOOT, NPC_VILLAGER, 0, 0}));
    CHECK(!memcmp(&before, &game.party, sizeof(Party)));
    CHECK(save_valid());
}

static void permanent_perks() {
    game_new();
    PartyMember& member = game.party.members[0];
    CHECK(member.perk_ranks == 0 && party_unspent_perks(member) == 0);
    CHECK(!party_learn_perk(member, PERK_MOVEMENT));
    CHECK(member.perk_ranks == 0 && save_valid());
    member.hp = 8;
    CHECK(party_gain_experience(member, 10) == 1 && party_unspent_perks(member) == 1);
    CHECK(party_learn_perk(member, PERK_MOVEMENT));
    CHECK(party_movement_perk_rank(member) == 1 && party_attack_perk_rank(member) == 0);
    CHECK(member.hp == 8 && member.ap == 4 && party_max_hp(member) == 12);
    CHECK(!party_learn_perk(member, PERK_ATTACK));
    CHECK(party_gain_experience(member, 35) == 2 && party_unspent_perks(member) == 1);
    CHECK(party_learn_perk(member, PERK_MOVEMENT) && party_unspent_perks(member) == 0);
    CHECK(party_max_hp(member) == 14);
    party_gain_experience(member, 255);
    CHECK(member.level == 10 && party_unspent_perks(member) == 3 && party_max_hp(member) == 16);
    CHECK(party_learn_perk(member, PERK_ATTACK) && party_learn_perk(member, PERK_ATTACK));
    CHECK(party_learn_perk(member, PERK_ATTACK));
    CHECK(!party_learn_perk(member, PERK_MOVEMENT) && !party_learn_perk(member, PERK_ATTACK));
    CHECK(!party_learn_perk(member, (PERK_TRACK_KIND)255));
    Game saved = game;
    CHECK(save_valid());
    game_new();
    CHECK(game.party.members[0].perk_ranks == 0);
    game = saved;
    CHECK(save_restore());
    CHECK(party_movement_perk_rank(member) == 2 && party_attack_perk_rank(member) == 3);
    CHECK(party_unspent_perks(member) == 0 && member.hp == 8);

    static constexpr uint8_t INVALID_RANKS[] = {5, 27, 34, 40, 47, 63, 0x40, 0x80};
    for(uint8_t bad : INVALID_RANKS) {
        member.perk_ranks = bad;
        PartyMember before = member;
        CHECK(!save_valid() && !save_restore());
        CHECK(!party_learn_perk(member, PERK_MOVEMENT) && !party_learn_perk(member, PERK_ATTACK));
        CHECK(!memcmp(&before, &member, sizeof(member)));
    }
    member = saved.party.members[0];
    member.level = 2;
    CHECK(!save_valid() && !party_learn_perk(member, PERK_ATTACK));

    PartyMember delayed = party_new_member(NPC_ARCHER, MOVEMENT_LEAP, ATTACK_SHOOT);
    CHECK(party_gain_experience(delayed, 100) == 5);
    CHECK(delayed.level == 6 && party_unspent_perks(delayed) == 3);
    CHECK(party_learn_perk(delayed, PERK_ATTACK));
    CHECK(party_attack_perk_rank(delayed) == 1 && party_movement_perk_rank(delayed) == 0);
    CHECK(party_learn_perk(delayed, PERK_MOVEMENT) && party_unspent_perks(delayed) == 1);
}

static void equipment_operations() {
    static_assert(equipment_flag(ITEM_FIRSTSTRIKE_SWORD) == FLAG_ITEM_FIRST);
    // Pieces from ITEM_LATE_FIRST keep their bits at the end, so that no saved bit moves.
    static_assert(equipment_flag(ITEM_LATE_FIRST - 1) == FLAG_ITEM_END - 1);
    static_assert(equipment_flag(ITEM_LATE_FIRST) == FLAG_ITEM_LATE_FIRST);
    static_assert(equipment_flag(ITEM_DEFINED_COUNT - 1) == FLAG_EXPLORER_NOTE - 1);
    // Flags appended after the item run take the next bits.
    static_assert(FLAG_EXPLORER_NOTE == 500 && FLAG_EXPLORER_GATE == 501);
    static_assert(equipment_flag(ITEM_NONE) == FLAG_COUNT);
    static_assert(equipment_flag(ITEM_DEFINED_COUNT) == FLAG_COUNT);

    game_start();
    for(uint8_t id = 0; id < ITEM_DEFINED_COUNT; ++id) {
        auto item = (ITEM_ID)id;
        CHECK(!equipment_owned(item));
        CHECK(equipment_decode(equipment_encode(item)) == item);
        CHECK(equipment_flag(id) == (id < ITEM_LATE_FIRST
                                         ? FLAG_ITEM_FIRST + id
                                         : FLAG_ITEM_LATE_FIRST + id - ITEM_LATE_FIRST));
    }
    CHECK(party_add(party_new_member(NPC_ARCHER, MOVEMENT_STEP, ATTACK_SHOOT)));
    CHECK(!equipment_equip(0, ITEM_FIRSTSTRIKE_SWORD));
    CHECK(!equipment_equip(PARTY_CAPACITY, ITEM_FIRSTSTRIKE_SWORD));
    CHECK(!equipment_acquire(ITEM_NONE) && !equipment_acquire(ITEM_DEFINED_COUNT));
    CHECK(!equipment_unequip(0, SLOT_COUNT));

    for(ITEM_ID item :
        {ITEM_CRACKED_SABER, ITEM_LEATHER_JERKIN, ITEM_MOON_SHARD, ITEM_TESSAS_ROSETTE}) {
        CHECK(equipment_acquire(item));
        CHECK(!equipment_acquire(item));
    }

    auto& leader = game.party.members[0];
    auto& rowan = game.party.members[1];
    CHECK(equipment_equip(0, ITEM_CRACKED_SABER));
    CHECK(leader.hp == 9 && party_max_hp(leader) == 9);
    CHECK(equipment_equip(0, ITEM_LEATHER_JERKIN));
    CHECK(leader.hp == 9 && party_max_hp(leader) == 12);
    CHECK(equipment_equip(0, ITEM_MOON_SHARD));
    CHECK(leader.ap == 4 && party_max_ap(leader) == 5);
    leader.ap = 5;
    CHECK(equipment_equip(1, ITEM_MOON_SHARD));
    CHECK(leader.ap == 4 && rowan.ap == 4 && party_max_ap(rowan) == 5);
    CHECK(equipment_unequip(0, SLOT_WEAPON));
    CHECK(equipment_equip(0, ITEM_TESSAS_ROSETTE));
    leader.hp = party_max_hp(leader);
    CHECK(leader.hp == 16);

    leader.hp = 0;
    Game before = game;
    CHECK(!equipment_equip(0, ITEM_CRACKED_SABER));
    CHECK(!equipment_equip(0, ITEM_MOON_SHARD));
    CHECK(!equipment_unequip(0, SLOT_RELIC) && !equipment_unequip(0, SLOT_ARMOR));
    CHECK(!equipment_equip(1, ITEM_TESSAS_ROSETTE) && !equipment_equip(1, ITEM_LEATHER_JERKIN));
    CHECK(!memcmp(&before, &game, sizeof(Game)));
    CHECK(save_valid());
    CHECK(supplies_add(game.supplies, SUPPLY_REVIVE, 1));
    CHECK(supply_use(game.supplies, game.party, SUPPLY_REVIVE, 0) && leader.hp == 7);
    CHECK(equipment_equip(1, ITEM_TESSAS_ROSETTE));
    CHECK(equipment_unequip(0, SLOT_ARMOR));
    CHECK(save_valid());
}

// Taking a piece off keeps the margin above the maximum; putting one on never heals.
static void equipment_margin() {
    game_start();
    auto& leader = game.party.members[0];
    CHECK(equipment_acquire(ITEM_LEATHER_JERKIN) && equipment_acquire(ITEM_MOON_SHARD));
    uint8_t bare_hp = party_max_hp(leader), bare_ap = party_max_ap(leader);
    CHECK(leader.hp == bare_hp && leader.ap == bare_ap);
    CHECK(equipment_equip(0, ITEM_LEATHER_JERKIN) && equipment_equip(0, ITEM_MOON_SHARD));
    uint8_t hp = party_max_hp(leader), ap = party_max_ap(leader);
    CHECK(hp > bare_hp && ap > bare_ap);
    // Dressing raised the maximum and left the current values where they were.
    CHECK(leader.hp == bare_hp && leader.ap == bare_ap && save_valid());

    // A hero at the ceiling who takes a piece off is three above the lower maximum.
    leader.hp = hp + PARTY_HP_MARGIN;
    leader.ap = ap + PARTY_AP_MARGIN;
    CHECK(equipment_unequip(0, SLOT_ARMOR));
    CHECK(party_max_hp(leader) == bare_hp && leader.hp == bare_hp + PARTY_HP_MARGIN);
    CHECK(equipment_unequip(0, SLOT_RELIC));
    CHECK(party_max_ap(leader) == bare_ap && leader.ap == bare_ap + PARTY_AP_MARGIN);
    CHECK(leader.hp <= party_hp_ceiling(leader) && leader.ap <= party_ap_ceiling(leader));
    CHECK(save_valid());

    // Putting the pieces back leaves the surplus where it was.
    CHECK(equipment_equip(0, ITEM_LEATHER_JERKIN) && equipment_equip(0, ITEM_MOON_SHARD));
    CHECK(leader.hp == bare_hp + PARTY_HP_MARGIN && leader.ap == bare_ap + PARTY_AP_MARGIN);

    // A hero below the maximum who takes a piece off follows the old clamp.
    leader.hp = hp - 1;
    leader.ap = ap - 1;
    CHECK(equipment_unequip(0, SLOT_ARMOR) && leader.hp == bare_hp);
    CHECK(equipment_unequip(0, SLOT_RELIC) && leader.ap == bare_ap);
    // A hero a little above the old maximum keeps only what they had above it.
    CHECK(equipment_equip(0, ITEM_LEATHER_JERKIN));
    leader.hp = hp + 1;
    CHECK(equipment_unequip(0, SLOT_ARMOR) && leader.hp == bare_hp + 1);
}

static void equipment_saves() {
    game_start();
    CHECK(party_add(party_new_member(NPC_ARCHER, MOVEMENT_LEAP, ATTACK_SHOOT)));
    CHECK(equipment_acquire(ITEM_TESSAS_ROSETTE));
    CHECK(equipment_acquire(ITEM_FIRSTSTRIKE_SWORD));
    CHECK(equipment_equip(0, ITEM_TESSAS_ROSETTE) && equipment_equip(0, ITEM_FIRSTSTRIKE_SWORD));
    CHECK(equipment_acquire(ITEM_TRAVELERS_BOOTS) && equipment_equip(1, ITEM_TRAVELERS_BOOTS));
    game.party.members[0].hp = 13;
    game.party.members[0].ap = 2;
    Game saved = game;

    auto reject = [&] {
        Game corrupt = game;
        CHECK(!save_valid() && !save_restore());
        CHECK(!memcmp(&corrupt, &game, sizeof(Game)));
        game = saved;
    };
    game.party.members[0].equipment[SLOT_WEAPON] = 255;
    reject();
    game.clear_flag(equipment_flag(ITEM_FIRSTSTRIKE_SWORD));
    reject();
    game.party.members[1].equipment[SLOT_WEAPON] = equipment_encode(ITEM_FIRSTSTRIKE_SWORD);
    reject();
    game.party.members[0].equipment[SLOT_ARMOR] = equipment_encode(ITEM_TESSAS_ROSETTE);
    reject();
    game.party.members[2].equipment[SLOT_WEAPON] = equipment_encode(ITEM_FIRSTSTRIKE_SWORD);
    reject();
    game.party.members[0].hp = party_hp_ceiling(game.party.members[0]) + 1;
    reject();
    if constexpr(FLAG_COUNT % 8 != 0) {
        game.flags.bytes[WorldFlags::BYTE_COUNT - 1] |= 0x80;
        reject();
    }

    game_start();
    unsigned char image[sizeof(Game)];
    memcpy(image, &saved, sizeof(image));
    memcpy(&game, image, sizeof(image));
    CHECK(save_restore());
    PartyMember const& leader = game.party.members[0];
    CHECK(equipment_owned(ITEM_FIRSTSTRIKE_SWORD) && equipment_owned(ITEM_TESSAS_ROSETTE));
    CHECK(equipment_owned(ITEM_TRAVELERS_BOOTS));
    CHECK(equipment_get(game.party.members[1], SLOT_ARMOR) == ITEM_TRAVELERS_BOOTS);
    CHECK(equipment_get(leader, SLOT_WEAPON) == ITEM_FIRSTSTRIKE_SWORD);
    CHECK(equipment_get(leader, SLOT_RELIC) == ITEM_TESSAS_ROSETTE);
    CHECK(leader.hp == 13 && leader.ap == 2 && party_max_hp(leader) == 13);
}

// The shortest time that a state of `length` clock steps from `mark` lasts, over two rounds of the
// tick counter.
static uint32_t shortest_state(uint16_t rate, uint8_t delay, uint8_t mark, uint8_t length) {
    uint32_t run = 0, shortest = UINT32_MAX;
    bool whole = false;
    for(uint32_t tick = 0; tick < 2 * 0x10000; ++tick) {
        if((uint8_t)(obstacle_clock((uint16_t)tick, rate, delay) - mark) < length) {
            ++run;
            continue;
        }
        // A run that was under way at the first tick is not counted.
        if(run && whole && run < shortest)
            shortest = run;
        whole = true;
        run = 0;
    }
    return shortest;
}

// The shared clock of timed obstacles, over every value of the tick counter and across its wrap.
static void obstacle_clocks() {
    // At a rate of 256 the clock is the tick itself, less the delay.
    for(uint32_t tick = 0; tick < 0x10000; ++tick) {
        CHECK(obstacle_clock((uint16_t)tick, 256, 24) == (uint8_t)(tick - 24));
        CHECK(obstacle_clock_reaches((uint16_t)tick, 256, 24, 100) == ((uint8_t)tick == 124));
    }
    for(uint16_t rate : {64, 192, 256, 320, 333, 384, 512, 1024}) {
        uint8_t const step = (uint8_t)(rate / 256);
        for(uint8_t delay : {0, 24, 255}) {
            // A tick advances the clock by the rate's share of a cycle, at the wrap too.
            for(uint32_t tick = 0; tick < 0x10000; ++tick) {
                uint8_t const moved = (uint8_t)(obstacle_clock((uint16_t)(tick + 1), rate, delay) -
                                                obstacle_clock((uint16_t)tick, rate, delay));
                CHECK(moved == step || (rate % 256 && moved == step + 1));
            }
            // A mark is reached once in each cycle, on the first tick at which the clock stands on
            // it or has passed it.
            for(uint8_t mark : {0, 1, 100, 208}) {
                uint32_t reached = 0;
                for(uint32_t tick = 0; tick < 0x10000; ++tick) {
                    if(!obstacle_clock_reaches((uint16_t)tick, rate, delay, mark))
                        continue;
                    ++reached;
                    CHECK((uint8_t)(obstacle_clock((uint16_t)tick, rate, delay) - mark) <= step);
                    CHECK((uint8_t)(obstacle_clock((uint16_t)(tick - 1), rate, delay) - mark) >
                          127);
                }
                // Over a round of the counter there are as many cycles as the rate.
                CHECK(reached == rate);
            }
        }
    }

    // The steps for a length in ticks make a state that long in every cycle, and a step fewer would
    // not.
    struct Length {
        uint16_t rate, ticks;
        uint8_t steps;
    };

    static constexpr Length LENGTHS[] = {
        {64, 160, obstacle_steps(64, 160)},  {192, 40, obstacle_steps(192, 40)},
        {256, 48, obstacle_steps(256, 48)},  {320, 41, obstacle_steps(320, 41)},
        {333, 40, obstacle_steps(333, 40)},  {512, 25, obstacle_steps(512, 25)},
        {1024, 13, obstacle_steps(1024, 13)}};
    static_assert(obstacle_steps(256, 40) == 40 && obstacle_steps(320, 40) == 50);
    for(Length const& length : LENGTHS) {
        uint32_t fewer = UINT32_MAX;
        for(uint8_t delay : {0, 255}) {
            for(uint8_t mark : {0, 1, 100, 208}) {
                CHECK(shortest_state(length.rate, delay, mark, length.steps) >= length.ticks);
                uint32_t const cut =
                    shortest_state(length.rate, delay, mark, (uint8_t)(length.steps - 1));
                fewer = cut < fewer ? cut : fewer;
            }
        }
        CHECK(fewer < length.ticks);
    }
}

int main() {
    dialog_camera_bounds();
    animate();
    movement();
    hostile_patrol_unloads();
    contact_range();
    enemy_encounters();
    exploration();
    saves();
    party_statistics();
    party_progression();
    permanent_perks();
    equipment_operations();
    equipment_saves();
    equipment_margin();
    obstacle_clocks();
    printf("PASS 16x16 core: %u checks\n", checks);
}
