#include "quests/hollow_mountain.h"
#include <algorithm>
#include "rpg.h"
#include "chunk.h"
#include "dialog.h"
#include "encounter.h"
#include "journal.h"
#include "logic/debug_start.h"
#include "equipment.h"
#include "logic/enemy_catalog.h"
#include "logic/laser_vault.h"
#include "logic/lights_out_cave.h"
#include "logic/handlers.h"
#include "logic/inscription_shrine.h"
#include "logic/npc_logic.h"
#include "logic/story.h"
#include "logic/village_services.h"
#include "map_positions.h"
#include "music_zones.h"
#include "npc.h"
#include "overlay.h"
#include "pause_menu.h"
#include "quest.h"
#include "runtime_workspace.h"
#include "save_areas.h"
#include "sfx.h"
#include "shop.h"
#include "story_stub.h"
#include "tile_ids.h"
#include "world_assets.h"

#include <array>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>

// Where the Light Ends returns in Venlor after the opening cutscene.
static_assert(area_zone(AREA_OUTDOOR) != ZONE_DREAD &&
              area_zone(AREA_VILLAGE_INTERIORS) != ZONE_DREAD && MUSIC_DEFAULT != MUSIC_CREEPY);

constexpr ZoneMap ZONES = make_zone_map();

constexpr MUSIC_ZONE tile_zone(TilePos tile) {
    uint8_t const a = tile.area - 1;
    return ZONES.zones[ZONES.first[a] + tile.y / CHUNK_HEIGHT * STATIC_AREAS[a].columns +
                       tile.x / CHUNK_WIDTH];
}

// The village's zone takes in its houses, the doors on its streets, and Bram's post, and nothing
// beyond them.
constexpr bool village_zone_valid() {
    for(TilePos inside :
        {positions::AldenDoor, positions::ElizaDoor, positions::ShopDoor, positions::GarrickDoor,
         positions::InnDoor, positions::AbandonedHouseDoor, positions::BarnDoor,
         positions::JoryDoor, positions::AldenExit, positions::ElizaExit, positions::ShopExit,
         positions::InnExit, positions::AbandonedHouseExit, positions::GarrickExit,
         positions::JoryExit})
        if(tile_zone(inside) != ZONE_VILLAGE)
            return false;
    for(TilePos outside :
        {positions::MinerDwellingDoor, positions::MinerDwellingExit, positions::HutDoor,
         positions::HutExit, positions::WatchtowerDoor, positions::BramBesideBridge})
        if(tile_zone(outside) != ZONE_WILDS)
            return false;
    return tile_zone(positions::NapAreaRegion.origin) == ZONE_WILDS;
}

static_assert(village_zone_valid());

// The abbey's zone takes in its doors, its rooms, its sign, its graves, and the oak behind the
// beehives. The cellar under it is a dungeon.
constexpr bool abbey_zone_valid() {
    for(TilePos inside :
        {positions::ChurchDoor, positions::DormitoryDoor, positions::RefectoryDoor,
         positions::GuestHouseDoor, positions::ScriptoriumDoor, positions::WorkshopDoor,
         positions::InfirmaryDoor, positions::ChurchExit, positions::DormitoryExit,
         positions::RefectoryExit, positions::GuestHouseExit, positions::ScriptoriumExit,
         positions::WorkshopExit, positions::InfirmaryExit, positions::AbbeySign,
         positions::OldestGrave, positions::OakBoots})
        if(tile_zone(inside) != ZONE_ABBEY)
            return false;
    return area_zone(AREA_MALREC_CELLAR) == ZONE_CAVE;
}

static_assert(abbey_zone_valid());

// Stonehaven's zone takes in every door within its walls, open or shut, its rooms, its gate, and
// the streets where its people walk. The cellar under the Keep is a dungeon.
constexpr bool stonehaven_zone_valid() {
    for(TilePos inside :
        {positions::StonehavenGateSign, positions::GatehouseDoor,   positions::VeteranDoor,
         positions::SmithyDoor,         positions::CooperDoor,      positions::StonehavenInnDoor,
         positions::ApothecaryDoor,     positions::BakerDoor,       positions::KeepDoor,
         positions::TownHallDoor,       positions::ClockmakerDoor,  positions::CarriersHallDoor,
         positions::TollkeeperDoor,     positions::FisherDoor,      positions::ArchiveDoor,
         positions::ScholarDoor,        positions::CarterDoor,      positions::ChandlerDoor,
         positions::GranaryDoor,        positions::WeaverDoor,      positions::ShepherdDoor,
         positions::WidowDoor,          positions::BoatwrightDoor,  positions::FerrymanDoor,
         positions::UndertakerDoor,     positions::JossRoad,        positions::HesperStreet,
         positions::LowenStreet,        positions::PellStreet,      positions::DaraBank,
         positions::CorinBank,          positions::SmithyExit,      positions::KeepExit,
         positions::ArchiveExit,        positions::CarriersHallExit})
        if(tile_zone(inside) != ZONE_STONEHAVEN)
            return false;
    return area_zone(AREA_ARCHIVE_VAULT) == ZONE_STONEHAVEN &&
           area_zone(AREA_UNDERCROFT) == ZONE_CAVE;
}

static_assert(stonehaven_zone_valid());

// Peaceful Village is heard in the village's zone and no other, Vespers in the abbey's, and
// Banners of Stonehaven in Stonehaven's.
constexpr bool local_songs_stay_home() {
    for(uint8_t zone = 0; zone < ZONE_COUNT; ++zone)
        if(!!(ZONE_SONGS[zone] & song_bit(MUSIC_PEACEFUL3)) != (zone == ZONE_VILLAGE) ||
           !!(ZONE_SONGS[zone] & song_bit(MUSIC_ABBEY)) != (zone == ZONE_ABBEY) ||
           !!(ZONE_SONGS[zone] & song_bit(MUSIC_STONEHAVEN)) != (zone == ZONE_STONEHAVEN))
            return false;
    return true;
}

static_assert(local_songs_stay_home());

// Chance chooses among a set's songs, never the one that just ended while there is another, and
// every other one can come.
constexpr bool song_turns_valid() {
    for(SongSet songs :
        {ZONE_SONGS[ZONE_WILDS], ZONE_SONGS[ZONE_VILLAGE], ZONE_SONGS[ZONE_CAVE],
         ZONE_SONGS[ZONE_DREAD], ZONE_SONGS[ZONE_ABBEY], ZONE_SONGS[ZONE_STONEHAVEN], BATTLE_SONGS})
        for(uint8_t last = 0; last <= MUSIC_COUNT; ++last) {
            SongSet reached = 0;
            for(uint16_t random = 0; random < 256; ++random)
                reached |= song_bit(song_after(songs, (MUSIC_TRACK)last, (uint8_t)random));
            SongSet const others = (SongSet)(songs & ~song_bit((MUSIC_TRACK)last));
            if(reached != (others ? others : songs))
                return false;
        }
    return true;
}

static_assert(song_turns_valid());

static unsigned checks;
#define CHECK(value)                                                                               \
    do {                                                                                           \
        ++checks;                                                                                  \
        if(!(value)) {                                                                             \
            fprintf(stderr, "FAIL %s:%d %s\n", __FILE__, __LINE__, #value);                        \
            exit(1);                                                                               \
        }                                                                                          \
    } while(0)

// Garrick comes with the party of the starts past the stone guardian (src/logic/debug_start.cpp),
// to make their fights easy to win. The quests after the guardian are written for a traveler who
// travels alone, so their tests send him away without a record, as the starts before him leave
// the party. The starts of the Chains Below and Isolde, which are about him, keep him.
static void debug_start_alone(DEBUG_START_POINT point) {
    debug_start(point);
    if(game.party.count > 1 && game.party.members[1].id == NPC_GARRICK &&
       point != DEBUG_START_CHAINS_OFFER && point != DEBUG_START_CHAINS_HOIST &&
       point != DEBUG_START_CHAINS_REPORT && point != DEBUG_START_ISOLDE_OFFER &&
       point != DEBUG_START_ISOLDE_FULL && point != DEBUG_START_SOUTHERN_MINE &&
       point != DEBUG_START_FALLEN_FULL && point != DEBUG_START_ROAD_FULL &&
       point != DEBUG_START_CRYSTAL_CAVE_PARTY && point != DEBUG_START_GUARDIAN_COMPANION) {
        for(uint8_t i = 1; i + 1 < game.party.count; ++i)
            game.party.members[i] = game.party.members[i + 1];
        game.party.members[--game.party.count] = PartyMember{};
    }
}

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

// Whether the lines so far begin with this beat of a dialog script.
template <class Beat> static bool began_with(Beat beat) {
    unsigned const told = line_count;
    beat();
    unsigned const count = line_count - told;
    bool same = count && told >= count;
    for(unsigned i = 0; same && i < count; ++i)
        same = lines[told + i].speaker == lines[i].speaker &&
               !strcmp(lines[told + i].words, lines[i].words);
    line_count = told;
    return same;
}

// Quest panels, as the exploration screen takes them after each frame.
static unsigned notices;
static QUEST_ID last_started, last_completed;
static uint8_t last_experience, last_gold;
static bool track_start_notices = true;

static void take_notices() {
    QuestNotice notice;
    while(quest_take_notice(notice)) {
        ++notices;
        if(notice.started) {
            last_started = notice.quest;
            if(track_start_notices)
                quest_select(notice.quest);
        } else {
            last_completed = notice.quest;
            last_experience = notice.experience;
            last_gold = notice.gold;
        }
    }
    quest_take_level_ups();
}

static void frame() {
    game_update(0);
    take_notices();
}

// The panels shown in the middle of a conversation, and how many lines had been said by then.
static unsigned lines_before_panels;

static void show_panels() {
    lines_before_panels = line_count;
    take_notices();
}

// How many lines a beat of a dialog script has.
template <class Beat> static unsigned length_of(Beat beat) {
    unsigned const told = line_count;
    beat();
    unsigned const length = line_count - told;
    line_count = told;
    return length;
}

static void quiet_frames(unsigned count) {
    line_count = 0;
    while(count--)
        frame();
}

static void stand(TilePos cell, DIRECTION facing = SOUTH) {
    world_enter(cell.area, (uint16_t)(cell.x * TILE), (uint16_t)(cell.y * TILE), facing);
}

// The scene that is due, which the exploration loop would play, here only recorded as seen.
static CUTSCENE play_due_scene() {
    CUTSCENE scene = story_cutscene_due();
    if(scene != CUTSCENE_NONE)
        story_cutscene_played(scene);
    return scene;
}

// The Vanishing Act, The Unbeatable Sir Bertram, and The Backward Burglar are told to their ends,
// so that nobody has a rumor of any of them for the traveler.
static void rumors_over() {
    static_assert(FLAG_BERTRAM_STARTED == FLAG_ROSE_REPORTED + 1);
    for(uint16_t flag = FLAG_ROSE_STARTED; flag <= FLAG_BERTRAM_REPORTED; ++flag)
        game.set_flag((FLAG)flag);
    for(uint16_t flag = FLAG_BURGLAR_STARTED; flag <= FLAG_BURGLAR_REPORTED; ++flag)
        game.set_flag((FLAG)flag);
}

// Before anybody has heard of the burglar.
static void burglar_unheard() {
    for(uint16_t flag = FLAG_BURGLAR_STARTED; flag <= FLAG_BURGLAR_REPORTED; ++flag)
        game.clear_flag((FLAG)flag);
}

static void look_at(TilePos place);

static void talk(NPC_ID id) {
    line_count = 0;
    npc_talk(id);
    frame();
}

// Hale asks for help with the quarry lift until the traveler has said yes. Conversations that are
// about something else turn him down, whatever the answer was.
static void talk_declining(NPC_ID id) {
    bool const asked = answer_yes;
    answer_yes = false;
    talk(id);
    answer_yes = asked;
}

static constexpr TilePos tile(uint8_t area, uint8_t x, uint8_t y) {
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
    // Eliza's call started the quest, whose first step is to talk to them. Nothing is declined:
    // the plea sends Alden on the way.
    CHECK(quest_status(QUEST_GIANT_RAT) == QUEST_ACTIVE && quest_selected() == QUEST_GIANT_RAT);
    CHECK(!strcmp(quest_objective(QUEST_GIANT_RAT), "Talk to Eliza"));
    CHECK(!npc_find(NPC_GIANT_RAT) && !game.get_flag(FLAG_RAT_ACCEPTED));
    TilePos marker{};
    CHECK(quest_map_marker(game.area, marker) && marker.area == game.area);
    CHECK(quest_map_marker(AREA_OUTDOOR, marker) && marker == positions::AldenDoor);
    talk(NPC_ELIZA);
    CHECK(spoke(dialog::giant_rat::plea, dialog::giant_rat::thanks));
    CHECK(quest_status(QUEST_GIANT_RAT) == QUEST_ACTIVE);
    CHECK(!strcmp(quest_objective(QUEST_GIANT_RAT), "Go to Eliza's home"));
    CHECK(quest_map_marker(AREA_OUTDOOR, marker) && marker == positions::ElizaDoor);
    talk(NPC_ELIZA);
    CHECK(spoke(dialog::giant_rat::waiting));

    // The rat holds still in the bedroom until Alden comes close and has chosen how to fight.
    stand(tile(AREA_VILLAGE_INTERIORS, 26, 5), EAST);
    CHECK(npc_find(NPC_GIANT_RAT));
    quiet_frames(100);
    CHECK(!line_count && !story_class_choice_due());
    encounter_contact(NPC_GIANT_RAT);
    CHECK(!encounter_pending());
    Npc* rat = npc_find(NPC_GIANT_RAT);
    CHECK(rat->actor.x == positions::RatNest.x * TILE &&
          rat->actor.y == positions::RatNest.y * TILE);
    stand(tile(AREA_VILLAGE_INTERIORS, 29, 5), EAST);
    line_count = 0;
    frame();
    CHECK(!story_class_choice_due() && !game.get_flag(FLAG_RAT_SIGHTED));
    CHECK(play_due_scene() == CUTSCENE_RAT_RAMPAGE);
    CHECK(story_class_choice_due() && story_stub_battles() == 0);
    // What the rat wrecked in the scene stays in the room: a spilled drawer, and a smashed pot with
    // its soil.
    frame();
    TilePos const wreck = positions::RatWreck;
    CHECK(cached_tile(wreck) == HOUSE_TILE_DEBRIS &&
          cached_tile({wreck.area, (uint8_t)(wreck.x - 2), (uint8_t)(wreck.y + 2)}) ==
              HOUSE_TILE_POT_BROKEN &&
          cached_tile({wreck.area, (uint8_t)(wreck.x - 1), (uint8_t)(wreck.y + 2)}) ==
              HOUSE_TILE_DEBRIS);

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
        CHECK(encounter_run() == PLAY_CONTINUE);
    }
    CHECK(story_stub_battles() == 1 && game.get_flag(FLAG_RAT_DEFEATED));
    CHECK(!npc_find(NPC_GIANT_RAT));
    CHECK(!strcmp(quest_objective(QUEST_GIANT_RAT), "Go back to Eliza"));
    CHECK(save_valid());

    uint16_t gold = game.gold;
    CHECK(!supply_count(game.supplies, SUPPLY_POTION) &&
          story_locked_menu_items() == 1u << PAUSE_SUPPLIES);
    stand({positions::ElizaAtAlden.area, positions::ElizaAtAlden.x,
           (uint8_t)(positions::ElizaAtAlden.y + 1)},
          NORTH);
    // Her thanks come with a potion, and the Supplies menu opens to use it.
    talk(NPC_ELIZA);
    CHECK(spoke(dialog::giant_rat::report, dialog::giant_rat::advice,
                dialog::giant_rat::supplies_hint));
    // The panel shows as soon as the potion is handed over, before Eliza goes on.
    CHECK(lines_before_panels == length_of(dialog::giant_rat::report));
    CHECK(quest_status(QUEST_GIANT_RAT) == QUEST_COMPLETED);
    CHECK(last_completed == QUEST_GIANT_RAT);
    CHECK(last_experience == 5 && last_gold == 10 && game.gold == gold + 10);
    CHECK(supply_count(game.supplies, SUPPLY_POTION) == 1 && !story_locked_menu_items());
    CHECK(npc_location(NPC_ELIZA) == positions::ElizaGarden);
    talk(NPC_ELIZA);
    CHECK(spoke(dialog::giant_rat::grateful));
    CHECK(game.gold == gold + 10 && quest_status(QUEST_GIANT_RAT) == QUEST_COMPLETED);
    CHECK(supply_count(game.supplies, SUPPLY_POTION) == 1);
    CHECK(save_valid() && save_restore());

    // The menu cannot be open before she has heard. A save from after the report that still has it
    // shut gets the potion on its next frame, and only once.
    game.clear_flag(FLAG_RAT_REPORTED);
    CHECK(!save_valid());
    game.set_flag(FLAG_RAT_REPORTED);
    game.clear_flag(FLAG_MENU_SUPPLIES);
    CHECK(save_valid() && save_restore());
    line_count = 0;
    frame();
    CHECK(spoke(dialog::giant_rat::supplies_hint));
    CHECK(supply_count(game.supplies, SUPPLY_POTION) == 2 && !story_locked_menu_items());
    quiet_frames(3);
    CHECK(!line_count && supply_count(game.supplies, SUPPLY_POTION) == 2);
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

    Site sites[256] = {};
    unsigned count = 0;
    auto add = [&](NPC_ID id, auto const& locations) {
        bool object = npc_definition(id)->body == NPC_BODY_STATIC;
        for(TilePos at : locations)
            if(at != NO_LOCATION) {
                CHECK(count < 256);
                sites[count++] = {at, object};
            }
    };
    (add((NPC_ID)(I + 1), LocationPolicy<(NPC_ID)(I + 1)>::locations), ...);
    for(unsigned i = 0; i < ENEMY_SPAWN_COUNT; ++i) {
        CHECK(count < 256);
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
    rumors_over();
}

// The player's marker takes the tracked quest's place on the map and on the exploration arrow,
// which leads out toward it from indoors. Tracking a quest removes it.
static void own_marker() {
    settled_game();
    CHECK(quest_select(QUEST_GO_HOME));
    TilePos objective{}, marker{};
    CHECK(quest_map_marker(AREA_OUTDOOR, objective));
    TilePos const placed{AREA_OUTDOOR, 3, 5};
    place_custom_marker(placed.x, placed.y);
    CHECK(quest_selected() == QUEST_NONE && quest_status(QUEST_GO_HOME) == QUEST_ACTIVE);
    CHECK(quest_map_marker(AREA_OUTDOOR, marker) && marker == placed);
    CHECK(quest_exploration_marker(marker) && marker == placed);
    CHECK(save_valid() && save_restore());
    CHECK(quest_map_marker(AREA_OUTDOOR, marker) && marker == placed);

    for(auto const& link : handler_impl::HOUSE_LINKS)
        if(link.rooms.origin.area) {
            stand(link.rooms.origin);
            CHECK(!quest_map_marker(game.area, marker));
            CHECK(quest_exploration_marker(marker) && marker == link.exit);
            break;
        }
    stand(positions::PlayerStart);

    // Placing again moves it, and its corner tiles are markers like any other.
    for(TilePos corner : {TilePos{AREA_OUTDOOR, 0, 0},
                          TilePos{AREA_OUTDOOR, OUTDOOR_WIDTH - 1, OUTDOOR_HEIGHT - 1}}) {
        place_custom_marker(corner.x, corner.y);
        CHECK(quest_map_marker(AREA_OUTDOOR, marker) && marker == corner && save_valid());
    }
    remove_custom_marker();
    CHECK(quest_selected() == QUEST_NONE && !quest_map_marker(AREA_OUTDOOR, marker));
    CHECK(!quest_exploration_marker(marker));

    place_custom_marker(placed.x, placed.y);
    CHECK(quest_select(QUEST_GO_HOME));
    CHECK(!game.custom_marker && quest_map_marker(AREA_OUTDOOR, marker) && marker == objective);

    // A save holds one of the two at most, and only a tile of the outdoor map.
    game.custom_marker = 1;
    CHECK(!save_valid());
    game.selected_quest = QUEST_NONE;
    CHECK(save_valid());
    game.custom_marker = OUTDOOR_WIDTH * OUTDOOR_HEIGHT + 1;
    CHECK(!save_valid());
    game.custom_marker = 0;
}

// Activating a door enters its house, and walking onto the exit returns to the door. Garrick's
// door opens once Garrick is home, the carriers' hall once the trader has been heard, the gatehouse
// and the baker's door once the giant is beaten, the clockmaker's once the hour has stopped,
// and Bess's house and the granary in the course of The Backward Burglar.
static void houses() {
    settled_game();
    game.set_flag(FLAG_WATCHMAN_REPORTED);
    game.set_flag(FLAG_MOON_REPORTED);
    game.set_flag(FLAG_GIANT_DEFEATED);
    game.set_flag(FLAG_HOUR_STARTED);
    game.set_flag(FLAG_ROSE_STARTED);
    game.set_flag(FLAG_ROSE_HOUSE);
    game.set_flag(FLAG_BURGLAR_ROAD_CLEAR);
    game.set_flag(FLAG_BURGLAR_LEDGER);
    for(auto const& link : handler_impl::HOUSE_LINKS) {
        stand({link.door.area, link.door.x, (uint8_t)(link.door.y + 1)}, NORTH);
        frame();
        CHECK(game.area == link.door.area && game.can_interact);
        sfx_stub_reset();
        game_update(0, BTN_A);
        CHECK(game.area == link.exit.area);
        CHECK(sfx_stub_count() && sfx_stub_record(0).effect == SFX_DOOR_OPEN);
        CHECK(game.player.x == link.exit.x * TILE && game.player.y == (link.exit.y - 1) * TILE);
        CHECK((!link.rooms.origin.area || game.player_is_in_region(link.rooms)) &&
              player_terrain_clear(game.player.x, game.player.y));
        for(unsigned i = 0; i < 2 * TILE && game.area == link.exit.area; ++i)
            game_update(BTN_DOWN);
        CHECK(game.area == link.door.area && game.player.x == link.door.x * TILE &&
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
            if(link.rooms.origin.area)
                leads_out(link.rooms, link.exit);
        stand_in(positions::PlayerStart);
        CHECK(quest_exploration_marker(marker) && marker == objective);
        for(auto const& link : handler_impl::CAVE_LINKS)
            leads_out(link.rooms, link.exit);
        for(TilePos exit : {positions::BarnExit, positions::WatchtowerExit, positions::LaserVaultExit,
                            positions::InscriptionShrineLadder, positions::CrystalCaveExit,
                            positions::RunicCaveExit, positions::BarnCellarLadder,
                            positions::SouthernMineExit}) {
            Area const* area = world_area(exit.area);
            // The cave floors start inside their map boundaries. Guidance applies to the whole area.
            leads_out({{exit.area, 0, 0}, area->width, area->height}, exit);
        }
        // A battle or a cutscene overwrites the cached exit lookup.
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

// A story that has reached the report of the giant rat, with Alden outdoors.
static void after_the_rat() {
    story_stub_reset(BATTLE_VICTORY);
    settled_game();
    for(FLAG flag : {FLAG_LEFT_CLEARING, FLAG_HOME_REACHED, FLAG_ELIZA_GREETED, FLAG_RAT_ACCEPTED,
                     FLAG_RAT_SIGHTED, FLAG_CLASSES_CHOSEN, FLAG_RAT_DEFEATED, FLAG_RAT_REPORTED,
                     FLAG_MENU_PARTY, FLAG_MENU_SUPPLIES})
        game.set_flag(flag);
}

static bool at_site(NPC_ID id, TilePos site) {
    Npc const* n = npc_find(id);
    return n && n->actor.x == site.x * TILE && n->actor.y == site.y * TILE;
}

static constexpr NPC_ID enemy_id(uint8_t spawn) {
    return (NPC_ID)(NPC_ENEMY_FIRST + spawn);
}

// Moves the traveler, without a new scene, to stand near an actor on open ground, so that the
// actor's route goes on.
static void keep_near(NPC_ID id) {
    Npc const* n = npc_find(id);
    CHECK(n);
    // Behind the actor or beside them, never in the way of the next steps.
    static constexpr int OFFSETS[][2] = {{0, -32},  {-32, 0}, {0, 32},  {-32, -32},
                                         {-32, 32}, {0, -48}, {-48, 0}, {0, 48}};
    for(auto const& offset : OFFSETS) {
        uint16_t const x = (uint16_t)(n->actor.x + offset[0]);
        uint16_t const y = (uint16_t)(n->actor.y + offset[1]);
        if(player_terrain_clear(x, y)) {
            game.player.x = x;
            game.player.y = y;
            return;
        }
    }
    CHECK(false);
}

// Runs frames, after `act` each time, until `done`, while the character `id` walks. They are never
// seen to jump, to appear or to vanish, except through a door. Returns where they were last.
template <class Done, class Act> static Actor watch_walk(NPC_ID id, Done done, Act act) {
    Actor last{};
    for(unsigned i = 0; i < 4000 && !done(); ++i) {
        act();
        Npc const* n = npc_find(id);
        bool const present = n;
        if(present)
            last = n->actor;
        sfx_stub_reset();
        frame();
        bool door = false;
        for(unsigned s = 0; s < sfx_stub_count(); ++s)
            door |= sfx_stub_record(s).effect == SFX_DOOR_CLOSE;
        n = npc_find(id);
        if(present && n) {
            int const dx = (int)n->actor.x - last.x, dy = (int)n->actor.y - last.y;
            CHECK(dx * dx + dy * dy <= 1);
        } else if(present) {
            CHECK(door || !npc_visible(last.x, last.y));
        } else if(n) {
            CHECK(!npc_visible(n->actor.x, n->actor.y));
        }
    }
    CHECK(done());
    return last;
}

static void stay() {}

// Walks into the group by `spawn`, and fights the battle that the contact starts.
static void fight_beside(TilePos from, BattleEncounter const* encounter) {
    unsigned const fought = story_stub_battles(), logged = story_stub_count();
    stand(from);
    line_count = 0;
    for(unsigned i = 0; i < 200 && story_stub_battles() == fought; ++i) {
        frame();
        CHECK(encounter_run() == PLAY_CONTINUE);
    }
    CHECK(story_stub_battles() == fought + 1);
    CHECK(story_stub_event(logged).kind == STORY_EVENT_BATTLE &&
          story_stub_event(logged).encounter == encounter);
}

// Whether the overlay shows `frame` on a tile of the view.
static bool overlay_shows(TilePos pos, uint8_t frame) {
    uint8_t const x = (uint8_t)(pos.x - tile_overlay.left), y = (uint8_t)(pos.y - tile_overlay.top);
    return pos.area == game.area && tile_overlay.used && x < VIEW_SPAN_WIDTH &&
           y < VIEW_SPAN_HEIGHT && tile_overlay.frames[y * VIEW_SPAN_WIDTH + x] == frame;
}

static bool marking_shown() {
    return overlay_shows(positions::MineMarking, OVERLAY_SCORCH_NORTH_WEST) &&
           overlay_shows(positions::MineMarkingNorthEast, OVERLAY_SCORCH_NORTH_EAST) &&
           overlay_shows(positions::MineMarkingSouthWest, OVERLAY_SCORCH_SOUTH_WEST) &&
           overlay_shows(positions::MineMarkingSouthEast, OVERLAY_SCORCH_SOUTH_EAST);
}

// Whether the landslide, as far as the view above it reaches, shows the road that its fall leaves.
static bool landslide_open() {
    for(uint8_t row = 0; row < 4; ++row)
        if(cached_tile({AREA_OUTDOOR, LANDSLIDE.origin.x,
                        (uint8_t)(LANDSLIDE.origin.y + row)}) != TILE_ROAD_NS)
            return false;
    return true;
}

// The stone guardian: the fallen rock wakes into a battle, its defeat of the party ends the game,
// and beating it opens the road for good.
static void stone_guardian() {
    constexpr TilePos north = positions::LandslideNorth;
    constexpr TilePos rock = positions::StoneGuardian;
    constexpr uint16_t wake_y = rock.y * TILE - (FOOT_BOTTOM + 1) - 2;
    constexpr uint8_t outdoor_state = 0xA5;
    settled_game();
    world_enter(rock.area, rock.x * TILE, north.y * TILE - FOOT_CENTER_Y, SOUTH);
    game.transient_bits.write_byte(0, outdoor_state);
    story_stub_reset(BATTLE_DEFEAT);
    frame();
    CHECK(cached_tile(rock) == TILE_BOULDER_BIG_TOP_LEFT && !landslide_open());
    CHECK(encounter_run() == PLAY_CONTINUE && !story_stub_battles() && !stone_guardian_awake());

    // The guardian stays asleep even three pixels from the rocks, including when pressing A.
    for(uint16_t y = game.player.y; y < wake_y - 1; ++y) {
        game_update(BTN_DOWN);
        CHECK(game.player.y == y + 1 && encounter_run() == PLAY_CONTINUE && !story_stub_battles());
    }
    game_update(0, BTN_A);
    CHECK(encounter_run() == PLAY_CONTINUE && !story_stub_battles());

    // Coming within two pixels wakes it automatically. Losing keeps the rocks and ends the game.
    Game const saved = game;
    game_update(BTN_DOWN);
    CHECK(game.player.y == wake_y);
    frame();
    CHECK(encounter_run() == PLAY_GAME_OVER);
    CHECK(story_stub_battles() == 1 && story_stub_event(0).kind == STORY_EVENT_BATTLE &&
          story_stub_event(0).encounter == &BATTLE_STONE_GUARDIAN);
    CHECK(!stone_guardian_fallen() && !stone_guardian_awake() && !npc_find(STONE_GUARDIAN_ID));
    CHECK(game.transient_bits.read_byte(0) == outdoor_state);
    // A load finds it asleep.
    game = saved;
    reload();
    CHECK(!stone_guardian_awake() && !landslide_open());

    // The east half also triggers the battle, regardless of facing or party size.
    CHECK(game.party.count == 1);
    story_stub_reset(BATTLE_VICTORY);
    world_enter(rock.area, (rock.x + 1) * TILE, wake_y, EAST);
    game.transient_bits.write_byte(0, outdoor_state);
    CHECK(!stone_guardian_awake() && !story_stub_battles());
    frame();
    CHECK(encounter_run() == PLAY_CONTINUE);
    CHECK(story_stub_battles() == 1 && stone_guardian_fallen() && !stone_guardian_awake());
    CHECK(game.transient_bits.read_byte(0) == outdoor_state);
    stand(north, SOUTH);
    frame();
    CHECK(landslide_open() && !npc_find(STONE_GUARDIAN_ID));

    // The road is open to walk, past the old rocks to the ground below them.
    for(unsigned i = 0; i < 9 * TILE; ++i) {
        frame();
        game_update(BTN_DOWN);
    }
    CHECK(game.player.y > positions::LandslideSouth.y * TILE);

    // The fall is permanent: a load, Malrec's practice and another approach bring nothing back.
    reload();
    practice_reset();
    CHECK(stone_guardian_fallen());
    stand(north, SOUTH);
    frame();
    CHECK(landslide_open() && encounter_run() == PLAY_CONTINUE && story_stub_battles() == 1);
}

static void wilderness_encounters() {
    constexpr uint8_t QUARRY_BEETLES = 18;
    constexpr FLAG rats_defeated = enemy_defeated_flag_at(CAMP_RATS_SPAWN);
    constexpr FLAG beetles_defeated = enemy_defeated_flag_at(QUARRY_BEETLES);
    static_assert(rats_defeated < FLAG_ENEMY_END && beetles_defeated >= FLAG_ENEMY_EXTRA_FIRST);
    constexpr TilePos camp = positions::CampRats, quarry = positions::QuarryBeetles;
    constexpr TilePos beside_camp{camp.area, camp.x + 1, camp.y};
    constexpr TilePos beside_quarry{quarry.area, quarry.x + 1, quarry.y};

    settled_game();
    CHECK(npc_location(enemy_id(CAMP_RATS_SPAWN)) == NO_LOCATION);
    CHECK(npc_location(enemy_id(QUARRY_BEETLES)) == NO_LOCATION);

    debug_start_alone(DEBUG_START_WATCHMAN_BRIDGE);
    story_stub_reset(BATTLE_VICTORY);
    fight_beside(beside_camp, &BATTLE_CAMP_RATS);
    CHECK(game.get_flag(rats_defeated) && !npc_find(enemy_id(CAMP_RATS_SPAWN)));
    CHECK(game.practice_timer == PRACTICE_DELAY_FRAMES);
    CHECK(npc_location(enemy_id(QUARRY_BEETLES)) == NO_LOCATION);

    game.set_flag(FLAG_STONE_GUARDIAN_DEFEATED);
    fight_beside(beside_quarry, &BATTLE_QUARRY_BEETLES);
    CHECK(game.get_flag(beetles_defeated) && !npc_find(enemy_id(QUARRY_BEETLES)));
    reload();
    CHECK(game.get_flag(rats_defeated) && game.get_flag(beetles_defeated));
    CHECK(npc_location(enemy_id(QUARRY_BEETLES)) == NO_LOCATION);

    game.practice_timer = 1;
    CHECK(practice_tick());
    practice_reset();
    CHECK(!game.get_flag(rats_defeated) && !game.get_flag(beetles_defeated));
    CHECK(stone_guardian_fallen() && game.get_flag(FLAG_RAT_DEFEATED));
    stand(beside_quarry);
    CHECK(at_site(enemy_id(QUARRY_BEETLES), quarry));
    stand(beside_camp);
    CHECK(at_site(enemy_id(CAMP_RATS_SPAWN), camp));
}

// The creatures of the wild (src/logic/wilderness.h) stay hidden until the traveler may cross the
// river, and those southwest of the landslide until the guardian has fallen. The toll guard holds
// the bridge to Venlor and stays beaten; the others return when Malrec practices.
static void wilderness() {
    using namespace positions;
    constexpr unsigned first = ENEMY_WILD_FIRST, count = ENEMY_DEFEAT_WILD_COUNT;
    static_assert(SEAL_SLIME_SPAWN == first + count && ENEMY_SPAWN_COUNT == ENEMY_SPAWN_CAPACITY);
    static_assert(enemy_defeated_flag_at(first) == FLAG_WILD_FIRST &&
                  enemy_defeated_flag_at(first + count - 1) == FLAG_FORD_FLOAT - 1);
    constexpr FLAG toll_beaten = enemy_defeated_flag_at(first);
    constexpr FLAG ghosts_beaten = enemy_defeated_flag_at(first + 3);
    static_assert(AuthoredEnemies::positions[first].x == TollBridgeGuard.x &&
                  !AuthoredEnemies::resummoned[first]);
    static_assert(AuthoredEnemies::positions[first + 3].x == NorthShoreGhosts.x &&
                  AuthoredEnemies::resummoned[first + 3]);
    static_assert(AuthoredEnemies::positions[first + 1].x == VenlorRoadPatrol.x);

    // Every creature has a bit of its own, which no other creature shares.
    for(unsigned i = first; i < first + count; ++i) {
        CHECK(enemy_defeated_flag_at(i) >= FLAG_WILD_FIRST &&
              enemy_defeated_flag_at(i) < FLAG_COUNT);
        CHECK(AuthoredEnemies::positions[i].area == AREA_OUTDOOR);
        for(unsigned j = i + 1; j < first + count; ++j)
            CHECK(enemy_defeated_flag_at(i) != enemy_defeated_flag_at(j));
    }

    settled_game();
    for(unsigned i = first; i < first + count; ++i)
        CHECK(npc_location(enemy_id(i)) == NO_LOCATION);

    debug_start_alone(DEBUG_START_WATCHMAN_BRIDGE);
    CHECK(game.get_flag(FLAG_TROUBLE_REPORTED) && !game.get_flag(FLAG_STONE_GUARDIAN_DEFEATED));
    for(unsigned i = first; i < first + count; ++i) {
        TilePos const site = AuthoredEnemies::positions[i];
        CHECK(npc_location(enemy_id(i)) == (site.x < 64 && site.y >= 62 ? NO_LOCATION : site));
    }
    game.set_flag(FLAG_STONE_GUARDIAN_DEFEATED);
    for(unsigned i = first; i < first + count; ++i)
        CHECK(npc_location(enemy_id(i)) == AuthoredEnemies::positions[i]);

    // The toll guard stands on the bridge; beating it starts no countdown and is never undone.
    story_stub_reset(BATTLE_VICTORY);
    fight_beside({AREA_OUTDOOR, (uint8_t)(TollBridgeGuard.x - 1), TollBridgeGuard.y},
                 &BATTLE_TOLL_BRIDGE_GUARD);
    CHECK(game.get_flag(toll_beaten) && !game.practice_timer);
    CHECK(npc_location(enemy_id(first)) == NO_LOCATION);

    // A patrol walks out from its site, and a wanderer beaten comes back after Malrec practices.
    fight_beside({AREA_OUTDOOR, (uint8_t)(NorthShoreGhosts.x + 1), NorthShoreGhosts.y},
                 &BATTLE_NORTH_SHORE_GHOSTS);
    CHECK(game.get_flag(ghosts_beaten) && game.practice_timer == PRACTICE_DELAY_FRAMES);
    CHECK(save_valid());
    reload();
    CHECK(game.get_flag(toll_beaten) && game.get_flag(ghosts_beaten));
    game.practice_timer = 1;
    CHECK(practice_tick());
    practice_reset();
    CHECK(game.get_flag(toll_beaten) && !game.get_flag(ghosts_beaten));
    CHECK(npc_location(enemy_id(first)) == NO_LOCATION);
    CHECK(npc_location(enemy_id(first + 3)) == NorthShoreGhosts);

    // Every bit that the creatures own is a defeat, and a save with all of them set is whole.
    for(unsigned i = first; i < first + count; ++i)
        game.set_flag(enemy_defeated_flag_at(i));
    CHECK(save_valid());
    for(unsigned i = first; i < first + count; ++i)
        CHECK(npc_location(enemy_id(i)) == NO_LOCATION);
}

static void practice_debug_start() {
    constexpr NPC_ID rats = enemy_id(CAMP_RATS_SPAWN);
    story_stub_reset(BATTLE_VICTORY);
    line_count = 0;
    debug_start_alone(DEBUG_START_PRACTICE);
    update_visible_world(0, false);
    CHECK(save_valid() && story_cutscene_due() == CUTSCENE_NONE);
    CHECK(game.area == AREA_OUTDOOR && player_terrain_clear(game.player.x, game.player.y));
    CHECK(game.practice_timer == 250 && npc_location(rats) == NO_LOCATION);
    for(unsigned i = 0; i < 250; ++i) {
        frame();
        CHECK(practice_tick() == (i == 249));
        CHECK(encounter_run() == PLAY_CONTINUE);
    }
    CHECK(!line_count && !story_stub_battles());
    // Malrec's session is no story scene: once it has played, a story scene that waits still does.
    game.set_flag(FLAG_CUTSCENE_PENDING);
    story_cutscene_played(CUTSCENE_PRACTICE);
    CHECK(game.get_flag(FLAG_CUTSCENE_PENDING) && !game.practice_timer && !practice_tick());
    game.clear_flag(FLAG_CUTSCENE_PENDING);
    frame();
    CHECK(npc_find(rats) && npc_location(rats) == positions::CampRats);
    CHECK(game.get_flag(FLAG_RAT_DEFEATED));
}

// Malrec's fall ends his practice sessions: a countdown that runs stops, one found in a save
// stops on load, and no later victory starts another, so the dead stay down.
static void malrec_ends_practice() {
    constexpr FLAG rats = enemy_defeated_flag_at(CAMP_RATS_SPAWN);
    constexpr FLAG beetles = enemy_defeated_flag_at(18);
    constexpr TilePos quarry = positions::QuarryBeetles;
    constexpr TilePos beside_quarry{quarry.area, quarry.x + 1, quarry.y};

    story_stub_reset(BATTLE_VICTORY);
    debug_start_alone(DEBUG_START_CIRCLE);
    CHECK(game.get_flag(FLAG_MALREC_BEATEN) && !game.practice_timer);

    // A countdown found with a save made after the wizard fell is cancelled when it loads.
    game.set_flag(rats);
    game.practice_timer = 250;
    reload();
    CHECK(!game.practice_timer && game.get_flag(rats));
    for(unsigned i = 0; i < 300; ++i)
        CHECK(!practice_tick());

    // Wilderness creatures beaten afterward start no countdown, and none is due on a later load.
    game.set_flag(FLAG_STONE_GUARDIAN_DEFEATED);
    fight_beside(beside_quarry, &BATTLE_QUARRY_BEETLES);
    CHECK(game.get_flag(beetles) && !game.practice_timer);
    reload();
    for(unsigned i = 0; i < 300; ++i)
        CHECK(!practice_tick());
    CHECK(game.get_flag(rats) && game.get_flag(beetles) && !game.practice_timer);

    // Before the wizard falls, the same victory starts the countdown.
    game.clear_flag(FLAG_MALREC_BEATEN);
    game.clear_flag(beetles);
    fight_beside(beside_quarry, &BATTLE_QUARRY_BEETLES);
    CHECK(game.practice_timer == PRACTICE_DELAY_FRAMES);
    practice_reset();
}

// Nothing of the first of Bram's quests shows before it starts; its creatures fight as one group,
// the mark is noticed where it shows, and the report opens the bridge.
static void trouble_close_to_home() {
    after_the_rat();
    constexpr TilePos LOOK = tile(AREA_OUTDOOR, 20, 25);
    stand(LOOK);
    quiet_frames(3);
    CHECK(!npc_find(enemy_id(CLEARING_BAT_SPAWN)) && !npc_find(enemy_id(CLEARING_RAT_SPAWN)));
    stand(tile(AREA_OUTDOOR, 18, 25));
    CHECK(!marking_shown());
    talk(NPC_ROOK);
    CHECK(spoke(dialog::village::rook));
    CHECK(quest_status(QUEST_TROUBLE_CLOSE_TO_HOME) == QUEST_NOT_STARTED);

    // Bram stays on the bridge until the report.
    stand({positions::BramPost.area, positions::BramPost.x, (uint8_t)(positions::BramPost.y - 1)},
          SOUTH);
    CHECK(at_site(NPC_BRAM, positions::BramPost));
    talk(NPC_BRAM);
    CHECK(spoke(dialog::trouble_close_to_home::report_rat));
    CHECK(quest_status(QUEST_TROUBLE_CLOSE_TO_HOME) == QUEST_ACTIVE &&
          quest_selected() == QUEST_TROUBLE_CLOSE_TO_HOME);
    CHECK(last_started == QUEST_TROUBLE_CLOSE_TO_HOME);
    CHECK(!strcmp(quest_objective(QUEST_TROUBLE_CLOSE_TO_HOME), "Search the old mine"));
    TilePos marker{};
    CHECK(quest_map_marker(AREA_OUTDOOR, marker) && marker == positions::MineBat);
    talk(NPC_BRAM);
    CHECK(spoke(dialog::trouble_close_to_home::waiting));
    talk(NPC_ROOK);
    CHECK(spoke(dialog::village::rook_hunt));
    talk(NPC_WILLA);
    CHECK(spoke(dialog::village::willa_creatures));

    // The creatures and the mark are there now. Either creature brings both into one battle.
    stand(tile(AREA_OUTDOOR, 17, 24));
    quiet_frames(2);
    CHECK(npc_find(enemy_id(CLEARING_BAT_SPAWN)) && npc_find(enemy_id(CLEARING_RAT_SPAWN)));
    CHECK(marking_shown());
    CHECK(!story_stub_battles());
    fight_beside(tile(AREA_OUTDOOR, 20, 23), &BATTLE_MINE_CLEARING);
    CHECK(game.get_flag(FLAG_CLEARING_DEFEATED) &&
          game.get_flag(enemy_defeated_flag_at(CLEARING_RAT_SPAWN)));
    CHECK(!npc_find(enemy_id(CLEARING_BAT_SPAWN)) && !npc_find(enemy_id(CLEARING_RAT_SPAWN)));
    CHECK(save_valid());
    CHECK(!strcmp(quest_objective(QUEST_TROUBLE_CLOSE_TO_HOME), "Search the clearing"));
    CHECK(quest_map_marker(AREA_OUTDOOR, marker) && marker == positions::MineMarking);
    talk(NPC_WILLA);
    CHECK(spoke(dialog::village::willa));

    // The mark is noticed only near it, once.
    stand(tile(AREA_OUTDOOR, 20, 23));
    quiet_frames(3);
    CHECK(!line_count && !game.get_flag(FLAG_MINE_MARKING_SEEN));
    stand(positions::MineMarkingSightRegion.origin);
    line_count = 0;
    frame();
    CHECK(play_due_scene() == CUTSCENE_MINE_MARK && game.get_flag(FLAG_MINE_MARKING_SEEN));
    CHECK(story_cutscene_due() == CUTSCENE_NONE);
    quiet_frames(3);
    CHECK(!line_count && !strcmp(quest_objective(QUEST_TROUBLE_CLOSE_TO_HOME), "Report to Bram"));
    CHECK(quest_map_marker(AREA_OUTDOOR, marker) && marker == positions::BramPost);
    CHECK(save_valid());

    // The report pays and starts the second quest, and Bram walks off the bridge.
    stand({positions::BramPost.area, positions::BramPost.x, (uint8_t)(positions::BramPost.y - 1)},
          SOUTH);
    uint16_t const gold = game.gold;
    talk(NPC_BRAM);
    CHECK(spoke(dialog::trouble_close_to_home::report, dialog::missing_watchman::send,
                dialog::missing_watchman::bridge_open));
    // The reward's panel shows as soon as Bram hands it over.
    CHECK(lines_before_panels == length_of(dialog::trouble_close_to_home::report));
    CHECK(quest_status(QUEST_TROUBLE_CLOSE_TO_HOME) == QUEST_COMPLETED);
    CHECK(game.gold == gold + 20 && last_completed == QUEST_TROUBLE_CLOSE_TO_HOME);
    CHECK(quest_status(QUEST_MISSING_WATCHMAN) == QUEST_ACTIVE &&
          quest_selected() == QUEST_MISSING_WATCHMAN);
    CHECK(at_site(NPC_BRAM, positions::BramPost) && npc_find(NPC_BRAM)->behavior == NPC_ROUTE);
    CHECK(save_valid());
    reload();
    watch_walk(NPC_BRAM, [] { return at_site(NPC_BRAM, positions::BramBesideBridge); }, stay);
    CHECK(npc_find(NPC_BRAM)->behavior == NPC_STAND);
    talk(NPC_ROOK);
    CHECK(spoke(dialog::village::rook_relieved));
    // Hamlin has an errand of his own once the bridge is open. It is not taken here either.
    answer_yes = false;
    talk(NPC_HAMLIN);
    CHECK(spoke(dialog::serpent_ford::ask, dialog::serpent_ford::decline));
    CHECK(quest_status(QUEST_SERPENT_FORD) == QUEST_NOT_STARTED);
    // Isolde now has an errand for a traveler who may cross the bridge. They are not asked to take
    // it here.
    answer_yes = false;
    talk(NPC_ISOLDE);
    CHECK(spoke(dialog::inn::isolde_open, dialog::moon_hunt::ask, dialog::moon_hunt::decline));
    CHECK(quest_status(QUEST_MOON_HUNT) == QUEST_NOT_STARTED);
    CHECK(save_valid());
    reload();

    // A save cannot hold a later fact without the earlier ones.
    game.clear_flag(FLAG_MINE_MARKING_SEEN);
    CHECK(!save_valid());
    game.set_flag(FLAG_MINE_MARKING_SEEN);
    CHECK(save_valid());
}

static void missing_watchman() {
    // Continues from trouble_close_to_home(). The road runs on across the bridge to the
    // countryside, the southern part of the same map, and back.
    stand(tile(AREA_OUTDOOR, positions::BramPost.x, (uint8_t)(positions::BramPost.y - 1)));
    for(unsigned i = 0; i < 8 * TILE; ++i) {
        frame();
        game_update(BTN_DOWN);
    }
    CHECK(game.area == AREA_OUTDOOR && game.player.y > (positions::BramPost.y + 6) * TILE);
    for(unsigned i = 0; i < 10 * TILE; ++i) {
        frame();
        game_update(BTN_UP);
    }
    CHECK(game.area == AREA_OUTDOOR && game.player.y < positions::BramPost.y * TILE);
    TilePos marker{};
    CHECK(quest_map_marker(AREA_OUTDOOR, marker) && marker == positions::WatchtowerDoor);
    CHECK(area_allows_saving(AREA_WATCHTOWER));

    // The chest beyond the pond pays out once.
    uint16_t const purse = game.gold;
    stand({positions::SouthRoadChest.area, positions::SouthRoadChest.x,
           (uint8_t)(positions::SouthRoadChest.y + 1)},
          NORTH);
    for(unsigned i = 0; i < 2; ++i) {
        frame();
        game_update(0, BTN_A);
        CHECK(game.get_flag(FLAG_SOUTH_ROAD_CHEST_LOOTED) && game.gold == purse + 15 &&
              equipment_owned(ITEM_HUNTERS_BLADE));
    }

    // Clearing the road before meeting Garrick takes the spear from the skeleton, so that
    // meeting them hands it over and they set out at once.
    Game const before_tower = game;
    TilePos const by_garrick = {positions::GarrickShelter.area, positions::GarrickShelter.x,
                                (uint8_t)(positions::GarrickShelter.y + 1)};
    fight_beside(
        tile(AREA_OUTDOOR, (uint8_t)(positions::TowerSkeleton.x + 1), positions::TowerSkeleton.y),
        &BATTLE_WATCHTOWER);
    CHECK(game.get_flag(FLAG_TOWER_DEFEATED) && !game.get_flag(FLAG_GARRICK_FOUND));
    stand(by_garrick, NORTH);
    talk(NPC_GARRICK);
    CHECK(spoke(dialog::missing_watchman::found_clear, dialog::missing_watchman::retrieved,
                dialog::missing_watchman::returned_spear, dialog::missing_watchman::lead));
    CHECK(game.get_flag(FLAG_GARRICK_FOUND) && game.get_flag(FLAG_GARRICK_LEADING));
    CHECK(save_valid());
    game = before_tower;

    // The cot rests the party, and Garrick waits beside it.
    stand({positions::WatchtowerDoor.area, positions::WatchtowerDoor.x,
           (uint8_t)(positions::WatchtowerDoor.y + 1)},
          NORTH);
    frame();
    game_update(0, BTN_A);
    CHECK(game.area == AREA_WATCHTOWER);
    quiet_frames(2);
    CHECK(at_site(NPC_GARRICK, positions::GarrickShelter));
    game.party.members[0].hp = 1;
    look_at(positions::WatchLog);
    CHECK(!game.get_flag(FLAG_GARRICK_FOUND) && game.party.members[0].hp == 1);
    CHECK(line_count == 3 && said(0, NPC_NONE, dialog::missing_watchman::log_first()) &&
          said(2, NPC_NONE, dialog::missing_watchman::log_third()));
    constexpr TilePos cot = positions::WatchtowerCotRegion.origin;
    stand({cot.area, (uint8_t)(cot.x + 1), cot.y}, WEST);
    frame();
    line_count = 0;
    game_update(0, BTN_A);
    CHECK(spoke(dialog::missing_watchman::rest, dialog::missing_watchman::rested));
    CHECK(game.party.members[0].hp == party_max_hp(game.party.members[0]));
    talk(NPC_GARRICK);
    CHECK(spoke(dialog::missing_watchman::found, dialog::missing_watchman::spear_request));
    CHECK(game.get_flag(FLAG_GARRICK_FOUND) && !game.get_flag(FLAG_GARRICK_LEADING));
    CHECK(!strcmp(quest_objective(QUEST_MISSING_WATCHMAN), "Drive off the creatures"));
    talk(NPC_GARRICK);
    CHECK(spoke(dialog::missing_watchman::still_there));
    CHECK(save_valid());

    // The tower's creatures fight as one, and the traveler says that it is over.
    fight_beside(
        tile(AREA_OUTDOOR, (uint8_t)(positions::TowerSkeleton.x + 1), positions::TowerSkeleton.y),
        &BATTLE_WATCHTOWER);
    CHECK(spoke(dialog::missing_watchman::cleared));
    CHECK(game.get_flag(FLAG_TOWER_DEFEATED) &&
          game.get_flag(enemy_defeated_flag_at(TOWER_BAT_SPAWN)));
    CHECK(!npc_find(enemy_id(TOWER_SKELETON_SPAWN)) && !npc_find(enemy_id(TOWER_BAT_SPAWN)));
    CHECK(!strcmp(quest_objective(QUEST_MISSING_WATCHMAN),
                  dialog::missing_watchman::objective_spear()));
    // The spear stays in hand through a load, until Garrick takes it.
    reload();
    frame();
    CHECK(!game.get_flag(FLAG_GARRICK_LEADING));
    stand(by_garrick, NORTH);
    talk(NPC_GARRICK);
    CHECK(spoke(dialog::missing_watchman::retrieved, dialog::missing_watchman::returned_spear,
                dialog::missing_watchman::lead));
    CHECK(game.get_flag(FLAG_GARRICK_LEADING) && at_site(NPC_GARRICK, positions::GarrickShelter) &&
          npc_find(NPC_GARRICK)->behavior == NPC_ROUTE);
    CHECK(!strcmp(quest_objective(QUEST_MISSING_WATCHMAN), "Follow Garrick"));
    // Garrick walks to the door and goes out through it.
    Actor out = watch_walk(NPC_GARRICK, [] { return !npc_find(NPC_GARRICK); }, stay);
    CHECK(out.x == positions::WatchtowerExit.x * TILE &&
          out.y == positions::WatchtowerExit.y * TILE);
    CHECK(!game.get_flag(FLAG_GARRICK_AT_RUINS));
    stand({positions::WatchtowerDoor.area, positions::WatchtowerDoor.x,
           (uint8_t)(positions::WatchtowerDoor.y + 1)});
    quiet_frames(1);
    CHECK(npc_find(NPC_GARRICK) && npc_find(NPC_GARRICK)->behavior == NPC_ROUTE);

    // Leaving and coming back starts the walk again from the tower, where the arrow leads while
    // Garrick is out of sight, and a load resumes it.
    stand(positions::BramBesideBridge);
    quiet_frames(1);
    CHECK(!npc_find(NPC_GARRICK));
    CHECK(quest_map_marker(AREA_OUTDOOR, marker) && marker == positions::GarrickOutsideTower);
    stand({positions::WatchtowerDoor.area, positions::WatchtowerDoor.x,
           (uint8_t)(positions::WatchtowerDoor.y + 1)});
    CHECK(npc_find(NPC_GARRICK) && npc_find(NPC_GARRICK)->behavior == NPC_ROUTE);
    talk(NPC_GARRICK);
    CHECK(spoke(dialog::missing_watchman::walking));
    for(unsigned i = 0; i < 200; ++i) {
        keep_near(NPC_GARRICK);
        quiet_frames(1);
    }
    CHECK(save_valid());
    reload();
    CHECK(npc_find(NPC_GARRICK) && npc_find(NPC_GARRICK)->behavior == NPC_ROUTE);
    line_count = 0;
    unsigned const before_escort = story_stub_battles();
    for(unsigned i = 0; i < 2000 && story_cutscene_due() == CUTSCENE_NONE; ++i) {
        if(!game.get_flag(FLAG_GARRICK_AT_RUINS))
            keep_near(NPC_GARRICK);
        else {
            game.player.x = positions::RuinsSightRegion.origin.x * TILE;
            game.player.y = (uint16_t)((positions::RuinsSightRegion.origin.y + 1) * TILE);
        }
        frame();
        CHECK(story_stub_battles() == before_escort);
    }
    CHECK(story_cutscene_due() == CUTSCENE_RUIN_SLIME);
    Game const at_ruin = game;
    game.set_flag(FLAG_RUBBINGS_STARTED);
    CHECK(!rubbing_available(RUBBING_RUINS) && story_cutscene_due() == CUTSCENE_RUIN_SLIME);
    game = at_ruin;
    story_stub_reset(BATTLE_DEFEAT);
    CHECK(play_due_scene() == CUTSCENE_RUIN_SLIME);
    CHECK(encounter_run() == PLAY_GAME_OVER && !game.get_flag(FLAG_RUINS_SEEN));
    CHECK(!game.get_flag(enemy_defeated_flag_at(RUIN_SLIME_SPAWN)));
    game = at_ruin;
    CHECK(play_due_scene() == CUTSCENE_RUIN_SLIME);
    CHECK(!game.get_flag(FLAG_RUINS_SEEN));
    story_stub_reset(BATTLE_VICTORY);
    CHECK(encounter_run() == PLAY_CONTINUE && story_stub_battles() == 1);
    CHECK(story_stub_event(0).encounter == &BATTLE_ROAD_SLIME);
    CHECK(game.get_flag(enemy_defeated_flag_at(RUIN_SLIME_SPAWN)));
    CHECK(game.get_flag(FLAG_GARRICK_AT_RUINS) && game.get_flag(FLAG_RUINS_SEEN));
    CHECK(spoke(dialog::missing_watchman::ruins));
    CHECK(npc_find(NPC_GARRICK) && npc_find(NPC_GARRICK)->behavior == NPC_ROUTE);
    CHECK(!strcmp(quest_objective(QUEST_MISSING_WATCHMAN), "Return to Bram"));
    // Saves from before the slime encounter already recorded the discovery.
    game.clear_flag(enemy_defeated_flag_at(RUIN_SLIME_SPAWN));
    CHECK(save_valid() && story_cutscene_due() == CUTSCENE_NONE);
    game.set_flag(enemy_defeated_flag_at(RUIN_SLIME_SPAWN));
    // Garrick walks off toward the bridge, and goes on unseen.
    watch_walk(NPC_GARRICK, [] { return !npc_find(NPC_GARRICK); }, stay);
    CHECK(npc_location(NPC_GARRICK) == positions::GarrickBesideBridge);
    CHECK(quest_map_marker(AREA_OUTDOOR, marker) && marker == positions::BramBesideBridge);
    CHECK(save_valid());

    // Back at the bridge, Bram hears of it and Garrick sets out for home.
    TilePos const beside = tile(AREA_OUTDOOR, (uint8_t)(positions::BramBesideBridge.x - 1),
                                positions::BramBesideBridge.y);
    stand(beside, EAST);
    CHECK(at_site(NPC_GARRICK, positions::GarrickBesideBridge));
    talk(NPC_GARRICK);
    CHECK(spoke(dialog::missing_watchman::at_bridge));
    uint16_t const gold = game.gold;
    talk(NPC_BRAM);
    CHECK(spoke(dialog::missing_watchman::report, dialog::missing_watchman::report_leave,
                dialog::reader_of_marks::start));
    CHECK(lines_before_panels == length_of(dialog::missing_watchman::report));
    CHECK(quest_status(QUEST_MISSING_WATCHMAN) == QUEST_COMPLETED);
    // Bram sends the traveler southeast to ask in Stonehaven, with no marker for the way there.
    CHECK(quest_status(QUEST_READER_OF_MARKS) == QUEST_ACTIVE &&
          quest_selected() == QUEST_READER_OF_MARKS && game.get_flag(FLAG_READER_STARTED));
    CHECK(!strcmp(quest_objective(QUEST_READER_OF_MARKS),
                  dialog::reader_of_marks::objective_stonehaven()));
    CHECK(!quest_map_marker(AREA_OUTDOOR, marker));
    CHECK(game.gold == gold + 30);
    CHECK(npc_location(NPC_GARRICK) == positions::GarrickHomeSite);
    CHECK(npc_find(NPC_GARRICK) && npc_find(NPC_GARRICK)->behavior == NPC_ROUTE);
    CHECK(save_valid());
    Game const reported = game;
    // Left alone, Garrick walks out of sight.
    watch_walk(NPC_GARRICK, [] { return !npc_find(NPC_GARRICK); }, stay);
    // The key to his locker at the tower is in the lock, and the knuckles inside are the
    // traveler's.
    CHECK(!equipment_owned(ITEM_BRASS_KNUCKLE) &&
          length_of(dialog::missing_watchman::report_leave) == 2);
    look_at(positions::WatchtowerLocker);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::chests::watchtower_locker()));
    CHECK(equipment_owned(ITEM_BRASS_KNUCKLE) && save_valid());
    // Followed, Garrick walks all the way to the door of their home and goes in.
    game = reported;
    reload();
    Actor in = watch_walk(
        NPC_GARRICK, [] { return !npc_find(NPC_GARRICK); },
        [] {
            if(npc_find(NPC_GARRICK))
                keep_near(NPC_GARRICK);
        });
    CHECK(in.x == positions::GarrickDoor.x * TILE && in.y == (positions::GarrickDoor.y + 1) * TILE);
    quiet_frames(100);
    CHECK(!npc_find(NPC_GARRICK));
    talk(NPC_BRAM);
    CHECK(spoke(dialog::missing_watchman::farewell));

    // At home Garrick offers to come along.
    stand({positions::GarrickHomeSite.area, positions::GarrickHomeSite.x,
           (uint8_t)(positions::GarrickHomeSite.y + 1)},
          NORTH);
    answer_yes = false;
    talk(NPC_GARRICK);
    CHECK(spoke(dialog::missing_watchman::home, dialog::missing_watchman::offer,
                dialog::missing_watchman::decline));
    CHECK(game.party.count == 1);
    answer_yes = true;
    talk(NPC_GARRICK);
    CHECK(spoke(dialog::missing_watchman::home, dialog::missing_watchman::offer,
                dialog::missing_watchman::join));
    CHECK(game.party.count == 2 && party_contains(NPC_GARRICK) && !npc_find(NPC_GARRICK));
    CHECK(story_stub_joins() == 1 && story_stub_last_join() == NPC_GARRICK);
    PartyMember& garrick = game.party.members[1];
    CHECK(garrick.level == 1 && garrick.movement_class == MOVEMENT_CHARGE &&
          garrick.attack_class == ATTACK_REACH && garrick.hp == party_max_hp(garrick));
    quiet_frames(100);
    CHECK(!npc_find(NPC_GARRICK) && save_valid());
    reload();
}

// Dismissal sends a companion home with their level and perks and returns their equipment.
static void companions() {
    CHECK(game.party.count == 2);
    PartyMember& garrick = game.party.members[1];
    party_gain_experience(garrick, 52);
    CHECK(garrick.level == 4 && garrick.experience == 7);
    CHECK(party_learn_perk(garrick, PERK_MOVEMENT));
    CHECK(party_learn_perk(garrick, PERK_ATTACK));
    garrick.hp = 5;
    garrick.ap = 1;
    equipment_acquire(ITEM_LEATHER_JERKIN);
    CHECK(equipment_equip(1, ITEM_LEATHER_JERKIN));
    PartyMember const left = game.party.members[1];
    CHECK(!party_dismiss(0) && !party_dismiss(2) && game.party.count == 2);
    CHECK(party_dismiss(1) && game.party.count == 1 && !party_contains(NPC_GARRICK));
    CHECK(equipment_owned(ITEM_LEATHER_JERKIN) &&
          equipment_wearer(ITEM_LEATHER_JERKIN) == PARTY_CAPACITY);
    CHECK(save_valid());
    reload();
    quiet_frames(100);
    // Cast at home again, off screen or on a new scene.
    stand({positions::GarrickHomeSite.area, positions::GarrickHomeSite.x,
           (uint8_t)(positions::GarrickHomeSite.y + 1)},
          NORTH);
    CHECK(at_site(NPC_GARRICK, positions::GarrickHomeSite));
    talk(NPC_GARRICK);
    CHECK(game.party.count == 2);
    PartyMember const& back = game.party.members[1];
    CHECK(back.id == NPC_GARRICK && back.level == left.level &&
          back.experience == left.experience && back.perk_ranks == left.perk_ranks &&
          back.hp == party_max_hp(back) && back.ap == party_max_ap(back) &&
          !back.equipment[SLOT_ARMOR]);
    CHECK(save_valid());

    // A record must describe a possible member who is away. Garrick left at level 4, with 7 of the
    // 25 experience that the next level needs.
    CHECK(party_dismiss(1) && save_valid());
    uint16_t const record = game.flags.read_bits(FLAG_GARRICK_RECORD_FIRST, COMPANION_RECORD_BITS);
    CHECK((record >> 10) == 7);
    uint16_t const progress = record & 0x3ff;
    game.flags.write_bits(FLAG_GARRICK_RECORD_FIRST, COMPANION_RECORD_BITS,
                          (uint16_t)(progress | 24 << 10));
    CHECK(save_valid());
    game.flags.write_bits(FLAG_GARRICK_RECORD_FIRST, COMPANION_RECORD_BITS,
                          (uint16_t)(progress | 25 << 10));
    CHECK(!save_valid());
    game.flags.write_bits(FLAG_GARRICK_RECORD_FIRST, COMPANION_RECORD_BITS, record);
    CHECK(save_valid());
    game.flags.write_bits(FLAG_GARRICK_RECORD_FIRST, 4, 15);
    CHECK(!save_valid());
    game.flags.write_bits(FLAG_GARRICK_RECORD_FIRST, 4, 0);
    CHECK(!save_valid()); // The other bits are left behind.
    game.flags.write_bits(FLAG_GARRICK_RECORD_FIRST, COMPANION_RECORD_BITS, 0);
    CHECK(save_valid());
}

// A first hire joins two levels below the traveler, from level 1 to level 5, with the perk choices
// that their level has earned still to make. A companion who was dismissed returns as they left,
// with their experience, however far the traveler has come, and nothing scales them up.
static void companion_records() {
    auto isolde_ready = [] {
        settled_game();
        game.set_flag(FLAG_MOON_REPORTED);
        game.set_flag(FLAG_WATCHMAN_REPORTED);
    };

    // Neither of Isolde's two pieces of news is enough alone, and both are.
    settled_game();
    game.set_flag(FLAG_MOON_REPORTED);
    CHECK(!party_recruit(NPC_ISOLDE) && game.party.count == 1);
    settled_game();
    game.set_flag(FLAG_WATCHMAN_REPORTED);
    CHECK(!party_recruit(NPC_ISOLDE) && game.party.count == 1);
    isolde_ready();
    CHECK(party_recruit(NPC_ISOLDE) && party_contains(NPC_ISOLDE) && !party_recruit(NPC_ISOLDE));

    static constexpr uint8_t FIRST_LEVELS[][2] = {{1, 1}, {2, 1}, {3, 1}, {4, 2}, {5, 3},
                                                  {6, 4}, {7, 5}, {8, 5}, {10, 5}};
    for(auto const& pair : FIRST_LEVELS) {
        isolde_ready();
        game.party.members[0].level = pair[0];
        CHECK(party_recruit(NPC_ISOLDE));
        PartyMember const& hire = game.party.members[1];
        CHECK(hire.level == pair[1] && !hire.experience && !hire.perk_ranks &&
              party_unspent_perks(hire) == pair[1] / 2 && party_progress_valid(hire) &&
              hire.movement_class == MOVEMENT_CHARGE && hire.attack_class == ATTACK_FLANK &&
              hire.hp == party_max_hp(hire) && hire.ap == party_max_ap(hire));
        CHECK(companion_records_valid());
        // Every companion joins by the same rule.
        CHECK(party_recruit(NPC_GARRICK) && game.party.members[2].level == pair[1]);
    }

    // Every level and every amount of experience toward the next level survives a dismissal.
    isolde_ready();
    uint16_t round_trips = 0;
    for(uint8_t level = 1; level <= PARTY_MAX_LEVEL; ++level) {
        uint8_t const span = level < PARTY_MAX_LEVEL ? party_experience_needed(level) : 1;
        for(uint8_t experience = 0; experience < span; ++experience) {
            CHECK(party_recruit(NPC_ISOLDE));
            PartyMember& hire = game.party.members[1];
            hire.level = level;
            hire.experience = experience;
            hire.perk_ranks = 0;
            for(uint8_t i = 0; i < level / 2; ++i)
                party_learn_perk(hire, i % 2 ? PERK_ATTACK : PERK_MOVEMENT);
            PartyMember const left = hire;
            CHECK(party_progress_valid(left) && party_dismiss(1) && game.party.count == 1);
            CHECK(party_recruit(NPC_ISOLDE));
            PartyMember const& back = game.party.members[1];
            CHECK(back.level == left.level && back.experience == left.experience &&
                  back.perk_ranks == left.perk_ranks);
            CHECK(party_dismiss(1));
            ++round_trips;
        }
    }
    CHECK(round_trips == 271 && companion_records_valid());

    // A companion who left at level 2 does not return at the first-hire level of a stronger
    // traveler, and neither does one who left at level 1 without a point of experience.
    isolde_ready();
    game.party.members[0].level = 3;
    CHECK(party_recruit(NPC_ISOLDE) && game.party.members[1].level == 1);
    party_gain_experience(game.party.members[1], 12);
    CHECK(game.party.members[1].level == 2 && game.party.members[1].experience == 2);
    CHECK(party_dismiss(1) && party_recruit(NPC_GARRICK) && game.party.members[1].level == 1);
    CHECK(party_dismiss(1));
    game.party.members[0].level = 10;
    CHECK(party_recruit(NPC_ISOLDE) && party_recruit(NPC_GARRICK));
    CHECK(game.party.members[1].level == 2 && game.party.members[1].experience == 2);
    CHECK(game.party.members[2].level == 1 && !game.party.members[2].experience);
    CHECK(companion_records_valid());

    // Rotating the roster heals only the member who is swapped, and only where they live. The
    // traveler and everyone else keep their wounds, so it never beats the free cot in the tower.
    game.party.members[0].hp = 1;
    game.party.members[1].hp = 0;
    game.party.members[1].ap = 0;
    CHECK(party_dismiss(1) && party_recruit(NPC_ISOLDE));
    PartyMember const& rested = game.party.members[2];
    CHECK(rested.id == NPC_ISOLDE && rested.hp == party_max_hp(rested) &&
          rested.ap == party_max_ap(rested) && game.party.members[0].hp == 1);

    // A record that cannot belong to a member is rejected, whichever field is wrong.
    isolde_ready();
    CHECK(party_recruit(NPC_ISOLDE));
    PartyMember& hire = game.party.members[1];
    hire.level = 4;
    hire.experience = 9;
    CHECK(party_dismiss(1) && companion_records_valid());
    constexpr FLAG record = FLAG_ISOLDE_RECORD_FIRST;
    uint16_t const kept = game.flags.read_bits(record, COMPANION_RECORD_BITS);
    CHECK(kept == (4 | 9 << 10));
    auto invalid = [&](uint16_t bits) {
        game.flags.write_bits(record, COMPANION_RECORD_BITS, bits);
        return !companion_records_valid();
    };
    CHECK(!invalid(4 | 24 << 10) && invalid(4 | 25 << 10) && invalid(4 | 63 << 10));
    CHECK(invalid(10 | 1 << 10) && !invalid(10) && !invalid(9 | 49 << 10) && invalid(9 | 50 << 10));
    CHECK(invalid(11) && invalid(15) && invalid(0x3f0) && invalid(0x400));
    CHECK(invalid(4 | 5 << 4) && !invalid(4 | 1 << 4) && !invalid(4 | 1 << 4 | 1 << 7));
    CHECK(invalid(4 | 1 << 4 | 1 << 7 | 1 << 8));
    game.flags.write_bits(record, COMPANION_RECORD_BITS, kept);
    CHECK(companion_records_valid());
    // A record is invalid while its owner is in the party.
    CHECK(party_recruit(NPC_ISOLDE) && companion_records_valid());
    game.flags.write_bits(record, COMPANION_RECORD_BITS, kept);
    CHECK(!companion_records_valid());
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
    if(game.player.x != x || game.player.y != y)
        fprintf(stderr, "Area %u: at (%u, %u), walking to (%u, %u), tick %u\n",
                game.area, game.player.x, game.player.y, x, y, game.ticks);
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
    static_assert(area_zone(AREA_VILLAGE_CAVES) == ZONE_CAVE);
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
    CHECK(game.area == AREA_LASER_VAULT);
    walk_to(9, 6);
    walk_to(9, 4);
}

// Out the way one came, from the middle of the room.
static void leave_vault() {
    walk_to(9, 8);
    for(unsigned i = 0; i < 4 * TILE && game.area == AREA_LASER_VAULT; ++i)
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
    static_assert(area_zone(AREA_LASER_VAULT) == ZONE_CAVE);
    constexpr TilePos exit_tile = positions::LaserVaultExit, gate = positions::LaserVaultGate,
                      chest = positions::LaserVaultChest;

    // The southern clearing is open, and its mine door leads to the antechamber.
    settled_game();
    CHECK(quest_select(QUEST_GO_HOME));
    stand(VAULT_MOUTH, NORTH);
    CHECK(!tile_overlay.used);
    climb();
    CHECK(game.area == AREA_LASER_VAULT && game.player.facing == NORTH);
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
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::signs::laser_vault_fixed_mirror()));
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
    CHECK(game.area == AREA_LASER_VAULT && mirrors_turned() == 0b0001);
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

// Talking to a resident says their few words, and changes nothing but who speaks.
static void residents() {
    settled_game();

    struct Resident {
        NPC_ID id;
        TilePos site;
        void (*beat)();
    };

    static Resident const RESIDENTS[] = {
        {NPC_TILDA, positions::TildaSquare, dialog::village::tilda},
        {NPC_ROOK, positions::RookCorner, dialog::village::rook},
        {NPC_WILLA, positions::WillaPath, dialog::village::willa},
        {NPC_HAMLIN, positions::HamlinBank, dialog::village::hamlin},
        {NPC_ISOLDE, positions::InnGuestStanding, dialog::inn::isolde},
        {NPC_FENN, positions::InnGuestWandering, dialog::inn::fenn},
        {NPC_ODILE, positions::InnGuestPacing, dialog::inn::odile},
    };
    for(Resident const& resident : RESIDENTS) {
        stand({resident.site.area, resident.site.x, (uint8_t)(resident.site.y + 1)}, NORTH);
        CHECK(npc_find(resident.id));
        Game before = game;
        talk(resident.id);
        CHECK(spoke(resident.beat));
        CHECK(game.gold == before.gold && !memcmp(&game.flags, &before.flags, sizeof(WorldFlags)));
    }

    // Petra's few words come with the Hungry Mirror's offer, which declining leaves as it was.
    stand(
        {positions::PetraLane.area, positions::PetraLane.x, (uint8_t)(positions::PetraLane.y + 1)},
        NORTH);
    CHECK(npc_find(NPC_PETRA));
    Game before = game;
    answer_yes = false;
    talk(NPC_PETRA);
    CHECK(spoke(dialog::village::petra, dialog::hungry_mirror::offer,
                dialog::hungry_mirror::decline));
    CHECK(game.gold == before.gold && !memcmp(&game.flags, &before.flags, sizeof(WorldFlags)));
    CHECK(quest_status(QUEST_HUNGRY_MIRROR) == QUEST_NOT_STARTED);

    // Each guest keeps to its room while the traveler watches from the hall below it, and the
    // pacer walks the whole of its route. The rooms lie on rows 1 to 3, four columns wide.
    struct Guest {
        NPC_ID id;
        TilePos site;
        uint16_t range;
    };

    for(Guest const& guest : {Guest{NPC_ISOLDE, positions::InnGuestStanding, 0},
                              Guest{NPC_FENN, positions::InnGuestWandering, 0},
                              Guest{NPC_ODILE, positions::InnGuestPacing, 2 * TILE}}) {
        stand({guest.site.area, guest.site.x, (uint8_t)(guest.site.y + 3)}, NORTH);
        uint16_t left = UINT16_MAX, right = 0;
        for(unsigned i = 0; i < 2000; ++i) {
            frame();
            Npc const* npc = npc_find(guest.id);
            CHECK(npc);
            uint8_t const column = (uint8_t)((npc->actor.x + FOOT_CENTER_X) >> TILE_SHIFT),
                          row = (uint8_t)((npc->actor.y + FOOT_CENTER_Y) >> TILE_SHIFT);
            CHECK(row >= 1 && row <= 3 && column + 2 >= guest.site.x && column <= guest.site.x + 2);
            left = npc->actor.x < left ? npc->actor.x : left;
            right = npc->actor.x > right ? npc->actor.x : right;
        }
        if(guest.range)
            CHECK(right - left == guest.range);
        if(guest.id == NPC_ISOLDE)
            CHECK(right == left);
    }
    CHECK(save_valid() && save_restore());
}

// The brothers indoors are in their rooms with a few words each, which change nothing, and a game
// saved among them loads again.
static void brothers_indoors() {
    settled_game();

    struct Brother {
        NPC_ID id;
        TilePos site;
        int8_t dx, dy; // A floor cell beside the brother to speak from.
        void (*beat)();
    };

    static Brother const BROTHERS[] = {
        {NPC_SIMEON, positions::SimeonAltar, -1, 0, dialog::abbey::simeon},
        {NPC_MATTHIAS, positions::MatthiasPews, -1, 0, dialog::abbey::matthias},
        {NPC_ODO, positions::OdoBellRope, 0, 1, dialog::abbey::odo},
        {NPC_GILBERT, positions::GilbertTable, 1, 0, dialog::abbey::gilbert},
        {NPC_HUGH, positions::HughKitchen, 0, -1, dialog::abbey::hugh},
        {NPC_FABIAN, positions::FabianDormitory, 0, -1, dialog::abbey::fabian},
        {NPC_ANSELM, positions::AnselmDesk, 0, 1, dialog::abbey::anselm},
        {NPC_BEDE, positions::BedeShelves, -1, 0, dialog::abbey::bede},
        {NPC_CUTHBERT, positions::CuthbertInfirmary, 0, 1, [] {
             dialog::bell_of_the_dead::complaint();
             dialog::bell_of_the_dead::ask();
             dialog::bell_of_the_dead::decline();
         }},
    };
    answer_yes = false;
    for(Brother const& brother : BROTHERS) {
        stand({brother.site.area, (uint8_t)(brother.site.x + brother.dx),
               (uint8_t)(brother.site.y + brother.dy)});
        CHECK(player_terrain_clear(game.player.x, game.player.y) && npc_find(brother.id));
        Game before = game;
        talk(brother.id);
        CHECK(spoke(brother.beat));
        CHECK(game.gold == before.gold && !memcmp(&game.flags, &before.flags, sizeof(WorldFlags)));
        CHECK(scene_allows_saving() && save_valid() && save_restore());
    }
}

// Pressing A while standing on a tile and facing one way.
static void press_from(TilePos from, DIRECTION facing) {
    stand(from, facing);
    line_count = 0;
    sfx_stub_reset();
    game_update(0, BTN_A);
}

// The shop opens from its keeper and from every cell of its counter.
static void shop() {
    settled_game();
    constexpr TileRegion counter = positions::ShopCounterRegion;
    static_assert(counter.width == 5 && positions::ShopkeeperPost.y == counter.origin.y - 1);
    for(uint8_t i = 0; i < counter.width; ++i) {
        shop_requested = false;
        press_from(
            {counter.origin.area, (uint8_t)(counter.origin.x + i), (uint8_t)(counter.origin.y + 1)},
            NORTH);
        CHECK(shop_requested == SHOP_STOCK_GENERAL && spoke(dialog::shop::welcome));
    }
    shop_requested = false;
    talk(NPC_MAREN);
    CHECK(shop_requested == SHOP_STOCK_GENERAL && spoke(dialog::shop::welcome));
    shop_requested = false;
    CHECK(npc_find(NPC_MAREN) && game.gold == 0);
}

// A room costs 10 gold, its bed heals the party once, and the next night is paid for again.
static void inn() {
    settled_game();
    CHECK(party_add(party_new_member(NPC_TILDA, MOVEMENT_LEAP, ATTACK_SHOOT)));
    constexpr TileRegion counter = positions::InnCounterRegion;
    constexpr TilePos lobby{counter.origin.area, positions::InnkeeperPost.x,
                            (uint8_t)(counter.origin.y + 1)};
    constexpr TilePos bed = positions::InnBedRegion.tile_at(0, 1);
    constexpr TilePos beside{bed.area, (uint8_t)(bed.x - 1), bed.y};

    // Turning the offer down, and offering too little, reserve nothing.
    answer_yes = false;
    press_from(lobby, NORTH);
    CHECK(spoke(dialog::inn::offer, dialog::inn::declined));
    answer_yes = true;
    game.gold = INN_ROOM_PRICE - 1;
    press_from(lobby, NORTH);
    CHECK(spoke(dialog::inn::offer, dialog::inn::short_of_gold));
    CHECK(!game.get_flag(FLAG_INN_ROOM_RESERVED) && game.gold == INN_ROOM_PRICE - 1);

    // A bed does nothing for a traveler who has not paid, and no guest's bed is for the taking.
    game.party.members[0].hp = 1;
    game.party.members[0].ap = 0;
    game.party.members[1].hp = 0;
    press_from(beside, EAST);
    CHECK(spoke(dialog::inn::unpaid) && game.party.members[0].hp == 1);

    // Each is faced from its foot, or from beside it where furniture stands at its foot.
    struct Approach {
        TilePos from;
        DIRECTION facing;
    };

    constexpr TilePos a = positions::InnBedARegion.tile_at(0, 1),
                      b = positions::InnBedBRegion.tile_at(0, 1),
                      c = positions::InnBedCRegion.tile_at(0, 1);
    for(Approach const& taken : {Approach{{a.area, a.x, (uint8_t)(a.y + 1)}, NORTH},
                                 Approach{{b.area, (uint8_t)(b.x - 1), b.y}, EAST},
                                 Approach{{c.area, c.x, (uint8_t)(c.y + 1)}, NORTH}}) {
        press_from(taken.from, taken.facing);
        CHECK(spoke(dialog::inn::taken) && game.party.members[1].hp == 0);
    }

    // Paying reserves the room, once.
    game.gold = 2 * INN_ROOM_PRICE + 5;
    talk(NPC_CORWIN);
    CHECK(spoke(dialog::inn::offer, dialog::inn::directions));
    CHECK(game.get_flag(FLAG_INN_ROOM_RESERVED) && game.gold == INN_ROOM_PRICE + 5);
    for(uint8_t i = 0; i < counter.width; ++i) {
        press_from(
            {counter.origin.area, (uint8_t)(counter.origin.x + i), (uint8_t)(counter.origin.y + 1)},
            NORTH);
        CHECK(spoke(dialog::inn::reserved) && game.gold == INN_ROOM_PRICE + 5);
    }

    // A save keeps the reservation, and either cell of the bed takes the night.
    Game saved = game;
    game_new();
    game = saved;
    reload();
    CHECK(game.get_flag(FLAG_INN_ROOM_RESERVED));
    press_from(beside, EAST);
    CHECK(spoke(dialog::inn::rested) && !game.get_flag(FLAG_INN_ROOM_RESERVED));
    CHECK(sfx_stub_count() == 1 && sfx_stub_record(0).effect == SFX_ORB_LIGHT);
    for(uint8_t i = 0; i < game.party.count; ++i) {
        PartyMember const& member = game.party.members[i];
        CHECK(member.hp == party_max_hp(member) && member.ap == party_max_ap(member));
    }
    game.party.members[0].hp = 1;
    press_from({beside.area, beside.x, (uint8_t)(beside.y - 1)}, EAST);
    CHECK(spoke(dialog::inn::unpaid) && game.party.members[0].hp == 1);
    CHECK(save_valid());
}

static bool party_is_rested() {
    for(uint8_t i = 0; i < game.party.count; ++i) {
        PartyMember const& member = game.party.members[i];
        if(member.hp != party_max_hp(member) || member.ap != party_max_ap(member))
            return false;
    }
    return true;
}

// Stonehaven's inn lets a room down its back hall, paid at the counter before the night.
static void stonehaven_inn() {
    settled_game();
    CHECK(party_add(party_new_member(NPC_TILDA, MOVEMENT_LEAP, ATTACK_SHOOT)));
    constexpr TileRegion counter = positions::StonehavenInnCounterRegion;
    constexpr TilePos lobby{counter.origin.area, positions::GretaPost.x,
                            (uint8_t)(counter.origin.y + 1)};
    constexpr TilePos bed = positions::StonehavenInnBedRegion.tile_at(0, 1);
    constexpr TilePos beside{bed.area, (uint8_t)(bed.x - 1), bed.y};

    // Too little gold lets no room, and a bed does nothing for a traveler who has not paid.
    answer_yes = true;
    game.gold = INN_ROOM_PRICE - 1;
    press_from(lobby, NORTH);
    CHECK(spoke(dialog::inn::greta_offer, dialog::inn::greta_short));
    quiet_frames(1);
    CHECK(npc_find(NPC_GRETA));
    game.party.members[0].hp = 1;
    game.party.members[1].hp = 0;
    press_from(beside, EAST);
    CHECK(spoke(dialog::inn::greta_unpaid) && game.party.members[0].hp == 1);

    // The other seven rooms have their guests' beds.
    struct Taken {
        TileRegion bed;
        DIRECTION facing;
    };

    constexpr Taken TAKEN[] = {
        {positions::StonehavenInnBedARegion, WEST}, {positions::StonehavenInnBedBRegion, WEST},
        {positions::StonehavenInnBedCRegion, EAST}, {positions::StonehavenInnBedDRegion, WEST},
        {positions::StonehavenInnBedERegion, EAST}, {positions::StonehavenInnBedFRegion, WEST},
        {positions::StonehavenInnBedGRegion, EAST}};
    for(Taken const& taken : TAKEN) {
        TilePos const foot = taken.bed.tile_at(0, 1);
        press_from({foot.area, (uint8_t)(taken.facing == WEST ? foot.x + 1 : foot.x - 1), foot.y},
                   taken.facing);
        CHECK(spoke(dialog::inn::greta_taken) && game.party.members[1].hp == 0);
    }

    // Paying reserves the room once, and the save keeps it until the night is slept.
    game.gold = 2 * INN_ROOM_PRICE;
    press_from(lobby, NORTH);
    CHECK(spoke(dialog::inn::greta_offer, dialog::inn::greta_directions));
    press_from(lobby, NORTH);
    CHECK(spoke(dialog::inn::greta_reserved) && game.gold == INN_ROOM_PRICE);
    Game saved = game;
    game_new();
    game = saved;
    reload();
    CHECK(game.get_flag(FLAG_STONEHAVEN_ROOM_RESERVED));
    press_from(beside, EAST);
    CHECK(spoke(dialog::inn::rested) && !game.get_flag(FLAG_STONEHAVEN_ROOM_RESERVED));
    CHECK(party_is_rested() && save_valid());
}

// Alden's own bed and the abbey's bed for travelers ask first, and cost nothing.
static void free_beds() {
    settled_game();
    // Eliza has had her say already, so that she does not call at Alden's home.
    quest_start(QUEST_GIANT_RAT);

    struct Bed {
        TilePos from;
        DIRECTION facing;
        bool (*question)();
        void (*after)();
    };

    // Alden's is faced from beside its foot, and the guest bed from below, past the table.
    constexpr TilePos alden = positions::AldenBedRegion.tile_at(0, 1),
                      guest = positions::GuestBedRegion.tile_at(0, 1);
    Bed const BEDS[] = {{{alden.area, (uint8_t)(alden.x + 1), alden.y},
                         WEST,
                         dialog::inn::own_bed,
                         dialog::inn::own_rested},
                        {{guest.area, guest.x, (uint8_t)(guest.y + 1)},
                         NORTH,
                         dialog::inn::guest_bed,
                         dialog::inn::rested}};
    for(Bed const& bed : BEDS) {
        game.party.members[0].hp = 1;
        answer_yes = false;
        press_from(bed.from, bed.facing);
        CHECK(spoke(bed.question) && game.party.members[0].hp == 1);
        answer_yes = true;
        press_from(bed.from, bed.facing);
        CHECK(spoke(bed.question, bed.after));
        CHECK(party_is_rested() && save_valid());
    }
}

// Holds a direction until the player leaves the area, as a passage takes them.
static void walk_out(uint8_t button) {
    uint8_t const from = game.area;
    for(unsigned i = 0; i < 3 * TILE && game.area == from; ++i)
        game_update(button);
    CHECK(game.area != from);
}

static constexpr TilePos TRAPDOOR = positions::AbandonedHouseTrapdoor;
static constexpr TilePos DRESSER_ASIDE = positions::AbandonedHouseDresserAside;
// The cell west of the trapdoor, which the dresser is pushed from.
static constexpr TilePos WEST_OF_TRAPDOOR{TRAPDOOR.area, (uint8_t)(TRAPDOOR.x - 1), TRAPDOOR.y};

static bool dresser_at(TilePos tile) {
    return at_tile(npc_find(NPC_ABANDONED_HOUSE_DRESSER), tile.x, tile.y);
}

// Enters the abandoned house by its door and walks up to the clear row below its trapdoor.
static void enter_abandoned_house() {
    stand({positions::AbandonedHouseDoor.area, positions::AbandonedHouseDoor.x,
           (uint8_t)(positions::AbandonedHouseDoor.y + 1)},
          NORTH);
    frame();
    game_update(0, BTN_A);
    CHECK(game.area == AREA_VILLAGE_INTERIORS &&
          game.player_is_in_region(positions::AbandonedHouseRoomsRegion));
    walk_to(positions::AbandonedHouseExit.x, (uint8_t)(positions::AbandonedHouseTrapdoor.y + 1));
}

// The frame that the overlay shows on a tile.
static uint8_t marking(TilePos tile) {
    uint8_t const x = (uint8_t)(tile.x - tile_overlay.left),
                  y = (uint8_t)(tile.y - tile_overlay.top);
    if(!tile_overlay.used || x >= VIEW_SPAN_WIDTH || y >= VIEW_SPAN_HEIGHT)
        return OVERLAY_EMPTY;
    return tile_overlay.frames[y * VIEW_SPAN_WIDTH + x];
}

struct Marking {
    TilePos tile;
    uint8_t frame;
};

// Every marking of the shrine, with its frame.
static unsigned shrine_markings(Marking (&out)[32]) {
    unsigned count = 0;
    for(TilePos step : SHRINE_PATH)
        out[count++] = {step, OVERLAY_RUNE_PATH};
    for(TilePos step : {positions::InscriptionShrineTrailA, positions::InscriptionShrineTrailB,
                        positions::InscriptionShrineTrailC, positions::InscriptionShrineTrailD,
                        positions::InscriptionShrineTrailE})
        out[count++] = {step, OVERLAY_RUNE_PATH};

    struct Clue {
        TilePos symbol;
        SHRINE_SEAL seal;
    };

    for(Clue clue : {Clue{positions::InscriptionShrineDiamondClueRegion.tile_at(0, 0), SEAL_DIAMOND},
                     Clue{positions::InscriptionShrineCircleClueRegion.tile_at(0, 0), SEAL_CIRCLE},
                     Clue{positions::InscriptionShrineTriangleClueRegion.tile_at(0, 0), SEAL_TRIANGLE},
                     Clue{positions::InscriptionShrineSquareClueRegion.tile_at(0, 0), SEAL_SQUARE}}) {
        out[count++] = {clue.symbol, (uint8_t)(OVERLAY_RUNE_DIAMOND + (uint8_t)clue.seal)};
        out[count++] = {{clue.symbol.area, (uint8_t)(clue.symbol.x + 1), clue.symbol.y},
                        (uint8_t)(OVERLAY_RUNE_ONE + shrine_seal_place(clue.seal))};
    }
    if(!shrine_passage_open())
        out[count++] = {positions::InscriptionShrineHiddenWall, OVERLAY_RUNE_PASSAGE};
    return count;
}

// Whether the overlay shows exactly the markings that the lantern reaches from where the player
// stands, and the flames of the lit seals.
static bool shrine_reveals() {
    frame();
    Marking markings[32];
    unsigned const count = shrine_markings(markings);
    int const px = (game.player.x + FOOT_CENTER_X) >> TILE_SHIFT,
              py = (game.player.y + FOOT_CENTER_Y) >> TILE_SHIFT;
    uint8_t const left = (uint8_t)(camera.x >> TILE_SHIFT), top = (uint8_t)(camera.y >> TILE_SHIFT);
    for(uint8_t row = 0; row < VIEW_SPAN_HEIGHT; ++row) {
        for(uint8_t column = 0; column < VIEW_SPAN_WIDTH; ++column) {
            TilePos const here{game.area, (uint8_t)(left + column), (uint8_t)(top + row)};
            uint8_t wanted = OVERLAY_EMPTY;
            for(unsigned i = 0; i < count; ++i)
                if(markings[i].tile == here && shrine_lantern_held() &&
                   abs(here.x - px) + abs(here.y - py) <= SHRINE_LANTERN_REACH)
                    wanted = markings[i].frame;
            TilePos const SEALS[] = {
                positions::InscriptionShrineDiamondSeal, positions::InscriptionShrineCircleSeal,
                positions::InscriptionShrineTriangleSeal, positions::InscriptionShrineSquareSeal};
            for(uint8_t seal = 0; seal < SEAL_COUNT; ++seal)
                if(SEALS[seal] == here && shrine_seal_lit(shrine_seal_place((SHRINE_SEAL)seal)))
                    wanted = OVERLAY_SEAL_LIT;
            if(marking(here) != wanted)
                return false;
        }
    }
    return true;
}

static void walk_to_tile(TilePos tile) {
    walk_to(tile.x, tile.y);
}

// Walks the safe path from the landing south of the cursed floor to the one north of it, or back.
static void cross_floor(bool north) {
    constexpr unsigned count = sizeof(SHRINE_PATH) / sizeof(SHRINE_PATH[0]);
    TilePos const first = SHRINE_PATH[north ? 0 : count - 1];
    walk_to(first.x, (uint8_t)(north ? first.y + 1 : first.y - 1));
    sfx_stub_reset();
    for(unsigned i = 0; i < count; ++i) {
        TilePos const step = SHRINE_PATH[north ? i : count - 1 - i];
        walk_to_tile(step);
        CHECK(shrine_reveals());
    }
    TilePos const last = SHRINE_PATH[north ? count - 1 : 0];
    walk_to(last.x, (uint8_t)(north ? last.y - 1 : last.y + 1));
    CHECK(!sfx_stub_count());
}

// Holds a direction until the cursed floor takes the traveler back, which it must.
static void misstep(uint8_t button) {
    constexpr TilePos back = positions::InscriptionShrineCurseReturn;
    sfx_stub_reset();
    for(unsigned i = 0; i < 2 * TILE && !sfx_stub_count(); ++i)
        game_update(button);
    CHECK(sfx_stub_count() == 1 && sfx_stub_record(0).effect == SFX_ARCANE_SURGE);
    CHECK(game.player.x == back.x * TILE && game.player.y == back.y * TILE &&
          game.player.facing == NORTH && game.area == AREA_INSCRIPTION_SHRINE);
}

// Walks to a tile and presses A there, facing one way.
static void touch(uint8_t tx, uint8_t ty, DIRECTION facing) {
    walk_to(tx, ty);
    game.player.facing = facing;
    line_count = 0;
    sfx_stub_reset();
    game_update(0, BTN_A);
}

// The hall of seals: its north row, its row between the pairs of seals, and the column west of
// its shortcut, which the passage from the cursed floor leads into.
static constexpr uint8_t HALL_NORTH = positions::InscriptionShrineTriangleSeal.y - 1;
static constexpr uint8_t HALL_MIDDLE = positions::InscriptionShrineCircleClueRegion.origin.y;
static constexpr uint8_t HALL_ENTRY = positions::InscriptionShrineShortcut.x - 1;
static constexpr uint8_t HALL_AISLE = positions::InscriptionShrineTriangleSeal.x + 1;

// Touches a seal from the cell north of it. The walk there keeps to the north row, the middle row
// and the aisle between the pairs, which are clear.
static void touch_seal(SHRINE_SEAL seal) {
    TilePos const SEALS[] = {
        positions::InscriptionShrineDiamondSeal, positions::InscriptionShrineCircleSeal,
        positions::InscriptionShrineTriangleSeal, positions::InscriptionShrineSquareSeal};
    TilePos const at = SEALS[seal];
    uint8_t const row = (uint8_t)(at.y - 1);
    uint8_t const here = (uint8_t)((game.player.y + FOOT_CENTER_Y) >> TILE_SHIFT);
    uint8_t const aisle = at.x == positions::InscriptionShrineTriangleSeal.x ? (uint8_t)(at.x + 1)
                                                                             : (uint8_t)(at.x - 1);
    walk_to(aisle, here);
    walk_to(aisle, row);
    touch(at.x, row, SOUTH);
}

static uint8_t seals_lit() {
    return (uint8_t)game.transient_bits.read_bits(SHRINE_BIT_SEALS, SHRINE_SEAL_BITS);
}

// Descends from the abandoned house's floor, with the dresser aside.
static void descend() {
    walk_to(WEST_OF_TRAPDOOR.x, WEST_OF_TRAPDOOR.y);
    walk_out(BTN_RIGHT);
    CHECK(game.area == AREA_INSCRIPTION_SHRINE);
}

// From the foot of the ladder: takes the lantern, opens the wall and goes through it.
static void to_the_floor() {
    constexpr TilePos pedestal = positions::InscriptionShrinePedestal;
    touch((uint8_t)(pedestal.x + 1), pedestal.y, WEST);
    CHECK(shrine_lantern_held());
    constexpr TilePos wall = positions::InscriptionShrineHiddenWall;
    touch(wall.x, (uint8_t)(wall.y + 1), NORTH);
    CHECK(shrine_passage_open());
    walk_to(wall.x, (uint8_t)(wall.y - 1));
}

static void inscription_shrine() {
    static_assert(area_zone(AREA_INSCRIPTION_SHRINE) == ZONE_CAVE);
    constexpr TilePos ladder = positions::InscriptionShrineLadder,
                      pedestal = positions::InscriptionShrinePedestal,
                      wall = positions::InscriptionShrineHiddenWall,
                      gate = positions::InscriptionShrineVaultGate,
                      shortcut = positions::InscriptionShrineShortcut,
                      chest = positions::InscriptionShrineChest;

    // The dresser stands on the trapdoor. A push that has nowhere to go finds the clue.
    settled_game();
    CHECK(quest_select(QUEST_GO_HOME));
    enter_abandoned_house();
    walk_to(TRAPDOOR.x, (uint8_t)(TRAPDOOR.y + 1));
    CHECK(dresser_at(TRAPDOOR));
    for(unsigned i = 0; i < 2 * TILE; ++i)
        game_update(BTN_UP);
    // The foot box stops under the dresser's square, and the foot center stays off the trapdoor.
    CHECK(game.area == AREA_VILLAGE_INTERIORS && game.player.y == TRAPDOOR.y * TILE + FOOT_TOP &&
          !game.player_is_on_tile(TRAPDOOR));
    touch(TRAPDOOR.x, (uint8_t)(TRAPDOOR.y + 1), NORTH);
    CHECK(spoke(dialog::abandoned_house::stuck));
    CHECK(sfx_stub_count() == 1 && sfx_stub_record(0).effect == SFX_ERROR);

    // A push from the west rolls it aside, and the trapdoor leads down.
    touch(WEST_OF_TRAPDOOR.x, WEST_OF_TRAPDOOR.y, EAST);
    CHECK(sfx_stub_count() == 1 && sfx_stub_record(0).effect == SFX_BOULDER_ROLL && !line_count);
    for(unsigned i = 0; i < TILE + 2; ++i)
        frame();
    CHECK(dresser_at(DRESSER_ASIDE));
    descend();
    CHECK(game.player.x == ladder.x * TILE && game.player.y == (ladder.y + 1) * TILE &&
          game.player.facing == SOUTH);
    TilePos marker{};
    CHECK(quest_exploration_marker(marker) && marker == ladder);

    // Without the lantern nothing shows, and the wall is only a wall.
    CHECK(shrine_reveals() && !tile_overlay.used);
    touch(wall.x, (uint8_t)(wall.y + 1), NORTH);
    CHECK(!shrine_passage_open() && !game.can_interact && !tile_overlay.used);

    // The pedestal gives the lantern, once, and its light shows the trail.
    touch((uint8_t)(pedestal.x + 1), pedestal.y, WEST);
    CHECK(spoke(dialog::inscription_shrine::lantern) && shrine_lantern_held());
    CHECK(sfx_stub_count() == 1 && sfx_stub_record(0).effect == SFX_ORB_LIGHT);
    CHECK(cached_tile(pedestal) == DUNGEON_TILE_PEDESTAL);
    CHECK(marking(positions::InscriptionShrineTrailA) == OVERLAY_RUNE_PATH);
    line_count = 0;
    game_update(0, BTN_A);
    CHECK(line_count == 1 && said(0, NPC_NONE, "The pedestal is empty."));
    CHECK(shrine_reveals());
    for(TilePos step : {positions::InscriptionShrineTrailB, positions::InscriptionShrineTrailC,
                        positions::InscriptionShrineTrailD, positions::InscriptionShrineTrailE}) {
        walk_to_tile(step);
        CHECK(shrine_reveals());
    }
    CHECK(marking(wall) == OVERLAY_RUNE_PASSAGE);

    // A at the marked wall opens it, and the wall shows no more mark.
    touch(wall.x, (uint8_t)(wall.y + 1), NORTH);
    CHECK(shrine_passage_open());
    CHECK(sfx_stub_count() == 1 && sfx_stub_record(0).effect == SFX_GRIND_OPEN);
    CHECK(shrine_reveals() && cached_tile(wall) == DUNGEON_TILE_ARCHWAY);
    walk_to(wall.x, (uint8_t)(wall.y - 1));
    CHECK(shrine_reveals());

    // A step off the path goes back to the start of the floor, keeping the visit. The path's first
    // tile shows from the landing beside it, and the tile north of the archway is not safe.
    CHECK(!shrine_floor_safe({AREA_INSCRIPTION_SHRINE, wall.x, (uint8_t)(wall.y - 2)}));
    misstep(BTN_UP);
    CHECK(shrine_lantern_held() && shrine_passage_open() && shrine_reveals());
    // Far along the path, a step aside is punished the same way.
    walk_to(SHRINE_PATH[0].x, (uint8_t)(SHRINE_PATH[0].y + 1));
    for(unsigned i = 0; i < 5; ++i)
        walk_to_tile(SHRINE_PATH[i]);
    CHECK(!shrine_floor_safe(
        {AREA_INSCRIPTION_SHRINE, (uint8_t)(SHRINE_PATH[4].x - 1), SHRINE_PATH[4].y}));
    misstep(BTN_LEFT);

    // The path crosses without harm, and leads to the hall of seals.
    cross_floor(true);
    walk_to(HALL_ENTRY, HALL_NORTH);
    CHECK(game.area == AREA_INSCRIPTION_SHRINE && !shrine_solved());
    walk_to((uint8_t)(gate.x - 1), HALL_NORTH);
    walk_to((uint8_t)(gate.x - 1), gate.y);
    CHECK(cached_tile(gate) == DUNGEON_TILE_GATE_SIDE);
    walk_to((uint8_t)(gate.x - 1), HALL_NORTH);

    // Each seal in its turn lights. A wrong one puts them all out, and a lit one takes no touch.
    touch_seal(SHRINE_ORDER[0]);
    CHECK(seals_lit() == 1 && shrine_reveals());
    CHECK(sfx_stub_count() == 1 && sfx_stub_record(0).effect == SFX_CRYSTAL_CHIME);
    sfx_stub_reset();
    game_update(0, BTN_A);
    CHECK(seals_lit() == 1 && !sfx_stub_count() && !game.can_interact);
    touch_seal(SHRINE_ORDER[2]);
    CHECK(!seals_lit() && shrine_reveals());
    CHECK(sfx_stub_count() == 1 && sfx_stub_record(0).effect == SFX_ERROR);
    touch_seal(SHRINE_ORDER[0]);
    touch_seal(SHRINE_ORDER[1]);
    CHECK(seals_lit() == 2);

    // A save keeps the visit, and a load resumes it.
    Game saved = game;
    game_new();
    CHECK(!shrine_lantern_held());
    game = saved;
    reload();
    CHECK(shrine_lantern_held() && shrine_passage_open() && seals_lit() == 2 && shrine_reveals());

    // Leaving ends the visit. The climb comes up past the dresser, which still stands aside, and
    // below the shrine everything is as it began.
    walk_to(HALL_AISLE, (uint8_t)((game.player.y + FOOT_CENTER_Y) >> TILE_SHIFT));
    walk_to(HALL_AISLE, HALL_NORTH);
    walk_to(HALL_ENTRY, HALL_NORTH);
    cross_floor(false);
    walk_to(wall.x, (uint8_t)(wall.y - 1));
    walk_to(wall.x, (uint8_t)(wall.y + 1));
    walk_to(ladder.x, (uint8_t)(ladder.y + 1));
    walk_out(BTN_UP);
    CHECK(game.area == AREA_VILLAGE_INTERIORS && game.player.x == TRAPDOOR.x * TILE &&
          game.player.y == (TRAPDOOR.y + 1) * TILE && game.player.facing == SOUTH);
    frame();
    CHECK(dresser_at(DRESSER_ASIDE) && !shrine_lantern_held() && !shrine_passage_open() &&
          !seals_lit());
    descend();
    CHECK(shrine_reveals() && !tile_overlay.used && cached_tile(wall) != DUNGEON_TILE_ARCHWAY);

    // A later visit to the house finds the dresser back on the trapdoor.
    settled_game();
    enter_abandoned_house();
    walk_to(WEST_OF_TRAPDOOR.x, (uint8_t)(WEST_OF_TRAPDOOR.y + 1));
    CHECK(dresser_at(TRAPDOOR));
    touch(WEST_OF_TRAPDOOR.x, WEST_OF_TRAPDOOR.y, EAST);
    for(unsigned i = 0; i < TILE + 2; ++i)
        frame();
    descend();

    // The four seals in order solve the shrine: the gates grind open and every seal stays lit.
    to_the_floor();
    cross_floor(true);
    walk_to(HALL_ENTRY, HALL_NORTH);
    for(uint8_t i = 0; i + 1 < SEAL_COUNT; ++i)
        touch_seal(SHRINE_ORDER[i]);
    CHECK(!shrine_solved());
    touch_seal(SHRINE_ORDER[SEAL_COUNT - 1]);
    CHECK(shrine_solved() && save_valid());
    CHECK(sfx_stub_count() == 1 && sfx_stub_record(0).effect == SFX_ORB_LIGHT &&
          sfx_stub_record(0).then == SFX_GRIND_OPEN);
    CHECK(shrine_reveals());

    // The sealed chamber is open, and its chest pays once.
    walk_to((uint8_t)(gate.x - 1), HALL_NORTH);
    walk_to((uint8_t)(gate.x - 1), gate.y);
    CHECK(cached_tile(gate) == DUNGEON_TILE_GATE_SIDE_OPEN);
    uint16_t const gold = game.gold;
    CHECK(!equipment_owned(ITEM_ASH_CLOAK));
    touch((uint8_t)(chest.x - 1), chest.y, EAST);
    CHECK(line_count == 1 && said(0, NPC_NONE, "You found 30 G"));
    CHECK(game.gold == gold + 30 && equipment_owned(ITEM_ASH_CLOAK));
    CHECK(game.get_flag(FLAG_INSCRIPTION_SHRINE_LOOTED));
    line_count = 0;
    game_update(0, BTN_A);
    CHECK(line_count == 1 && said(0, NPC_NONE, "The chest is empty."));
    CHECK(game.gold == gold + 30 && cached_tile(chest) == DUNGEON_TILE_CHEST_OPEN);

    // The shortcut leads straight back to the lantern's chamber, whose ladder leads up.
    walk_to((uint8_t)(gate.x - 1), gate.y);
    walk_to((uint8_t)(gate.x - 1), HALL_NORTH);
    walk_to(HALL_AISLE, HALL_NORTH);
    walk_to(HALL_AISLE, HALL_MIDDLE);
    walk_to(shortcut.x, HALL_MIDDLE);
    walk_to(shortcut.x, (uint8_t)(shortcut.y - 1));
    CHECK(cached_tile(shortcut) == DUNGEON_TILE_GATE_FRONT_OPEN);
    walk_to(shortcut.x, (uint8_t)(shortcut.y + 2));
    walk_to(ladder.x, (uint8_t)(ladder.y + 1));
    walk_out(BTN_UP);

    // Solved for good: the dresser stays aside on every visit, the lantern is in hand, the wall
    // is open, and no bit of the visit is needed.
    settled_game();
    game.set_flag(FLAG_INSCRIPTION_SHRINE_SOLVED);
    game.set_flag(FLAG_INSCRIPTION_SHRINE_LOOTED);
    enter_abandoned_house();
    walk_to(WEST_OF_TRAPDOOR.x, (uint8_t)(WEST_OF_TRAPDOOR.y + 1));
    CHECK(dresser_at(DRESSER_ASIDE));
    descend();
    walk_to_tile(positions::InscriptionShrineTrailE);
    CHECK(shrine_reveals() && marking(positions::InscriptionShrineTrailE) == OVERLAY_RUNE_PATH);
    CHECK(cached_tile(pedestal) == DUNGEON_TILE_PEDESTAL &&
          cached_tile(wall) == DUNGEON_TILE_ARCHWAY &&
          cached_tile(shortcut) == DUNGEON_TILE_GATE_FRONT_OPEN);
    walk_to(shortcut.x, (uint8_t)(ladder.y + 1));
    walk_to(shortcut.x, (uint8_t)(shortcut.y - 2));
    CHECK(game.area == AREA_INSCRIPTION_SHRINE && shrine_seal_lit(SEAL_COUNT - 1));
}

static constexpr TilePos beside(TilePos pos, int8_t dx, int8_t dy) {
    return {pos.area, (uint8_t)(pos.x + dx), (uint8_t)(pos.y + dy)};
}

// Presses A at a place from the first side that the traveler can stand on. Entering a blocked
// cell puts the traveler on open ground beside it instead.
static void look_at(TilePos place) {
    struct Side {
        int8_t dx, dy;
        DIRECTION facing;
    };

    for(Side const& side :
        {Side{0, 1, NORTH}, Side{0, -1, SOUTH}, Side{-1, 0, EAST}, Side{1, 0, WEST}}) {
        TilePos const from = beside(place, side.dx, side.dy);
        stand(from, side.facing);
        if(game.player.x == from.x * TILE && game.player.y == from.y * TILE) {
            press_from(from, side.facing);
            return;
        }
    }
    CHECK(!"a side to stand on");
}

// The discoveries are optional even with a quest tracked. Only a deliberate inspection
// gives the nearby resident something new to say.
static void roadside_discoveries() {
    using namespace positions;
    settled_game();
    CHECK(quest_select(QUEST_GO_HOME));
    unsigned const panels = notices;
    Game before = game;

    stand(beside(InnMendingBox, -1, 1));
    line_count = 0;
    walk_to_tile(beside(InnMendingBox, 1, 1));
    CHECK(!line_count);
    talk(NPC_FENN);
    CHECK(spoke(dialog::inn::fenn));
    // The box is the inn's find, a Split Button for whoever looks and takes no job. Nothing else
    // changes, and a second look finds the cuff as it was.
    CHECK(!equipment_owned(ITEM_SPLIT_BUTTON));
    press_from(beside(InnMendingBox, 0, 1), NORTH);
    CHECK(line_count == 2 && said(0, NPC_NONE, dialog::signs::mending_box()) &&
          said(1, NPC_NONE, dialog::finds::split_button_found()));
    CHECK(equipment_owned(ITEM_SPLIT_BUTTON));
    before.set_flag(equipment_flag(ITEM_SPLIT_BUTTON));
    press_from(beside(InnMendingBox, 0, 1), NORTH);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::signs::mending_box()));
    reload();
    walk_to_tile(beside(InnGuestWandering, 0, 3));
    CHECK(npc_find(NPC_FENN));
    talk(NPC_FENN);
    CHECK(spoke(dialog::inn::fenn_coat));
    talk(NPC_FENN);
    CHECK(spoke(dialog::inn::fenn));

    stand(beside(QuarryCrookedCart, 1, 1));
    line_count = 0;
    walk_to_tile(beside(QuarryCrookedCart, -1, 1));
    CHECK(!line_count);
    talk_declining(NPC_HALE);
    CHECK(spoke(dialog::clear_the_mine::hale, dialog::chains_below::offer,
                dialog::chains_below::decline));
    press_from(beside(QuarryCrookedCart, 0, 1), NORTH);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::signs::crooked_cart()));
    reload();
    walk_to_tile(beside(MinerHalePost, 1, 0));
    CHECK(npc_find(NPC_HALE));
    talk_declining(NPC_HALE);
    CHECK(spoke(dialog::clear_the_mine::hale, dialog::clear_the_mine::hale_wheel,
                dialog::chains_below::offer, dialog::chains_below::decline));
    talk_declining(NPC_HALE);
    CHECK(spoke(dialog::clear_the_mine::hale, dialog::chains_below::offer,
                dialog::chains_below::decline));

    // A teleport ends the local conversation, including when the two visits use the same bit.
    press_from(beside(QuarryCrookedCart, 0, 1), NORTH);
    stand(beside(InnGuestWandering, 0, 1));
    talk(NPC_FENN);
    CHECK(spoke(dialog::inn::fenn));

    stand(beside(CampFootprints, 0, -1));
    line_count = 0;
    walk_to_tile(CampBootprints);
    CHECK(overlay_shows(CampFootprints, OVERLAY_CAMP_FOOTPRINTS));
    CHECK(overlay_shows(CampBootprints, OVERLAY_CAMP_BOOTPRINTS));
    walk_to_tile(beside(CampHorse, 1, 0));
    CHECK(!line_count && !memcmp(&game.flags, &before.flags, sizeof(WorldFlags)));
    press_from(CampFootprints, WEST);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::signs::camp_remains()));
    press_from(CampBootprints, NORTH);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::signs::camp_footprints()));
    press_from(CampFootprints, SOUTH);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::signs::camp_bootprints()));
    press_from(CampBootprints, SOUTH);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::signs::camp_horse()));
    CHECK(game.get_flag(FLAG_CAMP_TRACKS));
    frame();
    CHECK(quest_selected() == QUEST_GO_HOME && notices == panels && game.gold == before.gold);
    CHECK(!memcmp(&game.party, &before.party, sizeof(Party)) &&
          !memcmp(&game.supplies, &before.supplies, sizeof(Supplies)));

    // The watchman's story travels home, survives a save, and leaves the offer intact.
    game_new();
    debug_start_alone(DEBUG_START_GARRICK_HOME);
    answer_yes = false;
    talk(NPC_GARRICK);
    CHECK(spoke(dialog::missing_watchman::home, dialog::missing_watchman::offer,
                dialog::missing_watchman::decline));
    press_from(CampBootprints, NORTH);
    CHECK(game.get_flag(FLAG_CAMP_TRACKS));
    reload();
    stand(beside(GarrickHomeSite, 0, 1), NORTH);
    talk(NPC_GARRICK);
    CHECK(spoke(dialog::missing_watchman::carried_home, dialog::missing_watchman::home,
                dialog::missing_watchman::offer, dialog::missing_watchman::decline));
    CHECK(!game.get_flag(FLAG_CAMP_TRACKS));
    answer_yes = true;
    talk(NPC_GARRICK);
    CHECK(spoke(dialog::missing_watchman::home, dialog::missing_watchman::offer,
                dialog::missing_watchman::join));
    CHECK(party_contains(NPC_GARRICK));
    press_from(CampBootprints, SOUTH);
    CHECK(spoke([] { dialog_show(dialog::signs::camp_horse()); },
                dialog::missing_watchman::carried_home));
    CHECK(!game.get_flag(FLAG_CAMP_TRACKS) && save_valid());
}

struct BarnCrossing {
    TilePos from, to;
    uint8_t button;
};

// Use the real map, actor movement and hazard judgment to measure straight crossing windows.
static std::array<bool, 256> barn_crossing_windows(BarnCrossing crossing) {
    std::array<bool, 256> safe{};
    uint16_t x = crossing.to.x * TILE, y = crossing.to.y * TILE;
    for(unsigned tick = 0; tick < safe.size(); ++tick) {
        game.ticks = (uint16_t)tick;
        stand(crossing.from);
        CHECK(!player_defeated());
        for(unsigned step = 0; step <= 4 * TILE && !player_defeated(); ++step) {
            if(game.player.x == x && game.player.y == y) {
                frame();
                safe[tick] = !player_defeated();
                break;
            }
            game_update(crossing.button);
        }
    }
    return safe;
}

static unsigned barn_longest_window(std::array<bool, 256> const& safe) {
    unsigned longest = 0, run = 0;
    for(unsigned i = 0; i < 2 * safe.size(); ++i) {
        run = safe[i % safe.size()] ? run + 1 : 0;
        if(run > longest)
            longest = run;
    }
    return longest;
}

static void cross_barn_rail(BarnCrossing crossing, std::array<bool, 256> const& safe) {
    CHECK(game.player.x == crossing.from.x * TILE && game.player.y == crossing.from.y * TILE);
    unsigned wait = 0;
    // Give the crossing at least three safe starting frames on either side of the chosen moment.
    for(; wait < safe.size(); ++wait) {
        unsigned tick = game.ticks + wait;
        bool window = true;
        for(unsigned i = tick + safe.size() - 3; i <= tick + safe.size() + 3; ++i)
            window &= safe[i % safe.size()];
        if(window)
            break;
    }
    CHECK(wait < safe.size());
    quiet_frames(wait);
    CHECK(!player_defeated());
    walk_to_tile(crossing.to);
    CHECK(!player_defeated());
}

static void barn_cellar() {
    using namespace positions;
    constexpr BarnCrossing CROSSINGS[] = {
        {beside(BarnCellarSouthSaw, -2, 0), beside(BarnCellarSouthSaw, 2, 0), BTN_RIGHT},
        {beside(BarnCellarEastSaw, 0, 1), beside(BarnCellarEastSaw, 0, -2), BTN_UP},
        {beside(BarnCellarNeckSaw, 0, 1), beside(BarnCellarNeckSaw, 0, -2), BTN_UP},
        {beside(BarnCellarNorthSaw, 2, 1), beside(BarnCellarNorthSaw, -2, 1), BTN_LEFT},
    };
    std::array<bool, 256> windows[4];
    debug_start_barn_cellar();
    unsigned previous_window = 256;
    for(unsigned i = 0; i < 4; ++i) {
        windows[i] = barn_crossing_windows(CROSSINGS[i]);
        unsigned widest = barn_longest_window(windows[i]);
        CHECK(widest >= 7 && widest < previous_window);
        previous_window = widest;
        BarnCrossing const crossing = CROSSINGS[i];
        uint8_t const reverse = crossing.button == BTN_UP   ? BTN_DOWN
                                : crossing.button == BTN_LEFT ? BTN_RIGHT
                                                              : BTN_LEFT;
        CHECK(barn_longest_window(barn_crossing_windows({crossing.to, crossing.from, reverse})) >= 7);
    }

    // Play the loop continuously, starting from the village door.
    settled_game();
    stand(beside(BarnDoor, 0, 1), NORTH);
    CHECK(game_update(0, BTN_A));
    CHECK(game.area == AREA_BARN && scene_allows_saving());
    TilePos const push_from = beside(BarnHatch, -1, 0);
    walk_to(BarnSpawn.x, push_from.y);
    walk_to_tile(push_from);
    CHECK(cached_tile(BarnHatch) == HOUSE_TILE_CRATE);
    game_update(BTN_RIGHT);
    CHECK(game.player.facing == EAST);
    game_update(0, BTN_A);
    CHECK(!scene_allows_saving());
    // Follow the crate while it slides. The hole must still take the player once it clears.
    walk_out(BTN_RIGHT);
    CHECK(game.get_flag(FLAG_BARN_HATCH_REVEALED));
    CHECK(game.area == AREA_BARN_CELLAR && !scene_allows_saving() && !save_valid());
    CHECK(cached_tile(BarnCellarGate) == DUNGEON_TILE_GATE_FRONT);
    walk_to(BarnCellarSpawn.x, CROSSINGS[0].from.y);
    for(unsigned i = 0; i < 4; ++i) {
        walk_to_tile(CROSSINGS[i].from);
        cross_barn_rail(CROSSINGS[i], windows[i]);
    }

    walk_to(BarnCellarChest.x, CROSSINGS[3].to.y);
    game_update(BTN_UP);
    game_update(0, BTN_A);
    CHECK(equipment_owned(ITEM_BARN_FORK) && game.gold == 15);
    game_update(0, BTN_A);
    CHECK(game.gold == 15 && cached_tile(BarnCellarChest) == DUNGEON_TILE_CHEST_OPEN);

    walk_to(BarnCellarPlate.x, CROSSINGS[3].to.y);
    walk_to_tile(BarnCellarPlate);
    CHECK(game.get_flag(FLAG_BARN_CELLAR_SHORTCUT) &&
          cached_tile(BarnCellarGate) == DUNGEON_TILE_GATE_FRONT_OPEN);
    walk_to(BarnCellarGate.x, BarnCellarSpawn.y);
    walk_to_tile(BarnCellarSpawn);
    walk_out(BTN_UP);
    CHECK(game.area == AREA_BARN && scene_allows_saving());
    CHECK(cached_tile(BarnHatch) == HOUSE_TILE_HOLE_LADDER &&
          cached_tile(BarnCrateAside) == HOUSE_TILE_CRATE);
    reload();
    walk_out(BTN_UP);
    CHECK(game.area == AREA_BARN_CELLAR &&
          cached_tile(BarnCellarGate) == DUNGEON_TILE_GATE_FRONT_OPEN);

    stand(BarnHatch);
    CHECK(game.area == AREA_BARN && !game.player.walking);
    CHECK(game_update(0) && game.area == AREA_BARN_CELLAR);
}

// The 4x4 board of the southern mine: the plate's tile, and the plates lowered by its bits.
static constexpr TileRegion MINE_BOARD = positions::SouthernMineLightsOutPlatesRegion;

static TilePos mine_plate(uint8_t index) {
    return {MINE_BOARD.origin.area, (uint8_t)(MINE_BOARD.origin.x + index % 4),
            (uint8_t)(MINE_BOARD.origin.y + index / 4)};
}

// Whether the plates in sight of the traveler show exactly the plates of `down` lowered. The board
// is four plates tall, which is the height of the view, so only some of it is on screen at a time.
static bool mine_board_shows(uint16_t down) {
    int const px = (game.player.x + 8) >> 4, py = (game.player.y + 8) >> 4;
    unsigned seen = 0;
    for(uint8_t i = 0; i < 16; ++i) {
        TilePos const at = mine_plate(i);
        if(abs(at.x - px) > 3 || abs(at.y - py) > 1)
            continue;
        ++seen;
        if(cached_tile(at) !=
           ((down >> i) & 1 ? CAVE_TILE_PRESSURE_PLATE_DOWN : CAVE_TILE_PRESSURE_PLATE))
            return false;
    }
    return seen != 0;
}

// Clear the Mine: the foreman and her miners, the mine's four chambers with their creatures and
// chests, the 4x4 board and the shortcut, and the report that pays the traveler.
static void southern_mine() {
    using namespace positions;
    constexpr uint8_t mine = AREA_SOUTHERN_MINE;
    static_assert(area_zone(AREA_SOUTHERN_MINE) == ZONE_CAVE);
    static_assert(lights_out_toggles(0, 4) == 0x013 && lights_out_toggles(5, 4) == 0x272 &&
                  lights_out_toggles(15, 4) == 0xC800);
    static_assert(MINE_SKELETON_SPAWN == SUNKEN_SPIDER_WEST_SPAWN - 3 &&
                  enemy_defeated_flag_at(MINE_RATS_SPAWN) == FLAG_ENEMY_LATE_FIRST);
    static_assert(AuthoredEnemies::positions[MINE_GOBLIN_SPAWN].x == MineGoblins.x &&
                  AuthoredEnemies::positions[MINE_GOBLIN_SPAWN].area == mine);

    // The miners outside send the traveler to the foreman inside the dwelling.
    after_the_rat();
    talk(NPC_TOBIN);
    CHECK(spoke(dialog::clear_the_mine::tobin));
    talk_declining(NPC_HALE);
    CHECK(spoke(dialog::clear_the_mine::hale, dialog::chains_below::offer,
                dialog::chains_below::decline));
    CHECK(quest_status(QUEST_CLEAR_THE_MINE) == QUEST_NOT_STARTED);
    stand(beside(MinerDwellingDoor, 0, 1), NORTH);
    frame();
    game_update(0, BTN_A);
    CHECK(game.area == AREA_VILLAGE_INTERIORS &&
          game.player_is_in_region(MinerDwellingRoomsRegion));
    CHECK(at_site(NPC_BRENNA, BrennaPost));
    stand(beside(BrennaPost, 0, 1), NORTH);
    CHECK(at_site(NPC_BRENNA, BrennaPost));
    CHECK(!npc_find(NPC_TOBIN) && !npc_find(NPC_HALE));
    CHECK(!party_recruit(NPC_BRENNA) && !party_contains(NPC_BRENNA));

    // She asks once the traveler is willing, and the traveler may refuse.
    answer_yes = false;
    talk(NPC_BRENNA);
    CHECK(spoke(dialog::clear_the_mine::offer, dialog::clear_the_mine::decline));
    CHECK(quest_status(QUEST_CLEAR_THE_MINE) == QUEST_NOT_STARTED);
    answer_yes = true;
    talk(NPC_BRENNA);
    CHECK(spoke(dialog::clear_the_mine::offer, dialog::clear_the_mine::accept));
    CHECK(quest_status(QUEST_CLEAR_THE_MINE) == QUEST_ACTIVE &&
          quest_selected() == QUEST_CLEAR_THE_MINE && last_started == QUEST_CLEAR_THE_MINE);
    CHECK(game.get_flag(FLAG_MINE_QUEST_STARTED));
    CHECK(!strcmp(quest_objective(QUEST_CLEAR_THE_MINE), "Clear the southern mine"));
    TilePos marker{};
    CHECK(quest_map_marker(AREA_OUTDOOR, marker) && marker == MineEntrance);
    CHECK(quest_map_marker(mine, marker) && marker == MineSkeleton);
    talk(NPC_BRENNA);
    CHECK(spoke(dialog::clear_the_mine::waiting));
    stand(beside(MinerTobinPost, 0, 1), NORTH);
    talk(NPC_TOBIN);
    CHECK(spoke(dialog::clear_the_mine::tobin_started));
    talk_declining(NPC_HALE);
    CHECK(spoke(dialog::clear_the_mine::hale_started, dialog::chains_below::offer,
                dialog::chains_below::decline));
    CHECK(save_valid());

    // The entrance leads in to the first chamber, facing north, and the exit leads back out.
    stand(beside(MineEntrance, 0, 1), NORTH);
    climb();
    CHECK(game.area == mine && game.player.facing == NORTH && !scene_allows_saving());
    CHECK(game.player.x == SouthernMineExit.x * TILE &&
          game.player.y == (SouthernMineExit.y - 1) * TILE);
    CHECK(quest_exploration_marker(marker) && marker == MineSkeleton);
    walk_out(BTN_DOWN);
    CHECK(game.area == AREA_OUTDOOR && game.player.facing == SOUTH &&
          game.player.x == MineEntrance.x * TILE && game.player.y == (MineEntrance.y + 1) * TILE);

    // The skeleton walks the first chamber alone, and one battle beats it.
    stand(beside(MineSkeleton, 0, 3), NORTH);
    quiet_frames(2);
    CHECK(npc_find(enemy_id(MINE_SKELETON_SPAWN)) && !npc_find(enemy_id(MINE_GOBLIN_SPAWN)));
    fight_beside(beside(MineSkeleton, 0, 1), &BATTLE_MINE_SKELETON);
    CHECK(game.get_flag(enemy_defeated_flag_at(MINE_SKELETON_SPAWN)) && !mine_cleared());
    CHECK(quest_map_marker(mine, marker) && marker == MineGoblins);

    // The goblins' chest is shut until they are beaten, whichever way the traveler reached it.
    uint16_t const gold = game.gold;
    line_count = 0;
    CHECK(!handler_impl::ChestReward<SouthernMineGoblinChest>::claim());
    CHECK(line_count == 1 && said(0, NPC_NONE, "The goblins' chest is guarded.") &&
          game.gold == gold && !equipment_owned(ITEM_MUD_SLING));
    // They stand at the mouth of the nook and chase a traveler who comes near.
    stand(beside(MineGoblins, 0, 3), NORTH);
    quiet_frames(2);
    CHECK(npc_find(enemy_id(MINE_GOBLIN_SPAWN)));
    fight_beside(beside(MineGoblins, 0, 3), &BATTLE_MINE_GOBLINS);
    CHECK(game.get_flag(enemy_defeated_flag_at(MINE_GOBLIN_SPAWN)));
    CHECK(!npc_find(enemy_id(MINE_GOBLIN_SPAWN)));
    stand(beside(SouthernMineGoblinChest, 0, 1), NORTH);
    quiet_frames(2);
    line_count = 0;
    game_update(0, BTN_A);
    CHECK(line_count == 1 && said(0, NPC_NONE, "You found 25 G"));
    CHECK(game.gold == gold + 25 && equipment_owned(ITEM_MUD_SLING) &&
          game.get_flag(FLAG_MINE_GOBLIN_CHEST_LOOTED));
    frame();
    CHECK(cached_tile(SouthernMineGoblinChest) == CAVE_TILE_CHEST_OPEN);
    CHECK(quest_map_marker(mine, marker) && marker == MineRats);

    // The 4x4 board: a step onto a plate toggles it and its neighbors, as on the cave's board.
    constexpr uint8_t left = MINE_BOARD.origin.x, top = MINE_BOARD.origin.y;
    stand(tile(mine, left, (uint8_t)(top - 1)), SOUTH);
    quiet_frames(2);
    CHECK(!game.transient_bits.read_bits(0, 16) && mine_board_shows(0));
    CHECK(!player_terrain_clear(SouthernMineLightsOutGate.x * TILE,
                                SouthernMineLightsOutGate.y * TILE));
    walk_to(left, top);
    CHECK(game.transient_bits.read_bits(0, 16) == lights_out_toggles(0, 4) &&
          mine_board_shows(lights_out_toggles(0, 4)));
    walk_to(left, (uint8_t)(top - 1));
    CHECK(game.transient_bits.read_bits(0, 16) == lights_out_toggles(0, 4));
    // The rest of the solution: every plate down at once opens the gate, and locks the board.
    for(uint8_t plate_index : {1, 2, 3, 4, 7, 8, 9, 10, 11}) {
        if(game.get_flag(FLAG_MINE_LIGHTS_OUT_SOLVED))
            break;
        lights_out_step_plate(plate_index, lights_out_toggles(plate_index, 4), 16,
                              FLAG_MINE_LIGHTS_OUT_SOLVED);
    }
    CHECK(game.get_flag(FLAG_MINE_LIGHTS_OUT_SOLVED));
    frame();
    CHECK(mine_board_shows(0xFFFF) &&
          cached_tile(SouthernMineLightsOutGate) == CAVE_TILE_GATE_SIDE_OPEN);
    uint16_t const locked = game.transient_bits.read_bits(0, 16);
    walk_to(left, top);
    walk_to(left, (uint8_t)(top - 1));
    CHECK(game.transient_bits.read_bits(0, 16) == locked && mine_board_shows(0xFFFF));
    // The chest behind the gate pays once.
    stand(beside(SouthernMineLightsOutChest, 0, 1), NORTH);
    quiet_frames(2);
    uint16_t const gold_before = game.gold;
    line_count = 0;
    game_update(0, BTN_A);
    CHECK(line_count == 1 && said(0, NPC_NONE, "You found 30 G"));
    CHECK(game.gold == gold_before + 30 && equipment_owned(ITEM_GUARD_VEST) &&
          game.get_flag(FLAG_MINE_LIGHTS_OUT_LOOTED));

    // The plate in front of the shortcut's gate opens it for good.
    stand(beside(SouthernMineShortcutPlate, 0, -2), SOUTH);
    quiet_frames(2);
    CHECK(cached_tile(SouthernMineShortcutGate) == CAVE_TILE_GATE_FRONT &&
          !player_terrain_clear(SouthernMineShortcutGate.x * TILE,
                                SouthernMineShortcutGate.y * TILE));
    sfx_stub_reset();
    walk_to(SouthernMineShortcutPlate.x, SouthernMineShortcutPlate.y);
    CHECK(game.get_flag(FLAG_MINE_SHORTCUT));
    frame();
    CHECK(cached_tile(SouthernMineShortcutGate) == CAVE_TILE_GATE_FRONT_OPEN &&
          cached_tile(SouthernMineShortcutPlate) == CAVE_TILE_PRESSURE_PLATE_DOWN);
    CHECK(
        player_terrain_clear(SouthernMineShortcutGate.x * TILE, SouthernMineShortcutGate.y * TILE));

    // The four rats are one battle, and the last creature clears the mine.
    CHECK(!mine_cleared());
    stand(beside(MineRats, 0, 3), NORTH);
    quiet_frames(2);
    CHECK(npc_find(enemy_id(MINE_RATS_SPAWN)));
    fight_beside(beside(MineRats, 0, 1), &BATTLE_MINE_RATS);
    CHECK(game.get_flag(enemy_defeated_flag_at(MINE_RATS_SPAWN)) && mine_cleared());
    CHECK(!strcmp(quest_objective(QUEST_CLEAR_THE_MINE), "Report to Brenna"));
    CHECK(quest_map_marker(AREA_OUTDOOR, marker) && marker == MinerDwellingDoor);
    CHECK(quest_map_marker(AREA_VILLAGE_INTERIORS, marker) && marker == BrennaPost);
    CHECK(!scene_allows_saving());

    // The report pays, and Brenna hands over the lantern wick.
    stand(beside(BrennaPost, 0, 1), NORTH);
    uint16_t const gold_report = game.gold;
    CHECK(!equipment_owned(ITEM_LANTERN_WICK));
    CHECK(!party_recruit(NPC_BRENNA)); // Clearing the mine still requires a report.
    talk(NPC_BRENNA);
    CHECK(said(line_count - 1, NPC_NONE, "You received a Lantern Wick!"));
    --line_count;
    CHECK(spoke(dialog::clear_the_mine::report, dialog::clear_the_mine::wick));
    CHECK(quest_status(QUEST_CLEAR_THE_MINE) == QUEST_COMPLETED &&
          last_completed == QUEST_CLEAR_THE_MINE && last_experience == 20 && last_gold == 40);
    CHECK(game.gold == gold_report + 40 && equipment_owned(ITEM_LANTERN_WICK));
    CHECK(game.get_flag(FLAG_MINE_QUEST_REPORTED) && save_valid());
    answer_yes = false;
    talk(NPC_BRENNA);
    CHECK(spoke(dialog::clear_the_mine::thanks, dialog::clear_the_mine::recruit_offer,
                dialog::clear_the_mine::recruit_decline));
    CHECK(!party_contains(NPC_BRENNA) && at_site(NPC_BRENNA, BrennaPost));
    answer_yes = true;
    talk(NPC_TOBIN);
    CHECK(spoke(dialog::clear_the_mine::tobin_clear));
    talk_declining(NPC_HALE);
    CHECK(spoke(dialog::clear_the_mine::hale_clear, dialog::chains_below::offer,
                dialog::chains_below::decline));
    reload();

    // A save cannot hold the report without the mine's creatures beaten.
    game.clear_flag(enemy_defeated_flag_at(MINE_RATS_SPAWN));
    CHECK(!save_valid());
    game.set_flag(enemy_defeated_flag_at(MINE_RATS_SPAWN));
    CHECK(save_valid());

    // If the party is full, Brenna waits for a place to open.
    Game const after_report = game;
    for(NPC_ID id : {NPC_GARRICK, NPC_TOBIN, NPC_HALE})
        CHECK(party_add(party_new_member(id, MOVEMENT_STEP, ATTACK_STRIKE)));
    talk(NPC_BRENNA);
    CHECK(spoke(dialog::clear_the_mine::thanks, dialog::clear_the_mine::recruit_full));
    CHECK(!party_recruit(NPC_BRENNA) && !party_contains(NPC_BRENNA));

    // A save with the quest reported can load and recruit Brenna at her usual post.
    game = after_report;
    reload();
    CHECK(at_site(NPC_BRENNA, BrennaPost));
    unsigned const joins = story_stub_joins();
    line_count = 0;
    game_update(0, BTN_A);
    CHECK(spoke(dialog::clear_the_mine::thanks, dialog::clear_the_mine::recruit_offer,
                dialog::clear_the_mine::recruit_join));
    CHECK(story_stub_joins() == joins + 1 && story_stub_last_join() == NPC_BRENNA);
    CHECK(game.party.count == 2 && !npc_find(NPC_BRENNA) && !party_recruit(NPC_BRENNA));
    PartyMember& brenna = game.party.members[1];
    CHECK(brenna.id == NPC_BRENNA && brenna.level == 1 && brenna.movement_class == MOVEMENT_VAULT &&
          brenna.attack_class == ATTACK_IMPACT && brenna.hp == party_max_hp(brenna) &&
          brenna.ap == party_max_ap(brenna));
    reload();
    CHECK(!npc_find(NPC_BRENNA));
    party_gain_experience(brenna, 28);
    CHECK(party_learn_perk(brenna, PERK_ATTACK));
    brenna.hp = 7;
    brenna.ap = 2;
    PartyMember const progress = brenna;
    CHECK(party_dismiss(1) && !party_contains(NPC_BRENNA));
    reload();
    // The regular residency rules defer recasting at a visible post until a fresh entry.
    stand(beside(MinerDwellingDoor, 0, 1), NORTH);
    game_update(0, BTN_A);
    CHECK(game.area == AREA_VILLAGE_INTERIORS);
    stand(beside(BrennaPost, 0, 1), NORTH);
    CHECK(at_site(NPC_BRENNA, BrennaPost));
    talk(NPC_BRENNA);
    CHECK(game.party.count == 2 && brenna.id == NPC_BRENNA && brenna.level == progress.level &&
          brenna.experience == progress.experience && brenna.perk_ranks == progress.perk_ranks &&
          brenna.hp == party_max_hp(brenna) && brenna.ap == party_max_ap(brenna));
    CHECK(!npc_find(NPC_BRENNA) && game.gold == gold_report + 40 && save_valid());

    // A traveler who cleared the mine before being asked is thanked at once, and paid.
    after_the_rat();
    for(uint8_t spawn : {MINE_SKELETON_SPAWN, MINE_GOBLIN_SPAWN, MINE_RATS_SPAWN})
        game.set_flag(enemy_defeated_flag_at(spawn));
    uint16_t const early = game.gold;
    talk(NPC_BRENNA);
    CHECK(said(line_count - 1, NPC_NONE, "You received a Lantern Wick!"));
    --line_count;
    CHECK(spoke(dialog::clear_the_mine::already_clear, dialog::clear_the_mine::wick));
    CHECK(quest_status(QUEST_CLEAR_THE_MINE) == QUEST_COMPLETED && game.gold == early + 40);
    CHECK(save_valid());
}

// Each debug start begins a game that the story leaves alone, standing just inside its area with
// the puzzle untouched, and walking back the way it came leaves the area.
// The pause menu offers Save outdoors and in friendly interiors, and in no puzzle dungeon.
static void saving_areas() {
    game_new();
    for(uint8_t area = 1; area <= NUM_AREAS; ++area) {
        bool const friendly = area == AREA_OUTDOOR || area == AREA_VILLAGE_INTERIORS ||
                              area == AREA_WATCHTOWER || area == AREA_BARN ||
                              area == AREA_ABBEY_INTERIORS || area == AREA_STONEHAVEN_INTERIORS ||
                              area == AREA_STONEHAVEN_FORTRESS || area == AREA_RITUAL;
        game.area = area;
        CHECK(area_allows_saving(area) == friendly);
        PauseMenuView const menu =
            pause_open(PAUSE_RESUME, true, false, area == AREA_OUTDOOR, hidden_menu_items());
        CHECK(((menu.visible & 1u << PAUSE_SAVE) != 0) == friendly);
        // Loading, and everything that the story has unlocked, stays on offer.
        CHECK(menu.visible & 1u << PAUSE_LOAD);
        CHECK((hidden_menu_items() & ~(1u << PAUSE_SAVE)) == story_locked_menu_items());
    }
}

// Operate each mechanism with a fresh press. Walk from the prepared site without
// crossing a visit boundary, including after restoring a field save.
static void prepare_mark(uint8_t site, bool restore) {
    using namespace positions;
    story_stub_set_choice(0);
    line_count = 0;
    switch(site) {
        case RUBBING_EAST:
            stand(EastMark, EAST);
            break;
        case RUBBING_OAK:
            stand(beside(OakOldCut, 1, 0), WEST);
            break;
        case RUBBING_QUARRY:
            stand(beside(QuarryBrake, 1, 0), WEST);
            break;
        default:
            stand(beside(RuinsMark, 1, 1), NORTH);
            break;
    }
    CHECK(!rubbing_ready(site));
    TilePos marker{};
    CHECK(quest_map_marker(AREA_OUTDOOR, marker));
    constexpr TilePos targets[] = {
        MeadowSurvey, OakOldCut, QuarryBrake, {RuinsMark.area, RuinsMark.x + 1, RuinsMark.y}};
    CHECK(marker == targets[site]);
    game_update(0, BTN_A);
    if(site == RUBBING_EAST)
        return;
    CHECK(rubbing_ready(site) && !game.get_flag(FLAG_CUTSCENE_PENDING));
    if(encounter_pending())
        CHECK(encounter_run() == PLAY_CONTINUE);
    if(restore)
        reload();
    CHECK(quest_map_marker(AREA_OUTDOOR, marker) && marker == rubbing_mark(site));
    for(unsigned i = 0; i < 32 && !game.get_flag(FLAG_CUTSCENE_PENDING); ++i) {
        game_update(site == RUBBING_OAK ? BTN_RIGHT : site == RUBBING_QUARRY ? BTN_DOWN : 0);
        if(encounter_pending())
            CHECK(encounter_run() == PLAY_CONTINUE);
    }
}

static void debug_starts() {
    struct Start {
        DEBUG_START_POINT start;
        uint8_t area;
        uint8_t way_out;
    };

    for(Start const& at : {Start{DEBUG_START_LIGHTS_OUT_CAVE, AREA_VILLAGE_CAVES, BTN_UP},
                           Start{DEBUG_START_LASER_VAULT, AREA_LASER_VAULT, BTN_DOWN},
                           Start{DEBUG_START_MIRROR_ROOM, AREA_MIRROR_ROOM, BTN_DOWN},
                           Start{DEBUG_START_INSCRIPTION_SHRINE, AREA_INSCRIPTION_SHRINE, BTN_UP},
                           Start{DEBUG_START_CRYSTAL_CAVE, AREA_CRYSTAL_CAVE, BTN_DOWN},
                           Start{DEBUG_START_RUNIC_CAVE, AREA_RUNIC_CAVE, BTN_DOWN},
                           Start{DEBUG_START_BARN, AREA_BARN, BTN_DOWN},
                           Start{DEBUG_START_BARN_CELLAR, AREA_BARN_CELLAR, BTN_UP}}) {
        // Whatever came before is gone.
        unsigned const told = notices;
        game_new();
        game.gold = 99;
        game.set_flag(FLAG_LASER_VAULT_SOLVED);
        debug_start_alone(at.start);
        update_visible_world(0, false);
        CHECK(game.area == at.area && player_terrain_clear(game.player.x, game.player.y));
        CHECK(!game.gold && !game.get_flag(FLAG_LASER_VAULT_SOLVED) && !shrine_solved() &&
              !game.get_flag(FLAG_LIGHTS_OUT_CAVE_SOLVED));
        CHECK(save_valid() == (at.area != AREA_RUNIC_CAVE && at.area != AREA_BARN_CELLAR));
        CHECK(story_cutscene_due() == CUTSCENE_NONE && !story_locked_menu_items());
        quiet_frames(5);
        CHECK(!line_count && notices == told && game.area == at.area);
        walk_out(at.way_out);
        quiet_frames(5);
        CHECK(!line_count);
    }

    debug_start_alone(DEBUG_START_CRYSTAL_CAVE_PARTY);
    update_visible_world(0, false);
    constexpr TilePos entrance = positions::CrystalCaveEntrance;
    CHECK(game.area == entrance.area && game.player.x == entrance.x * TILE &&
          game.player.y == (entrance.y + 1) * TILE && game.player.facing == NORTH);
    CHECK(save_valid() && game.party.count == PARTY_CAPACITY);
    CHECK(game.party.members[1].id == NPC_GARRICK && game.party.members[2].id == NPC_ELIZA &&
          game.party.members[3].id == NPC_BRENNA);
    walk_out(BTN_UP);
    CHECK(game.area == AREA_CRYSTAL_CAVE && game.party.count == PARTY_CAPACITY);

    debug_start_alone(DEBUG_START_ABBEY);
    update_visible_world(0, false);
    constexpr TilePos court = positions::AbbeyCourt;
    CHECK(game.area == court.area && game.player.x == court.x * TILE &&
          game.player.y == court.y * TILE && game.player.facing == WEST);
    CHECK(player_terrain_clear(game.player.x, game.player.y) && save_valid());
    CHECK(game.get_flag(FLAG_STONE_GUARDIAN_DEFEATED) && game.party.count == 1);
    CHECK(story_cutscene_due() == CUTSCENE_NONE && !story_locked_menu_items());
    quiet_frames(5);
    CHECK(!line_count && game.area == court.area);

    // The starts of Cold Iron and Rubbings: each has the traveler of the abbey start, stands where
    // the next step is a few moves away, and holds everything before it.
    auto begin = [](DEBUG_START_POINT point) {
        game_new();
        debug_start_alone(point);
        update_visible_world(0, false);
        frame();
        CHECK(player_terrain_clear(game.player.x, game.player.y) && save_valid());
        CHECK(game.get_flag(FLAG_STONE_GUARDIAN_DEFEATED) && !story_locked_menu_items());
        CHECK(story_cutscene_due() == CUTSCENE_NONE);
    };
    // Whether the traveler stands one tile from `cell`, facing `facing`.
    auto faces = [](TilePos from, DIRECTION facing) {
        return game.area == from.area && game.player_is_on_tile(from) &&
               game.player.facing == facing;
    };
    {
        using namespace positions;
        begin(DEBUG_START_COLD_IRON_OFFER);
        CHECK(faces(beside(UlfForge, -1, 0), EAST) && at_site(NPC_ULF, UlfForge));
        CHECK(quest_status(QUEST_COLD_IRON) == QUEST_NOT_STARTED);
        answer_yes = true;
        talk(NPC_ULF);
        CHECK(spoke(dialog::cold_iron::offer, dialog::cold_iron::accept));
        CHECK(quest_status(QUEST_COLD_IRON) == QUEST_ACTIVE);

        // With the ore, the next word starts the forge, and the scene is due when it is said.
        begin(DEBUG_START_COLD_IRON_FORGE);
        CHECK(faces(beside(UlfForge, -1, 0), EAST) && at_site(NPC_ULF, UlfForge));
        CHECK(quest_status(QUEST_COLD_IRON) == QUEST_ACTIVE && quest_selected() == QUEST_COLD_IRON);
        CHECK(game.get_flag(FLAG_COLD_IRON_ORE) && !game.get_flag(FLAG_COLD_IRON_FORGED));
        talk(NPC_ULF);
        CHECK(spoke(dialog::cold_iron::forge) && story_cutscene_due() == CUTSCENE_FORGING);

        // The Chains Below: the party that wins the goblins' fight, and each step before it.
        begin(DEBUG_START_CHAINS_OFFER);
        CHECK(faces(beside(MinerHalePost, 1, 0), WEST) && at_site(NPC_HALE, MinerHalePost));
        CHECK(game.party.count == 2 && party_contains(NPC_GARRICK) &&
              game.party.members[0].level == 5);
        CHECK(quest_status(QUEST_CHAINS_BELOW) == QUEST_NOT_STARTED);
        answer_yes = true;
        talk(NPC_HALE);
        CHECK(spoke(dialog::clear_the_mine::hale, dialog::chains_below::offer,
                    dialog::chains_below::accept));
        CHECK(quest_status(QUEST_CHAINS_BELOW) == QUEST_ACTIVE);

        begin(DEBUG_START_CHAINS_HOIST);
        CHECK(faces(beside(QuarryHoist, 0, 1), NORTH) && game.party.count == 2);
        CHECK(quest_status(QUEST_CHAINS_BELOW) == QUEST_ACTIVE &&
              quest_selected() == QUEST_CHAINS_BELOW && !game.get_flag(FLAG_CHAINS_CLEAR));
        answer_yes = true;
        press_from(beside(QuarryHoist, 0, 1), NORTH);
        CHECK(spoke(dialog::chains_below::ride) && story_cutscene_due() == CUTSCENE_CHAINS_DESCENT);

        begin(DEBUG_START_CHAINS_REPORT);
        CHECK(faces(beside(MinerHalePost, 1, 0), WEST) && game.get_flag(FLAG_CHAINS_CLEAR));
        CHECK(quest_status(QUEST_CHAINS_BELOW) == QUEST_ACTIVE &&
              !equipment_owned(ITEM_RIVETED_APRON));
        talk(NPC_HALE);
        CHECK(quest_status(QUEST_CHAINS_BELOW) == QUEST_COMPLETED &&
              equipment_owned(ITEM_RIVETED_APRON));

        // Sent to Stonehaven, the traveler stands inside its gate with no marker, and then outside
        // the village inn with Odile as the marker. The Archive's start names Edda.
        begin(DEBUG_START_STONEHAVEN_GATE);
        CHECK(faces(beside(StonehavenGateSign, 0, 1), WEST));
        CHECK(quest_status(QUEST_READER_OF_MARKS) == QUEST_ACTIVE &&
              quest_selected() == QUEST_READER_OF_MARKS && !game.get_flag(FLAG_READER_ODILE));
        begin(DEBUG_START_READER_ODILE);
        CHECK(faces(beside(InnDoor, 0, 1), NORTH) && game.get_flag(FLAG_READER_ODILE));
        CHECK(!strcmp(quest_objective(QUEST_READER_OF_MARKS), "Ask Odile at the village inn"));
        begin(DEBUG_START_RUBBINGS_OFFER);
        CHECK(faces(beside(EddaTable, 0, 1), NORTH) && at_site(NPC_EDDA, EddaTable));
        CHECK(!strcmp(quest_objective(QUEST_READER_OF_MARKS), "Find Edda at the Archive"));
        CHECK(quest_status(QUEST_RUBBINGS) == QUEST_NOT_STARTED);
        talk(NPC_EDDA);
        CHECK(spoke(dialog::rubbings::greeting, dialog::rubbings::offer, dialog::rubbings::accept));

        // Each mark's start is a few steps from it, with the quest taken and the earlier marks
        // copied. Walking on brings the scene.
        struct Mark {
            DEBUG_START_POINT point;
            TilePos mark;
            int8_t dx, dy;
            DIRECTION facing;
            uint8_t button;
        };

        for(Mark const& at : {Mark{DEBUG_START_RUBBINGS_EAST, EastMark, 0, -3, SOUTH, BTN_DOWN},
                              Mark{DEBUG_START_RUBBINGS_OAK, OakMark, 0, 3, NORTH, BTN_UP},
                              Mark{DEBUG_START_RUBBINGS_QUARRY, QuarryMark, 4, 0, WEST, BTN_LEFT},
                              Mark{DEBUG_START_RUBBINGS_RUINS, RuinsMark, 4, 0, WEST, BTN_LEFT}}) {
            begin(at.point);
            uint8_t const site = (uint8_t)(at.point - DEBUG_START_RUBBINGS_EAST);
            CHECK(faces(beside(at.mark, at.dx, at.dy), at.facing));
            CHECK(quest_status(QUEST_RUBBINGS) == QUEST_ACTIVE &&
                  quest_selected() == QUEST_RUBBINGS);
            for(uint8_t other = 0; other < RUBBING_SITES; ++other)
                CHECK(rubbed(other) == (other < site));
            CHECK(!game.get_flag(FLAG_RUBBINGS_SHOWN) && !game.get_flag(FLAG_CUTSCENE_PENDING));
            for(unsigned i = 0; i < 5 * TILE && !game.player_is_in_region({at.mark, 2, 2}); ++i)
                game_update(at.button);
            CHECK(game.player_is_in_region({at.mark, 2, 2}) &&
                  !game.get_flag(FLAG_CUTSCENE_PENDING));
            prepare_mark(site, false);
            CHECK(game.get_flag(FLAG_CUTSCENE_PENDING) && game.area == at.mark.area);
            CHECK(story_cutscene_due() == CUTSCENE_RUBBING && rubbings_site_here() == site);
            CHECK(play_due_scene() == CUTSCENE_RUBBING && rubbed(site));
        }

        begin(DEBUG_START_RUBBINGS_ANSELM);
        CHECK(faces(beside(AnselmDesk, 0, 1), NORTH) && at_site(NPC_ANSELM, AnselmDesk));
        CHECK(rubbings_all_copied() && game.get_flag(FLAG_RUBBINGS_SHOWN) &&
              !game.get_flag(FLAG_RUBBINGS_REPORTED) && quest_selected() == QUEST_RUBBINGS);
        talk(NPC_ANSELM);
        CHECK(spoke(dialog::rubbings::anselm_reads, dialog::rubbings::anselm_asks,
                    dialog::rubbings::anselm_thanks));
        CHECK(story_cutscene_due() == CUTSCENE_COPIES_TAKEN);
    }

    {
        using namespace positions;
        namespace lines = dialog::fallen_brother;
        constexpr QUEST_ID quest = QUEST_FALLEN_BROTHER;
        TilePos marker;
        begin(DEBUG_START_FALLEN_OSWIN);
        CHECK(quest_selected() == quest && !party_recruit(NPC_MATTHIAS));
        CHECK(quest_exploration_marker(marker) && marker == OswinChurchDoor);
        last_started = QUEST_NONE;
        game_update(0, BTN_A);
        CHECK(quest_selected() == quest && quest_status(quest) == QUEST_ACTIVE);
        take_notices();
        CHECK(last_started == QUEST_NONE && game.get_flag(FLAG_FALLEN_OSWIN));
        CHECK(quest_exploration_marker(marker) && marker == ChurchDoor);
        reload();

        begin(DEBUG_START_FALLEN_MATTHIAS);
        CHECK(quest_exploration_marker(marker) && marker == MatthiasPews);
        game_update(0, BTN_A);
        CHECK(game.get_flag(FLAG_FALLEN_CLUE) && !party_recruit(NPC_MATTHIAS));
        CHECK(quest_exploration_marker(marker) && marker == ChurchExit);

        begin(DEBUG_START_FALLEN_SEARCH);
        CHECK(quest_exploration_marker(marker) && marker == DormitoryStair);
        game.clear_flag(FLAG_FALLEN_CLUE);
        game_update(0, BTN_A);
        CHECK(!game.get_flag(FLAG_FALLEN_STAIR));
        game.set_flag(FLAG_FALLEN_CLUE);
        frame();
        game_update(0, BTN_A);
        CHECK(game.get_flag(FLAG_FALLEN_STAIR));
        reload();

        stand(beside(GilbertTable, 1, 0), WEST);
        talk(NPC_GILBERT);
        CHECK(spoke(lines::gilbert));

        begin(DEBUG_START_FALLEN_STAIR);
        walk_out(BTN_UP);
        CHECK(game.area == AREA_MALREC_CELLAR && game.player_is_on_tile(MalrecCellarSpawn));
        CHECK(quest_exploration_marker(marker) && marker == MalrecCellarDesk);
        walk_out(BTN_DOWN);
        CHECK(faces(beside(DormitoryStair, 0, 1), SOUTH));

        begin(DEBUG_START_MALREC_CELLAR);
        CHECK(game.player_is_on_tile(MalrecCellarSpawn));
        for(auto note : {CellarRoomNote, CellarCageNote, CellarPondNote}) {
            look_at(note);
            auto words = note == CellarRoomNote   ? lines::experiment_41()
                         : note == CellarCageNote ? lines::experiment_27()
                                                  : lines::experiment_4();
            CHECK(line_count == 1 && said(0, NPC_NONE, words));
            CHECK(!game.get_flag(FLAG_FALLEN_LIT) && !game.get_flag(FLAG_FALLEN_NOTEBOOK));
        }
        for(uint8_t spawn : {CELLAR_SLIME_SPAWN, CELLAR_EYE_SPAWN})
            CHECK(!game.get_flag(enemy_defeated_flag_at(spawn)));

        CHECK(!scene_allows_saving());
        story_stub_reset(BATTLE_VICTORY);
        fight_beside(beside(MalrecCellarSlime, 0, 1), &BATTLE_CELLAR_SLIME);
        CHECK(game.get_flag(enemy_defeated_flag_at(CELLAR_SLIME_SPAWN)));
        CHECK(!game.get_flag(enemy_defeated_flag_at(CELLAR_EYE_SPAWN)));
        fight_beside(beside(MalrecCellarEye, 0, 1), &BATTLE_CELLAR_EYE);
        CHECK(game.get_flag(enemy_defeated_flag_at(CELLAR_EYE_SPAWN)));

        begin(DEBUG_START_FALLEN_MIRRORS);
        CHECK(faces(beside(MalrecCellarMirrorA, 0, 1), NORTH));
        press_from(beside(MalrecCellarDesk, 0, 1), NORTH);
        CHECK(spoke(lines::locked) && !game.get_flag(FLAG_FALLEN_NOTEBOOK));
        // The last mirror is already right. Turn the other three in beam order.
        for(auto mirror : {MalrecCellarMirrorA, MalrecCellarMirrorB, MalrecCellarMirrorC}) {
            CHECK(!game.get_flag(FLAG_FALLEN_LIT));
            walk_to(MalrecCellarMirrorA.x - 1, mirror.y + 1);
            walk_to(mirror.x, mirror.y + 1);
            game.player.facing = NORTH;
            game_update(0, BTN_A);
        }
        CHECK(game.get_flag(FLAG_FALLEN_LIT));
        walk_to(MalrecCellarMirrorA.x - 1, MalrecCellarDesk.y + 1);
        walk_to(MalrecCellarSpawn.x, MalrecCellarSpawn.y);
        walk_out(BTN_DOWN);
        reload();
        walk_out(BTN_UP);
        CHECK(game.get_flag(FLAG_FALLEN_LIT));

        begin(DEBUG_START_FALLEN_DESK);
        game_update(0, BTN_A);
        CHECK(game.get_flag(FLAG_FALLEN_NOTEBOOK));
        CHECK(quest_exploration_marker(marker) && marker == MalrecCellarExit);
        press_from(beside(MalrecCellarDesk, 0, 1), NORTH);
        CHECK(spoke(lines::found));

        begin(DEBUG_START_FALLEN_RECRUIT);
        answer_yes = false;
        game_update(0, BTN_A);
        CHECK(!party_contains(NPC_MATTHIAS) && at_site(NPC_MATTHIAS, MatthiasPews));
        answer_yes = true;
        talk(NPC_MATTHIAS);
        CHECK(party_contains(NPC_MATTHIAS) && !npc_find(NPC_MATTHIAS));
        PartyMember& brother = game.party.members[1];
        CHECK(brother.movement_class == MOVEMENT_STEP && brother.attack_class == ATTACK_BLAST);
        party_gain_experience(brother, 25);
        uint8_t level = brother.level;
        CHECK(level > 1 && party_dismiss(1));
        reload();
        stand(beside(MatthiasPews, 1, 0), WEST); // Return to the church after dismissal.
        CHECK(at_site(NPC_MATTHIAS, MatthiasPews));
        talk(NPC_MATTHIAS);
        CHECK(party_contains(NPC_MATTHIAS) && game.party.members[1].level == level);
        CHECK(party_dismiss(1));
        begin(DEBUG_START_FALLEN_FULL);
        CHECK(game.party.count == PARTY_CAPACITY);
        talk(NPC_MATTHIAS);
        CHECK(spoke(lines::full) && !party_contains(NPC_MATTHIAS));

        begin(DEBUG_START_FALLEN_ANSELM);
        CHECK(quest_exploration_marker(marker) && marker == AnselmDesk);
        game_update(0, BTN_A);
        CHECK(quest_status(quest) == QUEST_COMPLETED && last_completed == quest &&
              last_experience == 35 && last_gold == 70 && save_valid());
        constexpr QUEST_ID next = QUEST_BENEATH_STONEHAVEN;
        CHECK(last_started == next && quest_selected() == next &&
              quest_status(next) == QUEST_ACTIVE);
        CHECK(!game.get_flag(FLAG_ARCHIVE_OPEN));
        reload();
        CHECK(quest_selected() == next && !strcmp(quest_objective(next), "Ask Edda for the map"));
        CHECK(quest_exploration_marker(marker) && marker == ScriptoriumExit);
        CHECK(quest_map_marker(AREA_OUTDOOR, marker) && marker == ArchiveDoor);
        quest_deselect();
        reload();
        CHECK(quest_listed(next) && quest_select(next));
        last_started = QUEST_NONE;
        uint16_t gold = game.gold;
        talk(NPC_ANSELM);
        CHECK(spoke(lines::next) && game.gold == gold && last_started == QUEST_NONE);
        stand(beside(MatthiasPews, 1, 0), WEST);
        talk(NPC_MATTHIAS);
        CHECK(party_contains(NPC_MATTHIAS));
        game.clear_flag(FLAG_FALLEN_LIT);
        CHECK(!save_valid());

        begin(DEBUG_START_FALLEN_EDDA);
        CHECK(quest_status(quest) == QUEST_COMPLETED && !quest_objective(quest));
        line_count = 0;
        game_update(0, BTN_A);
        CHECK(spoke(lines::archive, dialog::beneath_stonehaven::unlock));
    }

    // No start leaves the game alone.
    game_new();
    Game const before = game;
    debug_start(DEBUG_START_NONE);
    CHECK(!memcmp(&before, &game, sizeof(Game)));
}

// Each quest start begins where its step of the story can be played at once: the actor it needs is
// there, nothing happens by itself, and the step goes on from there.
static void quest_debug_starts() {
    struct Start {
        DEBUG_START_POINT start;
        NPC_ID actor;
        QUEST_ID tracked;
        char const* objective;
        uint8_t level;
    };

    for(Start const& at : {
            Start{DEBUG_START_TROUBLE_OFFER, NPC_BRAM, QUEST_NONE, nullptr, 2},
            Start{DEBUG_START_TROUBLE_CLEARING, enemy_id(CLEARING_RAT_SPAWN),
                  QUEST_TROUBLE_CLOSE_TO_HOME, "Search the old mine", 2},
            Start{DEBUG_START_TROUBLE_REPORT, NPC_BRAM, QUEST_TROUBLE_CLOSE_TO_HOME,
                  "Report to Bram", 2},
            Start{DEBUG_START_WATCHMAN_BRIDGE, NPC_BRAM, QUEST_MISSING_WATCHMAN, "Find Garrick", 3},
            Start{DEBUG_START_WATCHMAN_TOWER, enemy_id(TOWER_SKELETON_SPAWN),
                  QUEST_MISSING_WATCHMAN, "Find Garrick", 3},
            Start{DEBUG_START_WATCHMAN_ESCORT, NPC_GARRICK, QUEST_MISSING_WATCHMAN,
                  "Follow Garrick", 3},
            Start{DEBUG_START_WATCHMAN_REPORT, NPC_BRAM, QUEST_MISSING_WATCHMAN, "Return to Bram",
                  3},
            Start{DEBUG_START_GARRICK_HOME, NPC_GARRICK, QUEST_NONE, nullptr, 4},
        }) {
        story_stub_reset(BATTLE_VICTORY);
        game_new();
        unsigned const told = notices;
        line_count = 0;
        debug_start_alone(at.start);
        update_visible_world(0, false);
        CHECK(player_terrain_clear(game.player.x, game.player.y));
        CHECK(save_valid() && story_cutscene_due() == CUTSCENE_NONE && !story_locked_menu_items());
        CHECK(game.party.count == 1 && game.party.members[0].level == at.level);
        CHECK(game.party.members[0].hp == party_max_hp(game.party.members[0]));
        quiet_frames(100);
        if(at.start == DEBUG_START_TROUBLE_CLEARING)
            CHECK(spoke(dialog::trouble_close_to_home::tracks));
        else
            CHECK(!line_count);
        CHECK(notices == told && !story_stub_battles());
        CHECK(npc_find(at.actor));
        CHECK(quest_selected() == at.tracked);
        if(at.objective)
            CHECK(!strcmp(quest_objective(at.tracked), at.objective));
        switch(at.start) {
            case DEBUG_START_TROUBLE_OFFER:
                talk(NPC_BRAM);
                CHECK(game.get_flag(FLAG_TROUBLE_STARTED));
                break;
            case DEBUG_START_TROUBLE_REPORT:
                talk(NPC_BRAM);
                CHECK(game.get_flag(FLAG_TROUBLE_REPORTED) && game.get_flag(FLAG_WATCHMAN_STARTED));
                break;
            case DEBUG_START_WATCHMAN_ESCORT:
                CHECK(npc_find(NPC_GARRICK)->behavior == NPC_ROUTE);
                break;
            case DEBUG_START_WATCHMAN_REPORT:
                talk(NPC_BRAM);
                CHECK(game.get_flag(FLAG_WATCHMAN_REPORTED));
                break;
            case DEBUG_START_GARRICK_HOME:
                talk(NPC_GARRICK);
                CHECK(game.party.count == 2 && party_contains(NPC_GARRICK));
                break;
            default:
                break;
        }
        CHECK(save_valid());
    }
}

// The starts of Eliza's Giant Rat, each of which has the quest at its step and nothing after it.
static void rat_debug_starts() {
    auto begin = [](DEBUG_START_POINT point) {
        story_stub_reset(BATTLE_VICTORY);
        game_new();
        line_count = 0;
        debug_start(point);
        update_visible_world(0, false);
        CHECK(player_terrain_clear(game.player.x, game.player.y) && save_valid());
        CHECK(game.party.count == 1 && game.party.members[0].level == 1);
        CHECK(!game.get_flag(FLAG_RAT_REPORTED) && !game.get_flag(FLAG_MENU_SUPPLIES));
    };

    begin(DEBUG_START_RAT_GREETING);
    CHECK(quest_status(QUEST_GIANT_RAT) == QUEST_NOT_STARTED && npc_find(NPC_ELIZA));
    quiet_frames(1);
    line_count = 0;
    frame();
    CHECK(quest_status(QUEST_GIANT_RAT) == QUEST_ACTIVE && game.get_flag(FLAG_ELIZA_GREETED));
    CHECK(!game.get_flag(FLAG_RAT_ACCEPTED));

    begin(DEBUG_START_RAT_PLEA);
    CHECK(quest_status(QUEST_GIANT_RAT) == QUEST_ACTIVE && quest_selected() == QUEST_GIANT_RAT);
    CHECK(!strcmp(quest_objective(QUEST_GIANT_RAT), "Talk to Eliza"));
    talk(NPC_ELIZA);
    CHECK(spoke(dialog::giant_rat::plea, dialog::giant_rat::thanks));
    CHECK(game.get_flag(FLAG_RAT_ACCEPTED));

    begin(DEBUG_START_RAT_BEDROOM);
    CHECK(!strcmp(quest_objective(QUEST_GIANT_RAT), "Go to Eliza's home"));
    quiet_frames(100);
    CHECK(!game.get_flag(FLAG_RAT_SIGHTED) && story_cutscene_due() == CUTSCENE_NONE);
    // The rat is cast as the traveler comes within view of the bedroom.
    stand(tile(AREA_VILLAGE_INTERIORS, 26, 5), EAST);
    CHECK(npc_find(NPC_GIANT_RAT));
    stand(tile(AREA_VILLAGE_INTERIORS, 29, 5), EAST);
    line_count = 0;
    frame();
    CHECK(play_due_scene() == CUTSCENE_RAT_RAMPAGE && story_class_choice_due());

    begin(DEBUG_START_RAT_CLASSES);
    CHECK(game.get_flag(FLAG_RAT_SIGHTED) && !game.get_flag(FLAG_CLASSES_CHOSEN));
    CHECK(story_cutscene_due() == CUTSCENE_NONE && story_class_choice_due());
    CHECK(npc_find(NPC_GIANT_RAT));

    begin(DEBUG_START_RAT_REPORT);
    CHECK(game.get_flag(FLAG_RAT_DEFEATED) && !npc_find(NPC_GIANT_RAT));
    CHECK(!strcmp(quest_objective(QUEST_GIANT_RAT), "Go back to Eliza"));
    talk(NPC_ELIZA);
    CHECK(spoke(dialog::giant_rat::report, dialog::giant_rat::advice,
                dialog::giant_rat::supplies_hint));
    CHECK(quest_status(QUEST_GIANT_RAT) == QUEST_COMPLETED && game.gold == 10);
    CHECK(save_valid());
}

// Each start at the stone guardian begins a step short of the rocks with its own party, and from
// there walking up wakes them.
static void guardian_debug_starts() {
    struct Start {
        DEBUG_START_POINT start;
        uint8_t level, count, equipped;
    };

    for(Start const& at : {Start{DEBUG_START_GUARDIAN_UNPREPARED, 3, 1, 0},
                           Start{DEBUG_START_GUARDIAN_ARMED, 3, 1, 1},
                           Start{DEBUG_START_GUARDIAN_EVEN, 4, 1, 2},
                           Start{DEBUG_START_GUARDIAN_VETERAN, 4, 1, 3},
                           Start{DEBUG_START_GUARDIAN_COMPANION, 3, 2, 0}}) {
        story_stub_reset(BATTLE_VICTORY);
        game_new();
        line_count = 0;
        debug_start_alone(at.start);
        update_visible_world(0, false);
        PartyMember const& traveler = game.party.members[0];
        CHECK(save_valid() && story_cutscene_due() == CUTSCENE_NONE && !story_locked_menu_items());
        CHECK(game.party.count == at.count && traveler.level == at.level &&
              traveler.hp == party_max_hp(traveler) && traveler.ap == party_max_ap(traveler));
        uint8_t equipped = 0;
        for(uint8_t slot : traveler.equipment)
            equipped += slot != 0;
        CHECK(equipped == at.equipped && party_movement_perk_rank(traveler) +
                                              party_attack_perk_rank(traveler) ==
                                          traveler.level / 2);
        CHECK(!stone_guardian_fallen() && quest_selected() == QUEST_NONE);
        quiet_frames(100);
        CHECK(!line_count && !story_stub_battles());
        for(unsigned i = 0; i < TILE && !stone_guardian_fallen(); ++i) {
            game_update(BTN_DOWN);
            CHECK(encounter_run() == PLAY_CONTINUE);
        }
        CHECK(story_stub_battles() == 1 && stone_guardian_fallen());
    }
}

// The southern mine's start brings a party that can clear its three fights without a rest: past the
// guardian, in the veteran's gear a level on, with supplies to heal between the fights.
static void mine_debug_start() {
    game_new();
    game.gold = 99;
    game.set_flag(FLAG_MINE_SHORTCUT);
    story_stub_reset(BATTLE_VICTORY);
    line_count = 0;
    unsigned const told = notices;
    debug_start_alone(DEBUG_START_SOUTHERN_MINE);
    update_visible_world(0, false);
    PartyMember const& traveler = game.party.members[0];
    CHECK(game.area == AREA_SOUTHERN_MINE && player_terrain_clear(game.player.x, game.player.y));
    CHECK(save_valid() && story_cutscene_due() == CUTSCENE_NONE && !story_locked_menu_items());
    CHECK(game.party.count == 2 && traveler.level == 5 && traveler.hp == party_max_hp(traveler) &&
          traveler.ap == party_max_ap(traveler));
    CHECK(traveler.movement_class == MOVEMENT_CHARGE && traveler.attack_class == ATTACK_REACH &&
          party_movement_perk_rank(traveler) + party_attack_perk_rank(traveler) ==
              traveler.level / 2);
    CHECK(equipment_get(traveler, SLOT_WEAPON) == ITEM_HUNTERS_BLADE &&
          equipment_get(traveler, SLOT_ARMOR) == ITEM_LEATHER_JERKIN &&
          equipment_get(traveler, SLOT_RELIC) == ITEM_MOON_SHARD);
    // Garrick is along at level 5 in the things no quest hands out, so that the fights are won.
    PartyMember const& garrick = game.party.members[1];
    CHECK(garrick.id == NPC_GARRICK && garrick.level == 5 && !garrick.experience &&
          party_attack_perk_rank(garrick) == 2 && garrick.hp == party_max_hp(garrick) &&
          garrick.ap == party_max_ap(garrick) && party_progress_valid(garrick));
    CHECK(equipment_get(garrick, SLOT_WEAPON) == ITEM_CLEAVER_AXE &&
          equipment_get(garrick, SLOT_ARMOR) == ITEM_GUARDIAN_CREST &&
          equipment_get(garrick, SLOT_RELIC) == ITEM_BALANCED_HOURGLASS);
    // Enough to heal between the fights, and the world the quests left: the guardian fallen, the
    // mine untouched and Brenna's request not yet made.
    CHECK(supply_count(game.supplies, SUPPLY_POTION) >= 4 &&
          supply_count(game.supplies, SUPPLY_ELIXIR) && supply_count(game.supplies, SUPPLY_REVIVE));
    CHECK(game.get_flag(FLAG_STONE_GUARDIAN_DEFEATED) && !mine_cleared() &&
          !game.get_flag(FLAG_MINE_QUEST_STARTED));
    // Whatever came before is gone.
    CHECK(game.gold != 99 && !game.get_flag(FLAG_MINE_SHORTCUT));
    quiet_frames(5);
    CHECK(!line_count && notices == told && game.area == AREA_SOUTHERN_MINE);
    walk_out(BTN_DOWN);
    quiet_frames(5);
    CHECK(!line_count);
}

// Every start past the stone guardian brings the party that wins the fights with ease: the level 5
// traveler, and Garrick at level 5 in the things that no quest hands out
// (src/logic/debug_start.cpp). The party is the same for all of them, and a recruit of a quest that
// follows still has a place.
static void veteran_party_starts() {
    for(DEBUG_START_POINT point :
        {DEBUG_START_SOUTHERN_MINE, DEBUG_START_ABBEY, DEBUG_START_MOON_ROAD,
         DEBUG_START_COLD_IRON_OFFER, DEBUG_START_READER_ODILE, DEBUG_START_RUBBINGS_OFFER,
         DEBUG_START_FORD_OFFER, DEBUG_START_BRIAR_OFFER, DEBUG_START_BELL_OFFER,
         DEBUG_START_CHAINS_OFFER, DEBUG_START_ISOLDE_OFFER, DEBUG_START_FALLEN_EDDA,
         DEBUG_START_KNIGHT_OFFER, DEBUG_START_HOUR_BAKERY, DEBUG_START_SHIP_OFFER,
         DEBUG_START_ROSE_DOOR, DEBUG_START_ROSE_GREEN, DEBUG_START_BERTRAM_INN,
         DEBUG_START_BERTRAM_BEAST}) {
        game_new();
        debug_start(point);
        CHECK(game.party.count == 2 && save_valid() && companion_records_valid());
        PartyMember const& traveler = game.party.members[0];
        PartyMember const& garrick = game.party.members[1];
        CHECK(traveler.level == 5 && equipment_get(traveler, SLOT_WEAPON) == ITEM_HUNTERS_BLADE &&
              equipment_get(traveler, SLOT_ARMOR) == ITEM_LEATHER_JERKIN &&
              equipment_get(traveler, SLOT_RELIC) == ITEM_MOON_SHARD);
        CHECK(garrick.id == NPC_GARRICK && garrick.level == 5 && party_progress_valid(garrick) &&
              equipment_get(garrick, SLOT_WEAPON) == ITEM_CLEAVER_AXE &&
              equipment_get(garrick, SLOT_ARMOR) == ITEM_GUARDIAN_CREST &&
              equipment_get(garrick, SLOT_RELIC) == ITEM_BALANCED_HOURGLASS);
        CHECK(garrick.hp == party_max_hp(garrick) && garrick.ap == party_max_ap(garrick));
        // A third and a fourth member can still be hired.
        CHECK(party_add(party_new_member(NPC_CUTHBERT, MOVEMENT_GLIDE, ATTACK_DRAIN)) &&
              party_add(party_new_member(NPC_TESSA, MOVEMENT_LEAP, ATTACK_REND)) &&
              game.party.count == PARTY_CAPACITY);
    }
}

// The slimes in the seal chamber stay on the floor around the ring, and each crystal's stance is
// crossed by them for part of the cycle, so that no stance is a place to wait.
static void seal_projections() {
    using namespace positions;
    constexpr TilePos STANCES[] = {{AREA_SEAL_CHAMBER, SealWest.x + 1, SealWest.y},
                                   {AREA_SEAL_CHAMBER, SealNorth.x, SealNorth.y + 1},
                                   {AREA_SEAL_CHAMBER, SealEast.x - 1, SealEast.y}};
    unsigned crossed[3] = {};
    for(unsigned tick = 0; tick < 256; ++tick)
        for(uint8_t lane = 0; lane < seal::PROJECTIONS; ++lane) {
            Actor slime = seal::projection((uint8_t)tick, lane);
            CHECK(slime.x >= 2 * TILE && slime.x <= 8 * TILE);
            CHECK(slime.y >= TILE && slime.y <= 7 * TILE);
            for(unsigned i = 0; i < 3; ++i) {
                unsigned dx = STANCES[i].x * TILE + FOOT_CENTER_X - slime.x - 2;
                unsigned dy = STANCES[i].y * TILE + FOOT_CENTER_Y - slime.y - 2;
                crossed[i] += dx < 12 && dy < 12;
            }
        }
    for(unsigned i = 0; i < 3; ++i)
        CHECK(crossed[i] >= 256 * 18 / 100 && crossed[i] <= 256 * 55 / 100);
}

// The armory start is the village start with every piece of equipment owned, the twelve worn by
// the party included.
static void midway_armory_start() {
    story_stub_reset(BATTLE_VICTORY);
    game_new();
    debug_start(DEBUG_START_MIDWAY_ARMORY);
    CHECK(save_valid() && companion_records_valid());
    CHECK(game.party.count == PARTY_CAPACITY);
    uint8_t worn = 0;
    for(uint8_t item = 0; item < ITEM_DEFINED_COUNT; ++item) {
        CHECK(equipment_owned((ITEM_ID)item));
        worn += equipment_wearer((ITEM_ID)item) != PARTY_CAPACITY;
    }
    CHECK(worn == 3 * PARTY_CAPACITY);
}

// The starts around the map, midway through the main story (src/logic/debug_start.cpp): the
// same full party of four at the top level in twelve distinct pieces, the countryside open, and a
// place on open ground that no creature reaches in the first seconds.
static void midway_starts() {
    using namespace positions;

    struct Start {
        DEBUG_START_POINT point;
        TilePos at;
    };

    auto below = [](TilePos at) { return TilePos{at.area, at.x, (uint8_t)(at.y + 1)}; };
    Start const STARTS[] = {
        {DEBUG_START_MIDWAY_VILLAGE, below(AldenDoor)},
        {DEBUG_START_MIDWAY_NORTH_MEADOW, MidwayNorthMeadow},
        {DEBUG_START_MIDWAY_WEST_MEADOW, MidwayWestMeadow},
        {DEBUG_START_MIDWAY_TOWER, below(WatchtowerDoor)},
        {DEBUG_START_MIDWAY_QUARRY, below(QuarryHoist)},
        {DEBUG_START_MIDWAY_ABBEY, AbbeyCourt},
        {DEBUG_START_MIDWAY_STONEHAVEN, below(StonehavenGateSign)},
        {DEBUG_START_MIDWAY_SOUTH_ROAD, MidwaySouthRoad},
        {DEBUG_START_MIDWAY_RIDGE, MidwayRidge},
        {DEBUG_START_MIDWAY_LAKE, MidwayLake},
        {DEBUG_START_MIDWAY_PLATEAU, MidwayPlateau},
        {DEBUG_START_MIDWAY_VENLOR_ROAD, MidwayVenlorRoad},
        {DEBUG_START_MIDWAY_KEEP_LAWN, MidwayKeepLawn},
        {DEBUG_START_MIDWAY_HEADLAND, MidwayHeadland},
    };
    static_assert(DEBUG_START_MIDWAY_HEADLAND - DEBUG_START_MIDWAY_VILLAGE + 1 ==
                  sizeof(STARTS) / sizeof(*STARTS));

    constexpr NPC_ID IDS[PARTY_CAPACITY] = {NPC_ALDEN, NPC_GARRICK, NPC_MATTHIAS, NPC_TAMSIN};
    for(Start const& start : STARTS) {
        story_stub_reset(BATTLE_VICTORY);
        game_new();
        debug_start(start.point);
        update_visible_world(0, false);
        CHECK(save_valid() && companion_records_valid());
        CHECK(game.area == start.at.area && game.player.x == start.at.x * TILE &&
              game.player.y == start.at.y * TILE &&
              player_terrain_clear(game.player.x, game.player.y));

        // The story is half told: the bridge is built and the seal is next, and the hollow
        // mountain, the crossing and Venlor are all ahead.
        CHECK(game.get_flag(FLAG_TROUBLE_REPORTED) && game.get_flag(FLAG_STONE_GUARDIAN_DEFEATED) &&
              game.get_flag(FLAG_BRIDGE_BUILT) && game.get_flag(FLAG_SEAL_MAP_READ));
        CHECK(!game.get_flag(FLAG_MINE_STAIR) && !game.get_flag(FLAG_VENLOR_KEY) &&
              !game.get_flag(FLAG_GIANT_DEFEATED));
        CHECK(game.selected_quest == QUEST_FIFTH_SEAL);

        // Four at the top level, with the perks that it pays for, in gear that nobody shares.
        CHECK(game.party.count == PARTY_CAPACITY);
        for(uint8_t i = 0; i < PARTY_CAPACITY; ++i) {
            PartyMember const& member = game.party.members[i];
            CHECK(member.id == IDS[i] && member.level == PARTY_MAX_LEVEL && !member.experience);
            CHECK(i == 0 ||
                  !npc_find(member.id)); // A member of the party is not also standing about.
            CHECK(party_progress_valid(member) && !party_unspent_perks(member));
            CHECK(party_movement_perk_rank(member) == 2 && party_attack_perk_rank(member) == 3);
            CHECK(member.hp == party_max_hp(member) && member.ap == party_max_ap(member));
            CHECK(party_max_hp(member) >= 16 + 2 * (i < 3));
            for(EQUIPMENT_SLOT slot : {SLOT_WEAPON, SLOT_ARMOR, SLOT_RELIC}) {
                ITEM_ID const item = equipment_get(member, slot);
                CHECK(item != ITEM_NONE && equipment_wearer(item) == i);
            }
        }
        CHECK(game.gold >= 500 && game.supplies.quantity[SUPPLY_POTION] >= 10);

        // Nothing is on the traveler's heels: the first seconds pass without a fight.
        for(unsigned i = 0; i < 150; ++i) {
            frame();
            CHECK(!encounter_pending());
        }
        CHECK(game.area == start.at.area && save_valid());
    }
}

// The starts that try a piece which the world does not give out yet: the midway party with the
// piece on Alden, and a battle that begins with the first frame of the world.
static void item_trial_starts() {
    using namespace positions;

    struct Trial {
        DEBUG_START_POINT point;
        EQUIPMENT_SLOT slot;
        ITEM_ID item;
    };

    Trial const TRIALS[] = {
        {DEBUG_START_HEROS_COAT, SLOT_ARMOR, ITEM_HEROS_COAT},
        {DEBUG_START_SHOWMANS_HAT, SLOT_RELIC, ITEM_SHOWMANS_HAT},
        {DEBUG_START_BURGLARS_CLOAK, SLOT_ARMOR, ITEM_BURGLARS_CLOAK},
    };
    for(Trial const& trial : TRIALS) {
        story_stub_reset(BATTLE_VICTORY);
        game_new();
        debug_start(trial.point);
        update_visible_world(0, false);
        CHECK(save_valid() && companion_records_valid());
        CHECK(game.party.count == PARTY_CAPACITY &&
              player_terrain_clear(game.player.x, game.player.y));
        PartyMember const& alden = game.party.members[0];
        CHECK(equipment_get(alden, trial.slot) == trial.item && equipment_wearer(trial.item) == 0);
        CHECK(alden.hp == (trial.point == DEBUG_START_HEROS_COAT ? 2 : party_max_hp(alden)));

        CHECK(encounter_pending() && !story_stub_battles());
        unsigned const logged = story_stub_count();
        CHECK(encounter_run() == PLAY_CONTINUE && story_stub_battles() == 1);
        CHECK(story_stub_event(logged).encounter == &BATTLE_SOUTH_BANK_GARGOYLES);
        CHECK(save_valid());
    }
}

// The debug starts keep Garrick's three things from the unsourced list (src/logic/debug_start.cpp),
// and the three quests of the gatehouse and the coast are their sources, so a test of the gifts
// takes them back first.
static void forget_garrick_things() {
    for(EQUIPMENT_SLOT slot : {SLOT_WEAPON, SLOT_ARMOR, SLOT_RELIC})
        equipment_unequip(1, slot);
    for(ITEM_ID item : {ITEM_CLEAVER_AXE, ITEM_GUARDIAN_CREST, ITEM_BALANCED_HOURGLASS})
        game.clear_flag(equipment_flag(item));
}

// A start of the three quests that the giant's fall opens, with its party and everything before.
static void begin_after_the_giant(DEBUG_START_POINT point, uint8_t area) {
    story_stub_reset(BATTLE_VICTORY);
    game_new();
    debug_start(point);
    rumors_over();
    quest_restore();
    update_visible_world(0, false);
    frame();
    CHECK(save_valid() && game.area == area && game.get_flag(FLAG_GIANT_DEFEATED));
    CHECK(game.party.count == 2 && companion_records_valid());
    line_count = 0;
}

// A start of a long quest, in its place and with a save that holds. Where nobody can save, the
// boards of §7.22 keep bodies in the pool that no save would accept.
static void begin_start(DEBUG_START_POINT point, uint8_t area) {
    story_stub_reset(BATTLE_VICTORY);
    game_new();
    debug_start(point);
    update_visible_world(0, false);
    frame();
    CHECK((save_valid() || !scene_allows_saving()) && game.area == area &&
          player_terrain_clear(game.player.x, game.player.y));
    CHECK(story_cutscene_due() == CUTSCENE_NONE && !encounter_pending());
    line_count = 0;
}

// Plays the fight that a scene leads to, and checks which it is.
static void scene_fight(BattleEncounter const* encounter) {
    unsigned const fought = story_stub_battles(), logged = story_stub_count();
    CHECK(encounter_pending());
    update_visible_world(0, false);
    CHECK(!game.get_flag(FLAG_CUTSCENE_PENDING) && story_cutscene_due() == CUTSCENE_NONE);
    CHECK(encounter_run() == PLAY_CONTINUE && story_stub_battles() == fought + 1);
    CHECK(story_stub_event(logged).encounter == encounter && !encounter_pending());
}

// The Vanishing Act: many ways to hear of it, places that stand shut until the silk rose is found,
// a trail whose middle two steps come in either order, and a showman beaten before the whole town.
static void vanishing_act() {
    using namespace positions;
    namespace words = dialog::vanishing_act;
    static_assert(enemy_defeated_flag_at(ROSE_FIELD_SPAWN) == FLAG_ROSE_FIELD_CLEAR &&
                  enemy_defeated_flag_at(ROSE_BRIDGE_SPAWN) == FLAG_ROSE_BRIDGE_CLEAR &&
                  enemy_defeated_flag_at(ROSE_HALL_SPAWN) == FLAG_ROSE_HALL_CLEAR &&
                  enemy_defeated_flag_at(ROSE_FINALE_SPAWN) == FLAG_ROSE_FINALE_CLEAR);
    TilePos marker{};

    // In a new game the showman's places stand shut, and the village keeps its news of the weaver
    // until the bridge is open. Nothing else waits on the story.
    story_stub_reset(BATTLE_VICTORY);
    game_new();
    line_count = 0;
    for(NPC_ID id : {NPC_MAREN, NPC_ELIZA})
        rose_rumor(id);
    CHECK(!line_count && quest_status(QUEST_VANISHING_ACT) == QUEST_NOT_STARTED);
    game.set_flag(FLAG_TROUBLE_REPORTED);
    rose_rumor(NPC_MAREN);
    CHECK(spoke(words::maren) && game.get_flag(FLAG_ROSE_STARTED));
    line_count = 0;
    rose_rumor(NPC_MAREN);
    rose_rumor(NPC_ELIZA);
    CHECK(!line_count);

    // Long before the giant, the trail can be found and followed to its end.
    story_stub_reset(BATTLE_VICTORY);
    game_new();
    debug_start(DEBUG_START_BELL_OFFER);
    CHECK(!game.get_flag(FLAG_GIANT_DEFEATED) && save_valid());
    look_at(OldFoldEntrance);
    CHECK(line_count == 1 && said(0, NPC_NONE, words::fold_door()) && game.area == AREA_OUTDOOR);
    CHECK(cached_tile(OldFoldEntrance) == TILE_CELLAR_HATCH);
    look_at(HallOfCabinetsEntrance);
    CHECK(line_count == 1 && said(0, NPC_NONE, words::hall_shut()));
    stand(beside(LoomStool, 0, 1), NORTH);
    quiet_frames(3);
    CHECK(cached_tile(LoomStool) == TILE_LOOM_STOOL && story_cutscene_due() == CUTSCENE_NONE);
    CHECK(quest_status(QUEST_VANISHING_ACT) == QUEST_NOT_STARTED);
    look_at(WeaverDoor);
    take_notices();
    CHECK(spoke(words::door) && game.area == AREA_STONEHAVEN_INTERIORS);
    CHECK(play_due_scene() == CUTSCENE_ROSE_HOUSE && save_valid());
    for(uint16_t flag = FLAG_ROSE_FIELD_CLEAR; flag <= FLAG_ROSE_REPORTED; ++flag)
        game.set_flag((FLAG)flag);
    CHECK(save_valid() && !game.get_flag(FLAG_GIANT_DEFEATED));

    // Everyone who knows something starts the quest, and each leads to her door.
    struct Rumor {
        NPC_ID id;
        void (*beat)();
    };

    static constexpr Rumor RUMORS[] = {
        {NPC_GRETA, words::greta}, {NPC_DUNN, words::dunn},
        {NPC_PELL, words::pell},   {NPC_HESPER, words::hesper},
        {NPC_IVEN, words::iven},   {NPC_ELIZA, words::eliza},
        {NPC_MAREN, words::maren}, {NPC_SIMEON, words::simeon},
        {NPC_TESSA, words::tessa}, {NPC_LOWEN, words::lowen},
        {NPC_PIERS, words::piers}, {NPC_HOODED_FIGURE, words::malrec},
    };
    for(Rumor const& rumor : RUMORS) {
        begin_start(DEBUG_START_ROSE_DOOR, AREA_OUTDOOR);
        CHECK(quest_status(QUEST_VANISHING_ACT) == QUEST_NOT_STARTED);
        rose_rumor(rumor.id);
        CHECK(spoke(rumor.beat));
        take_notices();
        CHECK(quest_status(QUEST_VANISHING_ACT) == QUEST_ACTIVE &&
              last_started == QUEST_VANISHING_ACT && save_valid());
        CHECK(quest_map_marker(AREA_OUTDOOR, marker) && marker == WeaverDoor);
        // The silence ends when the house has been seen.
        game.set_flag(FLAG_ROSE_HOUSE);
        line_count = 0;
        rose_rumor(rumor.id);
        CHECK(!line_count);
    }
    // So do the notice at Town Hall and the things that Pettifer's trades have left about.
    begin_start(DEBUG_START_ROSE_DOOR, AREA_OUTDOOR);
    rose_rumor(NPC_NONE);
    CHECK(said(0, NPC_NONE, words::notice()) && game.get_flag(FLAG_ROSE_STARTED));
    begin_start(DEBUG_START_ROSE_DOOR, AREA_OUTDOOR);
    look_at(LoomStool);
    CHECK(said(0, NPC_NONE, words::stool()) && game.get_flag(FLAG_ROSE_STARTED));
    CHECK(cached_tile(LoomStool) == TILE_LOOM_STOOL);
    begin_start(DEBUG_START_ROSE_DOOR, AREA_OUTDOOR);
    look_at(RoseBridgeFigure);
    CHECK(said(0, NPC_NONE, words::bridge_figure_quiet()) && game.get_flag(FLAG_ROSE_STARTED));

    // Hearing of it opens nothing. The field is only a field, and the cabinets stay shut.
    stand(RoseFieldRegion.tile_at(2, 2));
    quiet_frames(3);
    CHECK(!game.get_flag(FLAG_CUTSCENE_PENDING) && story_cutscene_due() == CUTSCENE_NONE);
    look_at(OldFoldEntrance);
    CHECK(said(0, NPC_NONE, words::fold_door()) && game.area == AREA_OUTDOOR);
    look_at(HallOfCabinetsEntrance);
    CHECK(said(0, NPC_NONE, words::hall_shut()) && game.area == AREA_OUTDOOR);
    CHECK(!npc_find(enemy_id(ROSE_BRIDGE_SPAWN)));

    // The door, with nobody asked first: broken in, it starts the quest and the scene inside, and
    // the traveler comes away with the silk rose.
    begin_start(DEBUG_START_ROSE_DOOR, AREA_OUTDOOR);
    game_update(0, BTN_A);
    take_notices();
    CHECK(spoke(words::door) && game.area == AREA_STONEHAVEN_INTERIORS);
    CHECK(game.player_is_in_region(WeaverRoomsRegion) && game.get_flag(FLAG_ROSE_STARTED));
    CHECK(story_cutscene_due() == CUTSCENE_ROSE_HOUSE && !game.get_flag(FLAG_ROSE_HOUSE));
    line_count = 0;
    CHECK(play_due_scene() == CUTSCENE_ROSE_HOUSE && game.get_flag(FLAG_ROSE_HOUSE));
    CHECK(line_count == 1 && said(0, NPC_NONE, words::silk_rose()) && save_valid());
    CHECK(story_cutscene_due() == CUTSCENE_NONE);
    look_at(WeaverLoom);
    CHECK(line_count == 1 && said(0, NPC_NONE, words::scarecrow()));
    look_at(WeaverBasket);
    CHECK(line_count == 1 && said(0, NPC_NONE, words::basket()));
    CHECK(cached_tile(WeaverDoorWreck) == HOUSE_TILE_DEBRIS);
    CHECK(quest_map_marker(AREA_OUTDOOR, marker) && marker == LoomStool);

    // The field: the scene, the wolves, and the bell.
    begin_start(DEBUG_START_ROSE_FIELD, AREA_OUTDOOR);
    CHECK(!strcmp(quest_objective(QUEST_VANISHING_ACT), words::objective_field()));
    for(unsigned i = 0; i < 16 * TILE && !game.get_flag(FLAG_CUTSCENE_PENDING); ++i)
        game_update(BTN_RIGHT);
    CHECK(play_due_scene() == CUTSCENE_ROSE_FIELD);
    line_count = 0;
    scene_fight(&BATTLE_ROSE_FIELD);
    CHECK(!line_count && game.get_flag(FLAG_ROSE_FIELD_CLEAR) && save_valid());
    quiet_frames(5);
    CHECK(story_cutscene_due() == CUTSCENE_NONE && !line_count);
    CHECK(quest_map_marker(AREA_OUTDOOR, marker) && marker == OldFoldEntrance);

    // The rose opens the fold's cabinet, and its poster plays the old act once.
    stand(beside(OldFoldEntrance, 0, 1), NORTH);
    frame();
    CHECK(cached_tile(OldFoldEntrance) == TILE_HOLE_LADDER);
    for(unsigned i = 0; i < 8 * TILE && game.area == AREA_OUTDOOR; ++i)
        game_update(BTN_UP);
    CHECK(game.area == AREA_OLD_FOLD && !scene_allows_saving());
    look_at(OldFoldRules);
    CHECK(line_count == 1 && said(0, NPC_NONE, words::old_fold_rules()));
    press_from(beside(FoldPoster, 0, 1), NORTH);
    CHECK(line_count == 1 && said(0, NPC_NONE, words::poster()));
    line_count = 0;
    CHECK(play_due_scene() == CUTSCENE_ROSE_ACT && line_count == 1 &&
          said(0, NPC_NONE, words::poster_back()));
    CHECK(game.get_flag(FLAG_ROSE_FOLD) && save_valid());
    press_from(beside(FoldPoster, 0, 1), NORTH);
    CHECK(line_count == 2 && said(1, NPC_NONE, words::poster_back()) &&
          !game.get_flag(FLAG_CUTSCENE_PENDING));

    // The islets come after it or before it, and the guard by the bridge after both.
    for(bool fold_first : {true, false}) {
        begin_start(fold_first ? DEBUG_START_ROSE_RIVER : DEBUG_START_OLD_FOLD,
                    fold_first ? AREA_OUTDOOR : AREA_OLD_FOLD);
        CHECK(game.get_flag(FLAG_ROSE_FOLD) == fold_first);
        press_from(beside(RiverNote, -1, 0), EAST);
        CHECK(said(0, NPC_NONE, words::river_note()) && line_count == 1);
        CHECK(game.get_flag(FLAG_ROSE_RIVER) && save_valid());
        CHECK(rose_trail_read() == fold_first);
        CHECK(quest_map_marker(AREA_OUTDOOR, marker) &&
              marker == (fold_first ? RoseBridgeGuard : OldFoldEntrance));
    }
    begin_start(DEBUG_START_ROSE_BRIDGE, AREA_OUTDOOR);
    look_at(RoseBridgeFigure);
    CHECK(line_count == 1 && said(0, NPC_NONE, words::bridge_figure()));
    CHECK(npc_find(enemy_id(ROSE_BRIDGE_SPAWN)));
    line_count = 0;
    encounter_contact(enemy_id(ROSE_BRIDGE_SPAWN));
    scene_fight(&BATTLE_ROSE_BRIDGE);
    CHECK(line_count == 1 && said(0, NPC_NONE, words::brass_rose()) &&
          game.get_flag(FLAG_ROSE_BRIDGE_CLEAR) && save_valid());
    CHECK(quest_map_marker(AREA_OUTDOOR, marker) && marker == HallOfCabinetsEntrance);

    // The hall opens to the brass rose. The creature holds the way to the second board, and Agnes
    // waits beyond it.
    stand(beside(HallOfCabinetsEntrance, 0, 1), NORTH);
    frame();
    for(unsigned i = 0; i < 8 * TILE && game.area == AREA_OUTDOOR; ++i)
        game_update(BTN_UP);
    CHECK(game.area == AREA_HALL_OF_CABINETS && !scene_allows_saving());
    game.set_flag(FLAG_ROSE_HALL_ONE);
    stand(beside(HallCreature, -2, 0));
    frame();
    CHECK(cached_tile(HallPortcullis) != DUNGEON_TILE_ARCHWAY);
    encounter_contact(enemy_id(ROSE_HALL_SPAWN));
    scene_fight(&BATTLE_ROSE_HALL);
    stand(beside(HallCreature, -2, 0));
    frame();
    CHECK(game.get_flag(FLAG_ROSE_HALL_CLEAR) &&
          cached_tile(HallPortcullis) == DUNGEON_TILE_ARCHWAY);
    game.set_flag(FLAG_ROSE_HALL_TWO);
    look_at(HallWayOut);
    CHECK(game.area == AREA_HALL_OF_CABINETS);
    game.clear_flag(FLAG_CUTSCENE_PENDING);
    stand(beside(HallAgnes, -2, 0), EAST);
    frame();
    CHECK(play_due_scene() == CUTSCENE_ROSE_AGNES && game.get_flag(FLAG_ROSE_AGNES) &&
          save_valid());
    CHECK(story_cutscene_due() == CUTSCENE_NONE);
    frame();
    CHECK(cached_tile(HallAgnes) == DUNGEON_TILE_TRADE_SCARECROW_A);
    CHECK(cached_tile(HallWayOut) == DUNGEON_TILE_DUNGEON_DOOR_OPEN);
    stand(beside(HallWayOut, 0, 1), NORTH);
    for(unsigned i = 0; i < 4 * TILE && game.area == AREA_HALL_OF_CABINETS; ++i)
        game_update(BTN_UP);
    CHECK(game.area == AREA_OUTDOOR && !line_count);

    // The green: the scene, the showman's fight, and what follows it at once. The hat is Alden's.
    begin_start(DEBUG_START_ROSE_GREEN, AREA_OUTDOOR);
    CHECK(quest_map_marker(AREA_OUTDOOR, marker) && marker == FairGreenStage);
    game.clear_flag(equipment_flag(ITEM_SHOWMANS_HAT));
    stand(beside(FairGreenStage, 0, 1), NORTH);
    frame();
    CHECK(play_due_scene() == CUTSCENE_ROSE_FINALE);
    scene_fight(&BATTLE_ROSE_FINALE);
    CHECK(game.get_flag(FLAG_ROSE_FINALE_CLEAR) && story_cutscene_due() == CUTSCENE_ROSE_AFTER);
    // A traveler who loads between the two sees the end when they come back to the green.
    game.clear_flag(FLAG_CUTSCENE_PENDING);
    reload();
    frame();
    CHECK(story_cutscene_due() == CUTSCENE_ROSE_AFTER);
    uint16_t const gold = game.gold;
    line_count = 0;
    CHECK(play_due_scene() == CUTSCENE_ROSE_AFTER);
    CHECK(line_count == 1 && said(0, NPC_NONE, words::showmans_hat()));
    take_notices();
    CHECK(equipment_owned(ITEM_SHOWMANS_HAT) && game.gold == gold + 60 && save_valid() &&
          quest_status(QUEST_VANISHING_ACT) == QUEST_COMPLETED &&
          last_completed == QUEST_VANISHING_ACT && last_experience == 40 && last_gold == 60);
    update_visible_world(0, false);
    quiet_frames(10);
    CHECK(story_cutscene_due() == CUTSCENE_NONE && !line_count);

    // Agnes is at her loom again, on her own stool, and Pettifer is behind bars.
    stand(beside(AgnesAtLoom, 1, 1));
    quiet_frames(20);
    CHECK(npc_find(NPC_AGNES) && cached_tile(WeaverLoom) == HOUSE_TILE_STOOL &&
          cached_tile(WeaverDoorWreck) != HOUSE_TILE_DEBRIS);
    talk(NPC_AGNES);
    CHECK(spoke(words::home, words::home_rose));
    look_at(LoomStool);
    CHECK(!line_count);
    look_at(PettiferBars);
    CHECK(line_count && npc_find(NPC_PETTIFER));
}

// A quest that points at a spot indoors points at the way there from outdoors as well, whatever
// point of the story each start sets out.
static void markers_lead_indoors() {
    for(unsigned i = 1; i <= DEBUG_START_BURGLARS_CLOAK; ++i) {
        story_stub_reset(BATTLE_VICTORY);
        game_new();
        debug_start((DEBUG_START_POINT)i);
        for(unsigned id = 1; id < QUEST_ID_LIMIT; ++id) {
            TilePos out;
            if(quest_status((QUEST_ID)id) != QUEST_ACTIVE ||
               quest_marker((QUEST_ID)id, AREA_OUTDOOR, out))
                continue;
            for(unsigned area = 1; area <= NUM_AREAS; ++area)
                if(quest_marker((QUEST_ID)id, (uint8_t)area, out)) {
                    fprintf(stderr, "start %u quest %u area %u (%u, %u)\n", i, id, area, out.x,
                            out.y);
                    CHECK(!"a marker indoors has none outdoors");
                }
        }
    }
}

// The Unbeatable Sir Bertram: many ways to hear of him, three sites in any order, a thread to the
// fourth, and the same story told again at the end.
static void unbeatable() {
    using namespace positions;
    namespace words = dialog::unbeatable;
    static_assert(enemy_defeated_flag_at(BERTRAM_TARN_SPAWN) == FLAG_BERTRAM_TARN_CLEAR &&
                  enemy_defeated_flag_at(BERTRAM_TOR_SPAWN) == FLAG_BERTRAM_TOR_CLEAR &&
                  enemy_defeated_flag_at(BERTRAM_CRAG_SPAWN) == FLAG_BERTRAM_CRAG_CLEAR &&
                  enemy_defeated_flag_at(BERTRAM_STRAND_SPAWN) == FLAG_BERTRAM_STRAND_CLEAR);
    TilePos marker{};

    // Each way to hear of him leads to the inn. Bram keeps it until he lets the traveler go.
    story_stub_reset(BATTLE_VICTORY);
    game_new();
    line_count = 0;
    bertram_rumor(NPC_BRAM);
    CHECK(!line_count && quest_status(QUEST_UNBEATABLE) == QUEST_NOT_STARTED);

    struct Rumor {
        NPC_ID id;
        void (*beat)();
    };

    static constexpr Rumor RUMORS[] = {
        {NPC_LINUS, words::linus}, {NPC_BRAM, words::bram}, {NPC_DUNN, words::dunn}};
    for(Rumor const& rumor : RUMORS) {
        begin_start(DEBUG_START_BERTRAM_INN, AREA_STONEHAVEN_INTERIORS);
        line_count = 0;
        bertram_rumor(rumor.id);
        CHECK(spoke(rumor.beat));
        take_notices();
        CHECK(last_started == QUEST_UNBEATABLE && save_valid());
        CHECK(quest_map_marker(AREA_STONEHAVEN_INTERIORS, marker) && marker == BertramTable);
        CHECK(quest_map_marker(AREA_OUTDOOR, marker) && marker == StonehavenInnDoor);
        line_count = 0;
        bertram_rumor(rumor.id);
        CHECK(!line_count);
    }
    for(TilePos ballad : {TilePos{StonehavenBallad}, TilePos{VillageBallad}}) {
        begin_start(DEBUG_START_BERTRAM_INN, AREA_STONEHAVEN_INTERIORS);
        look_at(ballad);
        CHECK(line_count == 5 && said(0, NPC_NONE, words::ballad_title()) &&
              said(4, NPC_NONE, words::ballad_torn()));
        take_notices();
        CHECK(last_started == QUEST_UNBEATABLE);
    }

    struct Plaque {
        TilePos at, entrance;
        char const* before;
        char const* after;
        uint8_t area;
    };

    Plaque const PLAQUES[] = {
        {TarnPlaque, TarnCaveEntrance, words::plaque_tarn(), words::plaque_tarn_after(),
         AREA_TARN_CAVE},
        {TorPlaque, TorCaveEntrance, words::plaque_tor(), words::plaque_tor_after(), AREA_TOR_CAVE},
        {CragPlaque, CragCaveEntrance, words::plaque_crag(), words::plaque_crag_after(),
         AREA_CRAG_CAVE},
    };
    for(Plaque const& plaque : PLAQUES) {
        begin_start(DEBUG_START_BERTRAM_INN, AREA_STONEHAVEN_INTERIORS);
        // The cave stands open with nobody asked, and nobody is in it.
        stand(beside(plaque.entrance, 0, 1), NORTH);
        for(unsigned i = 0; i < 4 * TILE && game.area == AREA_OUTDOOR; ++i)
            game_update(BTN_UP);
        CHECK(game.area == plaque.area && !scene_allows_saving());
        CHECK(quest_status(QUEST_UNBEATABLE) == QUEST_NOT_STARTED);
        look_at(plaque.at);
        CHECK(line_count == 1 && said(0, NPC_NONE, plaque.before));
        take_notices();
        CHECK(last_started == QUEST_UNBEATABLE);
        for(uint16_t flag = FLAG_BERTRAM_STARTED; flag <= FLAG_BERTRAM_REPORTED; ++flag)
            game.set_flag((FLAG)flag);
        look_at(plaque.at);
        CHECK(line_count == 1 && said(0, NPC_NONE, plaque.after));
    }

    // At the inn, with nobody asked first: his story, and then he is gone.
    begin_start(DEBUG_START_BERTRAM_INN, AREA_STONEHAVEN_INTERIORS);
    CHECK(at_site(NPC_BERTRAM, BertramTable) && !npc_find(NPC_LINNET));
    talk(NPC_BERTRAM);
    CHECK(play_due_scene() == CUTSCENE_BERTRAM_TALE);
    take_notices();
    CHECK(last_started == QUEST_UNBEATABLE && game.get_flag(FLAG_BERTRAM_HIRED) && save_valid());
    CHECK(story_cutscene_due() == CUTSCENE_NONE);
    // The scene leaves the traveler below the counter, where the table is out of sight.
    stand(beside(BertramTable, -6, 2), NORTH);
    quiet_frames(5);
    CHECK(!npc_find(NPC_BERTRAM));
    CHECK(quest_map_marker(AREA_OUTDOOR, marker) && marker == TarnCaveEntrance);
    look_at(BertramBasket);
    CHECK(!line_count && cached_tile(BertramBasket) == HOUSE_TILE_STOOL);

    // The three sites in an order of the traveler's own: a fight, its scene, and the way back.
    struct Site {
        DEBUG_START_POINT start;
        TilePos creatures, way_on;
        FLAG open, clear;
        uint8_t spawn;
        BattleEncounter const* battle;
    };

    static constexpr Site SITES[] = {
        {DEBUG_START_BERTRAM_CRAG, CragSpiders, CragBoardRegion.tile_at(7, 0),
         FLAG_BERTRAM_CRAG_OPEN, FLAG_BERTRAM_CRAG_CLEAR, BERTRAM_CRAG_SPAWN, &BATTLE_BERTRAM_CRAG},
        {DEBUG_START_BERTRAM_TARN, TarnSlimes, TarnBoardRegion.tile_at(3, 0),
         FLAG_BERTRAM_TARN_OPEN, FLAG_BERTRAM_TARN_CLEAR, BERTRAM_TARN_SPAWN, &BATTLE_BERTRAM_TARN},
        {DEBUG_START_BERTRAM_TOR, TorBrute, TorBoardRegion.tile_at(5, 0), FLAG_BERTRAM_TOR_OPEN,
         FLAG_BERTRAM_TOR_CLEAR, BERTRAM_TOR_SPAWN, &BATTLE_BERTRAM_TOR},
    };
    for(Site const& site : SITES) {
        CHECK(!bertram_gear_found());
        stand(beside(site.creatures, 0, 1), NORTH);
        frame();
        CHECK(!npc_find(enemy_id(site.spawn)));
        // They are there before the traveler comes up from the board far enough to see them.
        stand(site.way_on, NORTH);
        game.set_flag(site.open);
        for(unsigned i = 0; i < 2 * TILE && !npc_find(enemy_id(site.spawn)); ++i)
            game_update(BTN_UP);
        CHECK(npc_find(enemy_id(site.spawn)));
        encounter_contact(enemy_id(site.spawn));
        scene_fight(site.battle);
        CHECK(game.get_flag(site.clear) && play_due_scene() == CUTSCENE_BERTRAM_FALL);
        CHECK(save_valid() && story_cutscene_due() == CUTSCENE_NONE);
        CHECK(!strcmp(quest_objective(QUEST_UNBEATABLE),
                      !game.get_flag(FLAG_BERTRAM_TARN_CLEAR)  ? words::objective_tarn()
                      : !game.get_flag(FLAG_BERTRAM_TOR_CLEAR) ? words::objective_tor()
                                                               : words::objective_room()));
    }

    // His room, with a basket in it and nobody else. Greta knows which room.
    CHECK(quest_map_marker(AREA_OUTDOOR, marker) && marker == StonehavenInnDoor);
    line_count = 0;
    bertram_greta_talk();
    CHECK(spoke(words::greta_waiting));
    stand(beside(BertramTable, 0, 1), NORTH);
    frame();
    CHECK(!npc_find(NPC_BERTRAM));
    look_at(BertramBasket);
    CHECK(line_count == 1 && said(0, NPC_NONE, words::basket()) &&
          cached_tile(BertramBasket) == HOUSE_TILE_WOOL_BASKET);
    CHECK(game.get_flag(FLAG_BERTRAM_THREAD) && save_valid());

    // The marker runs along the thread, piece by piece, and every piece comes into view soon after
    // the one before it.
    static constexpr TilePos THREAD[] = {
        ThreadInn,       ThreadWestStreet, ThreadWestCorner,  ThreadCastleCorner, ThreadCastleWall,
        ThreadVeteran,   ThreadHesper,     ThreadNorthStreet, ThreadChandler,     ThreadGate,
        ThreadFence,     ThreadMeadow,     ThreadOrchard,     ThreadSouthRoad,    ThreadLake,
        ThreadBridge,    ThreadNorthBank,  ThreadRidge,       ThreadRoad,         ThreadBend,
        ThreadRiverside, ThreadCoast,      ThreadShore,       StrandCaveEntrance};
    CHECK(quest_map_marker(AREA_OUTDOOR, marker) && marker == ThreadInn);
    for(unsigned i = 0; i + 1 < std::size(THREAD); ++i) {
        stand(THREAD[i], NORTH);
        frame();
        CHECK(cached_tile(THREAD[i]) == TILE_THREAD);
        CHECK(quest_map_marker(AREA_OUTDOOR, marker) && marker == THREAD[i + 1]);
        CHECK(std::abs(THREAD[i + 1].x - THREAD[i].x) <= 6 &&
              std::abs(THREAD[i + 1].y - THREAD[i].y) <= 5);
    }
    stand(beside(StonehavenInnDoor, 0, 1), NORTH);
    CHECK(quest_map_marker(AREA_OUTDOOR, marker) && marker == ThreadWestStreet);

    // Linnet at the end of it.
    begin_start(DEBUG_START_BERTRAM_SHORE, AREA_OUTDOOR);
    for(unsigned i = 0; i < 8 * TILE && !game.get_flag(FLAG_CUTSCENE_PENDING); ++i)
        game_update(BTN_DOWN);
    CHECK(play_due_scene() == CUTSCENE_BERTRAM_LUNCH && game.get_flag(FLAG_BERTRAM_LINNET) &&
          save_valid());
    stand(beside(ThreadCoast, 0, 1), NORTH);
    frame();
    CHECK(cached_tile(ThreadCoast) != TILE_THREAD);

    // The den plays its scene and its fight, and the end of it follows at once.
    begin_start(DEBUG_START_BERTRAM_BEAST, AREA_STRAND_CAVE);
    CHECK(quest_map_marker(AREA_STRAND_CAVE, marker) && marker == StrandStage);
    for(unsigned i = 0; i < 8 * TILE && !game.get_flag(FLAG_CUTSCENE_PENDING); ++i)
        game_update(BTN_UP);
    CHECK(play_due_scene() == CUTSCENE_BERTRAM_VERSE);
    line_count = 0;
    scene_fight(&BATTLE_BERTRAM_STRAND);
    CHECK(game.get_flag(FLAG_BERTRAM_STRAND_CLEAR) && play_due_scene() == CUTSCENE_BERTRAM_STORY &&
          !line_count);
    CHECK(story_cutscene_due() == CUTSCENE_NONE);
    look_at(StrandPlaque);
    CHECK(line_count == 1 && said(0, NPC_NONE, words::plaque_beast_after()));
    CHECK(quest_map_marker(AREA_OUTDOOR, marker) && marker == StonehavenInnDoor);

    // The true version, and the coat.
    begin_start(DEBUG_START_BERTRAM_TRUTH, AREA_STONEHAVEN_INTERIORS);
    game.clear_flag(equipment_flag(ITEM_HEROS_COAT));
    CHECK(at_site(NPC_BERTRAM, BertramTable) && at_site(NPC_LINNET, LinnetTable));
    talk(NPC_LINNET);
    uint16_t const gold = game.gold;
    line_count = 0;
    CHECK(play_due_scene() == CUTSCENE_BERTRAM_TRUTH);
    CHECK(line_count == 1 && said(0, NPC_NONE, words::heros_coat()));
    take_notices();
    CHECK(equipment_owned(ITEM_HEROS_COAT) && game.gold == gold + 60 && save_valid() &&
          quest_status(QUEST_UNBEATABLE) == QUEST_COMPLETED && last_completed == QUEST_UNBEATABLE &&
          last_experience == 40 && last_gold == 60);
    update_visible_world(0, false);
    talk(NPC_BERTRAM);
    CHECK(spoke(words::table_bertram) && story_cutscene_due() == CUTSCENE_NONE);
    talk(NPC_LINNET);
    CHECK(spoke(words::table_linnet));
    look_at(StonehavenBallad);
    CHECK(line_count == 5 && said(4, NPC_NONE, words::ballad_last()));
    look_at(BertramBasket);
    CHECK(line_count == 1 && said(0, NPC_NONE, words::basket_after()));
}

// The Backward Burglar: many ways to hear of the visit to Voss, two stores in either order, a watch
// that lets the burglar walk by twice, tea with her, and the last store with its owner behind the
// traveler.
static void backward_burglar() {
    using namespace positions;
    namespace words = dialog::backward_burglar;
    static_assert(enemy_defeated_flag_at(BURGLAR_MILL_SPAWN) == FLAG_BURGLAR_MILL_CLEAR &&
                  enemy_defeated_flag_at(BURGLAR_LAKE_SPAWN) == FLAG_BURGLAR_LAKE_CLEAR &&
                  enemy_defeated_flag_at(BURGLAR_ROAD_SPAWN) == FLAG_BURGLAR_ROAD_CLEAR &&
                  enemy_defeated_flag_at(BURGLAR_QUARRY_SPAWN) == FLAG_BURGLAR_QUARRY_CLEAR &&
                  enemy_defeated_flag_at(BURGLAR_OSBERT_SPAWN) == FLAG_BURGLAR_OSBERT_CLEAR);
    TilePos marker{};
    auto marked = [&](TilePos place) {
        return quest_map_marker(place.area, marker) && marker == place;
    };

    // Each way to hear of him leads to Voss. Greta complains about her mop first.
    struct Rumor {
        NPC_ID id;
        void (*beat)();
    };

    static constexpr Rumor RUMORS[] = {
        {NPC_GRETA, words::greta}, {NPC_PELL, words::pell}, {NPC_LOWEN, words::lowen}};
    for(Rumor const& rumor : RUMORS) {
        begin_start(DEBUG_START_BURGLAR_BOOT, AREA_STONEHAVEN_INTERIORS);
        game.clear_flag(FLAG_VOSS_MET);
        if(rumor.id == NPC_GRETA) {
            burglar_rumor(rumor.id);
            CHECK(!line_count && quest_status(QUEST_BACKWARD_BURGLAR) == QUEST_NOT_STARTED);
            game.set_flag(FLAG_BERTRAM_STARTED);
        }
        burglar_rumor(rumor.id);
        CHECK(spoke(rumor.beat));
        take_notices();
        CHECK(last_started == QUEST_BACKWARD_BURGLAR && save_valid());
        CHECK(marked(BurglarKey) && marked(VeteranDoor));
        line_count = 0;
        burglar_rumor(NPC_PELL);
        CHECK(!line_count);
    }
    begin_start(DEBUG_START_BURGLAR_BOOT, AREA_STONEHAVEN_INTERIORS);
    stand(beside(OsbertSquare, 0, 1), NORTH);
    frame();
    talk(NPC_OSBERT);
    CHECK(spoke(words::osbert_ask) && game.get_flag(FLAG_BURGLAR_HEARD));
    talk(NPC_OSBERT);
    CHECK(spoke(words::osbert_waiting));

    // A store's door, found first, sends the traveler to Osbert, and neither it nor the houses in
    // town open.
    for(TilePos door : {TilePos{MillHatch}, TilePos{LakeStoreDoor}, TilePos{QuarryStoreDoor}}) {
        begin_start(DEBUG_START_BURGLAR_BOOT, AREA_STONEHAVEN_INTERIORS);
        look_at(door);
        CHECK(line_count == 1 && said(0, NPC_NONE, words::door_shut()) &&
              game.area == AREA_OUTDOOR);
        take_notices();
        CHECK(last_started == QUEST_BACKWARD_BURGLAR && marked(OsbertSquare));
        look_at(WidowDoor);
        CHECK(line_count == 1 && said(0, NPC_NONE, words::door_nobody()));
        look_at(GranaryDoor);
        CHECK(line_count == 1 && said(0, NPC_NONE, words::door_granary()));
    }

    // Voss has met the traveler, and shows the boot with nobody asked. The key lies on his floor.
    begin_start(DEBUG_START_BURGLAR_BOOT, AREA_STONEHAVEN_INTERIORS);
    talk(NPC_VOSS);
    CHECK(spoke(words::voss_boot));
    CHECK(play_due_scene() == CUTSCENE_BURGLAR_VISIT && story_cutscene_due() == CUTSCENE_NONE);
    take_notices();
    CHECK(last_started == QUEST_BACKWARD_BURGLAR && marked(BurglarKey) && save_valid());
    CHECK(quest_summary(QUEST_BACKWARD_BURGLAR) == words::summary_key());
    stand(beside(BurglarKey, 0, 0), NORTH);
    frame();
    CHECK(cached_tile(BurglarKey) != HOUSE_TILE_BRASS_KEY || game.get_flag(FLAG_BURGLAR_KEY));
    CHECK(game.get_flag(FLAG_BURGLAR_KEY) && marked(MillHatch));

    // The journal keeps to what he has been shown. Lowen's bell is in it once Lowen has told of it,
    // and the lake once the bell, the mill's tally, or its own door has.
    auto journal = [](char const PROGMEM* summary, char const PROGMEM* objective) {
        return quest_summary(QUEST_BACKWARD_BURGLAR) == summary &&
               quest_objective(QUEST_BACKWARD_BURGLAR) == objective && save_valid();
    };
    CHECK(journal(words::summary_stores(), words::objective_mill()));
    burglar_rumor(NPC_LOWEN);
    CHECK(journal(words::summary_both(), words::objective_mill()));
    game.set_flag(FLAG_BURGLAR_MILL_OPEN);
    CHECK(journal(words::summary_tally(), words::objective_tally()) && marked(MillHatch) &&
          marked(MillTally));
    // The fight says nothing of the store, and the writing on its wall does.
    game.set_flag(FLAG_BURGLAR_MILL_CLEAR);
    CHECK(journal(words::summary_tally(), words::objective_tally()) && marked(MillTally));
    look_at(MillTally);
    CHECK(line_count == 1 && said(0, NPC_NONE, words::tally_mill()));
    CHECK(journal(words::summary_lake(), words::objective_lake()) && marked(LakeStoreDoor));
    // The arrow leads out of the mill's store on the way to the next.
    CHECK(quest_exploration_marker(marker) && marker == MillCellarExit);
    game.set_flag(FLAG_BURGLAR_LAKE_OPEN);
    CHECK(journal(words::summary_lake(), words::objective_lake_tally()) && marked(LakeTally));
    game.set_flag(FLAG_BURGLAR_LAKE_TALLY);
    game.clear_flag(FLAG_BURGLAR_TALLY);
    game.clear_flag(FLAG_BURGLAR_MILL_CLEAR);
    game.clear_flag(FLAG_BURGLAR_MILL_OPEN);
    CHECK(journal(words::summary_mill(), words::objective_mill()));

    // With him along, the scene plays as they come in.
    begin_start(DEBUG_START_BURGLAR_BOOT, AREA_STONEHAVEN_INTERIORS);
    game.set_flag(enemy_defeated_flag_at(VOSS_DUEL_SPAWN));
    CHECK(party_recruit(NPC_VOSS));
    stand(beside(VossQuarters, 0, 1), NORTH);
    frame();
    CHECK(play_due_scene() == CUTSCENE_BURGLAR_VISIT);

    // The lake before the mill, and Bess at both. The brass key does not turn at the quarry.
    begin_start(DEBUG_START_BURGLAR_MILL, AREA_MILL_CELLAR);
    look_at(QuarryStoreDoor);
    CHECK(line_count == 1 && said(0, NPC_NONE, words::door_quarry_key()));

    // What eats in a store goes for the traveler who comes in, and catches one who stands still.
    struct Store {
        TilePos door, goal, tally;
        FLAG open, clear, read;
        uint8_t spawn, area;
        BattleEncounter const* battle;
    };

    auto goal = [](TileRegion region, uint8_t board) {
        uint8_t const cell = lock_board::BOARDS[board].goal;
        return region.tile_at(cell & 15, cell >> 4);
    };
    Store const STORES[] = {
        {LakeStoreDoor, goal(LakeBoardRegion, lock_board::BOARD_LAKE), LakeTally,
         FLAG_BURGLAR_LAKE_OPEN, FLAG_BURGLAR_LAKE_CLEAR, FLAG_BURGLAR_LAKE_TALLY,
         BURGLAR_LAKE_SPAWN, AREA_LAKE_STORE, &BATTLE_BURGLAR_LAKE},
        {MillHatch, goal(MillBoardRegion, lock_board::BOARD_MILL), MillTally,
         FLAG_BURGLAR_MILL_OPEN, FLAG_BURGLAR_MILL_CLEAR, FLAG_BURGLAR_TALLY, BURGLAR_MILL_SPAWN,
         AREA_MILL_CELLAR, &BATTLE_BURGLAR_MILL},
        {QuarryStoreDoor, goal(QuarryBoardRegion, lock_board::BOARD_QUARRY), NO_LOCATION,
         FLAG_BURGLAR_QUARRY_OPEN, FLAG_BURGLAR_QUARRY_CLEAR, FLAG_COUNT, BURGLAR_QUARRY_SPAWN,
         AREA_QUARRY_STORE, &BATTLE_BURGLAR_QUARRY},
    };
    auto walk_in = [&](Store const& store) {
        world_enter(store.goal.area, (uint16_t)(store.goal.x * TILE),
                    (uint16_t)((store.goal.y + 1) * TILE), NORTH);
        update_visible_world(0, false);
        frame();
        CHECK(!npc_find(enemy_id(store.spawn)));
        for(unsigned i = 0; i < 2 * TILE; ++i)
            game_update(BTN_UP);
        CHECK(game.get_flag(store.open));
        // On through the archway, and then into the room.
        for(unsigned i = 0; i < 8 * TILE && !npc_find(enemy_id(store.spawn)); ++i)
            game_update(i < 2 * TILE ? BTN_UP : BTN_LEFT);
        if(!npc_find(enemy_id(store.spawn)))
            fprintf(stderr, "area %u: nothing came, traveler at %u, %u, camera %d, %d\n",
                    store.area, game.player.x, game.player.y, camera.x, camera.y);
        CHECK(npc_find(enemy_id(store.spawn)));
    };
    for(Store const& store : STORES) {
        if(store.area == AREA_QUARRY_STORE)
            game.set_flag(FLAG_BURGLAR_KITCHEN);
        look_at(store.door);
        CHECK(game.area == store.area && !scene_allows_saving());
        walk_in(store);
        for(unsigned i = 0; i < 900 && !encounter_pending(); ++i)
            frame();
        CHECK(encounter_pending());
        scene_fight(store.battle);
        CHECK(game.get_flag(store.clear) && story_cutscene_due() == CUTSCENE_NONE);
        if(store.read != FLAG_COUNT) {
            CHECK(!burglar_stores_found());
            look_at(store.tally);
            CHECK(game.get_flag(store.read));
        }
    }
    game.clear_flag(FLAG_BURGLAR_KITCHEN);
    game.clear_flag(FLAG_BURGLAR_QUARRY_OPEN);
    game.clear_flag(FLAG_BURGLAR_QUARRY_CLEAR);

    // One who runs reads the wall first, and need not fight at all.
    game.clear_flag(FLAG_BURGLAR_MILL_OPEN);
    game.clear_flag(FLAG_BURGLAR_MILL_CLEAR);
    game.clear_flag(FLAG_BURGLAR_TALLY);
    look_at(MillHatch);
    walk_in(STORES[1]);
    for(unsigned i = 0;
        i < 12 * TILE && !encounter_pending() &&
        (game.player.y > (MillTally.y + 1) * TILE || game.player.x != MillTally.x * TILE);
        ++i)
        game_update(game.player.y > (MillTally.y + 1) * TILE ? BTN_UP
                    : game.player.x < MillTally.x * TILE     ? BTN_RIGHT
                                                             : BTN_LEFT);
    game_update(BTN_UP);
    CHECK(!encounter_pending() && npc_find(enemy_id(BURGLAR_MILL_SPAWN)));
    line_count = 0;
    game_update(0, BTN_A);
    CHECK(line_count == 1 && said(0, NPC_NONE, words::tally_mill()));
    CHECK(burglar_stores_found() && !game.get_flag(FLAG_BURGLAR_MILL_CLEAR) && save_valid());
    CHECK(marked(IvenOffice) && marked(TollkeeperDoor));

    // The watch, the walk by, and the handcart.
    stand(beside(IvenOffice, 0, 1), NORTH);
    frame();
    talk(NPC_IVEN);
    CHECK(spoke(words::iven_plan) && marked(StakeoutSpot) && save_valid());
    stand(beside(StakeoutSpot, 3, 1), WEST);
    quiet_frames(5);
    CHECK(at_site(NPC_IVEN, IvenWatch) && at_site(NPC_VOSS, VossWatch));
    stand(StakeoutSpot, NORTH);
    frame();
    CHECK(play_due_scene() == CUTSCENE_BURGLAR_WATCH && marked(BessCart) && save_valid());
    stand(beside(BessCart, 4, 0), WEST);
    frame();
    CHECK(at_site(NPC_BESS, BessCart) && cached_tile(Handcart) == TILE_HANDCART);
    for(unsigned i = 0; i < 8 * TILE && !game.get_flag(FLAG_CUTSCENE_PENDING); ++i)
        game_update(BTN_LEFT);
    CHECK(play_due_scene() == CUTSCENE_BURGLAR_DINNER);
    scene_fight(&BATTLE_BURGLAR_ROAD);
    CHECK(game.get_flag(FLAG_BURGLAR_ROAD_CLEAR) && play_due_scene() == CUTSCENE_BURGLAR_CART);
    CHECK(marked(BessKitchen) && marked(WidowDoor) && story_cutscene_due() == CUTSCENE_NONE);

    // Tea, and the quarry's key. The ledger can be read whatever else is in the store.
    begin_start(DEBUG_START_BURGLAR_KITCHEN, AREA_STONEHAVEN_INTERIORS);
    CHECK(at_site(NPC_BESS, BessKitchen));
    // A save from before the lake's tally was kept has only the plan, and she does not wait at the
    // lake for it.
    game.clear_flag(FLAG_BURGLAR_LAKE_TALLY);
    CHECK(npc_location(NPC_BESS) == BessKitchen && save_valid());
    game.set_flag(FLAG_BURGLAR_LAKE_TALLY);
    talk(NPC_BESS);
    CHECK(spoke(words::bess_kitchen) && marked(QuarryStoreDoor) && save_valid());
    talk(NPC_BESS);
    CHECK(spoke(words::bess_quarry));
    look_at(QuarryStoreDoor);
    CHECK(game.area == AREA_QUARRY_STORE);
    game.set_flag(FLAG_BURGLAR_QUARRY_OPEN);
    look_at(QuarryLedger);
    CHECK(line_count == 1 && said(0, NPC_NONE, words::ledger()));
    CHECK(play_due_scene() == CUTSCENE_BURGLAR_FLOOD && marked(BessGranary) && save_valid());

    // The third sack, and the way under it.
    begin_start(DEBUG_START_BURGLAR_GRANARY, AREA_STONEHAVEN_INTERIORS);
    CHECK(at_site(NPC_BESS, BessGranary));
    talk(NPC_BESS);
    CHECK(spoke(words::bess_granary) && !game.get_flag(FLAG_BURGLAR_SACK));
    look_at(GranaryTrapdoor);
    CHECK(game.area == AREA_STONEHAVEN_INTERIORS && marked(GranaryTrapdoor));
    frame();
    CHECK(cached_tile(GranaryTrapdoor) == HOUSE_TILE_WREN_TRAPDOOR);
    for(unsigned i = 0; i < 2 * TILE && game.area == AREA_STONEHAVEN_INTERIORS; ++i)
        game_update(BTN_UP);
    CHECK(game.area == AREA_GRANARY_VAULT && !scene_allows_saving());

    // Osbert is right behind, and the end of his fight follows at once.
    begin_start(DEBUG_START_BURGLAR_OSBERT, AREA_GRANARY_VAULT);
    for(unsigned i = 0; i < 6 * TILE && !game.get_flag(FLAG_CUTSCENE_PENDING); ++i)
        game_update(BTN_UP);
    CHECK(play_due_scene() == CUTSCENE_BURGLAR_PAID);
    line_count = 0;
    scene_fight(&BATTLE_BURGLAR_OSBERT);
    CHECK(BATTLE_BURGLAR_OSBERT.ambush && game.get_flag(FLAG_BURGLAR_OSBERT_CLEAR) &&
          play_due_scene() == CUTSCENE_BURGLAR_CAUGHT && !line_count);
    CHECK(story_cutscene_due() == CUTSCENE_NONE && marked(OsbertSquare));

    // Everybody has everything back, and the cloak is on nobody's list.
    begin_start(DEBUG_START_BURGLAR_ROUNDS, AREA_OUTDOOR);
    game.clear_flag(equipment_flag(ITEM_BURGLARS_CLOAK));
    CHECK(at_site(NPC_BESS, OsbertSquare));
    game.clear_flag(FLAG_BURGLAR_LAKE_TALLY);
    CHECK(npc_location(NPC_BESS) == OsbertSquare && save_valid());
    game.set_flag(FLAG_BURGLAR_LAKE_TALLY);
    talk(NPC_BESS);
    CHECK(spoke(words::bess_square));
    uint16_t const gold = game.gold;
    line_count = 0;
    CHECK(play_due_scene() == CUTSCENE_BURGLAR_ROUNDS);
    CHECK(line_count == 1 && said(0, NPC_NONE, words::burglars_cloak()));
    take_notices();
    CHECK(equipment_owned(ITEM_BURGLARS_CLOAK) && game.gold == gold + 60 && save_valid() &&
          quest_status(QUEST_BACKWARD_BURGLAR) == QUEST_COMPLETED &&
          last_completed == QUEST_BACKWARD_BURGLAR && last_experience == 40 && last_gold == 60);
    CHECK(story_cutscene_due() == CUTSCENE_NONE);
    stand(beside(BessGranary, 0, 1), NORTH);
    frame();
    talk(NPC_BESS);
    CHECK(spoke(words::bess_after));
    look_at(OsbertBars);
    CHECK(spoke(words::osbert_cell) && npc_find(NPC_OSBERT));
}

// The Black Knight: Maud asks in the gate hall, the armor's stand answers a challenge with a scene
// and a bout, and the bout may be lost and fought again. The armor's sword is on its stand when it
// falls, and Maud's thanks come with the guard's crest and an offer to travel.
static void black_knight() {
    using namespace positions;
    static_assert(enemy_defeated_flag_at(KNIGHT_SPAWN) == FLAG_KNIGHT_CLEAR);
    static_assert(GatehouseRoomsRegion.origin.area == AREA_STONEHAVEN_INTERIORS);
    TilePos marker{};

    // The closed door first: before the giant is down, the gatehouse only answers.
    story_stub_reset(BATTLE_VICTORY);
    game_new();
    debug_start(DEBUG_START_BELL_OFFER);
    CHECK(!game.get_flag(FLAG_GIANT_DEFEATED));
    stand(beside(GatehouseDoor, 0, 1), NORTH);
    look_at(GatehouseDoor);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::signs::gatehouse_closed()));

    begin_after_the_giant(DEBUG_START_KNIGHT_OFFER, AREA_STONEHAVEN_INTERIORS);
    forget_garrick_things();
    CHECK(game.player_is_in_region(GatehouseRoomsRegion));
    CHECK(at_site(NPC_MAUD, MaudPost) && !npc_find(NPC_DARA));
    CHECK(game.player_is_on_tile(beside(MaudPost, -1, 0)) && game.player.facing == EAST);
    CHECK(story_cutscene_due() == CUTSCENE_NONE);

    // The armor is only armor until the quest is taken, and nothing in the armory is for the
    // taking.
    look_at(ArmorStand);
    CHECK(spoke(dialog::black_knight::stand_plain));
    CHECK(cached_tile(ArmorStand) == HOUSE_TILE_ARMOR_STAND);
    CHECK(!game.get_flag(FLAG_CUTSCENE_PENDING));
    look_at(ArmoryRack);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::finds::armory_rack_wait()));
    look_at(ArmoryCrate);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::finds::lost_crate_wait()));
    look_at(GateYardRack);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::finds::yard_rack_wait()));
    CHECK(!equipment_owned(ITEM_VANGUARD_LANCE) && !equipment_owned(ITEM_TURNSHOE) &&
          !equipment_owned(ITEM_SPARRING_MACE));

    // A refusal costs nothing, and the same ask comes again.
    answer_yes = false;
    for(unsigned i = 0; i < 2; ++i) {
        talk(NPC_MAUD);
        CHECK(spoke(dialog::black_knight::greeting, dialog::black_knight::shield,
                    dialog::black_knight::ask, dialog::black_knight::decline));
        CHECK(quest_status(QUEST_BLACK_KNIGHT) == QUEST_NOT_STARTED && save_valid());
    }
    CHECK(!party_recruit(NPC_MAUD) && game.party.count == 2);
    answer_yes = true;
    talk(NPC_MAUD);
    CHECK(spoke(dialog::black_knight::greeting, dialog::black_knight::shield,
                dialog::black_knight::ask, dialog::black_knight::accept));
    CHECK(quest_status(QUEST_BLACK_KNIGHT) == QUEST_ACTIVE &&
          quest_selected() == QUEST_BLACK_KNIGHT && last_started == QUEST_BLACK_KNIGHT &&
          game.get_flag(FLAG_KNIGHT_STARTED));
    CHECK(!strcmp(quest_objective(QUEST_BLACK_KNIGHT), dialog::black_knight::objective_armory()));
    CHECK(quest_map_marker(AREA_OUTDOOR, marker) && marker == GatehouseDoor);
    CHECK(quest_exploration_marker(marker) && marker == ArmorStand);

    // Scrolling the opening summary must reach its end, past byte 255.
    QuestJournal quests;
    JournalView view{quests};
    auto summary = quest_summary(QUEST_BLACK_KNIGHT);
    auto width = [](char const*, uint16_t from, uint16_t to) { return 3 * (to - from); };
    view.line_count = journal_wrap(summary, width, view.starts, JOURNAL_SUMMARY_LINES);
    CHECK(view.starts[view.line_count] == strlen(summary));

    talk(NPC_MAUD);
    CHECK(spoke(dialog::black_knight::waiting) && save_valid());

    // A no to the armor leaves everything as it was; a yes runs the scene that begins the bout.
    answer_yes = false;
    look_at(ArmorStand);
    CHECK(spoke(dialog::black_knight::challenge, dialog::black_knight::challenge_no));
    CHECK(!game.get_flag(FLAG_CUTSCENE_PENDING) && story_cutscene_due() == CUTSCENE_NONE);
    answer_yes = true;
    look_at(ArmorStand);
    CHECK(spoke(dialog::black_knight::challenge));
    CHECK(game.get_flag(FLAG_CUTSCENE_PENDING) && story_cutscene_due() == CUTSCENE_KNIGHT);

    // The bout is lost: the party stands as it was, Maud says so, and the challenge stands.
    story_stub_set_result(BATTLE_DEFEAT);
    unsigned fought = story_stub_battles(), logged = story_stub_count();
    CHECK(play_due_scene() == CUTSCENE_KNIGHT && !game.get_flag(FLAG_CUTSCENE_PENDING));
    CHECK(encounter_pending());
    update_visible_world(0, false);
    line_count = 0;
    CHECK(encounter_run() == PLAY_CONTINUE && story_stub_battles() == fought + 1);
    CHECK(story_stub_event(logged).kind == STORY_EVENT_BATTLE &&
          story_stub_event(logged).encounter == &BATTLE_KNIGHT);
    CHECK(spoke(dialog::black_knight::lost));
    CHECK(!game.get_flag(FLAG_KNIGHT_CLEAR) && !game.get_flag(FLAG_CUTSCENE_PENDING) &&
          !encounter_pending() && save_valid());
    CHECK(cached_tile(ArmorStand) == HOUSE_TILE_ARMOR_STAND);
    CHECK(game.party.members[0].hp == party_max_hp(game.party.members[0]));

    // Again, and won: the scene of the armor's end follows the fight, the flag is the defeat bit,
    // and nothing is paid until Maud has been told.
    story_stub_set_result(BATTLE_VICTORY);
    look_at(ArmorStand);
    CHECK(game.get_flag(FLAG_CUTSCENE_PENDING) && story_cutscene_due() == CUTSCENE_KNIGHT);
    uint16_t const gold = game.gold;
    uint8_t const experience = game.party.members[0].experience;
    CHECK(play_due_scene() == CUTSCENE_KNIGHT);
    update_visible_world(0, false);
    fought = story_stub_battles();
    CHECK(encounter_run() == PLAY_CONTINUE && story_stub_battles() == fought + 1);
    CHECK(game.get_flag(FLAG_KNIGHT_CLEAR) && !encounter_pending());
    CHECK(game.get_flag(FLAG_CUTSCENE_PENDING) && story_cutscene_due() == CUTSCENE_KNIGHT_DOWN);
    CHECK(play_due_scene() == CUTSCENE_KNIGHT_DOWN && !game.get_flag(FLAG_CUTSCENE_PENDING));
    update_visible_world(0, false);
    frame();
    CHECK(story_cutscene_due() == CUTSCENE_NONE && game.gold == gold &&
          game.party.members[0].experience == experience);
    CHECK(quest_status(QUEST_BLACK_KNIGHT) == QUEST_ACTIVE && !game.get_flag(FLAG_KNIGHT_REPORTED));
    CHECK(!strcmp(quest_objective(QUEST_BLACK_KNIGHT), dialog::black_knight::objective_report()));
    CHECK(quest_exploration_marker(marker) && marker == MaudPost);
    reload();
    CHECK(game.get_flag(FLAG_KNIGHT_CLEAR) && save_valid());
    CHECK(cached_tile(ArmorStand) == HOUSE_TILE_WALL_STONE);

    // The stand gives up the sword once; the rack and the crate open; the yard's rack waits for the
    // relief.
    look_at(ArmorStand);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::finds::armor_blade_found()));
    CHECK(equipment_owned(ITEM_DUELISTS_RAPIER));
    look_at(ArmorStand);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::finds::armor_blade_empty()));
    look_at(ArmoryRack);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::finds::armory_rack_found()));
    CHECK(equipment_owned(ITEM_VANGUARD_LANCE));
    look_at(ArmoryCrate);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::finds::lost_crate_found()));
    CHECK(equipment_owned(ITEM_TURNSHOE));
    look_at(ArmoryRack);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::finds::armory_rack_empty()));
    look_at(GateYardRack);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::finds::yard_rack_wait()) &&
          !equipment_owned(ITEM_SPARRING_MACE));

    // Maud's thanks: the crest for the traveler whether or not she travels, the pay, and Dara at
    // the gate from that moment. A no leaves the offer standing.
    answer_yes = false;
    CHECK(!equipment_owned(ITEM_GUARDIAN_CREST));
    talk(NPC_MAUD);
    CHECK(spoke(
        dialog::black_knight::reward, dialog::black_knight::guardian_crest,
        dialog::black_knight::relief, dialog::black_knight::recruit_offer,
        dialog::black_knight::recruit_decline));
    CHECK(equipment_owned(ITEM_GUARDIAN_CREST) && game.get_flag(FLAG_KNIGHT_REPORTED) &&
          game.party.count == 2 && save_valid());
    CHECK(quest_status(QUEST_BLACK_KNIGHT) == QUEST_COMPLETED &&
          last_completed == QUEST_BLACK_KNIGHT && last_experience == 18 && last_gold == 12 &&
          game.gold == gold + 12);
    CHECK(quest_objective(QUEST_BLACK_KNIGHT) == nullptr);
    talk(NPC_MAUD);
    CHECK(spoke(dialog::black_knight::thanks, dialog::black_knight::recruit_offer,
                dialog::black_knight::recruit_decline));
    CHECK(game.gold == gold + 12);
    look_at(GateYardRack);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::finds::yard_rack_found()));
    CHECK(equipment_owned(ITEM_SPARRING_MACE));
    look_at(GateYardRack);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::finds::yard_rack_empty()));
    reload();
    stand(beside(DaraGate, 0, 1), NORTH);
    quiet_frames(60);
    // She paces the table, one tile each way.
    CHECK(npc_find(NPC_DARA) && npc_find(NPC_DARA)->actor.x == DaraGate.x * TILE &&
          abs((int)npc_find(NPC_DARA)->actor.y - DaraGate.y * TILE) <= TILE);
    talk(NPC_DARA);
    CHECK(spoke(dialog::black_knight::dara_gate));

    // Yes takes Maud on the road, a dismissal sends her home with what she earned, and a full
    // party hears where she is.
    answer_yes = true;
    stand(beside(MaudPost, -1, 0), EAST);
    quiet_frames(60);
    talk(NPC_MAUD);
    CHECK(spoke(dialog::black_knight::thanks, dialog::black_knight::recruit_offer,
                dialog::black_knight::recruit_join));
    CHECK(party_contains(NPC_MAUD) && story_stub_last_join() == NPC_MAUD && !npc_find(NPC_MAUD));
    {
        PartyMember const& maud = game.party.members[2];
        CHECK(maud.id == NPC_MAUD && maud.movement_class == MOVEMENT_STEP &&
              maud.attack_class == ATTACK_STRIKE && maud.hp == party_max_hp(maud));
        CHECK(companion_records_valid() && save_valid());
        reload();
        CHECK(party_contains(NPC_MAUD) && !npc_find(NPC_MAUD));
        party_gain_experience(game.party.members[2], 16);
        PartyMember const left = game.party.members[2];
        CHECK(party_dismiss(2) && game.party.count == 2 && !party_contains(NPC_MAUD));
        reload();
        stand(beside(MaudPost, -1, 0), EAST);
        quiet_frames(100);
        CHECK(at_site(NPC_MAUD, MaudPost));
        talk(NPC_MAUD);
        CHECK(spoke(dialog::black_knight::thanks, dialog::black_knight::recruit_offer,
                    dialog::black_knight::recruit_join));
        PartyMember const& back = game.party.members[2];
        CHECK(back.id == NPC_MAUD && back.level == left.level &&
              back.experience == left.experience && back.perk_ranks == left.perk_ranks &&
              companion_records_valid() && save_valid());
        CHECK(party_dismiss(2));
    }
    party_add(party_new_member(NPC_ELIZA, MOVEMENT_STEP, ATTACK_SHOOT));
    party_add(party_new_member(NPC_BRENNA, MOVEMENT_VAULT, ATTACK_IMPACT));
    CHECK(game.party.count == PARTY_CAPACITY);
    reload();
    stand(beside(MaudPost, -1, 0), EAST);
    quiet_frames(100);
    talk(NPC_MAUD);
    CHECK(spoke(dialog::black_knight::thanks, dialog::black_knight::recruit_full));
    CHECK(!party_contains(NPC_MAUD) && at_site(NPC_MAUD, MaudPost));

    // Maud announces the reward even when the debug party already has the crest.
    begin_after_the_giant(DEBUG_START_KNIGHT_REPORT, AREA_STONEHAVEN_INTERIORS);
    CHECK(game.get_flag(FLAG_KNIGHT_CLEAR) && quest_status(QUEST_BLACK_KNIGHT) == QUEST_ACTIVE);
    CHECK(equipment_get(game.party.members[1], SLOT_ARMOR) == ITEM_GUARDIAN_CREST);
    CHECK(story_cutscene_due() == CUTSCENE_NONE);
    answer_yes = false;
    talk(NPC_MAUD);
    CHECK(spoke(
        dialog::black_knight::reward, dialog::black_knight::guardian_crest,
        dialog::black_knight::relief, dialog::black_knight::recruit_offer,
        dialog::black_knight::recruit_decline));
    CHECK(equipment_owned(ITEM_GUARDIAN_CREST) &&
          equipment_get(game.party.members[1], SLOT_ARMOR) == ITEM_GUARDIAN_CREST);

    // The challenge start stands before the stand, with the quest taken.
    begin_after_the_giant(DEBUG_START_KNIGHT_STAND, AREA_STONEHAVEN_INTERIORS);
    CHECK(quest_status(QUEST_BLACK_KNIGHT) == QUEST_ACTIVE && !game.get_flag(FLAG_KNIGHT_CLEAR));
    CHECK(game.player_is_on_tile(beside(ArmorStand, 0, 1)) && game.player.facing == NORTH);
}

// The Stolen Hour: once the giant is down, Hesper's bakery is stopped in the middle of a word, the
// scene that follows the imp starts the quest and opens the clockmaker's door, and the hour comes
// back by the backward clock or by a fight. Both pay the same.
static void stolen_hour() {
    using namespace positions;
    constexpr TilePos CLOCKS = ClockWallRegion.tile_at(1, 0);
    static_assert(ClockmakerRoomsRegion.contains(CLOCKS));
    static_assert(enemy_defeated_flag_at(HOUR_SPAWN) == FLAG_HOUR_CLEAR);
    static_assert(BakerRoomsRegion.origin.area == AREA_STONEHAVEN_INTERIORS &&
                  ClockmakerRoomsRegion.origin.area == AREA_STONEHAVEN_INTERIORS);
    TilePos marker{};

    // Before the giant the bakery's door only answers, Hesper keeps the street, and the
    // clockmaker's door answers the same.
    story_stub_reset(BATTLE_VICTORY);
    game_new();
    debug_start(DEBUG_START_BELL_OFFER);
    CHECK(!game.get_flag(FLAG_GIANT_DEFEATED));
    look_at(BakerDoor);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::signs::baker_closed()));
    look_at(ClockmakerDoor);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::signs::clockmaker_closed()));
    stand(beside(HesperStreet, 0, 1), NORTH);
    quiet_frames(60);
    CHECK(at_site(NPC_HESPER, HesperStreet));
    talk(NPC_HESPER);
    CHECK(spoke(dialog::reader_of_marks::hesper) && !game.get_flag(FLAG_CUTSCENE_PENDING));

    // The bakery: the oven stands stopped, and Hesper stands at it.
    begin_after_the_giant(DEBUG_START_HOUR_BAKERY, AREA_STONEHAVEN_INTERIORS);
    forget_garrick_things();
    CHECK(game.player_is_in_region(BakerRoomsRegion) && at_site(NPC_HESPER, HesperBakery));
    CHECK(game.player_is_on_tile(beside(HesperBakery, 0, 1)) && game.player.facing == NORTH);
    CHECK(cached_tile(BakeryOven) == HOUSE_TILE_OVEN_STOPPED);
    CHECK(story_cutscene_due() == CUTSCENE_NONE &&
          quest_status(QUEST_STOLEN_HOUR) == QUEST_NOT_STARTED);
    look_at(BakeryOven);
    CHECK(spoke(dialog::stolen_hour::oven_stopped));
    // The clockmaker's door is shut until the imp has run.
    look_at(ClockmakerDoor);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::signs::clockmaker_closed()));
    stand(beside(HesperBakery, 0, 1), NORTH);
    talk(NPC_HESPER);
    CHECK(!line_count && game.get_flag(FLAG_CUTSCENE_PENDING) &&
          story_cutscene_due() == CUTSCENE_HOUR);
    CHECK(quest_status(QUEST_STOLEN_HOUR) == QUEST_NOT_STARTED);
    CHECK(play_due_scene() == CUTSCENE_HOUR && !game.get_flag(FLAG_CUTSCENE_PENDING));
    frame();
    CHECK(quest_status(QUEST_STOLEN_HOUR) == QUEST_ACTIVE &&
          quest_selected() == QUEST_STOLEN_HOUR && last_started == QUEST_STOLEN_HOUR &&
          game.get_flag(FLAG_HOUR_STARTED) && save_valid());
    CHECK(!strcmp(quest_objective(QUEST_STOLEN_HOUR), dialog::stolen_hour::objective_bench()));
    CHECK(quest_exploration_marker(marker) && marker == BakerExit);
    CHECK(quest_map_marker(AREA_OUTDOOR, marker) && marker == ClockmakerDoor);
    CHECK(quest_map_marker(AREA_STONEHAVEN_INTERIORS, marker) && marker == CorinBench);
    stand(beside(HesperBakery, 0, 1), NORTH);
    talk(NPC_HESPER);
    CHECK(spoke(dialog::stolen_hour::hesper_frozen) && !game.get_flag(FLAG_CUTSCENE_PENDING));

    // A veteran already has the glass. The key is still there, and the marker moves onto the
    // wall, even after leaving the room and reloading.
    CHECK(equipment_acquire(ITEM_BALANCED_HOURGLASS));
    look_at(CLOCKS);
    CHECK(spoke(dialog::stolen_hour::wall_locked) && !game.get_flag(FLAG_HOUR_KEY));
    CHECK(quest_exploration_marker(marker) && marker == CorinBench);
    look_at(CorinBench);
    CHECK(spoke(dialog::stolen_hour::key) && game.get_flag(FLAG_HOUR_KEY));
    CHECK(quest_exploration_marker(marker) && marker == CLOCKS);
    CHECK(!strcmp(quest_summary(QUEST_STOLEN_HOUR), dialog::stolen_hour::summary_key()));
    CHECK(!strcmp(quest_objective(QUEST_STOLEN_HOUR), dialog::stolen_hour::objective_clock()));
    reload();
    CHECK(quest_exploration_marker(marker) && marker == CLOCKS);
    CHECK(quest_map_marker(AREA_OUTDOOR, marker) && marker == ClockmakerDoor);
    stand(beside(CorinBank, 0, 1), NORTH);
    talk(NPC_CORIN);
    CHECK(spoke(dialog::stolen_hour::corin_hint));
    stand(beside(CLOCKS, 0, 1), NORTH);
    CHECK(quest_exploration_marker(marker) && marker == CLOCKS);

    // An older save with the hour already restored needs no key. The key alone needs the start.
    begin_after_the_giant(DEBUG_START_HOUR_REPORT, AREA_OUTDOOR);
    game.clear_flag(FLAG_HOUR_KEY);
    reload();
    CHECK(game.get_flag(FLAG_HOUR_CLEAR) && quest_status(QUEST_STOLEN_HOUR) == QUEST_ACTIVE);
    CHECK(!strcmp(quest_objective(QUEST_STOLEN_HOUR), dialog::stolen_hour::objective_report()));
    game.clear_flag(FLAG_HOUR_CLEAR);
    game.clear_flag(FLAG_HOUR_STARTED);
    quest_deselect();
    game.set_flag(FLAG_HOUR_KEY);
    CHECK(!save_valid());
    game.clear_flag(FLAG_HOUR_KEY);
    talk(NPC_CORIN);
    CHECK(spoke(dialog::stolen_hour::corin_locked));
    game.set_flag(FLAG_HOUR_STARTED);
    talk(NPC_CORIN);
    CHECK(spoke(dialog::stolen_hour::corin_waiting));
    CHECK(!game.get_flag(FLAG_HOUR_REPORTED) && save_valid());

    // The clock wall. A wrong clock costs nothing, and a cancel leaves it as it was.
    begin_after_the_giant(DEBUG_START_HOUR_CLOCKS, AREA_STONEHAVEN_INTERIORS);
    forget_garrick_things();
    CHECK(game.player_is_in_region(ClockmakerRoomsRegion));
    CHECK(quest_status(QUEST_STOLEN_HOUR) == QUEST_ACTIVE && !game.get_flag(FLAG_HOUR_CLEAR));
    CHECK(game.get_flag(FLAG_HOUR_KEY) && quest_exploration_marker(marker) && marker == CLOCKS);
    game.clear_flag(FLAG_HOUR_KEY);
    look_at(CorinBench);
    CHECK(spoke(dialog::stolen_hour::key) && game.get_flag(FLAG_HOUR_KEY));
    look_at(CorinBench);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::finds::hourglass_wait()));
    CHECK(!equipment_owned(ITEM_BALANCED_HOURGLASS));
    for(uint8_t choice :
        {(uint8_t)dialog::stolen_hour::WALL::FAST, (uint8_t)dialog::stolen_hour::WALL::SLOW}) {
        story_stub_set_choice(choice);
        look_at(CLOCKS);
        CHECK(spoke(dialog::stolen_hour::wall, dialog::stolen_hour::wall_wrong));
        CHECK(!game.get_flag(FLAG_HOUR_CLEAR) && !game.get_flag(FLAG_CUTSCENE_PENDING));
    }
    story_stub_set_choice((uint8_t)dialog::stolen_hour::WALL::CANCEL);
    look_at(CLOCKS);
    CHECK(spoke(dialog::stolen_hour::wall));
    CHECK(!game.get_flag(FLAG_HOUR_CLEAR) && !game.get_flag(FLAG_CUTSCENE_PENDING) && save_valid());

    // The backward clock lets the hour out with no fight.
    Game const at_wall = game;
    story_stub_set_choice((uint8_t)dialog::stolen_hour::WALL::BACKWARD);
    unsigned fought = story_stub_battles();
    look_at(CLOCKS);
    CHECK(spoke(dialog::stolen_hour::wall, dialog::stolen_hour::wall_right));
    CHECK(game.get_flag(FLAG_HOUR_CLEAR) && game.get_flag(FLAG_CUTSCENE_PENDING) &&
          story_cutscene_due() == CUTSCENE_HOUR_RESTORED);
    CHECK(play_due_scene() == CUTSCENE_HOUR_RESTORED && !game.get_flag(FLAG_CUTSCENE_PENDING));
    update_visible_world(0, false);
    frame();
    CHECK(story_stub_battles() == fought && !encounter_pending() && save_valid());
    CHECK(story_cutscene_due() == CUTSCENE_NONE);
    CHECK(quest_status(QUEST_STOLEN_HOUR) == QUEST_ACTIVE &&
          !strcmp(quest_objective(QUEST_STOLEN_HOUR), dialog::stolen_hour::objective_report()));
    CHECK(quest_map_marker(AREA_OUTDOOR, marker) && marker == CorinBank);
    look_at(CLOCKS);
    CHECK(spoke(dialog::stolen_hour::wall_done));
    // The glass on the bench and Corin's pendant wait the same way for either way of letting the
    // hour out.
    look_at(CorinBench);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::finds::hourglass_found()));
    talk(NPC_CORIN);
    CHECK(equipment_owned(ITEM_BALANCED_HOURGLASS) && equipment_owned(ITEM_DAWN_PENDANT) &&
          game.get_flag(FLAG_HOUR_REPORTED) && save_valid());

    // The shaken wall fights instead: the scene, the goblins, and the same restoring scene after.
    game = at_wall;
    story_stub_reset(BATTLE_VICTORY);
    reload();
    story_stub_set_choice((uint8_t)dialog::stolen_hour::WALL::SHAKE);
    look_at(CLOCKS);
    CHECK(spoke(dialog::stolen_hour::wall, dialog::stolen_hour::wall_shake));
    CHECK(!game.get_flag(FLAG_HOUR_CLEAR) && game.get_flag(FLAG_CUTSCENE_PENDING) &&
          story_cutscene_due() == CUTSCENE_HOUR_FIGHT);
    CHECK(play_due_scene() == CUTSCENE_HOUR_FIGHT && encounter_pending());
    update_visible_world(0, false);
    unsigned const logged = story_stub_count();
    CHECK(encounter_run() == PLAY_CONTINUE && story_stub_battles() == 1);
    CHECK(story_stub_event(logged).kind == STORY_EVENT_BATTLE &&
          story_stub_event(logged).encounter == &BATTLE_HOUR);
    CHECK(game.get_flag(FLAG_HOUR_CLEAR) && !encounter_pending());
    CHECK(game.get_flag(FLAG_CUTSCENE_PENDING) && story_cutscene_due() == CUTSCENE_HOUR_RESTORED);
    CHECK(play_due_scene() == CUTSCENE_HOUR_RESTORED);
    update_visible_world(0, false);
    frame();
    CHECK(story_cutscene_due() == CUTSCENE_NONE && save_valid());
    reload();
    CHECK(game.get_flag(FLAG_HOUR_CLEAR));

    // The hour is back: the oven is lit, Hesper is herself and sells the cleaver, and the glass is
    // on the bench.
    stand(beside(HesperBakery, 0, 1), NORTH);
    quiet_frames(30);
    CHECK(cached_tile(BakeryOven) == HOUSE_TILE_FIREPLACE_LIT);
    look_at(BakeryOven);
    CHECK(spoke(dialog::stolen_hour::oven_lit));
    look_at(CorinBench);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::finds::hourglass_found()));
    CHECK(equipment_owned(ITEM_BALANCED_HOURGLASS));
    look_at(CorinBench);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::finds::hourglass_empty()));
    game.gold = 10;
    answer_yes = true;
    talk(NPC_HESPER);
    CHECK(spoke(dialog::stolen_hour::hesper_clear, dialog::stolen_hour::cleaver_offer,
                dialog::stolen_hour::cleaver_short));
    CHECK(game.gold == 10 && !equipment_owned(ITEM_CLEAVER_AXE));
    answer_yes = false;
    game.gold = 100;
    talk(NPC_HESPER);
    CHECK(spoke(dialog::stolen_hour::hesper_clear, dialog::stolen_hour::cleaver_offer,
                dialog::stolen_hour::cleaver_declined));
    CHECK(game.gold == 100 && !equipment_owned(ITEM_CLEAVER_AXE));
    answer_yes = true;
    talk(NPC_HESPER);
    CHECK(spoke(dialog::stolen_hour::hesper_clear, dialog::stolen_hour::cleaver_offer,
                dialog::stolen_hour::cleaver_sold));
    CHECK(game.gold == 64 && equipment_owned(ITEM_CLEAVER_AXE) && save_valid());
    talk(NPC_HESPER);
    CHECK(spoke(dialog::stolen_hour::hesper_thanks) && game.gold == 64);

    // Corin's report: the pendant and the pay, once.
    uint8_t const experience = game.party.members[0].experience;
    CHECK(!equipment_owned(ITEM_DAWN_PENDANT));
    stand(beside(CorinBank, 0, 1), NORTH);
    quiet_frames(30);
    talk(NPC_CORIN);
    CHECK(spoke(dialog::stolen_hour::corin_report,
                [] { dialog_show(dialog::stolen_hour::dawn_pendant()); }));
    CHECK(equipment_owned(ITEM_DAWN_PENDANT) && game.get_flag(FLAG_HOUR_REPORTED) &&
          game.gold == 72);
    CHECK(quest_status(QUEST_STOLEN_HOUR) == QUEST_COMPLETED &&
          last_completed == QUEST_STOLEN_HOUR && last_experience == 10 && last_gold == 8 &&
          game.party.members[0].experience != experience);
    talk(NPC_CORIN);
    CHECK(spoke(dialog::stolen_hour::corin_thanks) && game.gold == 72);
    CHECK(save_valid());
}

// The Ghost Ship: the cook's signals lead to the mail call on the headland. Only the right
// signal starts the fight. The chests along the path are for any traveler.
static void ghost_ship() {
    using namespace positions;
    static_assert(enemy_defeated_flag_at(SHIP_SPAWN) == FLAG_SHIP_CLEAR);
    static_assert(ShipRegion.origin.area == AREA_OUTDOOR && ShipCompass.area == AREA_OUTDOOR);
    TilePos marker{};

    // Before the giant, Pell has the neighbor's few words and no letter.
    story_stub_reset(BATTLE_VICTORY);
    game_new();
    debug_start(DEBUG_START_BELL_OFFER);
    CHECK(!game.get_flag(FLAG_GIANT_DEFEATED));
    rumors_over();
    stand(beside(PellStreet, 0, 1), NORTH);
    quiet_frames(30);
    CHECK(npc_find(NPC_PELL));
    answer_yes = true;
    talk(NPC_PELL);
    CHECK(spoke(dialog::reader_of_marks::pell) &&
          quest_status(QUEST_GHOST_SHIP) == QUEST_NOT_STARTED);

    // After it, the letter: a refusal costs nothing and the ask comes again.
    begin_after_the_giant(DEBUG_START_SHIP_OFFER, AREA_OUTDOOR);
    forget_garrick_things();
    CHECK(game.player_is_on_tile(beside(PellStreet, 0, 1)) && game.player.facing == NORTH);
    quiet_frames(30);
    CHECK(npc_find(NPC_PELL));
    answer_yes = false;
    for(unsigned i = 0; i < 2; ++i) {
        talk(NPC_PELL);
        CHECK(spoke(dialog::ghost_ship::letter, dialog::ghost_ship::ask,
                    dialog::ghost_ship::decline));
        CHECK(quest_status(QUEST_GHOST_SHIP) == QUEST_NOT_STARTED && save_valid());
    }

    game.set_flag(FLAG_SHIP_SIGNAL);
    CHECK(!save_valid());
    game.clear_flag(FLAG_SHIP_SIGNAL);

    // The shore is only a shore until the quest is taken, and the finds wait for the crew.
    stand(ShipSite);
    quiet_frames(30);
    CHECK(game.player_is_in_region(ShipRegion) && !game.get_flag(FLAG_CUTSCENE_PENDING) &&
          story_cutscene_due() == CUTSCENE_NONE);
    look_at(ShipCompass);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::finds::lunar_dial_wait()));
    look_at(HutStove);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::finds::hearth_ember_wait()));
    CHECK(!equipment_owned(ITEM_LUNAR_DIAL) && !equipment_owned(ITEM_HEARTH_EMBER));

    answer_yes = true;
    stand(beside(PellStreet, 0, 1), NORTH);
    talk(NPC_PELL);
    CHECK(spoke(dialog::ghost_ship::letter, dialog::ghost_ship::ask, dialog::ghost_ship::accept));
    CHECK(quest_status(QUEST_GHOST_SHIP) == QUEST_ACTIVE && quest_selected() == QUEST_GHOST_SHIP &&
          last_started == QUEST_GHOST_SHIP && game.get_flag(FLAG_SHIP_STARTED));
    CHECK(!strcmp(quest_objective(QUEST_GHOST_SHIP), dialog::ghost_ship::objective_stove()));
    CHECK(quest_map_marker(AREA_OUTDOOR, marker) && marker == HutDoor);
    CHECK(quest_map_marker(AREA_VILLAGE_INTERIORS, marker) && marker == HutStove);
    talk(NPC_PELL);
    CHECK(spoke(dialog::ghost_ship::waiting) && save_valid());

    // Visiting the shore early gives directions. The stove keeps the clue until the fight.
    look_at(ShipCompass);
    CHECK(spoke(dialog::ghost_ship::signal_needed) && !game.get_flag(FLAG_CUTSCENE_PENDING));
    stand(beside(HutStove, 0, 1), NORTH);
    CHECK(quest_exploration_marker(marker) && marker == HutStove);
    look_at(HutStove);
    CHECK(spoke(dialog::ghost_ship::stove) && game.get_flag(FLAG_SHIP_SIGNAL));
    CHECK(!equipment_owned(ITEM_HEARTH_EMBER) && !equipment_owned(ITEM_LUNAR_DIAL));
    CHECK(quest_exploration_marker(marker) && marker == HutExit);
    reload();
    look_at(HutStove);
    CHECK(spoke(dialog::ghost_ship::stove));
    CHECK(!strcmp(quest_summary(QUEST_GHOST_SHIP), dialog::ghost_ship::summary_signal()));
    CHECK(!strcmp(quest_objective(QUEST_GHOST_SHIP), dialog::ghost_ship::objective_headland()));
    CHECK(quest_map_marker(AREA_OUTDOOR, marker) && marker == ShipCompass);
    talk(NPC_PELL);
    CHECK(spoke(dialog::ghost_ship::reminder));
    using Signal = dialog::ghost_ship::SIGNAL;
    for(auto signal : {Signal::ONE, Signal::THREE, Signal::CANCEL}) {
        story_stub_set_choice((uint8_t)signal);
        look_at(ShipCompass);
        if(signal == Signal::CANCEL)
            CHECK(spoke(dialog::ghost_ship::signal));
        else
            CHECK(spoke(dialog::ghost_ship::signal, signal == Signal::ONE
                                                        ? dialog::ghost_ship::water
                                                        : dialog::ghost_ship::danger));
        CHECK(!game.get_flag(FLAG_SHIP_CLEAR) && !game.get_flag(FLAG_CUTSCENE_PENDING));
        CHECK(!encounter_pending() && save_valid());
    }

    // The debug start is in reach of the stump, with the signal known.
    begin_after_the_giant(DEBUG_START_SHIP_SHORE, AREA_OUTDOOR);
    forget_garrick_things();
    CHECK(game.get_flag(FLAG_SHIP_SIGNAL) && quest_status(QUEST_GHOST_SHIP) == QUEST_ACTIVE);
    CHECK(game.player_is_in_region(ShipRegion) && game.player.facing == EAST);
    CHECK(quest_exploration_marker(marker) && marker == ShipCompass);
    quiet_frames(10);
    CHECK(!game.get_flag(FLAG_CUTSCENE_PENDING));
    story_stub_set_choice((uint8_t)Signal::TWO);
    line_count = 0;
    game_update(0, BTN_A);
    CHECK(spoke(dialog::ghost_ship::signal));
    CHECK(game.get_flag(FLAG_CUTSCENE_PENDING) && story_cutscene_due() == CUTSCENE_SHIP);
    CHECK(!game.get_flag(FLAG_SHIP_CLEAR) && !encounter_pending());

    // The scene starts the crew's fight, which the traveler wins, and the farewell follows.
    unsigned const fought = story_stub_battles(), logged = story_stub_count();
    CHECK(play_due_scene() == CUTSCENE_SHIP && !game.get_flag(FLAG_CUTSCENE_PENDING));
    CHECK(encounter_pending());
    update_visible_world(0, false);
    // The fog does not ask for itself again between the scene and the fight.
    CHECK(!game.get_flag(FLAG_CUTSCENE_PENDING) && story_cutscene_due() == CUTSCENE_NONE);
    CHECK(encounter_run() == PLAY_CONTINUE && story_stub_battles() == fought + 1);
    CHECK(story_stub_event(logged).kind == STORY_EVENT_BATTLE &&
          story_stub_event(logged).encounter == &BATTLE_SHIP);
    CHECK(game.get_flag(FLAG_SHIP_CLEAR) && !encounter_pending());
    CHECK(game.get_flag(FLAG_CUTSCENE_PENDING) && story_cutscene_due() == CUTSCENE_SHIP_FAREWELL);
    CHECK(play_due_scene() == CUTSCENE_SHIP_FAREWELL && !game.get_flag(FLAG_CUTSCENE_PENDING));
    update_visible_world(0, false);
    frame();
    CHECK(story_cutscene_due() == CUTSCENE_NONE && !game.get_flag(FLAG_CUTSCENE_PENDING));
    quiet_frames(10);
    CHECK(story_cutscene_due() == CUTSCENE_NONE && save_valid());
    CHECK(!strcmp(quest_objective(QUEST_GHOST_SHIP), dialog::ghost_ship::objective_report()));
    CHECK(quest_map_marker(AREA_OUTDOOR, marker) && marker == PellStreet);
    reload();
    CHECK(game.get_flag(FLAG_SHIP_CLEAR) && story_cutscene_due() == CUTSCENE_NONE);

    // The compass and the hut's stove are the crew's, once, and the fog stays away.
    look_at(ShipCompass);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::finds::lunar_dial_found()));
    CHECK(equipment_owned(ITEM_LUNAR_DIAL) && !game.get_flag(FLAG_CUTSCENE_PENDING));
    look_at(ShipCompass);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::finds::lunar_dial_empty()));
    look_at(HutStove);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::finds::hearth_ember_found()));
    CHECK(equipment_owned(ITEM_HEARTH_EMBER) && save_valid());
    look_at(HutStove);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::finds::hearth_ember_empty()));

    // Pell's thanks: the pay, once.
    uint16_t const gold = game.gold;
    stand(beside(PellStreet, 0, 1), NORTH);
    quiet_frames(30);
    talk(NPC_PELL);
    CHECK(spoke(dialog::ghost_ship::report));
    CHECK(game.get_flag(FLAG_SHIP_REPORTED) && quest_status(QUEST_GHOST_SHIP) == QUEST_COMPLETED &&
          last_completed == QUEST_GHOST_SHIP && last_experience == 20 && last_gold == 15 &&
          game.gold == gold + 15 && save_valid());
    talk(NPC_PELL);
    CHECK(spoke(dialog::ghost_ship::thanks) && game.gold == gold + 15);

    // Older saves with the fight won can still report.
    begin_after_the_giant(DEBUG_START_SHIP_REPORT, AREA_OUTDOOR);
    game.clear_flag(FLAG_SHIP_SIGNAL);
    reload();
    CHECK(!strcmp(quest_objective(QUEST_GHOST_SHIP), dialog::ghost_ship::objective_report()));
    CHECK(game.get_flag(FLAG_SHIP_CLEAR) && quest_status(QUEST_GHOST_SHIP) == QUEST_ACTIVE);
    CHECK(game.player_is_on_tile(beside(PellStreet, 0, 1)) &&
          story_cutscene_due() == CUTSCENE_NONE);

    // The chests on the headland path are for any traveler, the quest or not.
    for(auto const& chest : {std::pair<TilePos, ITEM_ID>{LookoutChest, ITEM_CRAG_BOW},
                             std::pair<TilePos, ITEM_ID>{FarChest, ITEM_HERMITS_COIN}}) {
        story_stub_reset(BATTLE_VICTORY);
        game_new();
        debug_start(DEBUG_START_BELL_OFFER);
        CHECK(!equipment_owned(chest.second));
        look_at(chest.first);
        CHECK(line_count == 1 && equipment_owned(chest.second) && save_valid());
        CHECK(said(0, NPC_NONE,
                   chest.first == LookoutChest ? dialog::chests::lookout()
                                               : dialog::chests::hermit()));
        quiet_frames(1);
        CHECK(cached_tile(chest.first) == TILE_CHEST_OPEN);
        look_at(chest.first);
        CHECK(line_count == 1 && said(0, NPC_NONE, "The chest is empty."));
        reload();
        look_at(chest.first);
        CHECK(line_count == 1 && said(0, NPC_NONE, "The chest is empty."));
    }
}

// The pie is eaten and Malrec is held at the abbey or in the keep's cell. The party is Alden alone
// unless `with_party`, which keeps the debug start's companions.
static void begin_home(DEBUG_START_POINT point, bool with_party) {
    story_stub_reset(BATTLE_VICTORY);
    game_new();
    if(with_party) {
        debug_start(point);
        rumors_over();
        quest_restore();
    } else {
        debug_start_alone(point);
        rumors_over();
        quest_restore();
    }
    update_visible_world(0, false);
    frame();
}

static void begin_after_the_pie(DEBUG_START_POINT point, bool with_party = false) {
    begin_home(point, with_party);
    CHECK(game.get_flag(FLAG_PIE) && game.get_flag(FLAG_CIRCLE_BROKEN));
    // The undercroft cannot be saved in, so the keep's cell is checked from outside it.
    CHECK(game.area == AREA_UNDERCROFT || save_valid());
    line_count = 0;
}

// Speaks to Malrec where he is held.
static void visit_malrec() {
    using namespace positions;
    if(game.get_flag(FLAG_ABBEY_CUSTODY))
        press_from(beside(MalrecAbbey, -1, 0), EAST);
    else
        press_from(beside(MalrecBars, 0, 1), NORTH);
}

// The Wizard's Familiar, after the pie: Malrec's rat bolts from either place of custody, the squeaks
// lead to Eliza's bedroom, three giant rats fight there, and the rat goes home with Eliza or with
// Malrec, whichever the traveler asks. Each home pays the same, once.
static void wizards_familiar() {
    using namespace positions;
    TilePos marker{};
    static_assert(SEAL_SLIME_SPAWN == FAMILIAR_SPAWN + 1 + ENEMY_DEFEAT_WILD_COUNT);
    static_assert(enemy_defeated_flag_at(FAMILIAR_SPAWN) == FLAG_FAMILIAR_CLEAR);
    static_assert(enemy_id(FAMILIAR_SPAWN) == (NPC_ID)(NPC_ENEMY_FIRST + 64));

    for(bool abbey : {true, false}) {
        for(bool with_eliza : {true, false}) {
            begin_after_the_pie(abbey ? DEBUG_START_FAMILIAR_ABBEY : DEBUG_START_FAMILIAR_KEEP);
            CHECK(game.get_flag(FLAG_ABBEY_CUSTODY) == abbey);
            CHECK(quest_selected() == QUEST_NONE);
            CHECK(quest_status(QUEST_FAMILIAR) == QUEST_NOT_STARTED && !quest_listed(QUEST_FAMILIAR));

            // The visit is the traveler's choice, and the rat bolts when they make it.
            visit_malrec();
            CHECK(npc_find(NPC_HOODED_FIGURE) || !abbey);
            CHECK(spoke(dialog::wizards_familiar::warning));
            CHECK(game.get_flag(FLAG_CUTSCENE_PENDING) &&
                  story_cutscene_due() == CUTSCENE_FAMILIAR_ESCAPE);
            CHECK(quest_status(QUEST_FAMILIAR) == QUEST_NOT_STARTED);
            CHECK(play_due_scene() == CUTSCENE_FAMILIAR_ESCAPE && !game.get_flag(FLAG_CUTSCENE_PENDING));
            take_notices();
            CHECK(game.get_flag(FLAG_FAMILIAR_STARTED) && last_started == QUEST_FAMILIAR);
            CHECK(quest_status(QUEST_FAMILIAR) == QUEST_ACTIVE);
            visit_malrec();
            CHECK(spoke(dialog::wizards_familiar::waiting) && !game.get_flag(FLAG_CUTSCENE_PENDING));
            stand(RatHall, EAST);
            CHECK(save_valid());
            CHECK(!strcmp(quest_objective(QUEST_FAMILIAR), dialog::wizards_familiar::objective_follow()));
            CHECK(quest_map_marker(AREA_OUTDOOR, marker) && marker == ElizaDoor);
            CHECK(quest_map_marker(AREA_VILLAGE_INTERIORS, marker) && marker == RatNest);
            reload();

            // The squeaks begin in the hall of Eliza's house, and the bedroom shows the rat.
            quiet_frames(4);
            CHECK(game.transient_bits.get_flag(handler_impl::RAT_HEARD) && !game.get_flag(FLAG_CUTSCENE_PENDING));
            stand(beside(RatNest, -2, 0), EAST);
            quiet_frames(4);
            CHECK(game.get_flag(FLAG_CUTSCENE_PENDING) &&
                  story_cutscene_due() == CUTSCENE_FAMILIAR_NEST);
            unsigned const fought = story_stub_battles(), logged = story_stub_count();
            CHECK(play_due_scene() == CUTSCENE_FAMILIAR_NEST && encounter_pending());
            update_visible_world(0, false);
            // The nest does not ask for itself again between the scene and the fight.
            CHECK(!game.get_flag(FLAG_CUTSCENE_PENDING) && story_cutscene_due() == CUTSCENE_NONE);
            CHECK(encounter_run() == PLAY_CONTINUE && story_stub_battles() == fought + 1);
            CHECK(story_stub_event(logged).kind == STORY_EVENT_BATTLE &&
                  story_stub_event(logged).encounter == &BATTLE_FAMILIAR);
            CHECK(game.get_flag(FLAG_FAMILIAR_CLEAR) && !encounter_pending());
            CHECK(game.get_flag(FLAG_CUTSCENE_PENDING) &&
                  story_cutscene_due() == CUTSCENE_FAMILIAR_AFTER);
            CHECK(play_due_scene() == CUTSCENE_FAMILIAR_AFTER && !game.get_flag(FLAG_CUTSCENE_PENDING));
            update_visible_world(0, false);
            frame();
            quiet_frames(10);
            CHECK(story_cutscene_due() == CUTSCENE_NONE && save_valid());
            CHECK(!strcmp(quest_objective(QUEST_FAMILIAR), dialog::wizards_familiar::objective_home()));
            CHECK(quest_map_marker(AREA_VILLAGE_INTERIORS, marker) && marker == ElizaAtAlden);
            CHECK(quest_map_marker(AREA_OUTDOOR, marker) && marker == AldenDoor);
            reload();
            CHECK(game.get_flag(FLAG_FAMILIAR_CLEAR) && story_cutscene_due() == CUTSCENE_NONE);
            stand(beside(RatNest, -2, 0), EAST);
            quiet_frames(10);
            CHECK(!game.get_flag(FLAG_CUTSCENE_PENDING));

            // Eliza is asked, and Malrec is waiting.
            uint16_t const gold = game.gold;
            answer_yes = with_eliza;
            press_from(beside(ElizaAtAlden, -1, 0), EAST);
            if(with_eliza) {
                CHECK(spoke(dialog::wizards_familiar::eliza_rat, dialog::wizards_familiar::eliza_ask,
                            dialog::wizards_familiar::eliza_keeps));
                take_notices();
                CHECK(game.get_flag(FLAG_FAMILIAR_ELIZA) && game.get_flag(FLAG_FAMILIAR_REPORTED));
            } else {
                CHECK(spoke(dialog::wizards_familiar::eliza_rat, dialog::wizards_familiar::eliza_ask,
                            dialog::wizards_familiar::eliza_declines));
                CHECK(!game.get_flag(FLAG_FAMILIAR_REPORTED) &&
                      quest_status(QUEST_FAMILIAR) == QUEST_ACTIVE);
                visit_malrec();
                if(abbey)
                    CHECK(spoke(dialog::wizards_familiar::malrec_return_abbey));
                else
                    CHECK(spoke(dialog::wizards_familiar::malrec_return_keep));
                take_notices();
                CHECK(game.get_flag(FLAG_FAMILIAR_REPORTED) && !game.get_flag(FLAG_FAMILIAR_ELIZA));
                stand(beside(ElizaAtAlden, -1, 0), EAST);
            }
            CHECK(quest_status(QUEST_FAMILIAR) == QUEST_COMPLETED && last_completed == QUEST_FAMILIAR &&
                  last_experience == 6 && last_gold == 0 && game.gold == gold && save_valid());
            CHECK(!strcmp(quest_summary(QUEST_FAMILIAR),
                          with_eliza ? dialog::wizards_familiar::summary_done_eliza()
                                     : dialog::wizards_familiar::summary_done_malrec()));

            // Each home has its own greeting, and nothing is paid twice, in either place.
            reload();
            press_from(beside(ElizaAtAlden, -1, 0), EAST);
            if(with_eliza)
                CHECK(spoke(dialog::wizards_familiar::eliza_crumb));
            else
                CHECK(spoke(dialog::madness::after));
            visit_malrec();
            if(with_eliza)
                CHECK(spoke(abbey ? dialog::wizards_familiar::malrec_eliza_abbey
                                  : dialog::wizards_familiar::malrec_eliza_keep));
            else
                CHECK(spoke(abbey ? dialog::wizards_familiar::malrec_home_abbey
                                  : dialog::wizards_familiar::malrec_home_keep));
            notices = 0;
            take_notices();
            CHECK(notices == 0 && game.gold == gold);

            // The world's reset leaves the rat where the traveler put it.
            stand(beside(ElizaAtAlden, -1, 0), EAST);
            practice_reset();
            reload();
            CHECK(game.get_flag(FLAG_FAMILIAR_CLEAR) && quest_status(QUEST_FAMILIAR) == QUEST_COMPLETED);
        }
    }

    // A traveler who never asks Eliza takes the rat straight to Malrec, and one who skips the rat
    // altogether loses nothing: the pie's world goes on as it was.
    begin_after_the_pie(DEBUG_START_FAMILIAR_HOME);
    visit_malrec();
    CHECK(spoke(dialog::wizards_familiar::malrec_return_abbey));
    take_notices();
    CHECK(quest_status(QUEST_FAMILIAR) == QUEST_COMPLETED && save_valid());
    begin_after_the_pie(DEBUG_START_FAMILIAR_NEST);
    CHECK(quest_selected() == QUEST_FAMILIAR);
    begin_after_the_pie(DEBUG_START_FAMILIAR_ABBEY);
    press_from(beside(ElizaAtAlden, -1, 0), EAST);
    CHECK(spoke(dialog::madness::after));
    quiet_frames(30);
    CHECK(!game.get_flag(FLAG_CUTSCENE_PENDING) && save_valid());

    // The facts follow one another.
    begin_after_the_pie(DEBUG_START_FAMILIAR_ABBEY);
    for(FLAG later : {FLAG_FAMILIAR_CLEAR, FLAG_FAMILIAR_REPORTED, FLAG_FAMILIAR_ELIZA}) {
        game.set_flag(later);
        CHECK(!save_valid());
        game.clear_flag(later);
    }
    game.set_flag(FLAG_FAMILIAR_STARTED);
    game.set_flag(FLAG_FAMILIAR_REPORTED);
    CHECK(!save_valid());
    game.set_flag(FLAG_FAMILIAR_CLEAR);
    CHECK(save_valid());
    game.set_flag(FLAG_FAMILIAR_ELIZA);
    CHECK(save_valid());
    game.clear_flag(FLAG_PIE);
    CHECK(!save_valid());
}

// The road home, after the pie, answers what the traveler did on the way: both places of custody,
// the bridge built or not, the party that came back, and the services that the village keeps. A
// traveler who skipped every side story has the same welcome.
static void homecoming() {
    using namespace positions;
    namespace words = dialog::homecoming;

    for(bool abbey : {true, false}) {
        for(bool built : {true, false}) {
            for(bool with_party : {false, true}) {
                begin_home(DEBUG_START_PIE, with_party);
                CHECK(!game.get_flag(FLAG_PIE) && game.get_flag(FLAG_ABBEY_CUSTODY));
                game.selected_quest = QUEST_NONE;
                game.set_flag(FLAG_BRIDGE_BUILT);
                if(!built) {
                    // Tamsin is hired only with the bridge built, so she goes home too.
                    for(uint8_t i = 1; i < game.party.count; ++i)
                        if(game.party.members[i].id == NPC_TAMSIN) {
                            for(uint8_t j = i; j + 1 < game.party.count; ++j)
                                game.party.members[j] = game.party.members[j + 1];
                            game.party.members[--game.party.count] = {};
                            break;
                        }
                    game.clear_flag(FLAG_BRIDGE_BUILT);
                    game.flags.write_bits(FLAG_DECK_LENGTH, 2, 2);
                }
                if(!abbey)
                    game.clear_flag(FLAG_ABBEY_CUSTODY);
                CHECK(save_valid());
                // Whoever has not helped anyone gets the same pie and the same news.
                for(QUEST_ID side : {QUEST_CHAINS_BELOW, QUEST_HUNGRY_MIRROR, QUEST_MOON_HUNT,
                                     QUEST_SERPENT_FORD, QUEST_BRIAR_QUEEN, QUEST_BELL_DEAD,
                                     QUEST_BLACK_KNIGHT, QUEST_STOLEN_HOUR, QUEST_GHOST_SHIP})
                    CHECK(quest_status(side) == QUEST_NOT_STARTED);

                press_from(beside(ElizaAtAlden, -1, 0), EAST);
                unsigned const companions = companion_count();
                // The pie, the news of Malrec and the bridge, and a word from each companion.
                CHECK(line_count == 3 + 2 + companions);
                CHECK(lines[0].speaker == NPC_ELIZA && lines[2].speaker == NPC_ELIZA);
                CHECK(lines[3].speaker == NPC_ELIZA && lines[4].speaker == NPC_ELIZA);
                for(unsigned i = 0; i < companions; ++i)
                    CHECK(lines[5 + i].speaker == companion_id(i));
                unsigned const told = line_count;
                line_count = 0;
                if(abbey)
                    words::abbey_news();
                else
                    words::keep_news();
                if(built)
                    words::bridge_built_news();
                else
                    words::bridge_open_news();
                CHECK(line_count == 2);
                for(unsigned i = 0; i < 2; ++i)
                    CHECK(lines[i].speaker == NPC_ELIZA);
                line_count = told;
                take_notices();
                CHECK(quest_status(QUEST_MADNESS) == QUEST_COMPLETED && last_experience == 100);
                CHECK(save_valid());

                // The village's residents, each with a word for either custody and either bridge.
                struct Resident {
                    NPC_ID id;
                    void (*words)();
                };
                for(Resident const& resident : {Resident{NPC_TILDA, words::tilda},
                                                Resident{NPC_ROOK, words::rook},
                                                Resident{NPC_WILLA, abbey ? words::willa_abbey
                                                                          : words::willa_keep},
                                                Resident{NPC_HAMLIN, built ? words::hamlin_built
                                                                           : words::hamlin_open},
                                                Resident{NPC_PETRA, words::petra_scrape}}) {
                    line_count = 0;
                    village_talk(resident.id);
                    unsigned const spoken = line_count;
                    line_count = 0;
                    resident.words();
                    CHECK(spoken && line_count == spoken);
                    line_count = 0;
                }
                game.set_flag(FLAG_MIRROR_REPORTED);
                line_count = 0;
                village_talk(NPC_PETRA);
                CHECK(spoke(words::petra_mirror));
                game.clear_flag(FLAG_MIRROR_REPORTED);

                // Bram, and Tamsin at an unfinished bridge.
                line_count = 0;
                crossing::bram();
                CHECK(spoke(words::bram));
                answer_yes = false;
                line_count = 0;
                words::tamsin_dragon();
                unsigned const dragon = line_count;
                char const* const heard = lines[0].words;
                line_count = 0;
                bridge::tamsin();
                bool const said_it = line_count >= dragon && lines[0].words == heard;
                CHECK(said_it == !built);
                line_count = 0;

                // The inn charges nothing now, and a traveler with an empty purse still sleeps.
                game.gold = 0;
                answer_yes = true;
                line_count = 0;
                inn_serve();
                CHECK(spoke(words::inn_offer, dialog::inn::reserved));
                CHECK(game.get_flag(FLAG_INN_ROOM_RESERVED) && game.gold == 0 && save_valid());
                game.clear_flag(FLAG_INN_ROOM_RESERVED);
                answer_yes = false;
                line_count = 0;
                inn_serve();
                CHECK(spoke(words::inn_offer, dialog::inn::declined));
                CHECK(!game.get_flag(FLAG_INN_ROOM_RESERVED));

                // Services that the side stories changed work as they did, and the reset leaves them.
                for(FLAG fact : {FLAG_CHAINS_STARTED, FLAG_CHAINS_CLEAR, FLAG_CHAINS_REPORTED})
                    game.set_flag(fact);
                shop_requested = 0;
                apothecary_serve();
                CHECK(shop_requested & SHOP_STOCK_FORTIFYING);
                practice_reset();
                reload();
                CHECK(game.get_flag(FLAG_PIE) && save_valid());
            }
        }
    }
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
        {positions::VenlorForkSign, "North to Venlor."},
        {positions::ShopSign, "Shop."},
        {positions::InnSign, "Inn."},
        {positions::SouthRoadForkSign, "West: Watchtower.\nNorth: Village.\nSouth: Stonehaven."},
        {positions::GarrickSign, "Garrick's home."},
        {positions::AbandonedHouseSign, "An old house."},
        {positions::BarnSign, "A storehouse."},
        {positions::BramDoor, "The door is locked."},
        {positions::GarrickDoor, "No one answers."},
        // Stonehaven: five of the shut doors have a notice, and the rest only say that they are
        // locked.
        {positions::BakerDoor, dialog::signs::baker_closed()},
        {positions::ClockmakerDoor, "Back in an hour."},
        {positions::CarriersHallDoor, "Carriers' Hall. No parcels today."},
        {positions::GatehouseDoor, "Gatehouse. Closed."},
        {positions::FerrymanDoor, "Gone to the river."},
        {positions::CarterDoor, "The door is locked."},
        {positions::UndertakerDoor, "The door is locked."},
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

// The cooper, the apothecary and the scholar of Stonehaven each hold a room and have a few words,
// and no errand. Nim and Orrin only talk. Alys serves from her post or from any cell of her
// counter, and her shop sells Potions and Revives alone.
static void stonehaven_trades() {
    using namespace positions;
    after_the_rat();
    for(NPC_ID id : {NPC_NIM, NPC_ALYS, NPC_ORRIN}) {
        CHECK(npc_definition(id)->talkable);
        CHECK(npc_name(id)[0] && npc_location(id) != NO_LOCATION);
    }
    CHECK(!strcmp(npc_name(NPC_NIM), "Nim") && !strcmp(npc_name(NPC_ALYS), "Alys") &&
          !strcmp(npc_name(NPC_ORRIN), "Orrin"));
    Game const before = game;

    stand(beside(NimBench, 0, 1), NORTH);
    frame();
    CHECK(game.area == AREA_STONEHAVEN_INTERIORS && at_site(NPC_NIM, NimBench));
    talk(NPC_NIM);
    CHECK(spoke(dialog::stonehaven::nim) && !shop_requested);

    stand(beside(OrrinDesk, 0, 1), NORTH);
    frame();
    CHECK(at_site(NPC_ORRIN, OrrinDesk));
    talk(NPC_ORRIN);
    CHECK(spoke(dialog::stonehaven::orrin) && !shop_requested);

    // Alys answers from her post and from every cell of the counter, with the apothecary's stock.
    stand(beside(AlysPost, 0, 2), NORTH);
    frame();
    CHECK(at_site(NPC_ALYS, AlysPost));
    talk(NPC_ALYS);
    CHECK(shop_requested == SHOP_STOCK_APOTHECARY && spoke(dialog::stonehaven::alys));
    constexpr TileRegion counter = ApothecaryCounterRegion;
    static_assert(counter.width == 4 && AlysPost.y == counter.origin.y - 1);
    for(uint8_t i = 0; i < counter.width; ++i) {
        shop_requested = 0;
        press_from(
            {counter.origin.area, (uint8_t)(counter.origin.x + i), (uint8_t)(counter.origin.y + 1)},
            NORTH);
        CHECK(shop_requested == SHOP_STOCK_APOTHECARY && spoke(dialog::stonehaven::alys));
    }
    shop_requested = 0;

    // Talking costs and gives nothing, and Maren's shop keeps the general stock.
    CHECK(game.gold == before.gold && !memcmp(&game.flags, &before.flags, sizeof(WorldFlags)));
    CHECK(save_valid());
}

// Cold Iron: Ulf the smith asks for ore, Tobin at the old quarry hands it over, and the forge pays
// the traveler with an Iron Fang. Tobin never joins the party, so the ore is always at his post.
static void cold_iron() {
    using namespace positions;
    static_assert(QUEST_COLD_IRON + 1 == QUEST_RUBBINGS);
    after_the_rat();
    stand(beside(UlfForge, 0, 2), NORTH);
    frame();
    CHECK(game.area == AREA_STONEHAVEN_INTERIORS);
    CHECK(at_site(NPC_ULF, UlfForge));
    CHECK(!party_recruit(NPC_ULF) && quest_status(QUEST_COLD_IRON) == QUEST_NOT_STARTED);

    // The smith asks once, and the traveler may refuse.
    answer_yes = false;
    talk(NPC_ULF);
    CHECK(spoke(dialog::cold_iron::offer, dialog::cold_iron::decline));
    CHECK(quest_status(QUEST_COLD_IRON) == QUEST_NOT_STARTED);
    answer_yes = true;
    talk(NPC_ULF);
    CHECK(spoke(dialog::cold_iron::offer, dialog::cold_iron::accept));
    CHECK(quest_status(QUEST_COLD_IRON) == QUEST_ACTIVE && quest_selected() == QUEST_COLD_IRON &&
          last_started == QUEST_COLD_IRON);
    CHECK(game.get_flag(FLAG_COLD_IRON_STARTED) && !game.get_flag(FLAG_COLD_IRON_ORE));
    CHECK(!strcmp(quest_objective(QUEST_COLD_IRON), "Ask Tobin for ore"));
    TilePos marker{};
    CHECK(quest_map_marker(AREA_OUTDOOR, marker) && marker == MinerTobinPost);
    CHECK(!quest_map_marker(AREA_STONEHAVEN_INTERIORS, marker));
    talk(NPC_ULF);
    CHECK(spoke(dialog::cold_iron::waiting));
    CHECK(save_valid());

    // Without being asked, Tobin has only his usual word.
    Game const asked = game;
    game.clear_flag(FLAG_COLD_IRON_STARTED);
    stand(beside(MinerTobinPost, 0, 1), NORTH);
    frame();
    CHECK(at_site(NPC_TOBIN, MinerTobinPost));
    talk(NPC_TOBIN);
    CHECK(spoke(dialog::clear_the_mine::tobin));
    CHECK(!game.get_flag(FLAG_COLD_IRON_ORE));
    game = asked;
    stand(beside(MinerTobinPost, 0, 1), NORTH);
    frame();

    // A party that holds Brenna changes nothing: the ore is Tobin's, whoever travels.
    CHECK(party_add(party_new_member(NPC_BRENNA, MOVEMENT_VAULT, ATTACK_IMPACT)));
    talk(NPC_TOBIN);
    CHECK(said(line_count - 1, NPC_NONE, "You received Cold Iron Ore!"));
    --line_count;
    CHECK(spoke(dialog::cold_iron::from_tobin));
    CHECK(game.get_flag(FLAG_COLD_IRON_ORE) && quest_status(QUEST_COLD_IRON) == QUEST_ACTIVE);
    CHECK(!strcmp(quest_objective(QUEST_COLD_IRON), "Take the ore to Ulf"));
    CHECK(quest_map_marker(AREA_OUTDOOR, marker) && marker == SmithyDoor);
    CHECK(quest_map_marker(AREA_STONEHAVEN_INTERIORS, marker) && marker == UlfForge);
    CHECK(save_valid());
    talk(NPC_TOBIN);
    CHECK(spoke(dialog::clear_the_mine::tobin));
    game = asked;
    game.set_flag(FLAG_COLD_IRON_ORE);

    // Ulf takes the ore to the forge, and the traveler watches: the scene is due once the word is
    // over, and it pays nothing.
    stand(beside(UlfForge, 0, 2), NORTH);
    frame();
    CHECK(at_site(NPC_ULF, UlfForge));
    uint16_t const gold = game.gold;
    CHECK(!equipment_owned(ITEM_IRON_FANG) && story_cutscene_due() == CUTSCENE_NONE);
    talk(NPC_ULF);
    CHECK(spoke(dialog::cold_iron::forge));
    CHECK(game.get_flag(FLAG_CUTSCENE_PENDING) && !game.get_flag(FLAG_COLD_IRON_FORGED));
    CHECK(story_cutscene_due() == CUTSCENE_FORGING);
    CHECK(quest_status(QUEST_COLD_IRON) == QUEST_ACTIVE && game.gold == gold &&
          !equipment_owned(ITEM_IRON_FANG));
    // The area says which scene is asked for, and an area with none leaves the request waiting.
    {
        Game const asking = game;
        game.area = AREA_VILLAGE_CAVES;
        CHECK(story_cutscene_due() == CUTSCENE_NONE);
        game = asking;
    }
    CHECK(play_due_scene() == CUTSCENE_FORGING);
    CHECK(!game.get_flag(FLAG_CUTSCENE_PENDING) && game.get_flag(FLAG_COLD_IRON_FORGED));
    CHECK(story_cutscene_due() == CUTSCENE_NONE && save_valid());
    CHECK(!strcmp(quest_objective(QUEST_COLD_IRON), "Take the fang from Ulf"));
    CHECK(quest_map_marker(AREA_STONEHAVEN_INTERIORS, marker) && marker == UlfForge);
    reload();
    CHECK(game.get_flag(FLAG_COLD_IRON_FORGED) && quest_status(QUEST_COLD_IRON) == QUEST_ACTIVE);

    // The next word puts the fang in the traveler's hand, once.
    stand(beside(UlfForge, 0, 2), NORTH);
    frame();
    talk(NPC_ULF);
    unsigned const before_fang = length_of(dialog::cold_iron::forged);
    CHECK(said(before_fang, NPC_NONE, "You received an Iron Fang!"));
    for(unsigned i = before_fang; i + 1 < line_count; ++i)
        lines[i] = lines[i + 1];
    --line_count;
    CHECK(spoke(dialog::cold_iron::forged, dialog::cold_iron::thanks));
    CHECK(quest_status(QUEST_COLD_IRON) == QUEST_COMPLETED && last_completed == QUEST_COLD_IRON &&
          last_experience == 25 && last_gold == 40);
    CHECK(game.gold == gold + 40 && equipment_owned(ITEM_IRON_FANG));
    CHECK(game.get_flag(FLAG_COLD_IRON_REPORTED) && save_valid());
    CHECK(!game.get_flag(FLAG_CUTSCENE_PENDING) && story_cutscene_due() == CUTSCENE_NONE);
    CHECK(!quest_objective(QUEST_COLD_IRON));
    // With the work done, Ulf offers the mail shirt left over from the iron, once and for 54 G.
    // A refusal costs nothing, and so does an offer the traveler cannot pay for.
    bool const was_yes = answer_yes;
    answer_yes = false;
    talk(NPC_ULF);
    CHECK(spoke(dialog::cold_iron::farewell, dialog::cold_iron::iron_mail));
    CHECK(game.gold == gold + 40 && !equipment_owned(ITEM_IRON_MAIL));
    answer_yes = true;
    uint16_t const purse = game.gold;
    game.gold = IRON_MAIL_PRICE - 1;
    talk(NPC_ULF);
    CHECK(spoke(dialog::cold_iron::farewell, dialog::cold_iron::iron_mail,
                dialog::cold_iron::iron_mail_short));
    CHECK(game.gold == IRON_MAIL_PRICE - 1 && !equipment_owned(ITEM_IRON_MAIL));
    game.gold = IRON_MAIL_PRICE + 6;
    sfx_stub_reset();
    talk(NPC_ULF);
    CHECK(spoke(dialog::cold_iron::farewell, dialog::cold_iron::iron_mail,
                dialog::cold_iron::iron_mail_sold));
    CHECK(game.gold == 6 && equipment_owned(ITEM_IRON_MAIL) && save_valid());
    CHECK(sfx_stub_count() && sfx_stub_record(sfx_stub_count() - 1).effect == SFX_PRICE);
    talk(NPC_ULF);
    CHECK(spoke(dialog::cold_iron::farewell));
    CHECK(game.gold == 6);
    game.gold = purse;
    answer_yes = was_yes;
    reload();
    CHECK(quest_status(QUEST_COLD_IRON) == QUEST_COMPLETED);

    // A save cannot hold a later fact without the earlier one.
    game.clear_flag(FLAG_COLD_IRON_FORGED);
    CHECK(!save_valid());
    game.set_flag(FLAG_COLD_IRON_FORGED);
    game.clear_flag(FLAG_COLD_IRON_ORE);
    CHECK(!save_valid());
    game.set_flag(FLAG_COLD_IRON_ORE);
    game.clear_flag(FLAG_COLD_IRON_STARTED);
    CHECK(!save_valid());
}

// The Chains Below: Hale asks for help with the quarry lift, the traveler rides the cage down, the
// goblins below fight as one battle, and Marit is freed. Hale's next word completes the quest.
// The pieces of equipment that lie about the world for a traveler who looks (src/logic/finds.h),
// apart from the Riveted Apron, which is Hale's reward for the rescue.
static constexpr ITEM_ID FOUND_ITEMS[] = {
    ITEM_NEEDLE_SPEAR,   ITEM_CRACKED_SABER, ITEM_OAK_SHIELD,  ITEM_WALLGUARD_ARMOR,
    ITEM_JAGGED_HALBERD, ITEM_SLUICE_TALLY,  ITEM_LEAD_BOOTS,  ITEM_SIEGE_HAMMER,
    ITEM_BRASS_KNUCKLE,  ITEM_WINCH_HOOK,    ITEM_TETHER_BELT, ITEM_SOFT_BANDAGES};

static void chains_below() {
    using namespace positions;
    static_assert(enemy_defeated_flag_at(CHAINS_SPAWN) == FLAG_CHAINS_CLEAR);
    after_the_rat();
    CHECK(!strcmp(npc_name(NPC_MARIT), "Marit"));
    CHECK(npc_location(NPC_MARIT) == NO_LOCATION && !npc_definition(NPC_MARIT)->talkable);
    stand(beside(MinerHalePost, 1, 0), WEST);
    frame();
    CHECK(at_site(NPC_HALE, MinerHalePost));
    CHECK(quest_status(QUEST_CHAINS_BELOW) == QUEST_NOT_STARTED);

    // The hoist only knocks until Hale has asked.
    press_from(beside(QuarryHoist, 0, 1), NORTH);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::chains_below::hoist()));
    CHECK(!game.get_flag(FLAG_CUTSCENE_PENDING) && story_cutscene_due() == CUTSCENE_NONE);

    // Hale says what he always says, and then asks; the traveler may refuse.
    stand(beside(MinerHalePost, 1, 0), WEST);
    frame();
    answer_yes = false;
    talk(NPC_HALE);
    CHECK(spoke(dialog::clear_the_mine::hale, dialog::chains_below::offer,
                dialog::chains_below::decline));
    CHECK(quest_status(QUEST_CHAINS_BELOW) == QUEST_NOT_STARTED);
    answer_yes = true;
    talk(NPC_HALE);
    CHECK(spoke(dialog::clear_the_mine::hale, dialog::chains_below::offer,
                dialog::chains_below::accept));
    CHECK(quest_status(QUEST_CHAINS_BELOW) == QUEST_ACTIVE &&
          quest_selected() == QUEST_CHAINS_BELOW && last_started == QUEST_CHAINS_BELOW);
    CHECK(game.get_flag(FLAG_CHAINS_STARTED) && !game.get_flag(FLAG_CHAINS_CLEAR));
    CHECK(!strcmp(quest_objective(QUEST_CHAINS_BELOW), "Ride the quarry lift down"));
    TilePos marker{};
    CHECK(quest_map_marker(AREA_OUTDOOR, marker) && marker == QuarryHoist);
    talk(NPC_HALE);
    CHECK(spoke(dialog::chains_below::waiting));
    CHECK(save_valid());

    // Facing the hoist, the traveler says whether they are ready. No leaves everything as it was.
    answer_yes = false;
    press_from(beside(QuarryHoist, 0, 1), NORTH);
    CHECK(spoke(dialog::chains_below::ride));
    CHECK(!game.get_flag(FLAG_CUTSCENE_PENDING) && story_cutscene_due() == CUTSCENE_NONE);
    answer_yes = true;
    press_from(beside(QuarryHoist, 0, 1), NORTH);
    CHECK(spoke(dialog::chains_below::ride));
    CHECK(game.get_flag(FLAG_CUTSCENE_PENDING) && story_cutscene_due() == CUTSCENE_CHAINS_DESCENT);

    // The cage goes down, and the fight with the goblins follows the scene at once.
    unsigned const fought = story_stub_battles(), logged = story_stub_count();
    CHECK(play_due_scene() == CUTSCENE_CHAINS_DESCENT && !game.get_flag(FLAG_CUTSCENE_PENDING));
    CHECK(!game.get_flag(FLAG_CHAINS_CLEAR));
    for(unsigned i = 0; i < 200 && story_stub_battles() == fought; ++i) {
        frame();
        CHECK(encounter_run() == PLAY_CONTINUE);
    }
    CHECK(story_stub_battles() == fought + 1);
    CHECK(story_stub_event(logged).kind == STORY_EVENT_BATTLE &&
          story_stub_event(logged).encounter == &BATTLE_CHAINS);
    CHECK(game.get_flag(FLAG_CHAINS_CLEAR) && game.get_flag(FLAG_CUTSCENE_PENDING));
    CHECK(quest_status(QUEST_CHAINS_BELOW) == QUEST_ACTIVE && save_valid());
    CHECK(!strcmp(quest_objective(QUEST_CHAINS_BELOW), "Tell Hale that Marit is safe"));
    CHECK(quest_map_marker(AREA_OUTDOOR, marker) && marker == MinerHalePost);

    // Marit is freed and taken up, and the cage hangs empty afterwards.
    CHECK(story_cutscene_due() == CUTSCENE_CHAINS_REUNION);
    CHECK(play_due_scene() == CUTSCENE_CHAINS_REUNION && !game.get_flag(FLAG_CUTSCENE_PENDING));
    CHECK(story_cutscene_due() == CUTSCENE_NONE && save_valid());
    press_from(beside(QuarryHoist, 0, 1), NORTH);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::chains_below::hoist_empty()));
    CHECK(!game.get_flag(FLAG_CUTSCENE_PENDING) && !equipment_owned(ITEM_TETHER_BELT));
    look_at(MinerLocker);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::chests::miner_locker_shut()));
    CHECK(!equipment_owned(ITEM_WINCH_HOOK));
    reload();
    CHECK(game.get_flag(FLAG_CHAINS_CLEAR) && quest_status(QUEST_CHAINS_BELOW) == QUEST_ACTIVE);

    // Hale's next word hands over the apron, once.
    stand(beside(MinerHalePost, 1, 0), WEST);
    frame();
    uint16_t const gold = game.gold;
    CHECK(!equipment_owned(ITEM_RIVETED_APRON));
    talk(NPC_HALE);
    unsigned const before_apron = length_of(dialog::chains_below::reward);
    CHECK(said(before_apron, NPC_NONE, "You received a Riveted Apron!"));
    for(unsigned i = before_apron; i + 1 < line_count; ++i)
        lines[i] = lines[i + 1];
    --line_count;
    CHECK(spoke(dialog::chains_below::reward, dialog::chains_below::thanks));
    CHECK(quest_status(QUEST_CHAINS_BELOW) == QUEST_COMPLETED &&
          last_completed == QUEST_CHAINS_BELOW && last_experience == 22 && last_gold == 18);
    CHECK(game.gold == gold + 18 && equipment_owned(ITEM_RIVETED_APRON));
    CHECK(game.get_flag(FLAG_CHAINS_REPORTED) && save_valid() &&
          !quest_objective(QUEST_CHAINS_BELOW));
    talk(NPC_HALE);
    CHECK(spoke(dialog::clear_the_mine::hale));
    CHECK(game.gold == gold + 18);
    reload();
    CHECK(quest_status(QUEST_CHAINS_BELOW) == QUEST_COMPLETED);

    // The rescue pays the apron and nothing else by itself. The belt hangs on the winch hook and
    // the hook lies in Hale's locker, each for a traveler who looks, once.
    for(ITEM_ID item : FOUND_ITEMS)
        CHECK(!equipment_owned(item));
    press_from(beside(QuarryHoist, 0, 1), NORTH);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::chains_below::hoist_belt()));
    CHECK(equipment_owned(ITEM_TETHER_BELT) && game.gold == gold + 18 && save_valid());
    CHECK(sfx_stub_count() && sfx_stub_record(0).effect == SFX_CHEST_OPEN);
    press_from(beside(QuarryHoist, 0, 1), NORTH);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::chains_below::hoist_empty()));
    look_at(MinerLocker);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::chests::miner_locker()));
    CHECK(equipment_owned(ITEM_WINCH_HOOK) && game.gold == gold + 18 && save_valid());
    CHECK(cached_tile(MinerLocker) == HOUSE_TILE_CHEST_OPEN);
    look_at(MinerLocker);
    CHECK(line_count == 1 && said(0, NPC_NONE, "The chest is empty."));
    reload();
    CHECK(equipment_owned(ITEM_TETHER_BELT) && equipment_owned(ITEM_WINCH_HOOK));

    // A save cannot hold a later fact without the earlier one.
    game.clear_flag(FLAG_CHAINS_CLEAR);
    CHECK(!save_valid());
    game.set_flag(FLAG_CHAINS_CLEAR);
    game.clear_flag(FLAG_CHAINS_STARTED);
    CHECK(!save_valid());
}

// Maren rolled soft bandages for the traveler who got rid of the rat. She offers them with the
// shop's welcome, for a price, until they are bought.
static void soft_bandages() {
    settled_game();
    answer_yes = true;
    game.gold = BANDAGES_PRICE;
    shop_requested = false;
    talk(NPC_MAREN);
    CHECK(shop_requested && spoke(dialog::shop::welcome));
    CHECK(!equipment_owned(ITEM_SOFT_BANDAGES) && game.gold == BANDAGES_PRICE);

    // The offer follows the report, and a traveler with too little gold is told so.
    after_the_rat();
    game.gold = BANDAGES_PRICE - 1;
    talk(NPC_MAREN);
    CHECK(spoke(dialog::shop::welcome, dialog::shop::bandages, dialog::shop::bandages_short));
    CHECK(!equipment_owned(ITEM_SOFT_BANDAGES) && game.gold == BANDAGES_PRICE - 1);

    // Saying no leaves the offer for next time.
    answer_yes = false;
    game.gold = 2 * BANDAGES_PRICE;
    talk(NPC_MAREN);
    CHECK(spoke(dialog::shop::welcome, dialog::shop::bandages));
    CHECK(!equipment_owned(ITEM_SOFT_BANDAGES) && game.gold == 2 * BANDAGES_PRICE);

    // Paying hands them over, and the shop opens as before.
    answer_yes = true;
    shop_requested = false;
    sfx_stub_reset();
    talk(NPC_MAREN);
    CHECK(spoke(dialog::shop::welcome, dialog::shop::bandages, dialog::shop::bandages_sold));
    CHECK(equipment_owned(ITEM_SOFT_BANDAGES) && game.gold == BANDAGES_PRICE);
    CHECK(sfx_stub_count() && sfx_stub_record(0).effect == SFX_PRICE);
    CHECK(shop_requested);
    CHECK(save_valid());
    shop_requested = false;
    reload();
    CHECK(equipment_owned(ITEM_SOFT_BANDAGES));

    // Once they are bought, she only welcomes.
    talk(NPC_MAREN);
    CHECK(spoke(dialog::shop::welcome) && game.gold == BANDAGES_PRICE);
    shop_requested = false;
}

// The first of each drink lies in a chest of its own (finds.h). A sample is a supply and not an
// item, so each chest keeps a flag, and a full pack refuses the sample without spending it.
static void drink_samples() {
    using namespace positions;

    struct Cache {
        TilePos where;
        FLAG taken;
        SUPPLY_ID drink;
        char const* found;
        uint8_t open;
    };

    for(Cache const& cache : {Cache{QuarryShedChest, FLAG_DRAUGHT_SAMPLE_TAKEN, SUPPLY_FORTIFYING,
                                    dialog::chests::quarry_shed(), TILE_CHEST_OPEN},
                              Cache{AbandonedHouseChest, FLAG_TEA_SAMPLE_TAKEN, SUPPLY_CLEARBELL,
                                    dialog::chests::abandoned_house(), HOUSE_TILE_CHEST_OPEN}}) {
        settled_game();
        Game const before = game;
        CHECK(!supply_count(game.supplies, cache.drink) && !game.get_flag(cache.taken));

        // A full stack refuses the sample, and the chest keeps it.
        game.supplies.quantity[cache.drink] = DRINK_LIMIT;
        look_at(cache.where);
        CHECK(line_count == 1 && said(0, NPC_NONE, "You cannot carry all the supplies."));
        CHECK(!game.get_flag(cache.taken) && game.supplies.quantity[cache.drink] == DRINK_LIMIT);
        game.supplies.quantity[cache.drink] = 0;

        // The sample is one drink. Nothing else changes but the chest's flag.
        look_at(cache.where);
        CHECK(line_count == 1 && said(0, NPC_NONE, cache.found));
        CHECK(supply_count(game.supplies, cache.drink) == 1 && game.get_flag(cache.taken));
        CHECK(game.gold == before.gold && save_valid());
        CHECK(cached_tile(cache.where) == cache.open);
        for(uint8_t id = 0; id < SUPPLY_COUNT; ++id)
            CHECK(id == cache.drink || game.supplies.quantity[id] == before.supplies.quantity[id]);
        game.clear_flag(cache.taken);
        CHECK(!memcmp(&game.flags, &before.flags, sizeof(WorldFlags)));
        game.set_flag(cache.taken);

        // The chest stays empty after the drink is drunk, and across a save.
        look_at(cache.where);
        CHECK(line_count == 1 && said(0, NPC_NONE, "The chest is empty."));
        game.supplies.quantity[cache.drink] = 0;
        reload();
        look_at(cache.where);
        CHECK(line_count == 1 && said(0, NPC_NONE, "The chest is empty."));
        CHECK(!supply_count(game.supplies, cache.drink) && game.get_flag(cache.taken));
        quiet_frames(1);
        CHECK(cached_tile(cache.where) == cache.open);
    }
}

// Alys brews the draught once the traveler has brought Marit up, and Jerome the tea once the
// knight's bell is laid to rest or the mirror is fed (src/logic/village_services.cpp).
static void drink_shops() {
    using namespace positions;
    after_the_rat();
    stand(beside(AlysPost, 0, 2), NORTH);
    frame();
    CHECK(at_site(NPC_ALYS, AlysPost));
    shop_requested = 0;
    talk(NPC_ALYS);
    CHECK(shop_requested == SHOP_STOCK_APOTHECARY && spoke(dialog::stonehaven::alys));
    game.set_flag(FLAG_CHAINS_REPORTED);
    shop_requested = 0;
    talk(NPC_ALYS);
    CHECK(shop_requested == (SHOP_STOCK_APOTHECARY | SHOP_STOCK_FORTIFYING));
    CHECK(spoke(dialog::stonehaven::alys, dialog::stonehaven::alys_draught));
    // The other drink is not for sale here.
    CHECK(!(shop_requested >> SUPPLY_CLEARBELL & 1) && !(shop_requested >> SUPPLY_ETHER & 1));
    shop_requested = 0;
    // The gatehouse's guards ask for the same draught when the armor has been beaten, whether or
    // not the quarry's lift was ever mended.
    game.clear_flag(FLAG_CHAINS_REPORTED);
    talk(NPC_ALYS);
    CHECK(shop_requested == SHOP_STOCK_APOTHECARY && spoke(dialog::stonehaven::alys));
    shop_requested = 0;
    game.set_flag(FLAG_KNIGHT_STARTED);
    game.set_flag(FLAG_KNIGHT_CLEAR);
    talk(NPC_ALYS);
    CHECK(shop_requested == SHOP_STOCK_APOTHECARY && spoke(dialog::stonehaven::alys));
    shop_requested = 0;
    game.set_flag(FLAG_KNIGHT_REPORTED);
    talk(NPC_ALYS);
    CHECK(shop_requested == (SHOP_STOCK_APOTHECARY | SHOP_STOCK_FORTIFYING));
    CHECK(spoke(dialog::stonehaven::alys, dialog::stonehaven::alys_draught_guard));
    shop_requested = 0;
    game.clear_flag(FLAG_KNIGHT_REPORTED);
    game.clear_flag(FLAG_KNIGHT_CLEAR);
    game.clear_flag(FLAG_KNIGHT_STARTED);

    auto jerome = [](DEBUG_START_POINT point, uint8_t area) {
        story_stub_reset(BATTLE_VICTORY);
        debug_start(point);
        CHECK(game.area == area);
        reload();
    };
    jerome(DEBUG_START_BELL_OFFER, AREA_ABBEY_INTERIORS);
    stand(beside(JeromeWorkshop, 0, 3), NORTH);
    frame();
    CHECK(at_site(NPC_JEROME, JeromeWorkshop));
    CHECK(!game.get_flag(FLAG_BELL_REPORTED) && !game.get_flag(FLAG_MIRROR_REPORTED));
    for(FLAG key : {FLAG_BELL_REPORTED, FLAG_MIRROR_REPORTED}) {
        game.clear_flag(FLAG_BELL_REPORTED);
        game.clear_flag(FLAG_MIRROR_REPORTED);
        shop_requested = 0;
        talk(NPC_JEROME);
        CHECK(shop_requested == SHOP_STOCK_WORKSHOP && spoke(dialog::bell_of_the_dead::jerome));
        game.set_flag(key);
        shop_requested = 0;
        talk(NPC_JEROME);
        CHECK(shop_requested == (SHOP_STOCK_WORKSHOP | SHOP_STOCK_CLEARBELL));
        CHECK(spoke(dialog::bell_of_the_dead::jerome, dialog::bell_of_the_dead::jerome_tea));
        CHECK(!(shop_requested >> SUPPLY_FORTIFYING & 1));
    }
    shop_requested = 0;
}

// A piece of equipment lies in each of the places of src/logic/finds.h. Taking it is a few words
// and the item, and the item's own ownership bit is the whole record: looking again finds the place
// empty, a save keeps it so, and an item that came by any other road empties its place as well.
static void equipment_finds() {
    using namespace positions;

    struct Place {
        TilePos where;
        ITEM_ID item;
        char const* found;
        char const* empty;
        uint8_t taken;
    };

    constexpr char CHEST_EMPTY[] = "The chest is empty.";
    static Place const PLACES[] = {
        {BarnToolRack, ITEM_NEEDLE_SPEAR, dialog::finds::barn_rack_found(),
         dialog::finds::barn_rack_empty(), 0},
        {CampPot, ITEM_CRACKED_SABER, dialog::finds::camp_pot_found(),
         dialog::finds::camp_pot_empty(), TILE_POT_BROKEN},
        {HollowLogWest, ITEM_OAK_SHIELD, dialog::finds::hollow_log_found(),
         dialog::finds::hollow_log_empty(), 0},
        {HollowLogEast, ITEM_OAK_SHIELD, dialog::finds::hollow_log_found(),
         dialog::finds::hollow_log_empty(), 0},
        {RuinNiche, ITEM_WALLGUARD_ARMOR, dialog::finds::ruin_niche_found(),
         dialog::finds::ruin_niche_empty(), 0},
        {QuarryTools, ITEM_JAGGED_HALBERD, dialog::finds::quarry_tools_found(),
         dialog::finds::quarry_tools_empty(), 0},
        {LakeshoreChest, ITEM_SLUICE_TALLY, dialog::chests::lakeshore(), CHEST_EMPTY,
         TILE_CHEST_OPEN},
        {PlateauChest, ITEM_LEAD_BOOTS, dialog::chests::plateau(), CHEST_EMPTY, TILE_CHEST_OPEN},
        {QuarryFarChest, ITEM_SIEGE_HAMMER, dialog::chests::quarry_far(), CHEST_EMPTY,
         TILE_CHEST_OPEN},
        {RiverChest, ITEM_RIVER_CLOAK, dialog::chests::river_cloak(), CHEST_EMPTY, TILE_CHEST_OPEN},
        {OrchardRoots, ITEM_THORN_PIKE, dialog::finds::thorn_pike_found(),
         dialog::finds::thorn_pike_empty(), 0},
        {OrchardBlock, ITEM_WOODCUT_AXE, dialog::finds::woodcut_axe_found(),
         dialog::finds::woodcut_axe_empty(), 0},
        {OrchardRack, ITEM_HOPPER_VEST, dialog::finds::hopper_vest_found(),
         dialog::finds::hopper_vest_empty(), 0},
        {MeadowGateHorn, ITEM_RAM_HORN, dialog::finds::ram_horn_found(),
         dialog::finds::ram_horn_empty(), 0},
    };

    settled_game();
    for(Place const& place : PLACES) {
        // Nothing but the item's own bit changes, and the place is the same on the next visit.
        if(equipment_owned(place.item))
            continue;
        Game const before = game;
        look_at(place.where);
        CHECK(line_count == 1 && said(0, NPC_NONE, place.found));
        CHECK(sfx_stub_count() && sfx_stub_record(0).effect == SFX_CHEST_OPEN);
        CHECK(equipment_owned(place.item) && game.gold == before.gold && save_valid());
        game.clear_flag(equipment_flag(place.item));
        CHECK(!memcmp(&game.flags, &before.flags, sizeof(WorldFlags)));
        game.set_flag(equipment_flag(place.item));
        look_at(place.where);
        CHECK(line_count == 1 && said(0, NPC_NONE, place.empty) && game.gold == before.gold);
        if(place.taken)
            CHECK(cached_tile(place.where) == place.taken);
        reload();
        CHECK(equipment_owned(place.item));
        look_at(place.where);
        CHECK(line_count == 1 && said(0, NPC_NONE, place.empty));
        if(place.taken) {
            quiet_frames(1);
            CHECK(cached_tile(place.where) == place.taken);
        }
    }
    for(ITEM_ID item : FOUND_ITEMS)
        CHECK(equipment_owned(item) == (item != ITEM_BRASS_KNUCKLE && item != ITEM_WINCH_HOOK &&
                                        item != ITEM_TETHER_BELT && item != ITEM_SOFT_BANDAGES));

    // An item that was handed over some other way leaves its place empty from the start.
    for(Place const& place : PLACES) {
        settled_game();
        CHECK(equipment_acquire(place.item));
        Game const before = game;
        look_at(place.where);
        CHECK(line_count == 1 && said(0, NPC_NONE, place.empty));
        CHECK(game.gold == before.gold && !sfx_stub_count());
    }

    // Garrick's locker is padlocked until he is home, and Hale's until Marit is up.
    struct Locker {
        TilePos where;
        ITEM_ID item;
        FLAG key;
        char const* shut;
        char const* found;
    };

    for(Locker const& locker :
        {Locker{WatchtowerLocker, ITEM_BRASS_KNUCKLE, FLAG_WATCHMAN_REPORTED,
                dialog::chests::watchtower_locker_shut(), dialog::chests::watchtower_locker()},
         Locker{MinerLocker, ITEM_WINCH_HOOK, FLAG_CHAINS_REPORTED,
                dialog::chests::miner_locker_shut(), dialog::chests::miner_locker()}}) {
        settled_game();
        look_at(locker.where);
        CHECK(line_count == 1 && said(0, NPC_NONE, locker.shut));
        CHECK(!equipment_owned(locker.item) && !sfx_stub_count());
        CHECK(cached_tile(locker.where) == HOUSE_TILE_CHEST_CLOSED);
        game.set_flag(locker.key);
        look_at(locker.where);
        CHECK(line_count == 1 && said(0, NPC_NONE, locker.found));
        CHECK(equipment_owned(locker.item));
        quiet_frames(1);
        CHECK(cached_tile(locker.where) == HOUSE_TILE_CHEST_OPEN);
        look_at(locker.where);
        CHECK(line_count == 1 && said(0, NPC_NONE, CHEST_EMPTY));
    }
}

// The Hungry Mirror's puzzle, solved by walking. The model is the real game: the floor is read from
// the map as the tile pass leaves it for each arrangement of the plates, and the mirrors and plates
// are worked by walking and pressing A. A search over every place to stand and every arrangement of
// the room finds the shortest way to the light that burns both crystals.
namespace mirror_walk {

constexpr unsigned WIDTH = 16, HEIGHT = 12, CELLS = WIDTH * HEIGHT, STATES = 256;
constexpr int8_t DX[4] = {0, 1, 0, -1}, DY[4] = {-1, 0, 1, 0};
constexpr uint8_t BUTTONS[4] = {BTN_UP, BTN_RIGHT, BTN_DOWN, BTN_LEFT};

static bool clear_cell[8][CELLS];

constexpr unsigned cell_of(TilePos pos) {
    return pos.y * WIDTH + pos.x;
}

static unsigned plate_cell(unsigned plate) {
    return cell_of(mirror_room::PLATES[plate]);
}

static unsigned mirror_cell(unsigned mirror) {
    return cell_of(mirror_room::TURNING[mirror].pos);
}

// Whether block `i` stands raised with the plates as the arrangement `state` has them.
static bool raised(uint8_t state, unsigned i) {
    unsigned down = (state >> mirror_room::PLATE_BIT) & mirror_room::PILLARS[i].mask, parity = 0;
    for(; down; down >>= 1)
        parity ^= down & 1;
    return parity != mirror_room::PILLARS[i].lowered_when;
}

// Where a walker may stand when the plates are as `mask` has them (bit 0 is plate A).
static void read_floor() {
    for(unsigned mask = 0; mask < 8; ++mask) {
        uint8_t const state = (uint8_t)(mask << mirror_room::PLATE_BIT);
        game.transient_bits.write_byte(0, state);
        bool seen[mirror_room::PILLAR_COUNT + mirror_room::PLATE_COUNT] = {};
        for(unsigned cell = 0; cell < CELLS; ++cell) {
            game.player = {(uint16_t)(cell % WIDTH * TILE), (uint16_t)(cell / WIDTH * TILE), SOUTH,
                           0};
            // The exit leads out of the room as soon as it is walked onto, and is no floor here.
            if(cell == cell_of(positions::MirrorRoomExit))
                continue;
            game_update(0);
            CHECK(game.area == AREA_MIRROR_ROOM);
            clear_cell[mask][cell] = player_terrain_clear((uint16_t)(cell % WIDTH * TILE),
                                                          (uint16_t)(cell / WIDTH * TILE));
            // The tile pass draws the blocks and plates as the plates have them, wherever they are
            // in the cache. Each is seen from some cell for every setting of the plates.
            for(unsigned i = 0; i < mirror_room::PILLAR_COUNT; ++i) {
                TilePos const pos = mirror_room::PILLARS[i].pos;
                if(cached_tile(pos) == TILE_OUTSIDE)
                    continue;
                CHECK(cached_tile(pos) ==
                      (raised(state, i) ? DUNGEON_TILE_BLOCK_RAISED : DUNGEON_TILE_BLOCK_LOWERED));
                seen[i] = true;
            }
            for(unsigned i = 0; i < mirror_room::PLATE_COUNT; ++i) {
                TilePos const pos = mirror_room::PLATES[i];
                if(cached_tile(pos) == TILE_OUTSIDE)
                    continue;
                CHECK(cached_tile(pos) == ((mask >> i & 1) ? DUNGEON_TILE_PRESSURE_PLATE_DOWN
                                                           : DUNGEON_TILE_PRESSURE_PLATE));
                seen[mirror_room::PILLAR_COUNT + i] = true;
            }
        }
        for(bool drawn : seen)
            CHECK(drawn);
    }
    game.transient_bits.write_byte(0, 0);
}

// The arrangement that lights both crystals, found by turning the room's bits one at a time with
// the game's own check.
static uint8_t find_solution() {
    Game const saved = game;
    uint8_t found = 0;
    unsigned count = 0;
    for(unsigned state = 0; state < STATES; ++state) {
        game.clear_flag(FLAG_MIRROR_SOLVED);
        game.transient_bits.write_byte(0, (uint8_t)(state ^ 1));
        mirror_room::turn_mirror(0);
        if(game.get_flag(FLAG_MIRROR_SOLVED)) {
            found = (uint8_t)state;
            ++count;
        }
    }
    CHECK(count == 1);
    game = saved;
    return found;
}

struct Action {
    uint8_t kind; // 0 to 3: step that way. 4 to 8: turn that mirror.
    unsigned cell;
    uint8_t state;
};

// The shortest way, as steps and turns, from standing on `from` in arrangement `state` to a place
// and arrangement that `done` accepts. A step onto a plate presses it, unless `plates_press` is
// false, as in a room that is solved. Blocks are in the way as the plates say.
template <class Done>
static std::vector<Action> shortest(unsigned from, uint8_t state, bool plates_press, Done done) {
    std::vector<int32_t> before(CELLS * STATES, -1);
    std::vector<uint8_t> how(CELLS * STATES, 0);
    std::vector<uint32_t> queue;
    uint32_t const start = (uint32_t)(from * STATES + state);
    before[start] = (int32_t)start;
    queue.push_back(start);
    int32_t reached = -1;
    for(size_t head = 0; head < queue.size() && reached < 0; ++head) {
        uint32_t const node = queue[head];
        unsigned const cell = node / STATES;
        uint8_t const now = (uint8_t)(node % STATES);
        auto visit = [&](unsigned next_cell, uint8_t next_state, uint8_t kind) {
            uint32_t const next = (uint32_t)(next_cell * STATES + next_state);
            if(before[next] >= 0)
                return;
            before[next] = (int32_t)node;
            how[next] = kind;
            queue.push_back(next);
            if(reached < 0 && done(next_cell, next_state))
                reached = (int32_t)next;
        };
        for(uint8_t dir = 0; dir < 4; ++dir) {
            int const x = (int)(cell % WIDTH) + DX[dir], y = (int)(cell / WIDTH) + DY[dir];
            if(x < 0 || y < 0 || x >= (int)WIDTH || y >= (int)HEIGHT)
                continue;
            unsigned const next = (unsigned)y * WIDTH + (unsigned)x;
            if(next == cell_of(positions::MirrorRoomExit) ||
               !clear_cell[(now >> mirror_room::PLATE_BIT) & 7][next])
                continue;
            uint8_t after = now;
            for(unsigned plate = 0; plate < mirror_room::PLATE_COUNT; ++plate)
                if(plates_press && next == plate_cell(plate))
                    after ^= (uint8_t)(1u << (mirror_room::PLATE_BIT + plate));
            visit(next, after, dir);
        }
        if(!plates_press)
            continue;
        for(unsigned mirror = 0; mirror < mirror_room::MIRROR_COUNT; ++mirror) {
            unsigned const at = mirror_cell(mirror);
            for(uint8_t dir = 0; dir < 4; ++dir)
                if((int)(cell % WIDTH) + DX[dir] == (int)(at % WIDTH) &&
                   (int)(cell / WIDTH) + DY[dir] == (int)(at / WIDTH))
                    visit(cell, (uint8_t)(now ^ (1u << mirror)), (uint8_t)(4 + mirror));
        }
    }
    std::vector<Action> path;
    if(reached < 0)
        return path;
    for(int32_t node = reached; (uint32_t)node != start; node = before[(size_t)node])
        path.push_back({how[(size_t)node], (unsigned)node / STATES, (uint8_t)(node % STATES)});
    return {path.rbegin(), path.rend()};
}

// Walks one action in the real game, and checks that the room is where the search said it would be.
static void perform(Action const& action, unsigned& cell) {
    if(action.kind < 4) {
        uint16_t const x = (uint16_t)(action.cell % WIDTH * TILE),
                       y = (uint16_t)(action.cell / WIDTH * TILE);
        for(unsigned i = 0; i < 2 * TILE && (game.player.x != x || game.player.y != y); ++i)
            game_update(BUTTONS[action.kind]);
        CHECK(game.player.x == x && game.player.y == y);
        frame();
    } else {
        unsigned const at = mirror_cell(action.kind - 4u);
        for(uint8_t dir = 0; dir < 4; ++dir)
            if((int)(cell % WIDTH) + DX[dir] == (int)(at % WIDTH) &&
               (int)(cell / WIDTH) + DY[dir] == (int)(at / WIDTH))
                game.player.facing = (DIRECTION)dir;
        game_update(0, BTN_A);
        frame();
    }
    cell = action.cell;
    CHECK(mirror_room::state() == action.state);
}

} // namespace mirror_walk

// What the overlay holds at a tile of the view that the player's place on the map has put on
// screen.
static uint8_t overlay_frame_at(TilePos pos) {
    int const column = pos.x - (camera.x >> TILE_SHIFT), row = pos.y - (camera.y >> TILE_SHIFT);
    if(!tile_overlay.used || column < 0 || row < 0 || column >= VIEW_SPAN_WIDTH ||
       row >= VIEW_SPAN_HEIGHT)
        return OVERLAY_EMPTY;
    return tile_overlay.frames[row * VIEW_SPAN_WIDTH + column];
}

// The Hungry Mirror: Petra asks, the glass carries the traveler into the mirror room, the light
// that burns both crystals ends the puzzle, and the girl's scene and Petra's thanks follow.
static void hungry_mirror() {
    using namespace positions;
    using namespace mirror_walk;
    static_assert(area_zone(AREA_MIRROR_ROOM) == ZONE_CAVE);
    static_assert(!area_allows_saving(AREA_MIRROR_ROOM));

    // Before Petra has asked, the glass is only a mirror.
    settled_game();
    press_from(beside(AbandonedHouseMirror, 0, 1), NORTH);
    CHECK(game.area == AREA_VILLAGE_INTERIORS && line_count == 1 &&
          said(0, NPC_NONE, dialog::hungry_mirror::glass()));
    CHECK(story_cutscene_due() == CUTSCENE_NONE && !npc_find(NPC_MIRRA));

    // Petra asks once, and the traveler may refuse.
    stand(beside(PetraLane, 0, 1), NORTH);
    frame();
    CHECK(npc_find(NPC_PETRA) && quest_status(QUEST_HUNGRY_MIRROR) == QUEST_NOT_STARTED);
    answer_yes = false;
    talk(NPC_PETRA);
    CHECK(spoke(dialog::village::petra, dialog::hungry_mirror::offer,
                dialog::hungry_mirror::decline));
    CHECK(quest_status(QUEST_HUNGRY_MIRROR) == QUEST_NOT_STARTED &&
          !game.get_flag(FLAG_MIRROR_STARTED));
    answer_yes = true;
    talk(NPC_PETRA);
    CHECK(
        spoke(dialog::village::petra, dialog::hungry_mirror::offer, dialog::hungry_mirror::accept));
    CHECK(quest_status(QUEST_HUNGRY_MIRROR) == QUEST_ACTIVE &&
          quest_selected() == QUEST_HUNGRY_MIRROR && last_started == QUEST_HUNGRY_MIRROR);
    CHECK(game.get_flag(FLAG_MIRROR_STARTED) && !game.get_flag(FLAG_MIRROR_SOLVED));
    CHECK(!strcmp(quest_objective(QUEST_HUNGRY_MIRROR), dialog::hungry_mirror::objective_mirror()));
    TilePos marker{};
    CHECK(quest_map_marker(AREA_OUTDOOR, marker) && marker == AbandonedHouseDoor);
    CHECK(quest_map_marker(AREA_VILLAGE_INTERIORS, marker) && marker == AbandonedHouseMirror);
    talk(NPC_PETRA);
    CHECK(spoke(dialog::hungry_mirror::waiting) && save_valid());

    // The glass ripples and carries the traveler into the room of mirrors, which cannot be saved
    // in.
    press_from(beside(AbandonedHouseMirror, 0, 1), NORTH);
    CHECK(spoke(dialog::hungry_mirror::ripple));
    CHECK(game.area == AREA_MIRROR_ROOM && !area_allows_saving(game.area));
    CHECK(game.player.x == MirrorRoomSpawn.x * TILE && game.player.y == MirrorRoomSpawn.y * TILE &&
          game.player.facing == NORTH);
    CHECK(game.transient_bits.read_byte(0) == 0 && !game.get_flag(FLAG_MIRROR_SOLVED));
    CHECK(quest_map_marker(AREA_MIRROR_ROOM, marker) && marker == MirrorRoomGirl);
    CHECK(story_cutscene_due() == CUTSCENE_NONE && !game.get_flag(FLAG_CUTSCENE_PENDING));
    // The girl waves from her wall, out of sight of the doorway.
    CHECK(!npc_find(NPC_MIRRA));
    stand(beside(MirrorRoomGirl, -2, 0), EAST);
    CHECK(at_site(NPC_MIRRA, MirrorRoomGirl) && !game.get_flag(FLAG_CUTSCENE_PENDING));

    // The plaque, the pane of smoked glass and the fixed mirror speak.
    look_at(MirrorRoomPlaque);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::signs::mirror_room_plaque()));
    look_at(MirrorRoomSplitter);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::signs::sunken_splitter()));
    look_at(MirrorRoomFixedMirror);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::signs::laser_vault_fixed_mirror()));

    // Leaving puts the room back at rest.
    stand(MirrorRoomSpawn, NORTH);
    game.transient_bits.write_byte(0, 0b10100101);
    walk_out(BTN_DOWN);
    CHECK(game.area == AREA_VILLAGE_INTERIORS && story_cutscene_due() == CUTSCENE_NONE);
    press_from(beside(AbandonedHouseMirror, 0, 1), NORTH);
    CHECK(game.area == AREA_MIRROR_ROOM && game.transient_bits.read_byte(0) == 0);

    // The floor as the tile pass leaves it, for every setting of the plates.
    read_floor();
    stand(MirrorRoomSpawn, NORTH);
    frame();
    unsigned cell = cell_of(MirrorRoomSpawn);
    CHECK(clear_cell[0][cell]);
    for(unsigned mask = 0; mask < 8; ++mask) {
        // Standing blocks, a mirror, a plate, a crystal or a wall are not floor to stand on.
        CHECK(!clear_cell[mask][cell_of(MirrorRoomMirrorA)] &&
              !clear_cell[mask][cell_of(MirrorRoomCrystalNorth)]);
        CHECK(clear_cell[mask][plate_cell(0)] && clear_cell[mask][plate_cell(1)] &&
              clear_cell[mask][plate_cell(2)]);
    }

    // The room can be solved by walking, and not in a few steps.
    uint8_t const solution = find_solution();
    auto const solving =
        shortest(cell, 0, true, [&](unsigned, uint8_t state) { return state == solution; });
    CHECK(!solving.empty());
    unsigned turns = 0;
    for(Action const& action : solving)
        turns += action.kind >= 4;
    CHECK(solving.size() >= 30 && turns == 4);

    sfx_stub_reset();
    for(Action const& action : solving) {
        CHECK(!game.get_flag(FLAG_MIRROR_SOLVED));
        perform(action, cell);
    }
    CHECK(game.get_flag(FLAG_MIRROR_SOLVED) && game.get_flag(FLAG_CUTSCENE_PENDING));
    CHECK(mirror_room::state() == solution && save_valid());
    CHECK(sfx_stub_count() && sfx_stub_record(sfx_stub_count() - 1).effect == SFX_ORB_LIGHT &&
          sfx_stub_record(sfx_stub_count() - 1).then == SFX_GRIND_OPEN);
    CHECK(!strcmp(quest_objective(QUEST_HUNGRY_MIRROR), dialog::hungry_mirror::objective_report()));
    // The scene belongs to the house, and the girl has left her wall.
    CHECK(story_cutscene_due() == CUTSCENE_NONE);
    frame();
    CHECK(!npc_find(NPC_MIRRA));
    CHECK(quest_map_marker(AREA_OUTDOOR, marker) && marker == PetraLane);

    // Both crystals burn, and the room's turns are over.
    game.player = {(uint16_t)(12 * TILE), (uint16_t)(4 * TILE), EAST, 0};
    game_update(0);
    CHECK(overlay_frame_at(MirrorRoomCrystalNorth) != OVERLAY_EMPTY &&
          overlay_frame_at(MirrorRoomCrystalSouth) != OVERLAY_EMPTY);
    cell = cell_of({AREA_MIRROR_ROOM, 12, 4});
    sfx_stub_reset();
    game_update(0, BTN_A);
    CHECK(mirror_room::state() == solution && !sfx_stub_count());

    // The way out is open from wherever the traveler stands, and the girl's scene waits in the
    // house.
    unsigned const spawn = cell_of(MirrorRoomSpawn);
    auto const leaving =
        shortest(cell, solution, false, [&](unsigned at, uint8_t) { return at == spawn; });
    CHECK(!leaving.empty());
    for(Action const& action : leaving)
        perform(action, cell);
    walk_out(BTN_DOWN);
    CHECK(game.area == AREA_VILLAGE_INTERIORS &&
          game.player_is_in_region(AbandonedHouseRoomsRegion));
    CHECK(story_cutscene_due() == CUTSCENE_MIRROR);
    CHECK(play_due_scene() == CUTSCENE_MIRROR && !game.get_flag(FLAG_CUTSCENE_PENDING));
    CHECK(story_cutscene_due() == CUTSCENE_NONE && save_valid());
    reload();
    CHECK(game.get_flag(FLAG_MIRROR_SOLVED) && story_cutscene_due() == CUTSCENE_NONE);

    // The glass is quiet, and carries no one in again.
    press_from(beside(AbandonedHouseMirror, 0, 1), NORTH);
    CHECK(game.area == AREA_VILLAGE_INTERIORS && line_count == 1 &&
          said(0, NPC_NONE, dialog::hungry_mirror::glass_quiet()));

    // Petra will not touch the sandwich, and gives the robe, once.
    stand(beside(PetraLane, 0, 1), NORTH);
    frame();
    uint16_t const gold = game.gold;
    CHECK(!equipment_owned(ITEM_MOONWEAVE_ROBE));
    talk(NPC_PETRA);
    unsigned const before_robe = length_of(dialog::hungry_mirror::reward);
    CHECK(said(before_robe, NPC_NONE, "You received a Moonweave Robe!"));
    for(unsigned i = before_robe; i + 1 < line_count; ++i)
        lines[i] = lines[i + 1];
    --line_count;
    CHECK(spoke(dialog::hungry_mirror::reward, dialog::hungry_mirror::thanks));
    CHECK(quest_status(QUEST_HUNGRY_MIRROR) == QUEST_COMPLETED &&
          last_completed == QUEST_HUNGRY_MIRROR && last_experience == 12 && last_gold == 8);
    CHECK(game.gold == gold + 8 && equipment_owned(ITEM_MOONWEAVE_ROBE));
    CHECK(game.get_flag(FLAG_MIRROR_REPORTED) && save_valid() &&
          !quest_objective(QUEST_HUNGRY_MIRROR));
    talk(NPC_PETRA);
    CHECK(spoke(dialog::hungry_mirror::thanks) && game.gold == gold + 8);
    reload();
    CHECK(quest_status(QUEST_HUNGRY_MIRROR) == QUEST_COMPLETED);

    // Afterward a portrait of the girl hangs where the glass was.
    press_from(beside(AbandonedHouseMirror, 0, 1), NORTH);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::hungry_mirror::portrait()));
    quiet_frames(1);
    CHECK(cached_tile(AbandonedHouseMirror) == HOUSE_TILE_PAINTING_PORTRAIT);
    CHECK(game.area == AREA_VILLAGE_INTERIORS);

    // A save cannot hold a later fact without the earlier one.
    game.clear_flag(FLAG_MIRROR_SOLVED);
    CHECK(!save_valid());
    game.set_flag(FLAG_MIRROR_SOLVED);
    game.clear_flag(FLAG_MIRROR_STARTED);
    CHECK(!save_valid());
}

// Says yes to Dunn beside the wagon, then plays the scene and its fight as the exploration loop
// would, and returns once the wolves are beaten.
static void moon_fight() {
    unsigned const fought = story_stub_battles(), logged = story_stub_count();
    QUEST_STATUS const before = quest_status(QUEST_MOON_HUNT);
    stand(beside(positions::MoonTrader, -1, 0), EAST);
    frame();
    bool const asked = answer_yes;
    answer_yes = true;
    talk(NPC_DUNN);
    CHECK(spoke(dialog::moon_hunt::pinned, dialog::moon_hunt::drive));
    answer_yes = asked;
    CHECK(play_due_scene() == CUTSCENE_MOON_HUNT && !game.get_flag(FLAG_CUTSCENE_PENDING));
    CHECK(!game.get_flag(FLAG_MOON_CLEAR));
    // The scene starts no quest, so no notice comes between it and the fight.
    CHECK(quest_status(QUEST_MOON_HUNT) == before);
    // The world is refreshed between the scene and the fight, with the traveler still in the
    // wagon's region, and the scene does not ask for itself again: the fight is pending.
    CHECK(encounter_pending());
    update_visible_world(0, false);
    CHECK(!game.get_flag(FLAG_CUTSCENE_PENDING) && story_cutscene_due() == CUTSCENE_NONE);
    // The fight follows the scene at once, as the exploration loop has it.
    CHECK(encounter_run() == PLAY_CONTINUE);
    CHECK(story_stub_battles() == fought + 1);
    CHECK(story_stub_event(logged).kind == STORY_EVENT_BATTLE &&
          story_stub_event(logged).encounter == &BATTLE_MOON_WOLVES);
    CHECK(game.get_flag(FLAG_MOON_CLEAR) && !game.get_flag(FLAG_CUTSCENE_PENDING));
    // The road is clear, so the world's next frame has no scene to ask for.
    frame();
    CHECK(!game.get_flag(FLAG_CUTSCENE_PENDING));
}

// The Moon Hunt: Isolde hears a horn, the road's pennants lead to a wagon with a trader on its roof
// and two wolves around it, the fight clears the road, and the carriers' hall opens with the
// rewards of the people who heard.
static void moon_hunt() {
    using namespace positions;
    static_assert(enemy_defeated_flag_at(MOON_SPAWN) == FLAG_MOON_CLEAR);

    // Until the bridge is open there is no wagon: the road is bare, the scene never starts, and
    // Isolde has no errand.
    story_stub_reset(BATTLE_VICTORY);
    settled_game();
    stand(MoonRoadNorth, SOUTH);
    quiet_frames(3);
    CHECK(story_cutscene_due() == CUTSCENE_NONE && !game.get_flag(FLAG_CUTSCENE_PENDING));
    CHECK(!line_count);
    CHECK(cached_tile(MoonWagon) == TILE_GRASS_09 &&
          cached_tile(beside(MoonWagon, 1, 0)) == TILE_GRASS_08);
    CHECK(!npc_find(NPC_DUNN) && !npc_find(NPC_MOON_WOLF_NORTH));

    // Past the bridge the pennants and the wagon stand on the road, and the trader is on its roof.
    story_stub_reset(BATTLE_VICTORY);
    game_new();
    debug_start_alone(DEBUG_START_MOON_ROAD);
    rumors_over();
    update_visible_world(0, false);
    CHECK(save_valid() && game.area == AREA_OUTDOOR && story_cutscene_due() == CUTSCENE_NONE);
    quiet_frames(5);
    CHECK(!line_count && !game.get_flag(FLAG_CUTSCENE_PENDING));
    // A traveler who goes down the road unasked hears the trader call out, once, and nothing else
    // starts. A traveler who helps is started on the quest once the wolves are beaten.
    Game const unasked = game;
    line_count = 0;
    stand(beside(MoonRoadNorth, 0, 1), SOUTH);
    CHECK(cached_tile(MoonWagon) == TILE_MINECART_LOADED &&
          cached_tile(beside(MoonWagon, 1, 0)) == TILE_MINECART_TIPPED &&
          cached_tile(beside(MoonWagon, -1, 0)) == TILE_FLAG &&
          cached_tile(beside(MoonRoadNorth, 0, -1)) == TILE_FLAG &&
          cached_tile(beside(MoonRoadNorth, -2, 1)) == TILE_FLAG);
    frame();
    CHECK(spoke(dialog::moon_hunt::shout) && at_site(NPC_DUNN, MoonTrader));
    // Each wolf paces a short beat east from its own spot beside the trader, and is solid wherever
    // it has got to.
    constexpr NPC_ID WOLVES[] = {NPC_MOON_WOLF_NORTH, NPC_MOON_WOLF_SOUTH};
    constexpr TilePos DENS[] = {MoonWolfNorth, MoonWolfSouth};
    bool moved[2] = {};
    for(unsigned count = 0; count < 600; ++count) {
        frame();
        for(unsigned i = 0; i < 2; ++i) {
            Npc const* wolf = npc_find(WOLVES[i]);
            CHECK(wolf);
            uint16_t const x = wolf->actor.x, y = wolf->actor.y;
            int const dx = x - DENS[i].x * TILE, dy = y - DENS[i].y * TILE;
            CHECK(dx >= 0 && dx < TILE && !dy);
            CHECK(x >= (MoonTrader.x + 1) * TILE);
            CHECK(player_terrain_clear(x, y));
            CHECK(!npc_player_clear(x, y, WEST, false));
            moved[i] |= dx || dy;
        }
    }
    CHECK(moved[0] && moved[1]);
    quiet_frames(5);
    CHECK(!line_count && !game.get_flag(FLAG_CUTSCENE_PENDING) && !encounter_pending() &&
          story_cutscene_due() == CUTSCENE_NONE &&
          quest_status(QUEST_MOON_HUNT) == QUEST_NOT_STARTED);
    // The first pennant warns of what is ahead.
    press_from(beside(MoonPennant, -1, 0), EAST);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::moon_hunt::pennant()));
    moon_fight();
    CHECK(quest_status(QUEST_MOON_HUNT) == QUEST_ACTIVE && quest_selected() == QUEST_MOON_HUNT &&
          last_started == QUEST_MOON_HUNT && game.get_flag(FLAG_MOON_STARTED) && save_valid());
    game = unasked;
    reload();
    CHECK(quest_status(QUEST_MOON_HUNT) == QUEST_NOT_STARTED && !game.get_flag(FLAG_MOON_CLEAR));

    // Walking into either wolf starts the fight with no scene and no question, and winning it ends
    // the quest: Dunn thanks the traveler and pays there and then.
    for(TilePos const den : DENS) {
        game = unasked;
        reload();
        // The wagon stands north of the north wolf, so the traveler comes at it from the east.
        bool const north = den == MoonWolfNorth;
        stand(north ? beside(den, 2, 0) : beside(den, 0, 1), north ? WEST : NORTH);
        CHECK(player_terrain_clear(game.player.x, game.player.y));
        frame();
        unsigned const fought = story_stub_battles(), logged = story_stub_count();
        uint16_t const purse = game.gold;
        line_count = 0;
        last_started = QUEST_NONE;
        for(unsigned i = 0; i < 3 * TILE && !encounter_pending(); ++i)
            game_update(north ? BTN_LEFT : BTN_UP);
        CHECK(encounter_pending() && !game.get_flag(FLAG_CUTSCENE_PENDING));
        // Dunn may have shouted on the way. Nothing else is said before the fight.
        line_count = 0;
        CHECK(encounter_run() == PLAY_CONTINUE && story_stub_battles() == fought + 1);
        CHECK(story_stub_event(logged).encounter == &BATTLE_MOON_WOLVES);
        CHECK(!npc_find(NPC_MOON_WOLF_NORTH) && !npc_find(NPC_MOON_WOLF_SOUTH));
        CHECK(spoke(dialog::moon_hunt::thanks));
        // The quest is over as soon as it starts, so only its completion is announced.
        CHECK(quest_status(QUEST_MOON_HUNT) == QUEST_COMPLETED && last_started == QUEST_NONE &&
              last_completed == QUEST_MOON_HUNT && game.gold == purse + 10);
        CHECK(game.get_flag(FLAG_MOON_CLEAR) && game.get_flag(FLAG_MOON_REPORTED) && save_valid());
        CHECK(story_cutscene_due() == CUTSCENE_NONE && !encounter_pending());
    }
    game = unasked;
    reload();

    // Isolde's blanket comes first, for the traveler who brought Garrick home. Then she asks, and
    // the traveler may refuse. The pennants wait for an answer of yes.
    stand(beside(InnGuestStanding, 0, 1), NORTH);
    frame();
    CHECK(!equipment_owned(ITEM_PADDED_SHAWL));
    talk(NPC_ISOLDE);
    unsigned const before_shawl = length_of(dialog::moon_hunt::shawl);
    CHECK(said(before_shawl, NPC_NONE, "You received a Padded Shawl!"));
    for(unsigned i = before_shawl; i + 1 < line_count; ++i)
        lines[i] = lines[i + 1];
    --line_count;
    CHECK(spoke(dialog::moon_hunt::shawl) && equipment_owned(ITEM_PADDED_SHAWL));
    CHECK(quest_status(QUEST_MOON_HUNT) == QUEST_NOT_STARTED);
    answer_yes = false;
    talk(NPC_ISOLDE);
    CHECK(spoke(dialog::inn::isolde_open, dialog::moon_hunt::ask, dialog::moon_hunt::decline));
    CHECK(quest_status(QUEST_MOON_HUNT) == QUEST_NOT_STARTED && !game.get_flag(FLAG_MOON_STARTED));
    answer_yes = true;
    talk(NPC_ISOLDE);
    CHECK(spoke(dialog::inn::isolde_open, dialog::moon_hunt::ask, dialog::moon_hunt::accept));
    CHECK(quest_status(QUEST_MOON_HUNT) == QUEST_ACTIVE && quest_selected() == QUEST_MOON_HUNT &&
          last_started == QUEST_MOON_HUNT && game.get_flag(FLAG_MOON_STARTED));
    CHECK(!strcmp(quest_objective(QUEST_MOON_HUNT), dialog::moon_hunt::objective_road()));
    TilePos marker{};
    CHECK(quest_map_marker(AREA_OUTDOOR, marker) && marker == MoonWagon);
    talk(NPC_ISOLDE);
    CHECK(spoke(dialog::moon_hunt::waiting) && save_valid());

    // The trader asks for help. A no leaves the wolves walking, and the hall stays shut.
    stand(beside(MoonTrader, 1, -2), SOUTH);
    frame();
    CHECK(!game.get_flag(FLAG_CUTSCENE_PENDING) && at_site(NPC_DUNN, MoonTrader));
    answer_yes = false;
    talk(NPC_DUNN);
    CHECK(spoke(dialog::moon_hunt::pinned, dialog::moon_hunt::not_yet));
    CHECK(!game.get_flag(FLAG_CUTSCENE_PENDING) && !game.get_flag(FLAG_MOON_CLEAR));
    answer_yes = true;
    stand(beside(CarriersHallDoor, 0, 1), NORTH);
    frame();
    press_from(beside(CarriersHallDoor, 0, 1), NORTH);
    CHECK(game.area == AREA_OUTDOOR && line_count == 1 &&
          said(0, NPC_NONE, dialog::signs::carriers_hall_closed()));

    // Walking down the road starts nothing: the traveler may pass the wagon, and come back. A yes
    // to Dunn begins the scene, and the fight follows at once.
    stand(beside(MoonRoadNorth, 0, 1), SOUTH);
    quiet_frames(5);
    CHECK(story_cutscene_due() == CUTSCENE_NONE);
    moon_fight();
    CHECK(quest_status(QUEST_MOON_HUNT) == QUEST_ACTIVE && save_valid());
    CHECK(!strcmp(quest_objective(QUEST_MOON_HUNT), "Speak with Dunn at his wagon"));
    CHECK(story_cutscene_due() == CUTSCENE_NONE && !game.get_flag(FLAG_CUTSCENE_PENDING));
    reload();
    CHECK(game.get_flag(FLAG_MOON_CLEAR) && at_site(NPC_DUNN, MoonTrader));
    CHECK(quest_map_marker(AREA_OUTDOOR, marker) && marker == MoonTrader);
    // The wolves are beaten, and the scene does not play again.
    stand(beside(MoonRoadNorth, 0, -1), SOUTH);
    stand(MoonRoadNorth, SOUTH);
    quiet_frames(3);
    CHECK(story_cutscene_due() == CUTSCENE_NONE && !story_stub_battles() == false);
    CHECK(!npc_find(NPC_MOON_WOLF_NORTH) && !npc_find(NPC_MOON_WOLF_SOUTH));

    // Dunn climbs down for the traveler, and pays.
    stand(beside(MoonTrader, 0, -1), SOUTH);
    frame();
    uint16_t const gold = game.gold;
    talk(NPC_DUNN);
    CHECK(spoke(dialog::moon_hunt::thanks));
    CHECK(quest_status(QUEST_MOON_HUNT) == QUEST_COMPLETED && last_completed == QUEST_MOON_HUNT &&
          last_experience == 12 && last_gold == 10 && game.gold == gold + 10);
    CHECK(game.get_flag(FLAG_MOON_REPORTED) && save_valid() && !quest_objective(QUEST_MOON_HUNT));
    reload();

    // The road stands as it was, and the trader is gone from it.
    stand(beside(MoonRoadNorth, 0, 1), SOUTH);
    quiet_frames(3);
    CHECK(cached_tile(MoonWagon) == TILE_GRASS_09 &&
          cached_tile(beside(MoonWagon, 1, 0)) == TILE_GRASS_08 &&
          cached_tile(beside(MoonWagon, -1, 0)) == TILE_GRASS_09 &&
          cached_tile(beside(MoonRoadNorth, 0, -1)) == TILE_GRASS_08 &&
          cached_tile(beside(MoonRoadNorth, -2, 1)) == TILE_GRASS_16);
    CHECK(!npc_find(NPC_DUNN) && story_cutscene_due() == CUTSCENE_NONE);
    stand(MoonRoadNorth, SOUTH);
    quiet_frames(3);
    CHECK(story_cutscene_due() == CUTSCENE_NONE);

    // The hall opens for a traveler who has been thanked: Dunn is at his counter, and gives a Pack
    // Totem once. He offers the boots until they are bought, and sells them for 48 G.
    stand(beside(CarriersHallDoor, 0, 1), NORTH);
    frame();
    game_update(0, BTN_A);
    CHECK(game.area == AREA_STONEHAVEN_INTERIORS &&
          game.player_is_in_region(CarriersHallRoomsRegion));
    stand(beside(CarriersHallCounter, 0, 1), NORTH);
    frame();
    CHECK(at_site(NPC_DUNN, CarriersHallCounter));
    answer_yes = false;
    CHECK(!equipment_owned(ITEM_PACK_TOTEM) && !equipment_owned(ITEM_TRAVELERS_BOOTS));
    sfx_stub_reset();
    talk(NPC_DUNN);
    unsigned const before_totem =
        length_of(dialog::moon_hunt::hall) + length_of(dialog::moon_hunt::totem);
    CHECK(said(before_totem, NPC_NONE, "You received a Pack Totem!"));
    for(unsigned i = before_totem; i + 1 < line_count; ++i)
        lines[i] = lines[i + 1];
    --line_count;
    CHECK(spoke(dialog::moon_hunt::hall, dialog::moon_hunt::totem, dialog::moon_hunt::boots,
                dialog::moon_hunt::boots_declined));
    CHECK(equipment_owned(ITEM_PACK_TOTEM) && !equipment_owned(ITEM_TRAVELERS_BOOTS) &&
          game.gold == gold + 10);
    CHECK(sfx_stub_count() && sfx_stub_record(0).effect == SFX_CHEST_OPEN && save_valid());
    answer_yes = true;
    game.gold = BOOTS_PRICE - 1;
    talk(NPC_DUNN);
    CHECK(spoke(dialog::moon_hunt::hall_again, dialog::moon_hunt::boots,
                dialog::moon_hunt::boots_short));
    CHECK(game.gold == BOOTS_PRICE - 1 && !equipment_owned(ITEM_TRAVELERS_BOOTS));
    game.gold = BOOTS_PRICE + 4;
    sfx_stub_reset();
    talk(NPC_DUNN);
    CHECK(spoke(dialog::moon_hunt::hall_again, dialog::moon_hunt::boots,
                dialog::moon_hunt::boots_sold));
    CHECK(game.gold == 4 && equipment_owned(ITEM_TRAVELERS_BOOTS));
    CHECK(sfx_stub_count() && sfx_stub_record(0).effect == SFX_PRICE && save_valid());
    talk(NPC_DUNN);
    CHECK(spoke(dialog::moon_hunt::hall_again) && game.gold == 4);
    reload();
    CHECK(equipment_owned(ITEM_PACK_TOTEM) && equipment_owned(ITEM_TRAVELERS_BOOTS));
    // The way out leads back to the door.
    stand(beside(CarriersHallExit, 0, -1), SOUTH);
    walk_out(BTN_DOWN);
    CHECK(game.area == AREA_OUTDOOR);

    // Isolde and Fenn reward the traveler who saw the wagon home. Isolde gives the knife, and then
    // only talks of the horn.
    stand(beside(InnGuestStanding, 0, 1), NORTH);
    frame();
    CHECK(!equipment_owned(ITEM_PATHFINDERS_KNIFE));
    sfx_stub_reset();
    talk(NPC_ISOLDE);
    unsigned const before_knife = length_of(dialog::moon_hunt::knife);
    CHECK(said(before_knife, NPC_NONE, "You received a Pathfinder's Knife!"));
    for(unsigned i = before_knife; i + 1 < line_count; ++i)
        lines[i] = lines[i + 1];
    --line_count;
    CHECK(spoke(dialog::moon_hunt::knife));
    CHECK(equipment_owned(ITEM_PATHFINDERS_KNIFE));
    CHECK(sfx_stub_count() && sfx_stub_record(0).effect == SFX_CHEST_OPEN);
    // Garrick is home, so she offers to travel. This traveler never asks her along, and everything
    // that follows is as it would be without her.
    bool const asked = answer_yes;
    answer_yes = false;
    talk(NPC_ISOLDE);
    CHECK(spoke(dialog::moon_hunt::recruit_offer, dialog::moon_hunt::recruit_decline));
    CHECK(!party_contains(NPC_ISOLDE) && at_site(NPC_ISOLDE, InnGuestStanding));
    answer_yes = asked;

    stand(beside(InnGuestWandering, 0, 3), NORTH);
    frame();
    CHECK(!equipment_owned(ITEM_SURVIVORS_RIBBON));
    talk(NPC_FENN);
    unsigned const before_ribbon = length_of(dialog::moon_hunt::ribbon);
    CHECK(said(before_ribbon, NPC_NONE, "You received a Survivor's Ribbon!"));
    for(unsigned i = before_ribbon; i + 1 < line_count; ++i)
        lines[i] = lines[i + 1];
    --line_count;
    CHECK(spoke(dialog::moon_hunt::ribbon) && equipment_owned(ITEM_SURVIVORS_RIBBON));
    talk(NPC_FENN);
    CHECK(spoke(dialog::moon_hunt::ribbon_again));
    reload();

    // A save cannot hold a later fact without the earlier one.
    game.clear_flag(FLAG_MOON_CLEAR);
    CHECK(!save_valid());
    game.set_flag(FLAG_MOON_CLEAR);
    game.clear_flag(FLAG_MOON_STARTED);
    CHECK(!save_valid());
}

// Isolde's blanket is hers to give as soon as Garrick is home, with or without the Moon Hunt.
static void moon_hunt_blanket() {
    settled_game();
    game.set_flag(FLAG_WATCHMAN_REPORTED);
    stand(beside(positions::InnGuestStanding, 0, 1), NORTH);
    frame();
    talk(NPC_ISOLDE);
    unsigned const before_shawl = length_of(dialog::moon_hunt::shawl);
    CHECK(said(before_shawl, NPC_NONE, "You received a Padded Shawl!"));
    CHECK(equipment_owned(ITEM_PADDED_SHAWL) && !equipment_owned(ITEM_PATHFINDERS_KNIFE));
    CHECK(!game.get_flag(FLAG_MOON_STARTED));
}

// Isolde offers to travel once the wagon is home and Garrick is. The traveler may refuse and be
// asked again, may hold a full party and be told where to find her, and may send her home and bring
// her back. Her room stays taken while she travels, Fenn remarks on her absence, and in the
// carriers' hall she finds the stop that the board does not name, once a visit.
static void isolde_travels() {
    using namespace positions;
    auto begin = [](DEBUG_START_POINT point) {
        story_stub_reset(BATTLE_VICTORY);
        game_new();
        debug_start_alone(point);
        rumors_over();
        update_visible_world(0, false);
        frame();
        CHECK(save_valid() && at_site(NPC_ISOLDE, InnGuestStanding));
        CHECK(game.player_is_on_tile(beside(InnGuestStanding, 0, 1)) &&
              game.player.facing == NORTH);
        line_count = 0;
    };
    auto offer = [](auto answer) {
        answer_yes = answer;
        talk(NPC_ISOLDE);
    };

    // A refusal leaves her where she is, and the offer stands.
    begin(DEBUG_START_ISOLDE_OFFER);
    CHECK(game.party.count == 2 && equipment_owned(ITEM_PATHFINDERS_KNIFE) &&
          equipment_owned(ITEM_PADDED_SHAWL));
    for(unsigned i = 0; i < 2; ++i) {
        offer(false);
        CHECK(spoke(dialog::moon_hunt::recruit_offer, dialog::moon_hunt::recruit_decline));
        CHECK(game.party.count == 2 && at_site(NPC_ISOLDE, InnGuestStanding) && save_valid());
    }
    // Fenn has nothing to say of her while she is at home.
    equipment_acquire(ITEM_SURVIVORS_RIBBON);
    stand(beside(InnGuestWandering, 0, 3), NORTH);
    frame();
    talk(NPC_FENN);
    CHECK(spoke(dialog::moon_hunt::ribbon_again));
    stand(beside(InnGuestStanding, 0, 1), NORTH);
    frame();

    // Yes brings her, at two levels below the traveler's five, with her choices to make.
    unsigned joins = story_stub_joins();
    offer(true);
    CHECK(spoke(dialog::moon_hunt::recruit_offer, dialog::moon_hunt::recruit_join));
    CHECK(party_contains(NPC_ISOLDE) && !npc_find(NPC_ISOLDE) && game.party.count == 3);
    CHECK(story_stub_joins() == joins + 1 && story_stub_last_join() == NPC_ISOLDE);
    PartyMember& isolde = game.party.members[2];
    CHECK(isolde.id == NPC_ISOLDE && isolde.level == 3 && !isolde.experience &&
          isolde.movement_class == MOVEMENT_CHARGE && isolde.attack_class == ATTACK_FLANK &&
          party_unspent_perks(isolde) == 1 && isolde.hp == party_max_hp(isolde));
    CHECK(save_valid());
    quiet_frames(60);
    CHECK(!npc_find(NPC_ISOLDE) && save_valid());
    reload();
    CHECK(party_contains(NPC_ISOLDE) && !npc_find(NPC_ISOLDE));

    // Her bed is still taken while she is away. It is the first of the inn's guest rooms.
    constexpr TilePos bed = InnBedARegion.tile_at(0, 1);
    press_from({bed.area, bed.x, (uint8_t)(bed.y + 1)}, NORTH);
    CHECK(spoke(dialog::inn::taken) && !game.get_flag(FLAG_INN_ROOM_RESERVED));

    // Fenn notices that she has gone.
    stand(beside(InnGuestWandering, 0, 3), NORTH);
    frame();
    talk(NPC_FENN);
    CHECK(spoke(dialog::moon_hunt::fenn_travels));

    // In the hall she finds the stop that the board does not name, once on each visit.
    equipment_acquire(ITEM_PACK_TOTEM);
    equipment_acquire(ITEM_TRAVELERS_BOOTS);
    auto enter_hall = [] {
        stand(beside(CarriersHallDoor, 0, 1), NORTH);
        frame();
        game_update(0, BTN_A);
        CHECK(game.area == AREA_STONEHAVEN_INTERIORS);
        stand(beside(CarriersHallCounter, 0, 1), NORTH);
        frame();
        CHECK(at_site(NPC_DUNN, CarriersHallCounter));
    };
    for(unsigned visit = 0; visit < 2; ++visit) {
        enter_hall();
        talk(NPC_DUNN);
        CHECK(spoke(dialog::moon_hunt::hall_again, dialog::moon_hunt::unmarked_stop));
        talk(NPC_DUNN);
        CHECK(spoke(dialog::moon_hunt::hall_again));
        stand(beside(CarriersHallExit, 0, -1), SOUTH);
        walk_out(BTN_DOWN);
        CHECK(game.area == AREA_OUTDOOR);
    }

    // Sent home, she keeps what she earned and waits in her room, and Fenn forgets the remark.
    party_gain_experience(game.party.members[2], 16);
    PartyMember const left = game.party.members[2];
    CHECK(left.level == 3 && left.experience == 16);
    CHECK(party_dismiss(2) && game.party.count == 2 && save_valid());
    game.party.members[0].level = 10;
    reload();
    quiet_frames(100);
    stand(beside(InnGuestStanding, 0, 1), NORTH);
    frame();
    CHECK(at_site(NPC_ISOLDE, InnGuestStanding));
    stand(beside(InnGuestWandering, 0, 3), NORTH);
    frame();
    talk(NPC_FENN);
    CHECK(spoke(dialog::moon_hunt::ribbon_again));
    stand(beside(InnGuestStanding, 0, 1), NORTH);
    frame();
    // The offer stands, and she returns as she left, not as a traveler of level 10 would hire her.
    offer(false);
    CHECK(spoke(dialog::moon_hunt::recruit_offer, dialog::moon_hunt::recruit_decline));
    offer(true);
    CHECK(spoke(dialog::moon_hunt::recruit_offer, dialog::moon_hunt::recruit_join));
    PartyMember const& back = game.party.members[2];
    CHECK(party_contains(NPC_ISOLDE) && back.level == left.level &&
          back.experience == left.experience && back.perk_ranks == left.perk_ranks &&
          back.hp == party_max_hp(back) && back.ap == party_max_ap(back) && save_valid());

    // A full party is told where to find her, and the offer waits until a place opens.
    begin(DEBUG_START_ISOLDE_FULL);
    CHECK(game.party.count == PARTY_CAPACITY && party_contains(NPC_BRENNA));
    for(unsigned i = 0; i < 2; ++i) {
        offer(true);
        CHECK(spoke(dialog::moon_hunt::recruit_full));
        CHECK(!party_contains(NPC_ISOLDE) && at_site(NPC_ISOLDE, InnGuestStanding) &&
              game.party.count == PARTY_CAPACITY && save_valid());
    }
    CHECK(party_dismiss(3) && game.party.count == 3);
    offer(true);
    CHECK(spoke(dialog::moon_hunt::recruit_offer, dialog::moon_hunt::recruit_join));
    CHECK(party_contains(NPC_ISOLDE) && game.party.count == PARTY_CAPACITY && save_valid());
    CHECK(story_stub_last_join() == NPC_ISOLDE);

    // Without the recruit's news, the offer is not made: the wagon alone leaves her with the knife.
    story_stub_reset(BATTLE_VICTORY);
    settled_game();
    game.set_flag(FLAG_TROUBLE_REPORTED);
    game.set_flag(FLAG_MOON_STARTED);
    game.set_flag(FLAG_MOON_CLEAR);
    game.set_flag(FLAG_MOON_REPORTED);
    equipment_acquire(ITEM_PATHFINDERS_KNIFE);
    stand(beside(InnGuestStanding, 0, 1), NORTH);
    frame();
    answer_yes = true;
    talk(NPC_ISOLDE);
    CHECK(spoke(dialog::moon_hunt::knife_again) && !party_contains(NPC_ISOLDE));
}

// The scene that a talk starts, and the fight that follows it at once, as the exploration loop has
// them.
static void scene_and_fight(CUTSCENE scene, BattleEncounter const& fight, FLAG clear) {
    unsigned const fought = story_stub_battles(), logged = story_stub_count();
    CHECK(game.get_flag(FLAG_CUTSCENE_PENDING) && story_cutscene_due() == scene);
    CHECK(!game.get_flag(clear) && !encounter_pending());
    CHECK(play_due_scene() == scene && !game.get_flag(FLAG_CUTSCENE_PENDING));
    CHECK(encounter_pending());
    // The world is refreshed between the scene and the fight, and the scene does not ask again.
    update_visible_world(0, false);
    CHECK(!game.get_flag(FLAG_CUTSCENE_PENDING) && story_cutscene_due() == CUTSCENE_NONE);
    CHECK(encounter_run() == PLAY_CONTINUE);
    CHECK(story_stub_battles() == fought + 1);
    CHECK(story_stub_event(logged).kind == STORY_EVENT_BATTLE &&
          story_stub_event(logged).encounter == &fight);
    CHECK(game.get_flag(clear) && !encounter_pending());
    frame();
    CHECK(!game.get_flag(FLAG_CUTSCENE_PENDING));
}

// Runs frames, with the traveler out of sight of `place` first, until the actor is at the site.
static bool arrives_at(NPC_ID id, TilePos site) {
    for(unsigned i = 0; i < 400 && !at_site(id, site); ++i)
        frame();
    return at_site(id, site);
}

// The One That Got Away: once the bridge is open Hamlin asks for a hand with the net, the scene
// takes the rod and starts the quest, the float by the bridge points upstream, Piers shows where
// the rod stuck, and pulling it from the causeway's rock brings up a fight. Hamlin pays and gives
// the bead.
static void serpent_of_the_ford() {
    using namespace positions;
    static_assert(enemy_defeated_flag_at(FORD_SPAWN) == FLAG_FORD_CLEAR);
    static_assert(FLAG_FORD_LOCATED < FLAG_COUNT);
    auto begin = [](DEBUG_START_POINT point) {
        story_stub_reset(BATTLE_VICTORY);
        game_new();
        debug_start_alone(point);
        rumors_over();
        update_visible_world(0, false);
        frame();
        CHECK(save_valid() && game.area == AREA_OUTDOOR);
        line_count = 0;
    };
    TilePos marker{};
    TilePos const bank = beside(HamlinBank, 1, 0), shore = beside(FordFloat, 0, -1);

    // While the bridge is shut Hamlin only talks about the river.
    story_stub_reset(BATTLE_VICTORY);
    settled_game();
    answer_yes = true;
    talk(NPC_HAMLIN);
    CHECK(spoke(dialog::village::hamlin) && quest_status(QUEST_SERPENT_FORD) == QUEST_NOT_STARTED);
    CHECK(!game.get_flag(FLAG_FORD_STARTED) && !game.get_flag(FLAG_CUTSCENE_PENDING));

    // A refusal leaves the quest alone, and Hamlin asks again.
    begin(DEBUG_START_FORD_OFFER);
    CHECK(at_site(NPC_HAMLIN, HamlinBank) && game.player_is_on_tile(bank));
    CHECK(!tile_solid(cached_tile(bank)) && game.player.facing == WEST);
    for(unsigned i = 0; i < 2; ++i) {
        answer_yes = false;
        press_from(bank, WEST);
        CHECK(spoke(dialog::serpent_ford::ask, dialog::serpent_ford::decline));
        CHECK(quest_status(QUEST_SERPENT_FORD) == QUEST_NOT_STARTED &&
              quest_selected() == QUEST_NONE);
        CHECK(!game.get_flag(FLAG_CUTSCENE_PENDING) && save_valid());
    }
    // Before the line is taken there is no float and no rod, and Piers only passes the time.
    press_from(shore, SOUTH);
    CHECK(!line_count);
    press_from(FordRock, NORTH);
    CHECK(!line_count);
    talk(NPC_PIERS);
    CHECK(spoke(dialog::serpent_ford::idle) && !game.get_flag(FLAG_CUTSCENE_PENDING));

    // Yes brings on the scene, which starts the quest, and the notice comes after it. A tracked
    // quest stays tracked.
    stand(bank, WEST);
    game.set_flag(FLAG_READER_STARTED);
    CHECK(quest_select(QUEST_READER_OF_MARKS));
    answer_yes = true;
    talk(NPC_HAMLIN);
    CHECK(spoke(dialog::serpent_ford::ask));
    CHECK(quest_status(QUEST_SERPENT_FORD) == QUEST_NOT_STARTED);
    track_start_notices = false;
    CHECK(story_cutscene_due() == CUTSCENE_FORD_BITE);
    CHECK(play_due_scene() == CUTSCENE_FORD_BITE && !game.get_flag(FLAG_CUTSCENE_PENDING));
    frame();
    track_start_notices = true;
    CHECK(quest_status(QUEST_SERPENT_FORD) == QUEST_ACTIVE &&
          quest_selected() == QUEST_READER_OF_MARKS && last_started == QUEST_SERPENT_FORD);
    CHECK(quest_select(last_started));
    CHECK(!strcmp(quest_objective(QUEST_SERPENT_FORD), dialog::serpent_ford::objective_follow()));
    CHECK(quest_map_marker(AREA_OUTDOOR, marker) && marker == FordFloat);
    talk(NPC_HAMLIN);
    CHECK(spoke(dialog::serpent_ford::waiting) && save_valid());
    reload();
    CHECK(quest_status(QUEST_SERPENT_FORD) == QUEST_ACTIVE);

    // The float, examined from the bank, points upstream.
    stand(shore);
    frame();
    CHECK(!tile_solid(cached_tile(shore)) && tile_solid(cached_tile(FordFloat)));
    press_from(shore, SOUTH);
    CHECK(spoke(dialog::serpent_ford::float_found) && game.get_flag(FLAG_FORD_FLOAT));
    CHECK(!strcmp(quest_objective(QUEST_SERPENT_FORD), dialog::serpent_ford::objective_piers()));
    CHECK(quest_map_marker(AREA_OUTDOOR, marker) && marker == FordBench && save_valid());
    talk(NPC_HAMLIN);
    CHECK(spoke(dialog::serpent_ford::waiting_float));

    // Piers tells what Piers saw, and the scene that shows it marks the rod.
    stand(beside(FordBench, 1, 0), WEST);
    frame();
    CHECK(at_site(NPC_PIERS, FordBench) && !tile_solid(cached_tile(FordBench)));
    talk(NPC_PIERS);
    CHECK(spoke(dialog::serpent_ford::asked) && !game.get_flag(FLAG_FORD_LOCATED));
    CHECK(play_due_scene() == CUTSCENE_FORD_WITNESS && game.get_flag(FLAG_FORD_LOCATED));
    CHECK(!strcmp(quest_objective(QUEST_SERPENT_FORD), dialog::serpent_ford::objective_stones()));
    CHECK(quest_map_marker(AREA_OUTDOOR, marker) && marker == FordRodSnag && save_valid());
    talk(NPC_PIERS);
    CHECK(spoke(dialog::serpent_ford::located) && !game.get_flag(FLAG_CUTSCENE_PENDING));
    talk(NPC_HAMLIN);
    CHECK(spoke(dialog::serpent_ford::waiting_located));

    // The rod can be pulled only from the causeway's rock. A refusal leaves it there.
    begin(DEBUG_START_FORD_ROCK);
    CHECK(quest_selected() == QUEST_SERPENT_FORD && game.player_is_on_tile(FordRock));
    CHECK(game.player.facing == NORTH && game.player_is_in_region(FordRegion));
    CHECK(!tile_solid(cached_tile(FordRock)) && tile_solid(cached_tile(FordRodSnag)));
    answer_yes = false;
    press_from(FordRock, NORTH);
    CHECK(spoke(dialog::serpent_ford::pull, dialog::serpent_ford::pull_declined));
    CHECK(!game.get_flag(FLAG_CUTSCENE_PENDING) && story_cutscene_due() == CUTSCENE_NONE);
    quiet_frames(30);
    CHECK(!game.get_flag(FLAG_CUTSCENE_PENDING));
    // Yes starts the scene, which ends at the fight, and the rod is back.
    answer_yes = true;
    press_from(FordRock, NORTH);
    CHECK(spoke(dialog::serpent_ford::pull));
    uint16_t const gold = game.gold;
    line_count = 0;
    scene_and_fight(CUTSCENE_FORD, BATTLE_FORD, FLAG_FORD_CLEAR);
    CHECK(spoke([] { dialog_show(dialog::serpent_ford::rod_found()); }));
    CHECK(!game.get_flag(FLAG_FORD_REPORTED));
    CHECK(quest_status(QUEST_SERPENT_FORD) == QUEST_ACTIVE && game.gold == gold && save_valid());
    CHECK(!strcmp(quest_objective(QUEST_SERPENT_FORD), dialog::serpent_ford::objective_report()));
    CHECK(quest_map_marker(AREA_OUTDOOR, marker) && marker == HamlinBank);
    press_from(FordRock, NORTH);
    CHECK(!line_count);
    press_from(shore, SOUTH);
    CHECK(!line_count);
    CHECK(!game.get_flag(FLAG_BRIAR_CLEAR) && !npc_find(enemy_id(FORD_SPAWN)));
    // The fight starts no practice session: no creature returns while the story goes on.
    CHECK(game.practice_timer == 0);
    reload();
    CHECK(game.get_flag(FLAG_FORD_CLEAR) && !encounter_pending());

    // Piers saw the catch, and the bench's coat is still drying.
    talk(NPC_PIERS);
    CHECK(spoke(dialog::serpent_ford::landed));
    look_at(FordBenchLog);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::finds::reed_armor_wait()));
    CHECK(!equipment_owned(ITEM_REED_ARMOR));

    // Hamlin pays once, with a bead from the ferry rope.
    begin(DEBUG_START_FORD_REPORT);
    CHECK(!equipment_owned(ITEM_FERRY_BEAD));
    uint16_t const before = game.gold;
    notices = 0;
    talk(NPC_HAMLIN);
    CHECK(lines_before_panels <= line_count && quest_status(QUEST_SERPENT_FORD) == QUEST_COMPLETED);
    CHECK(spoke(dialog::serpent_ford::report, dialog::serpent_ford::bead,
                [] { dialog_show(dialog::serpent_ford::ferry_bead()); }));
    CHECK(equipment_owned(ITEM_FERRY_BEAD) && game.gold == before + 8);
    CHECK(last_completed == QUEST_SERPENT_FORD && last_experience == 10 && last_gold == 8);
    CHECK(game.get_flag(FLAG_FORD_REPORTED) && save_valid());
    talk(NPC_HAMLIN);
    CHECK(spoke(dialog::serpent_ford::thanks) && game.gold == before + 8);
    talk(NPC_PIERS);
    CHECK(spoke(dialog::serpent_ford::bench));
    reload();
    CHECK(quest_status(QUEST_SERPENT_FORD) == QUEST_COMPLETED && equipment_owned(ITEM_FERRY_BEAD));

    // The ferryman's bench holds a find that is the river's to give once Hamlin has paid, and the
    // chest on the north bank is never shut by the quest.
    begin(DEBUG_START_FORD_OFFER);
    look_at(FordBenchLog);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::finds::reed_armor_wait()));
    CHECK(!equipment_owned(ITEM_REED_ARMOR) && !sfx_stub_count());
    game.set_flag(FLAG_FORD_STARTED);
    game.set_flag(FLAG_FORD_CLEAR);
    look_at(FordBenchLog);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::finds::reed_armor_wait()));
    game.set_flag(FLAG_FORD_REPORTED);
    look_at(FordBenchLog);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::finds::reed_armor_found()));
    CHECK(equipment_owned(ITEM_REED_ARMOR) && save_valid());
    look_at(FordBenchLog);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::finds::reed_armor_empty()));
}

// The Briar Queen: a shepherd in Stonehaven has heard of the orchard, Tessa keeps its gate and has
// lost it to a spider and its mushrooms, the scene shows the queen, and one fight on the grove
// board clears it. Tessa thanks the traveler, sells her coat once, and offers to travel. The offer
// can be refused and stands, waits while the party is full, and a dismissed Tessa returns to her
// gate as she left it.
static void briar_queen() {
    using namespace positions;
    static_assert(enemy_defeated_flag_at(BRIAR_SPAWN) == FLAG_BRIAR_CLEAR);
    auto begin = [](DEBUG_START_POINT point) {
        story_stub_reset(BATTLE_VICTORY);
        game_new();
        debug_start_alone(point);
        rumors_over();
        update_visible_world(0, false);
        frame();
        CHECK(save_valid() && game.area == AREA_OUTDOOR);
        line_count = 0;
    };
    TilePos marker{};
    auto fight = [] { scene_and_fight(CUTSCENE_BRIAR, BATTLE_BRIAR, FLAG_BRIAR_CLEAR); };

    // Lowen's rumor, refused and then taken. A yes starts the quest and offers tracking.
    track_start_notices = false;
    story_stub_reset(BATTLE_VICTORY);
    settled_game();
    answer_yes = false;
    for(unsigned i = 0; i < 2; ++i) {
        talk(NPC_LOWEN);
        CHECK(spoke(dialog::reader_of_marks::lowen, dialog::briar_queen::rumor,
                    dialog::briar_queen::rumor_decline));
        CHECK(quest_status(QUEST_BRIAR_QUEEN) == QUEST_NOT_STARTED &&
              quest_selected() == QUEST_NONE);
    }
    answer_yes = true;
    talk(NPC_LOWEN);
    CHECK(spoke(dialog::reader_of_marks::lowen, dialog::briar_queen::rumor,
                dialog::briar_queen::rumor_accept));
    CHECK(quest_status(QUEST_BRIAR_QUEEN) == QUEST_ACTIVE &&
          quest_selected() == QUEST_NONE && last_started == QUEST_BRIAR_QUEEN &&
          game.get_flag(FLAG_BRIAR_STARTED));
    CHECK(quest_select(last_started));
    CHECK(quest_map_marker(AREA_OUTDOOR, marker) && marker == TessaPost);
    talk(NPC_LOWEN);
    CHECK(spoke(dialog::reader_of_marks::lowen, dialog::briar_queen::rumor_waiting) &&
          save_valid());
    reload();

    // Tessa at her gate asks, and the traveler who agreed in town is asked the same.
    begin(DEBUG_START_BRIAR_OFFER);
    CHECK(at_site(NPC_TESSA, TessaPost) && game.player_is_on_tile(beside(TessaPost, 1, 0)));
    CHECK(!tile_solid(cached_tile(beside(TessaPost, 1, 0))) && game.player.facing == WEST);
    CHECK(game.player_is_in_region(OrchardGateRegion));
    game.player.x += TILE / 2;
    game_update(0, BTN_A);
    CHECK(!line_count && !game.can_interact);
    for(unsigned i = 0; i < 2; ++i) {
        answer_yes = false;
        press_from(beside(TessaPost, 1, 0), WEST);
        CHECK(spoke(dialog::briar_queen::complaint, dialog::briar_queen::ask,
                    dialog::briar_queen::decline));
        CHECK(!game.get_flag(FLAG_CUTSCENE_PENDING) && story_cutscene_due() == CUTSCENE_NONE);
        CHECK(quest_status(QUEST_BRIAR_QUEEN) == QUEST_NOT_STARTED && save_valid());
    }
    quiet_frames(30);
    CHECK(!game.get_flag(FLAG_CUTSCENE_PENDING) && at_site(NPC_TESSA, TessaPost));
    // The recruit is not available before the orchard is clear.
    CHECK(!party_recruit(NPC_TESSA) && game.party.count == 1);

    // Yes starts the quest at Tessa's side, for a traveler who was not told, and then the scene
    // and the fight.
    answer_yes = true;
    talk(NPC_TESSA);
    CHECK(spoke(dialog::briar_queen::complaint, dialog::briar_queen::ask,
                dialog::briar_queen::accept));
    CHECK(quest_status(QUEST_BRIAR_QUEEN) == QUEST_ACTIVE && last_started == QUEST_BRIAR_QUEEN);
    CHECK(game.get_flag(FLAG_CUTSCENE_PENDING));
    fight();
    CHECK(quest_status(QUEST_BRIAR_QUEEN) == QUEST_ACTIVE &&
          quest_selected() == QUEST_NONE && game.get_flag(FLAG_BRIAR_STARTED) &&
          !game.get_flag(FLAG_BRIAR_REPORTED));
    CHECK(game.practice_timer == 0 && save_valid());
    CHECK(!strcmp(quest_objective(QUEST_BRIAR_QUEEN), dialog::briar_queen::objective_report()));
    reload();
    CHECK(game.get_flag(FLAG_BRIAR_CLEAR) && at_site(NPC_TESSA, TessaPost));

    // Her thanks come once, with a rosette. She offers her coat (a refusal costs nothing) and then
    // a place in the party, and both offers stand.
    uint16_t const gold = game.gold;
    answer_yes = false;
    talk(NPC_TESSA);
    CHECK(spoke(
        dialog::briar_queen::mushrooms, dialog::briar_queen::reward,
        [] { dialog_show(dialog::briar_queen::tessas_rosette()); },
        dialog::briar_queen::armor_offer, dialog::briar_queen::armor_declined,
        dialog::briar_queen::recruit_offer, dialog::briar_queen::recruit_decline));
    CHECK(quest_status(QUEST_BRIAR_QUEEN) == QUEST_COMPLETED && game.gold == gold + 10);
    CHECK(last_completed == QUEST_BRIAR_QUEEN && last_experience == 14 && last_gold == 10);
    CHECK(equipment_owned(ITEM_TESSAS_ROSETTE) && !equipment_owned(ITEM_THORNMAIL) && save_valid());
    for(unsigned i = 0; i < 2; ++i) {
        talk(NPC_TESSA);
        CHECK(spoke(dialog::briar_queen::thanks, dialog::briar_queen::armor_offer,
                    dialog::briar_queen::armor_declined, dialog::briar_queen::recruit_offer,
                    dialog::briar_queen::recruit_decline));
        CHECK(game.gold == gold + 10 && game.party.count == 1 && !party_contains(NPC_TESSA));
    }

    // Yes to the coat, which costs more than the traveler has, is told so. The coat sells when the
    // traveler can pay, once. Then only the offer to travel is made.
    answer_yes = true;
    game.party.members[0].level = 5;
    game.gold = THORNMAIL_PRICE - 1;
    {
        story_stub_reset(BATTLE_VICTORY);
        talk(NPC_TESSA);
        CHECK(spoke(dialog::briar_queen::thanks, dialog::briar_queen::armor_offer,
                    dialog::briar_queen::armor_short, dialog::briar_queen::recruit_offer,
                    dialog::briar_queen::recruit_join));
        // That was a yes to joining too: put her back for the next check.
        CHECK(party_contains(NPC_TESSA) && story_stub_last_join() == NPC_TESSA);
        CHECK(!equipment_owned(ITEM_THORNMAIL) && game.gold == THORNMAIL_PRICE - 1);
        PartyMember& tessa = game.party.members[1];
        CHECK(tessa.id == NPC_TESSA && tessa.level == 3 && !tessa.experience &&
              tessa.movement_class == MOVEMENT_LEAP && tessa.attack_class == ATTACK_REND &&
              party_unspent_perks(tessa) == 1 && tessa.hp == party_max_hp(tessa));
        CHECK(!npc_find(NPC_TESSA) && companion_records_valid() && save_valid());
        quiet_frames(60);
        CHECK(!npc_find(NPC_TESSA));
        reload();
        CHECK(party_contains(NPC_TESSA) && !npc_find(NPC_TESSA));

        // Sent home, she keeps what she earned and waits at her gate.
        party_gain_experience(game.party.members[1], 16);
        PartyMember const left = game.party.members[1];
        CHECK(party_dismiss(1) && game.party.count == 1 && !party_contains(NPC_TESSA) &&
              save_valid());
        game.party.members[0].level = 10;
        game.party.members[0].experience = 0;
        reload();
        stand(beside(TessaPost, 1, 0), WEST);
        quiet_frames(100);
        CHECK(at_site(NPC_TESSA, TessaPost));
        // She returns as she left, not as a traveler of level 10 would hire her. The coat has been
        // sold in the meantime, so the offer to travel is the whole of it.
        game.gold = 100;
        answer_yes = false;
        talk(NPC_TESSA);
        CHECK(spoke(dialog::briar_queen::thanks, dialog::briar_queen::armor_offer,
                    dialog::briar_queen::armor_declined, dialog::briar_queen::recruit_offer,
                    dialog::briar_queen::recruit_decline));
        answer_yes = true;
        talk(NPC_TESSA);
        CHECK(spoke(dialog::briar_queen::thanks, dialog::briar_queen::armor_offer,
                    dialog::briar_queen::armor_sold, dialog::briar_queen::recruit_offer,
                    dialog::briar_queen::recruit_join));
        CHECK(equipment_owned(ITEM_THORNMAIL) && game.gold == 100 - THORNMAIL_PRICE);
        PartyMember const& back = game.party.members[1];
        CHECK(party_contains(NPC_TESSA) && back.id == NPC_TESSA && back.level == left.level &&
              back.experience == left.experience && back.perk_ranks == left.perk_ranks &&
              back.hp == party_max_hp(back) && back.ap == party_max_ap(back) &&
              companion_records_valid() && save_valid());
        CHECK(party_dismiss(1));
        reload();
        stand(beside(TessaPost, 1, 0), WEST);
        quiet_frames(100);
        // With the coat owned, only the offer to travel remains, and it can be refused again.
        answer_yes = false;
        talk(NPC_TESSA);
        CHECK(spoke(dialog::briar_queen::thanks, dialog::briar_queen::recruit_offer,
                    dialog::briar_queen::recruit_decline));
        CHECK(!party_contains(NPC_TESSA) && at_site(NPC_TESSA, TessaPost));
    }

    // A full party is told where to find her, and the offer waits until a place opens.
    begin(DEBUG_START_BRIAR_REPORT);
    CHECK(quest_status(QUEST_BRIAR_QUEEN) == QUEST_ACTIVE && quest_selected() == QUEST_BRIAR_QUEEN);
    party_add(party_new_member(NPC_ELIZA, MOVEMENT_STEP, ATTACK_SHOOT));
    party_add(party_new_member(NPC_BRENNA, MOVEMENT_VAULT, ATTACK_IMPACT));
    party_add(party_new_member(NPC_GARRICK, MOVEMENT_STEP, ATTACK_STRIKE));
    CHECK(game.party.count == PARTY_CAPACITY);
    equipment_acquire(ITEM_THORNMAIL);
    answer_yes = true;
    for(unsigned i = 0; i < 2; ++i) {
        talk(NPC_TESSA);
        CHECK(i ? spoke(dialog::briar_queen::thanks, dialog::briar_queen::recruit_full)
                : spoke(
                      dialog::briar_queen::mushrooms, dialog::briar_queen::reward,
                      [] { dialog_show(dialog::briar_queen::tessas_rosette()); },
                      dialog::briar_queen::recruit_full));
        CHECK(!party_contains(NPC_TESSA) && at_site(NPC_TESSA, TessaPost) &&
              game.party.count == PARTY_CAPACITY && save_valid());
    }
    CHECK(party_dismiss(3) && game.party.count == 3);
    talk(NPC_TESSA);
    CHECK(spoke(dialog::briar_queen::thanks, dialog::briar_queen::recruit_offer,
                dialog::briar_queen::recruit_join));
    CHECK(party_contains(NPC_TESSA) && game.party.count == PARTY_CAPACITY && save_valid());
    CHECK(story_stub_last_join() == NPC_TESSA);

    // Nothing makes the offer before the orchard is clear, however the traveler asks.
    settled_game();
    CHECK(!party_recruit(NPC_TESSA));
    game.set_flag(FLAG_BRIAR_CLEAR);
    CHECK(party_recruit(NPC_TESSA) && party_contains(NPC_TESSA) && !party_recruit(NPC_TESSA));

    // Lowen's gifts follow the fight: the fang once, and the horn that he knows of.
    story_stub_reset(BATTLE_VICTORY);
    settled_game();
    game.set_flag(FLAG_BRIAR_STARTED);
    game.set_flag(FLAG_BRIAR_CLEAR);
    answer_yes = true;
    talk(NPC_LOWEN);
    CHECK(spoke(
        dialog::reader_of_marks::lowen, dialog::briar_queen::fang,
        [] { dialog_show(dialog::briar_queen::wolf_fang()); }, dialog::briar_queen::horn));
    CHECK(equipment_owned(ITEM_WOLF_FANG) && save_valid());
    talk(NPC_LOWEN);
    CHECK(spoke(dialog::reader_of_marks::lowen, dialog::briar_queen::horn));

    // The orchard's things lie where the old tree, the block, the rack and the meadow gate are. The
    // ring in the hollow is the queen's to keep until she is beaten.
    story_stub_reset(BATTLE_VICTORY);
    settled_game();
    look_at(OrchardHollow);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::finds::thorn_ring_wait()));
    CHECK(!equipment_owned(ITEM_THORN_RING) && !sfx_stub_count());
    game.set_flag(FLAG_BRIAR_STARTED);
    game.set_flag(FLAG_BRIAR_CLEAR);
    look_at(OrchardHollow);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::finds::thorn_ring_found()));
    CHECK(equipment_owned(ITEM_THORN_RING) && save_valid());
    look_at(OrchardHollow);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::finds::thorn_ring_empty()));

    // Closing the orchard's start notice leaves the ford tracked.
    track_start_notices = true;
    begin(DEBUG_START_FORD_OFFER);
    answer_yes = true;
    press_from(beside(HamlinBank, 1, 0), WEST);
    CHECK(play_due_scene() == CUTSCENE_FORD_BITE);
    frame();
    CHECK(last_started == QUEST_SERPENT_FORD && quest_selected() == QUEST_SERPENT_FORD);
    stand(beside(TessaPost, 2, 0), WEST);
    line_count = 0;
    game_update(BTN_LEFT);
    CHECK(!line_count && story_cutscene_due() == CUTSCENE_NONE);
    press_from(beside(TessaPost, 1, 0), WEST);
    CHECK(spoke(dialog::briar_queen::complaint, dialog::briar_queen::ask,
                dialog::briar_queen::accept));
    track_start_notices = false;
    take_notices();
    track_start_notices = true;
    CHECK(last_started == QUEST_BRIAR_QUEEN && quest_selected() == QUEST_SERPENT_FORD);
    fight();
    CHECK(quest_select(last_started) && quest_selected() == QUEST_BRIAR_QUEEN);
}

// The Bell of the Dead: Cuthbert asks in the infirmary, and the oldest grave in the graveyard is
// the other way in. Both reach the scene and the fight, and neither needs the sound.
static void bell_of_the_dead() {
    using namespace positions;
    static_assert(enemy_defeated_flag_at(BELL_SPAWN) == FLAG_BELL_CLEAR &&
                  enemy_defeated_flag_at(GARDEN_SPAWN) == FLAG_GARDEN_CLEAR);
    auto begin = [](DEBUG_START_POINT point, uint8_t area) {
        story_stub_reset(BATTLE_VICTORY);
        game_new();
        debug_start_alone(point);
        update_visible_world(0, false);
        frame();
        CHECK(save_valid() && game.area == area);
        line_count = 0;
    };
    TilePos marker{};
    // The scene, the fight and the farewell that follows it, from the black of the battle.
    auto fight_and_farewell = [] {
        unsigned const fought = story_stub_battles(), logged = story_stub_count();
        QUEST_STATUS const before = quest_status(QUEST_BELL_DEAD);
        CHECK(game.get_flag(FLAG_CUTSCENE_PENDING) && story_cutscene_due() == CUTSCENE_BELL);
        CHECK(!game.get_flag(FLAG_BELL_CLEAR) && !encounter_pending());
        CHECK(play_due_scene() == CUTSCENE_BELL && !game.get_flag(FLAG_CUTSCENE_PENDING));
        CHECK(encounter_pending());
        update_visible_world(0, false);
        CHECK(!game.get_flag(FLAG_CUTSCENE_PENDING) && story_cutscene_due() == CUTSCENE_NONE);
        CHECK(encounter_run() == PLAY_CONTINUE);
        CHECK(story_stub_battles() == fought + 1);
        CHECK(story_stub_event(logged).kind == STORY_EVENT_BATTLE &&
              story_stub_event(logged).encounter == &BATTLE_BELL);
        CHECK(game.get_flag(FLAG_BELL_CLEAR) && !encounter_pending());
        // Nobody speaks in between: the farewell is due at once, and plays where the fight was.
        CHECK(game.get_flag(FLAG_CUTSCENE_PENDING) && story_cutscene_due() == CUTSCENE_BELL_FAREWELL);
        // Nothing has started a quest, so no notice comes before the farewell.
        CHECK(quest_status(QUEST_BELL_DEAD) == before);
        CHECK(play_due_scene() == CUTSCENE_BELL_FAREWELL && !game.get_flag(FLAG_CUTSCENE_PENDING));
        update_visible_world(0, false);
        frame();
        CHECK(story_cutscene_due() == CUTSCENE_NONE && !game.get_flag(FLAG_CUTSCENE_PENDING));
    };

    // Entrance one: Cuthbert asks. The refusal costs nothing, and the same ask is made again.
    begin(DEBUG_START_BELL_OFFER, AREA_ABBEY_INTERIORS);
    CHECK(at_site(NPC_CUTHBERT, CuthbertInfirmary) && !npc_find(NPC_WILFRID));
    CHECK(game.player_is_on_tile(beside(CuthbertInfirmary, 0, 1)) && game.player.facing == NORTH);
    CHECK(game.player_is_in_region(InfirmaryRoomsRegion));
    answer_yes = false;
    for(unsigned i = 0; i < 2; ++i) {
        talk(NPC_CUTHBERT);
        CHECK(spoke(dialog::bell_of_the_dead::complaint, dialog::bell_of_the_dead::ask,
                    dialog::bell_of_the_dead::decline));
        CHECK(quest_status(QUEST_BELL_DEAD) == QUEST_NOT_STARTED && quest_selected() == QUEST_NONE);
        CHECK(!game.get_flag(FLAG_CUTSCENE_PENDING) && save_valid());
    }
    // Nothing is offered to a traveler who has not done the deed.
    CHECK(!party_recruit(NPC_CUTHBERT) && game.party.count == 1);
    answer_yes = true;
    talk(NPC_CUTHBERT);
    CHECK(spoke(dialog::bell_of_the_dead::complaint, dialog::bell_of_the_dead::ask,
                dialog::bell_of_the_dead::accept));
    CHECK(quest_status(QUEST_BELL_DEAD) == QUEST_ACTIVE && quest_selected() == QUEST_BELL_DEAD &&
          last_started == QUEST_BELL_DEAD && game.get_flag(FLAG_BELL_STARTED));
    CHECK(quest_map_marker(AREA_OUTDOOR, marker) && marker == OldestGrave);
    CHECK(!strcmp(quest_objective(QUEST_BELL_DEAD), dialog::bell_of_the_dead::objective_grave()));
    talk(NPC_CUTHBERT);
    CHECK(spoke(dialog::bell_of_the_dead::waiting) && save_valid());
    CHECK(!party_recruit(NPC_CUTHBERT));

    // The brothers say what they said before, while the bell rings.
    talk(NPC_AMBROSE);
    CHECK(spoke(dialog::abbey::ambrose));
    talk(NPC_ODO);
    CHECK(spoke(dialog::abbey::odo));

    // At the grave a knock is a question, and both answers are safe. Muted or not, a yes leads to
    // the scene and a fight that ends with the farewell.
    for(bool muted : {false, true}) {
        if(muted)
            begin(DEBUG_START_BELL_GRAVE, AREA_OUTDOOR);
        else
            stand(beside(OldestGrave, 0, 1), NORTH);
        game.options.sfx = muted ? 0 : OPTION_VOLUME_MAX;
        game.options.disabled = muted;
        CHECK(game.player_is_in_region(GraveRegion));
        answer_yes = false;
        for(unsigned i = 0; i < 2; ++i) {
            look_at(OldestGrave);
            CHECK(spoke(dialog::bell_of_the_dead::knock, dialog::bell_of_the_dead::knock_decline));
            CHECK(!game.get_flag(FLAG_CUTSCENE_PENDING) && !equipment_owned(ITEM_GRAVE_TOKEN));
            CHECK(story_cutscene_due() == CUTSCENE_NONE && save_valid());
        }
        CHECK(quest_status(QUEST_BELL_DEAD) ==
              (muted ? QUEST_NOT_STARTED : QUEST_ACTIVE));
        answer_yes = true;
        look_at(OldestGrave);
        CHECK(spoke(dialog::bell_of_the_dead::knock));
        fight_and_farewell();
        // The traveler who knocked unasked is started on the quest once the farewell is over, and
        // can track it from the notice.
        CHECK(quest_status(QUEST_BELL_DEAD) == QUEST_ACTIVE &&
              quest_selected() == QUEST_BELL_DEAD && game.get_flag(FLAG_BELL_STARTED) &&
              !game.get_flag(FLAG_BELL_REPORTED));
        CHECK(game.practice_timer == 0 && save_valid());
        CHECK(!strcmp(quest_objective(QUEST_BELL_DEAD),
                      dialog::bell_of_the_dead::objective_report()));
        CHECK(quest_map_marker(AREA_ABBEY_INTERIORS, marker) && marker == CuthbertInfirmary);
        reload();
        CHECK(game.get_flag(FLAG_BELL_CLEAR));
        game.options = {};
    }

    // The token is on the grave, once. The honor guard never stands in the world.
    look_at(OldestGrave);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::finds::grave_token_found()));
    CHECK(equipment_owned(ITEM_GRAVE_TOKEN) && save_valid());
    look_at(OldestGrave);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::finds::grave_token_empty()));
    CHECK(!game.get_flag(FLAG_CUTSCENE_PENDING));
    talk(NPC_AMBROSE);
    CHECK(spoke(dialog::bell_of_the_dead::ambrose_quiet));
    talk(NPC_ODO);
    CHECK(spoke(dialog::bell_of_the_dead::odo_quiet));
}

// The Bell of the Dead afterwards: the thanks and the pay, Cuthbert's offer to travel (a refusal,
// a full party, a dismissal and a return), Wilfrid and the Mercy Blade, the workshop's counter,
// the guest house's pillow, the finds about the grounds, and Alys's pendant.
static void bell_afterwards() {
    using namespace positions;
    auto begin = [](DEBUG_START_POINT point, uint8_t area) {
        story_stub_reset(BATTLE_VICTORY);
        game_new();
        debug_start_alone(point);
        update_visible_world(0, false);
        frame();
        CHECK(save_valid() && game.area == area);
        line_count = 0;
    };
    TilePos marker{};

    // The report: the quest is not finished before Cuthbert is told, and nobody stands in
    // Wilfrid's nook until then.
    begin(DEBUG_START_BELL_REPORT, AREA_ABBEY_INTERIORS);
    CHECK(game.get_flag(FLAG_BELL_CLEAR) && !game.get_flag(FLAG_BELL_REPORTED));
    CHECK(quest_status(QUEST_BELL_DEAD) == QUEST_ACTIVE && !npc_find(NPC_WILFRID));
    CHECK(!strcmp(quest_objective(QUEST_BELL_DEAD), dialog::bell_of_the_dead::objective_report()));
    CHECK(quest_map_marker(AREA_ABBEY_INTERIORS, marker) && marker == CuthbertInfirmary);
    uint16_t const gold = game.gold;
    answer_yes = false;
    talk(NPC_CUTHBERT);
    CHECK(spoke(dialog::bell_of_the_dead::reward, dialog::bell_of_the_dead::substitute,
                dialog::bell_of_the_dead::recruit_offer,
                dialog::bell_of_the_dead::recruit_decline));
    CHECK(quest_status(QUEST_BELL_DEAD) == QUEST_COMPLETED && game.gold == gold + 12);
    CHECK(last_completed == QUEST_BELL_DEAD && last_experience == 18 && last_gold == 12);
    CHECK(game.get_flag(FLAG_BELL_REPORTED) && game.party.count == 1 && save_valid());
    CHECK(quest_objective(QUEST_BELL_DEAD) == nullptr);
    // The thanks come once, and the offer stands.
    for(unsigned i = 0; i < 2; ++i) {
        talk(NPC_CUTHBERT);
        CHECK(spoke(dialog::bell_of_the_dead::thanks, dialog::bell_of_the_dead::recruit_offer,
                    dialog::bell_of_the_dead::recruit_decline));
        CHECK(game.gold == gold + 12 && game.party.count == 1 && !party_contains(NPC_CUTHBERT));
    }

    // Wilfrid takes the infirmary's cabinet as soon as the report is made, and hands over the
    // blade once, whether or not Cuthbert travels.
    quiet_frames(60);
    reload();
    stand(beside(WilfridCabinet, 0, 1), NORTH);
    quiet_frames(60);
    CHECK(at_site(NPC_WILFRID, WilfridCabinet) && !equipment_owned(ITEM_MERCY_BLADE));
    talk(NPC_WILFRID);
    CHECK(spoke(dialog::bell_of_the_dead::wilfrid, dialog::bell_of_the_dead::wilfrid_cabinet,
                [] { dialog_show(dialog::bell_of_the_dead::mercy_blade()); }));
    CHECK(equipment_owned(ITEM_MERCY_BLADE) && save_valid());
    talk(NPC_WILFRID);
    CHECK(spoke(dialog::bell_of_the_dead::wilfrid, dialog::bell_of_the_dead::wilfrid_after));

    // Yes to the offer takes Cuthbert on the road, and sent home he keeps what he earned and
    // returns to the infirmary.
    answer_yes = true;
    stand(beside(CuthbertInfirmary, 0, 1), NORTH);
    quiet_frames(60);
    talk(NPC_CUTHBERT);
    CHECK(spoke(dialog::bell_of_the_dead::thanks, dialog::bell_of_the_dead::recruit_offer,
                dialog::bell_of_the_dead::recruit_join));
    CHECK(party_contains(NPC_CUTHBERT) && story_stub_last_join() == NPC_CUTHBERT);
    {
        PartyMember& cuthbert = game.party.members[1];
        CHECK(cuthbert.id == NPC_CUTHBERT && cuthbert.movement_class == MOVEMENT_GLIDE &&
              cuthbert.attack_class == ATTACK_DRAIN && cuthbert.hp == party_max_hp(cuthbert));
        CHECK(!npc_find(NPC_CUTHBERT) && companion_records_valid() && save_valid());
        reload();
        CHECK(party_contains(NPC_CUTHBERT) && !npc_find(NPC_CUTHBERT));
        party_gain_experience(game.party.members[1], 16);
        PartyMember const left = game.party.members[1];
        CHECK(party_dismiss(1) && game.party.count == 1 && !party_contains(NPC_CUTHBERT));
        game.party.members[0].level = 10;
        game.party.members[0].experience = 0;
        reload();
        stand(beside(CuthbertInfirmary, 0, 1), NORTH);
        quiet_frames(100);
        CHECK(at_site(NPC_CUTHBERT, CuthbertInfirmary));
        talk(NPC_CUTHBERT);
        CHECK(spoke(dialog::bell_of_the_dead::thanks, dialog::bell_of_the_dead::recruit_offer,
                    dialog::bell_of_the_dead::recruit_join));
        PartyMember const& back = game.party.members[1];
        CHECK(party_contains(NPC_CUTHBERT) && back.id == NPC_CUTHBERT && back.level == left.level &&
              back.experience == left.experience && back.perk_ranks == left.perk_ranks &&
              back.hp == party_max_hp(back) && companion_records_valid() && save_valid());
        CHECK(party_dismiss(1));
    }

    // A full party is told where he is, and the offer waits until a place opens.
    party_add(party_new_member(NPC_ELIZA, MOVEMENT_STEP, ATTACK_SHOOT));
    party_add(party_new_member(NPC_BRENNA, MOVEMENT_VAULT, ATTACK_IMPACT));
    party_add(party_new_member(NPC_GARRICK, MOVEMENT_STEP, ATTACK_STRIKE));
    CHECK(game.party.count == PARTY_CAPACITY);
    reload();
    stand(beside(CuthbertInfirmary, 0, 1), NORTH);
    quiet_frames(100);
    talk(NPC_CUTHBERT);
    CHECK(spoke(dialog::bell_of_the_dead::thanks, dialog::bell_of_the_dead::recruit_full));
    CHECK(!party_contains(NPC_CUTHBERT) && at_site(NPC_CUTHBERT, CuthbertInfirmary));
    CHECK(party_dismiss(3) && game.party.count == 3);
    talk(NPC_CUTHBERT);
    CHECK(spoke(dialog::bell_of_the_dead::thanks, dialog::bell_of_the_dead::recruit_offer,
                dialog::bell_of_the_dead::recruit_join));
    CHECK(party_contains(NPC_CUTHBERT) && game.party.count == PARTY_CAPACITY && save_valid());

    // The report flag is the one that places Wilfrid, and nothing else does.
    begin(DEBUG_START_BELL_REPORT, AREA_ABBEY_INTERIORS);
    game.set_flag(FLAG_BELL_REPORTED);
    reload();
    stand(beside(WilfridCabinet, 0, 1), NORTH);
    quiet_frames(60);
    CHECK(at_site(NPC_WILFRID, WilfridCabinet));

    // Jerome's counter: the cauldron's keeper serves the workshop's one item from his place and
    // from every cell of his table.
    begin(DEBUG_START_BELL_OFFER, AREA_ABBEY_INTERIORS);
    stand(beside(JeromeWorkshop, 0, 3), NORTH);
    frame();
    CHECK(at_site(NPC_JEROME, JeromeWorkshop));
    shop_requested = 0;
    constexpr TileRegion counter = WorkshopCounterRegion;
    static_assert(counter.width == 3 && JeromeWorkshop.y + 2 == counter.origin.y);
    for(uint8_t i = 0; i < counter.width; ++i) {
        shop_requested = 0;
        press_from(
            {counter.origin.area, (uint8_t)(counter.origin.x + i), (uint8_t)(counter.origin.y + 1)},
            NORTH);
        CHECK(shop_requested == SHOP_STOCK_WORKSHOP && spoke(dialog::bell_of_the_dead::jerome));
    }
    shop_requested = 0;
    talk(NPC_JEROME);
    CHECK(shop_requested == SHOP_STOCK_WORKSHOP && spoke(dialog::bell_of_the_dead::jerome));
    shop_requested = 0;

    // The guest house's pillow: Fabian remarks on the boots only after the pillow has been
    // lifted, once.
    talk(NPC_FABIAN);
    CHECK(spoke(dialog::abbey::fabian));
    answer_yes = false;
    look_at(GuestPillow);
    CHECK(spoke(dialog::bell_of_the_dead::pillow, dialog::bell_of_the_dead::pillow_left));
    talk(NPC_FABIAN);
    CHECK(spoke(dialog::abbey::fabian));
    answer_yes = true;
    look_at(GuestPillow);
    CHECK(spoke(dialog::bell_of_the_dead::pillow, dialog::bell_of_the_dead::pillow_lifted));
    CHECK(game.transient_bits.get_flag(ABBEY_BIT_PILLOW));
    talk(NPC_FABIAN);
    CHECK(spoke(dialog::bell_of_the_dead::fabian_boots));
    CHECK(!game.transient_bits.get_flag(ABBEY_BIT_PILLOW));
    talk(NPC_FABIAN);
    CHECK(spoke(dialog::abbey::fabian) && save_valid());

    // The finds about the grounds. Each is claimed once, on the spot where it lies.
    answer_yes = false;
    look_at(WorkshopBench);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::finds::field_robe_found()));
    CHECK(equipment_owned(ITEM_FIELD_ROBE) && save_valid());
    look_at(WorkshopBench);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::finds::field_robe_empty()));
    look_at(OakBoots);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::finds::hare_boots_found()));
    CHECK(equipment_owned(ITEM_HARE_BOOTS) && save_valid());
    look_at(OakBoots);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::finds::hare_boots_empty()));

    // The ghost and the slime of the garden path leave a tooth, once.
    CHECK(!equipment_owned(ITEM_SIPHON_TOOTH));
    line_count = 0;
    bell_garden_won();
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::finds::siphon_tooth_found()));
    CHECK(equipment_owned(ITEM_SIPHON_TOOTH) && save_valid());
    line_count = 0;
    bell_garden_won();
    CHECK(line_count == 0);

    // Alys's pendant waits for the report, and costs 60 G. A refusal and a short purse leave it on
    // the shelf, and a buyer owns it once.
    begin(DEBUG_START_BELL_REPORT, AREA_ABBEY_INTERIORS);
    CHECK(!equipment_owned(ITEM_VITAL_PENDANT));
    line_count = 0;
    bell_pendant_offer();
    CHECK(line_count == 0);
    game.set_flag(FLAG_BELL_REPORTED);
    game.gold = 100;
    answer_yes = false;
    line_count = 0;
    bell_pendant_offer();
    CHECK(
        spoke(dialog::bell_of_the_dead::pendant_offer, dialog::bell_of_the_dead::pendant_declined));
    CHECK(game.gold == 100 && !equipment_owned(ITEM_VITAL_PENDANT));
    answer_yes = true;
    game.gold = PENDANT_PRICE - 1;
    line_count = 0;
    bell_pendant_offer();
    CHECK(spoke(dialog::bell_of_the_dead::pendant_offer, dialog::bell_of_the_dead::pendant_short));
    CHECK(game.gold == PENDANT_PRICE - 1 && !equipment_owned(ITEM_VITAL_PENDANT));
    game.gold = 100;
    line_count = 0;
    bell_pendant_offer();
    CHECK(spoke(dialog::bell_of_the_dead::pendant_offer, dialog::bell_of_the_dead::pendant_sold));
    CHECK(game.gold == 100 - PENDANT_PRICE && equipment_owned(ITEM_VITAL_PENDANT) && save_valid());
    line_count = 0;
    bell_pendant_offer();
    CHECK(line_count == 0 && game.gold == 100 - PENDANT_PRICE);
}

// What a quest's standing is, for every quest, so that a lead that started can be told from one
// that was left alone.
struct QuestStandings {
    QUEST_STATUS status[NUM_QUESTS];

    QuestStandings() {
        for(unsigned id = 1; id < NUM_QUESTS; ++id)
            status[id] = quest_status((QUEST_ID)id);
    }

    // The quests whose standing is not what it was, other than `except`.
    unsigned changed_from(QuestStandings const& before, QUEST_ID except) const {
        unsigned changed = 0;
        for(unsigned id = 1; id < NUM_QUESTS; ++id)
            changed += id != except && status[id] != before.status[id];
        return changed;
    }
};

// The leads that the release adds, asked for the answer that leaves them alone. Each one that asks
// is asked again, and nothing about the story, the Journal's objective or the party changes.
static void refuse_every_lead(QUEST_ID tracked) {
    QuestStandings const before;
    unsigned const members = game.party.count;
    uint16_t const gold = game.gold;
    bool const asked = answer_yes;
    answer_yes = false;
    for(NPC_ID id : {NPC_PETRA, NPC_HALE, NPC_ISOLDE, NPC_FENN, NPC_HAMLIN, NPC_LOWEN, NPC_TESSA,
                     NPC_CUTHBERT, NPC_ISOLDE, NPC_PETRA, NPC_HALE, NPC_HAMLIN, NPC_LOWEN}) {
        // Lowen, asked about the marks, answers that search, which is not a lead to refuse.
        if(id == NPC_LOWEN && tracked == QUEST_READER_OF_MARKS)
            continue;
        talk(id);
        CHECK(quest_selected() == tracked &&
              QuestStandings().changed_from(before, QUEST_NONE) == 0);
        CHECK(game.party.count == members && game.gold == gold);
    }
    answer_yes = asked;
}

// The story's road walked by a traveler who passes every new lead by. At each stop of the main
// line, the Journal keeps the objective that the traveler chose, each offer is refused and stands,
// and the one scene that the road begins by itself, at the trader's wagon, starts its quest without
// taking the objective away. The last stop is Edda's plan, after which the keep opens as ever.
static void story_only_run() {
    using namespace positions;

    struct Stop {
        DEBUG_START_POINT start;
        QUEST_ID tracked;
    };

    for(Stop const& at : {Stop{DEBUG_START_WATCHMAN_REPORT, QUEST_MISSING_WATCHMAN},
                          Stop{DEBUG_START_GARRICK_HOME, QUEST_NONE},
                          Stop{DEBUG_START_STONEHAVEN_GATE, QUEST_READER_OF_MARKS},
                          Stop{DEBUG_START_RUBBINGS_OFFER, QUEST_READER_OF_MARKS},
                          Stop{DEBUG_START_FALLEN_OSWIN, QUEST_FALLEN_BROTHER},
                          Stop{DEBUG_START_BENEATH_EDDA, QUEST_BENEATH_STONEHAVEN},
                          Stop{DEBUG_START_FIFTH_WILLA, QUEST_FIFTH_SEAL},
                          Stop{DEBUG_START_HOLLOW_BRAM, QUEST_HOLLOW_MOUNTAIN},
                          Stop{DEBUG_START_CROSSING_LANE, QUEST_LAST_CROSSING},
                          Stop{DEBUG_START_CROSSING_EDDA, QUEST_LAST_CROSSING},
                          Stop{DEBUG_START_VENLOR_DOOR, QUEST_MADNESS}})
        // Once with the party that the story has gathered by then, and once with Alden alone: the
        // run that never asks anyone along.
        for(bool solo : {false, true}) {
            story_stub_reset(BATTLE_VICTORY);
            game_new();
            debug_start_alone(at.start);
            // Lowen's rumor is told, not offered.
            rumors_over();
            update_visible_world(0, false);
            frame();
            while(solo && game.party.count > 1)
                CHECK(party_dismiss(game.party.count - 1));
            CHECK(save_valid() && quest_selected() == at.tracked &&
                  (!solo || game.party.count == 1));
            CHECK(quest_status(QUEST_MOON_HUNT) == QUEST_NOT_STARTED && moon_wagon_standing());
            char const* const objective = at.tracked ? quest_objective(at.tracked) : nullptr;
            CHECK(!at.tracked || objective);
            QuestStandings const before;
            unsigned const members = game.party.count;

            refuse_every_lead(at.tracked);

            // The road is the way to Stonehaven, and the wagon stands on it. A traveler may walk
            // past. Helping starts the Moon Hunt, and the quest the traveler was on is still the
            // one on the arrow.
            stand(beside(MoonRoadNorth, 0, 1), SOUTH);
            frame();
            CHECK(story_cutscene_due() == CUTSCENE_NONE);
            track_start_notices = false;
            moon_fight();
            track_start_notices = true;
            CHECK(quest_status(QUEST_MOON_HUNT) == QUEST_ACTIVE && quest_listed(QUEST_MOON_HUNT));
            CHECK(QuestStandings().changed_from(before, QUEST_MOON_HUNT) == 0);
            CHECK(game.party.count == members && save_valid());
            if(at.tracked) {
                CHECK(quest_selected() == at.tracked &&
                      !strcmp(quest_objective(at.tracked), objective));
            }
            reload();
            CHECK(quest_selected() == at.tracked);

            // The traveler walks on, and the story goes on from where it was.
            if(at.start == DEBUG_START_CROSSING_EDDA) {
                stand(beside(EddaBridge, 0, 1), NORTH);
                line_count = 0;
                answer_yes = true;
                game_update(0, BTN_A);
                take_notices();
                CHECK(quest_selected() == QUEST_MADNESS && last_started == QUEST_MADNESS);
                CHECK(quest_status(QUEST_MOON_HUNT) == QUEST_ACTIVE &&
                      game.get_flag(FLAG_EDDA_PLAN));
                reload();
                press_from(beside(VenlorDoor, 0, 1), NORTH);
                CHECK(game.area == AREA_VENLOR && game.get_flag(FLAG_VENLOR_OPEN));
                CHECK(quest_selected() == QUEST_MADNESS &&
                      quest_status(QUEST_MOON_HUNT) == QUEST_ACTIVE);
                CHECK(save_valid());
            }
            CHECK(!solo || game.party.count == 1);
        }
}

// Rewind a late start to three spans before Tamsin has offered to join.
static void withhold_bridge_report() {
    CHECK(game.party.count == 3 && game.party.members[1].id == NPC_TAMSIN && bridge::open());
    game.party.members[1] = game.party.members[2];
    game.party.members[2] = {};
    game.party.count = 2;
    game.clear_flag(FLAG_BRIDGE_BUILT);
    CHECK(save_valid());
}

// The story is over and the pie is eaten, and every lead that was passed by is still there. Hale's
// lift, Petra's mirror, the trader's wagon and Isolde's inn each ask and answer as they did, and
// the world's reset leaves what they have paid for alone.
static void after_the_pie() {
    using namespace positions;
    using namespace mirror_walk;
    story_stub_reset(BATTLE_VICTORY);
    game_new();
    debug_start_alone(DEBUG_START_PIE);
    update_visible_world(0, false);
    frame();
    withhold_bridge_report();
    CHECK(save_valid() && quest_selected() == QUEST_MADNESS && game.get_flag(FLAG_VENLOR_OPEN));
    press_from(beside(ElizaAtAlden, -1, 0), EAST);
    take_notices();
    CHECK(quest_status(QUEST_MADNESS) == QUEST_COMPLETED && quest_selected() == QUEST_NONE);
    CHECK(save_valid());
    for(QUEST_ID lead : {QUEST_CHAINS_BELOW, QUEST_HUNGRY_MIRROR, QUEST_MOON_HUNT})
        CHECK(quest_status(lead) == QUEST_NOT_STARTED && !quest_listed(lead));
    CHECK(moon_wagon_standing() && !moon_hall_open());
    reload();

    unsigned const before_report = game.gold;
    answer_yes = true;
    press_from(beside(TamsinWest, 0, -1), SOUTH);
    CHECK(bridge::open() && game.gold == before_report + 60);
    reload();
    press_from(beside(TamsinShop, 0, 1), NORTH);
    CHECK(game.gold == before_report + 60 && quest_status(QUEST_MADNESS) == QUEST_COMPLETED);
    answer_yes = true;

    // Hale asks, the lift goes down, and the goblins below are the same fight as ever.
    stand(beside(MinerHalePost, 1, 0), WEST);
    frame();
    CHECK(at_site(NPC_HALE, MinerHalePost));
    talk(NPC_HALE);
    CHECK(quest_status(QUEST_CHAINS_BELOW) == QUEST_ACTIVE &&
          quest_selected() == QUEST_CHAINS_BELOW);
    press_from(beside(QuarryHoist, 0, 1), NORTH);
    CHECK(story_cutscene_due() == CUTSCENE_CHAINS_DESCENT);
    CHECK(play_due_scene() == CUTSCENE_CHAINS_DESCENT);
    unsigned const fought = story_stub_battles();
    for(unsigned i = 0; i < 200 && story_stub_battles() == fought; ++i) {
        frame();
        CHECK(encounter_run() == PLAY_CONTINUE);
    }
    CHECK(story_stub_battles() == fought + 1 && game.get_flag(FLAG_CHAINS_CLEAR));
    CHECK(play_due_scene() == CUTSCENE_CHAINS_REUNION && save_valid());
    stand(beside(MinerHalePost, 1, 0), WEST);
    frame();
    talk(NPC_HALE);
    CHECK(quest_status(QUEST_CHAINS_BELOW) == QUEST_COMPLETED &&
          equipment_owned(ITEM_RIVETED_APRON));
    CHECK(quest_selected() == QUEST_NONE && save_valid());

    // Petra asks, the room of mirrors is solved by walking, and the girl's scene and the robe
    // follow.
    stand(beside(PetraLane, 0, 1), NORTH);
    frame();
    talk(NPC_PETRA);
    CHECK(quest_status(QUEST_HUNGRY_MIRROR) == QUEST_ACTIVE &&
          quest_selected() == QUEST_HUNGRY_MIRROR);
    press_from(beside(AbandonedHouseMirror, 0, 1), NORTH);
    CHECK(game.area == AREA_MIRROR_ROOM);
    read_floor();
    stand(MirrorRoomSpawn, NORTH);
    frame();
    unsigned cell = cell_of(MirrorRoomSpawn);
    uint8_t const solution = find_solution();
    for(Action const& action :
        shortest(cell, 0, true, [&](unsigned, uint8_t state) { return state == solution; }))
        perform(action, cell);
    CHECK(game.get_flag(FLAG_MIRROR_SOLVED));
    unsigned const spawn = cell_of(MirrorRoomSpawn);
    for(Action const &action :
        shortest(cell, solution, false, [&](unsigned at, uint8_t) { return at == spawn; }))
        perform(action, cell);
    walk_out(BTN_DOWN);
    CHECK(game.area == AREA_VILLAGE_INTERIORS && story_cutscene_due() == CUTSCENE_MIRROR);
    CHECK(play_due_scene() == CUTSCENE_MIRROR && save_valid());
    stand(beside(PetraLane, 0, 1), NORTH);
    frame();
    talk(NPC_PETRA);
    CHECK(quest_status(QUEST_HUNGRY_MIRROR) == QUEST_COMPLETED &&
          equipment_owned(ITEM_MOONWEAVE_ROBE));

    // Isolde asks, and the wagon is still on the road. The trader is thanked, the hall opens, and
    // a traveler who goes alone is let go with her knife and her blessing.
    stand(beside(InnGuestStanding, 0, 1), NORTH);
    frame();
    talk(NPC_ISOLDE);
    CHECK(equipment_owned(ITEM_PADDED_SHAWL));
    talk(NPC_ISOLDE);
    CHECK(quest_status(QUEST_MOON_HUNT) == QUEST_ACTIVE && quest_selected() == QUEST_MOON_HUNT);
    moon_fight();
    stand(beside(MoonTrader, 0, -1), SOUTH);
    frame();
    talk(NPC_DUNN);
    CHECK(quest_status(QUEST_MOON_HUNT) == QUEST_COMPLETED && moon_hall_open() &&
          !moon_wagon_standing());
    stand(beside(InnGuestStanding, 0, 1), NORTH);
    frame();
    talk(NPC_ISOLDE);
    CHECK(equipment_owned(ITEM_PATHFINDERS_KNIFE));
    answer_yes = false;
    talk(NPC_ISOLDE);
    CHECK(spoke(dialog::moon_hunt::recruit_offer, dialog::moon_hunt::recruit_decline));
    CHECK(game.party.count == 3 && !party_contains(NPC_ISOLDE) && save_valid());

    // The finds that nobody looked at wait where they were, and each gives its piece once.
    struct Find {
        TilePos where;
        ITEM_ID item;
    };

    for(Find const& find :
        {Find{BarnToolRack, ITEM_NEEDLE_SPEAR}, Find{CampPot, ITEM_CRACKED_SABER},
         Find{HollowLogWest, ITEM_OAK_SHIELD}, Find{RuinNiche, ITEM_WALLGUARD_ARMOR},
         Find{QuarryTools, ITEM_JAGGED_HALBERD}, Find{LakeshoreChest, ITEM_SLUICE_TALLY},
         Find{PlateauChest, ITEM_LEAD_BOOTS}, Find{QuarryFarChest, ITEM_SIEGE_HAMMER}}) {
        CHECK(!equipment_owned(find.item));
        look_at(find.where);
        CHECK(equipment_owned(find.item) && save_valid());
    }

    // The reset, which no victory starts after Malrec's fall, clears the wilderness and nothing
    // that these quests settled.
    practice_reset();
    frame();
    for(FLAG flag : {FLAG_CHAINS_CLEAR, FLAG_CHAINS_REPORTED, FLAG_MIRROR_SOLVED,
                     FLAG_MIRROR_REPORTED, FLAG_MOON_CLEAR, FLAG_MOON_REPORTED, FLAG_PIE})
        CHECK(game.get_flag(flag));
    CHECK(quest_status(QUEST_MADNESS) == QUEST_COMPLETED && save_valid());
    reload();
    for(QUEST_ID lead : {QUEST_CHAINS_BELOW, QUEST_HUNGRY_MIRROR, QUEST_MOON_HUNT})
        CHECK(quest_status(lead) == QUEST_COMPLETED);
}

// Presses A at a place from whichever side can be stood on, without entering the area anew, so
// that what the visit has gathered (transient bits) is kept.
static void look_here_at(TilePos place) {
    struct Side {
        int8_t dx, dy;
        DIRECTION facing;
    };

    for(Side const& side :
        {Side{0, 1, NORTH}, Side{0, -1, SOUTH}, Side{-1, 0, EAST}, Side{1, 0, WEST}}) {
        TilePos const from = beside(place, side.dx, side.dy);
        game.player = {(uint16_t)(from.x * TILE), (uint16_t)(from.y * TILE), side.facing, 0};
        game_update(0);
        if(game.player.x == from.x * TILE && game.player.y == from.y * TILE) {
            line_count = 0;
            sfx_stub_reset();
            game.player.facing = side.facing;
            game_update(0, BTN_A);
            return;
        }
    }
    CHECK(!"a side to stand on");
}

// The Shared Cup is laid at the spare place of Gilbert's table, for a traveler whom Hugh in the
// kitchen has told. It needs no quest.
static void shared_cup() {
    using namespace positions;
    settled_game();
    stand(beside(RefectorySparePlace, 0, 1), NORTH);
    frame();
    CHECK(game.area == AREA_ABBEY_INTERIORS && !equipment_owned(ITEM_SHARED_CUP));
    look_here_at(RefectorySparePlace);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::finds::shared_cup_wait()));
    CHECK(!equipment_owned(ITEM_SHARED_CUP) && !sfx_stub_count());
    // The cooks tell of it, and the place is theirs to show.
    talk(NPC_HUGH);
    CHECK(spoke(dialog::abbey::hugh));
    CHECK(game.transient_bits.get_flag(ABBEY_BIT_COOKS) && !equipment_owned(ITEM_SHARED_CUP));
    uint16_t const gold = game.gold;
    look_here_at(RefectorySparePlace);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::finds::shared_cup_found()));
    CHECK(equipment_owned(ITEM_SHARED_CUP) && game.gold == gold && save_valid());
    CHECK(sfx_stub_count() && sfx_stub_record(0).effect == SFX_CHEST_OPEN);
    look_here_at(RefectorySparePlace);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::finds::shared_cup_empty()));
    reload();
    CHECK(equipment_owned(ITEM_SHARED_CUP));

    // A cup that came by any other road leaves the place empty, with or without Hugh's word.
    settled_game();
    CHECK(equipment_acquire(ITEM_SHARED_CUP));
    look_at(RefectorySparePlace);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::finds::shared_cup_empty()));
}

// Rubbings: Edda sends the traveler to copy four burned marks, in any order. Her register shows
// what the copies mean, and Brother Anselm at the abbey reads the hand in them, which ends the
// quest.
static void rubbings() {
    using namespace positions;
    static_assert(FLAG_RUBBED_EAST + (unsigned)RUBBING_RUINS == FLAG_RUBBED_RUINS);

    struct Site {
        TilePos mark;
        FLAG flag;
        void (*beat)();
    };

    const Site SITES[] = {{EastMark, FLAG_RUBBED_EAST, dialog::rubbings::rub_east},
                          {OakMark, FLAG_RUBBED_OAK, dialog::rubbings::rub_oak},
                          {QuarryMark, FLAG_RUBBED_QUARRY, dialog::rubbings::rub_quarry},
                          {RuinsMark, FLAG_RUBBED_RUINS, dialog::rubbings::rub_ruins}};
    // Steps onto a cell of a mark: the traveler stands there for a frame.
    auto step_on = [](TilePos mark, uint8_t dx = 0, uint8_t dy = 0) {
        stand({mark.area, (uint8_t)(mark.x + dx), (uint8_t)(mark.y + dy)}, SOUTH);
        quiet_frames(1);
    };
    after_the_rat();

    // Until the traveler has the paper, a mark is only scenery, and the creatures are not there.
    CHECK(npc_location(enemy_id(36)) == NO_LOCATION);
    for(auto const& site : SITES) {
        step_on(site.mark);
        CHECK(!line_count && !game.get_flag(site.flag) && !game.get_flag(FLAG_CUTSCENE_PENDING));
        CHECK(story_cutscene_due() == CUTSCENE_NONE);
    }

    // Edda stands in the Archive's aisle, and asks once.
    stand(beside(EddaTable, 0, 1), NORTH);
    frame();
    CHECK(game.area == AREA_STONEHAVEN_INTERIORS && at_site(NPC_EDDA, EddaTable));
    CHECK(!party_recruit(NPC_EDDA) && quest_status(QUEST_RUBBINGS) == QUEST_NOT_STARTED);
    answer_yes = false;
    talk(NPC_EDDA);
    CHECK(spoke(dialog::rubbings::greeting, dialog::rubbings::offer, dialog::rubbings::decline));
    CHECK(quest_status(QUEST_RUBBINGS) == QUEST_NOT_STARTED);
    // The first word with Edda ended the search, once: the offer repeats without her greeting.
    CHECK(quest_status(QUEST_READER_OF_MARKS) == QUEST_COMPLETED);
    answer_yes = true;
    talk(NPC_EDDA);
    CHECK(spoke(dialog::rubbings::offer, dialog::rubbings::accept));
    CHECK(quest_status(QUEST_RUBBINGS) == QUEST_ACTIVE && quest_selected() == QUEST_RUBBINGS &&
          last_started == QUEST_RUBBINGS && game.get_flag(FLAG_RUBBINGS_STARTED));
    CHECK(!strcmp(quest_objective(QUEST_RUBBINGS), "Copy the four marks"));
    TilePos marker{};
    CHECK(quest_map_marker(AREA_OUTDOOR, marker) && marker == MeadowSurvey);
    CHECK(!quest_map_marker(AREA_STONEHAVEN_INTERIORS, marker));
    CHECK(npc_location(enemy_id(36)) == EastMarkCreatures);
    talk(NPC_EDDA);
    CHECK(spoke(dialog::rubbings::waiting));
    CHECK(save_valid());

    // Neither standing beside a mark nor stepping on an unprepared quarter earns a copy.
    for(auto const& site : SITES) {
        for(TilePos beside_it : {tile(site.mark.area, (uint8_t)(site.mark.x - 1), site.mark.y),
                                 tile(site.mark.area, site.mark.x, (uint8_t)(site.mark.y - 1)),
                                 tile(site.mark.area, (uint8_t)(site.mark.x + 2), site.mark.y),
                                 tile(site.mark.area, site.mark.x, (uint8_t)(site.mark.y + 2))}) {
            stand(beside_it, SOUTH);
            quiet_frames(1);
            CHECK(!game.get_flag(FLAG_CUTSCENE_PENDING));
        }
        for(uint8_t dy = 0; dy < 2; ++dy)
            for(uint8_t dx = 0; dx < 2; ++dx) {
                step_on(site.mark, dx, dy);
                CHECK(!game.get_flag(FLAG_CUTSCENE_PENDING));
            }
    }
    story_stub_set_choice(0);
    for(auto ash : {MeadowAshWest, MeadowAshEast}) {
        stand(ash, EAST);
        line_count = 0;
        game_update(0, BTN_A);
        CHECK(line_count >= 2 && !game.get_flag(FLAG_CUTSCENE_PENDING));
        CHECK(rubbings_site_here() == RUBBING_SITES);
    }
    stand(RuinsMark, EAST);
    game_update(0, BTN_A);
    CHECK(!rubbing_ready(RUBBING_RUINS));
    for(auto choice : {1, 255}) {
        story_stub_set_choice(choice);
        stand(beside(OakOldCut, 1, 0), WEST);
        game_update(0, BTN_A);
        CHECK(!rubbing_ready(RUBBING_OAK));
        stand(beside(QuarryBrake, 1, 0), WEST);
        game_update(0, BTN_A);
        CHECK(!rubbing_ready(RUBBING_QUARRY));
        stand(EastMark, EAST);
        game_update(0, BTN_A);
        CHECK(!game.get_flag(FLAG_CUTSCENE_PENDING));
    }

    // An unfinished tracing survives a field save but not another visit.
    story_stub_set_choice(0);
    stand(beside(OakOldCut, 1, 0), WEST);
    game_update(0, BTN_A);
    CHECK(rubbing_ready(RUBBING_OAK));
    stand(beside(GarrickShelter, 0, 1), NORTH);
    stand(beside(OakOldCut, 1, 0), WEST);
    CHECK(!rubbing_ready(RUBBING_OAK));
    CHECK(!strcmp(quest_objective(QUEST_RUBBINGS), dialog::rubbings::trace_oak()));
    CHECK(!game.flags.read_bits(FLAG_RUBBED_EAST, 4));

    Game const paper = game;
    uint8_t order[] = {0, 1, 2, 3};
    do {
        game = paper;
        unsigned prefix = 0;
        for(uint8_t site : order) {
            prepare_mark(site, true);
            CHECK(story_cutscene_due() == CUTSCENE_RUBBING && rubbings_site_here() == site);
            CHECK(play_due_scene() == CUTSCENE_RUBBING);
            prefix |= 1u << site;
            CHECK(game.flags.read_bits(FLAG_RUBBED_EAST, 4) == prefix);
            CHECK(save_valid());
            step_on(SITES[site].mark);
            game_update(0, BTN_A);
            CHECK(story_cutscene_due() == CUTSCENE_NONE && !game.get_flag(FLAG_CUTSCENE_PENDING));
            CHECK(!strcmp(quest_objective(QUEST_RUBBINGS),
                          prefix == 15 ? "Show Edda the copies" : "Copy the four marks"));
            CHECK(quest_map_marker(AREA_OUTDOOR, marker) &&
                  (marker == ArchiveDoor) == (prefix == 15));
        }
    } while(std::next_permutation(order, order + 4));
    CHECK(!strcmp(quest_objective(QUEST_RUBBINGS), "Show Edda the copies"));
    CHECK(quest_map_marker(AREA_STONEHAVEN_INTERIORS, marker) && marker == EddaTable);
    CHECK(!game.get_flag(FLAG_RUBBINGS_SHOWN));

    // Brother Anselm only has his usual word until Edda has read the copies.
    stand(beside(AnselmDesk, 0, 1), NORTH);
    frame();
    CHECK(at_site(NPC_ANSELM, AnselmDesk));
    talk(NPC_ANSELM);
    CHECK(spoke(dialog::abbey::anselm));
    CHECK(!game.get_flag(FLAG_RUBBINGS_REPORTED));

    // Edda reads them against the register, and sends the traveler to the abbey.
    stand(beside(EddaTable, 0, 1), NORTH);
    frame();
    talk(NPC_EDDA);
    CHECK(spoke(dialog::rubbings::reading));
    CHECK(game.get_flag(FLAG_RUBBINGS_SHOWN) && quest_status(QUEST_RUBBINGS) == QUEST_ACTIVE);
    CHECK(!strcmp(quest_objective(QUEST_RUBBINGS), "Take the copies to Anselm"));
    CHECK(quest_map_marker(AREA_ABBEY_INTERIORS, marker) && marker == AnselmDesk);
    CHECK(save_valid());
    talk(NPC_EDDA);
    CHECK(spoke(dialog::rubbings::farewell));

    // Anselm reads them, and pays once.
    stand(beside(AnselmDesk, 0, 1), NORTH);
    frame();
    CHECK(at_site(NPC_ANSELM, AnselmDesk));
    uint16_t const gold = game.gold;
    CHECK(story_cutscene_due() == CUTSCENE_NONE);
    talk(NPC_ANSELM);
    CHECK(spoke(dialog::rubbings::anselm_reads, dialog::rubbings::anselm_asks,
                dialog::rubbings::anselm_thanks));
    CHECK(quest_status(QUEST_RUBBINGS) == QUEST_COMPLETED && last_completed == QUEST_RUBBINGS &&
          last_experience == 30 && last_gold == 60);
    CHECK(game.gold == gold + 60 && game.get_flag(FLAG_RUBBINGS_REPORTED) && save_valid());
    CHECK(last_started == QUEST_FALLEN_BROTHER && quest_selected() == QUEST_FALLEN_BROTHER);
    CHECK(!game.get_flag(FLAG_FALLEN_OSWIN));
    // He takes the copies to the abbot, and the traveler watches him go.
    CHECK(game.get_flag(FLAG_CUTSCENE_PENDING) && story_cutscene_due() == CUTSCENE_COPIES_TAKEN);
    CHECK(play_due_scene() == CUTSCENE_COPIES_TAKEN);
    CHECK(!game.get_flag(FLAG_CUTSCENE_PENDING) && story_cutscene_due() == CUTSCENE_NONE);
    CHECK(!quest_objective(QUEST_RUBBINGS));
    talk(NPC_ANSELM);
    CHECK(spoke(dialog::rubbings::anselm_after));
    CHECK(game.gold == gold + 60);
    reload();
    CHECK(quest_status(QUEST_RUBBINGS) == QUEST_COMPLETED);

    CHECK(quest_selected() == QUEST_FALLEN_BROTHER);
    CHECK(!strcmp(quest_objective(QUEST_FALLEN_BROTHER), "Talk to Father Oswin"));
    CHECK(quest_map_marker(AREA_OUTDOOR, marker) && marker == OswinChurchDoor);
    quest_deselect();
    reload();
    CHECK(quest_listed(QUEST_FALLEN_BROTHER) && quest_select(QUEST_FALLEN_BROTHER));

    // A save cannot hold a later fact without the earlier one.
    game.clear_flag(FLAG_RUBBINGS_SHOWN);
    CHECK(!save_valid());
    game.set_flag(FLAG_RUBBINGS_SHOWN);
    game.clear_flag(FLAG_RUBBED_OAK);
    CHECK(!save_valid());
    game.set_flag(FLAG_RUBBED_OAK);
    game.clear_flag(FLAG_RUBBINGS_STARTED);
    CHECK(!save_valid());
}

// The veteran: dialog, a duel that the traveler fights alone for nothing, and a companion who joins
// only once the traveler has won.
static void veteran() {
    using namespace positions;
    static_assert(VOSS_DUEL_ID == enemy_id(VOSS_DUEL_SPAWN) &&
                  AuthoredEnemies::positions[VOSS_DUEL_SPAWN].area == AREA_STONEHAVEN_INTERIORS);
    static_assert(BATTLE_DUEL_VOSS.duel && BATTLE_DUEL_VOSS.enemy_count == 1 &&
                  BATTLE_DUEL_VOSS.enemies[0] == ENEMY_VETERAN);
    after_the_rat();
    stand(beside(VossQuarters, 0, 2), NORTH);
    frame();
    CHECK(game.area == AREA_STONEHAVEN_INTERIORS);
    CHECK(at_site(NPC_VOSS, VossQuarters));
    CHECK(!party_recruit(NPC_VOSS) && !party_contains(NPC_VOSS) && !voss_beaten());

    // He is met once; the traveler may decline, and no battle starts.
    answer_yes = false;
    Game const unmet = game;
    burglar_unheard();
    talk(NPC_VOSS);
    CHECK(spoke(dialog::veteran::meet, dialog::veteran::challenge, dialog::veteran::decline));
    // A traveler who has seen the boot is no stranger to him.
    game = unmet;
    talk(NPC_VOSS);
    CHECK(spoke(dialog::veteran::challenge, dialog::veteran::decline));
    CHECK(game.get_flag(FLAG_VOSS_MET) && !story_stub_battles());
    CHECK(encounter_run() == PLAY_CONTINUE && !story_stub_battles());

    // The duel starts when the conversation is over, never in the middle of it. A loss is no Game
    // Over: the world goes on and the veteran says his piece.
    answer_yes = true;
    story_stub_reset(BATTLE_DEFEAT);
    talk(NPC_VOSS);
    CHECK(spoke(dialog::veteran::rematch, dialog::veteran::accept));
    CHECK(!story_stub_battles());
    CHECK(encounter_run() == PLAY_CONTINUE && story_stub_battles() == 1);
    CHECK(story_stub_event(story_stub_count() - 1).kind == STORY_EVENT_BATTLE &&
          story_stub_event(story_stub_count() - 1).encounter == &BATTLE_DUEL_VOSS);
    CHECK(spoke(dialog::veteran::rematch, dialog::veteran::accept, dialog::veteran::lost));
    CHECK(!voss_beaten() && !party_contains(NPC_VOSS) && encounter_active_enemy() == NPC_NONE);
    CHECK(!game.get_flag(enemy_defeated_flag_at(VOSS_DUEL_SPAWN)) && save_valid());
    CHECK(!party_recruit(NPC_VOSS));
    CHECK(at_site(NPC_VOSS, VossQuarters));

    // A win records itself in the defeat bit, and he asks to join.
    story_stub_set_result(BATTLE_VICTORY);
    talk(NPC_VOSS);
    CHECK(encounter_run() == PLAY_CONTINUE && story_stub_battles() == 2);
    CHECK(spoke(dialog::veteran::rematch, dialog::veteran::accept, dialog::veteran::won,
                dialog::veteran::join_offer, dialog::veteran::join_yes));
    CHECK(voss_beaten() && party_contains(NPC_VOSS) && save_valid());
    CHECK(story_stub_last_join() == NPC_VOSS);
    quiet_frames(2);
    CHECK(!npc_find(NPC_VOSS));
    reload();
    CHECK(party_contains(NPC_VOSS));

    // A veteran who is sent home waits, never fights again, and asks again.
    Game const joined = game;
    uint8_t slot = 0;
    while(game.party.members[slot].id != NPC_VOSS)
        ++slot;
    CHECK(party_dismiss(slot) && !party_contains(NPC_VOSS));
    stand(beside(VossQuarters, 0, 2), NORTH);
    CHECK(at_site(NPC_VOSS, VossQuarters));
    answer_yes = false;
    game.clear_flag(FLAG_BURGLAR_REPORTED);
    talk(NPC_VOSS);
    game.set_flag(FLAG_BURGLAR_REPORTED);
    CHECK(spoke(dialog::veteran::home, dialog::veteran::join_offer, dialog::veteran::join_no));
    CHECK(story_stub_battles() == 2 && !party_contains(NPC_VOSS));
    answer_yes = true;
    talk(NPC_VOSS);
    CHECK(party_contains(NPC_VOSS));

    // A full party leaves him a place to wait for.
    game = joined;
    CHECK(party_dismiss(slot));
    reload();
    quiet_frames(2);
    for(NPC_ID id : {NPC_GARRICK, NPC_TOBIN, NPC_HALE})
        if(game.party.count < PARTY_CAPACITY)
            CHECK(party_add(party_new_member(id, MOVEMENT_STEP, ATTACK_STRIKE)));
    talk(NPC_VOSS);
    CHECK(spoke(dialog::backward_burglar::voss_after, dialog::veteran::join_full));
    CHECK(!party_contains(NPC_VOSS));

    // Without the duel won, nobody can enlist him, whatever else is true.
    game = joined;
    CHECK(party_dismiss(slot));
    game.clear_flag(enemy_defeated_flag_at(VOSS_DUEL_SPAWN));
    CHECK(!party_recruit(NPC_VOSS) && !party_contains(NPC_VOSS));
}

// The faced tile answers before a character past it, and a character short of it answers first.
static void faced_tile_first() {
    TilePos const sign = positions::ElizaSign;
    settled_game();
    for(auto flag : {FLAG_HOME_REACHED, FLAG_ELIZA_GREETED, FLAG_RAT_ACCEPTED, FLAG_RAT_DEFEATED,
                     FLAG_RAT_REPORTED, FLAG_MENU_SUPPLIES})
        game.set_flag(flag);
    uint16_t const x = (uint16_t)((sign.x - 1) * TILE), y = (uint16_t)(sign.y * TILE);

    // Beside the sign and a little low, within a character's reach of the player.
    stand({sign.area, (uint8_t)(sign.x - 1), sign.y}, EAST);
    Npc* eliza = npc_find(NPC_ELIZA);
    CHECK(eliza);
    eliza->actor = {(uint16_t)(x + TILE + 8), (uint16_t)(y + 8), SOUTH, 0};
    line_count = 0;
    game_update(0, BTN_A);
    CHECK(line_count == 1 && said(0, NPC_NONE, "Eliza's home."));
    CHECK(npc_find(NPC_ELIZA)->actor.facing == SOUTH);

    // Between the player and the sign.
    world_enter(sign.area, (uint16_t)(x - 8), y, EAST);
    eliza = npc_find(NPC_ELIZA);
    CHECK(eliza);
    eliza->actor = {(uint16_t)(x + 4), y, SOUTH, 0};
    line_count = 0;
    game_update(0, BTN_A);
    CHECK(spoke(dialog::giant_rat::grateful));
    CHECK(npc_find(NPC_ELIZA)->actor.facing == WEST);
}

// The Reader of Marks: Bram sends the traveler southeast, and in Stonehaven the neighbors, a notice
// and Odile say whom to ask, until the traveler meets Edda, who takes up Rubbings.
static void reader_of_marks() {
    using namespace positions;
    TilePos marker{};

    struct Neighbor {
        NPC_ID id;
        TilePos site;
        void (*beat)();
        bool names_odile;
    };

    static constexpr Neighbor NEIGHBORS[] = {
        {NPC_JOSS, JossRoad, dialog::reader_of_marks::joss, false},
        {NPC_HESPER, HesperStreet, dialog::reader_of_marks::hesper, false},
        {NPC_LOWEN, LowenStreet, dialog::reader_of_marks::lowen, false},
        {NPC_PELL, PellStreet, dialog::reader_of_marks::pell, true},
        {NPC_DARA, DaraBank, dialog::reader_of_marks::dara, false},
        {NPC_CORIN, CorinBank, dialog::reader_of_marks::corin, false},
    };

    // Lowen, after his words about the marks, mentions the orchard and asks whether the traveler
    // will see to it. The traveler says no here, and the search goes on as it did.
    answer_yes = false;
    auto heard = [](Neighbor const& neighbor) {
        if(neighbor.id != NPC_LOWEN)
            return spoke(neighbor.beat);
        return spoke(neighbor.beat, dialog::briar_queen::rumor, dialog::briar_queen::rumor_decline);
    };

    // Before Bram's request, a neighbor only speaks, and nothing is learned.
    after_the_rat();
    for(auto const& neighbor : NEIGHBORS) {
        stand(beside(neighbor.site, 0, 1), NORTH);
        frame();
        // A townsperson wanders no more than their leash of two tiles from their site.
        Npc const* person = npc_find(neighbor.id);
        CHECK(person && std::abs((int)person->actor.x - neighbor.site.x * TILE) <= 2 * TILE &&
              std::abs((int)person->actor.y - neighbor.site.y * TILE) <= 2 * TILE);
        talk(neighbor.id);
        CHECK(heard(neighbor));
        CHECK(!game.get_flag(FLAG_READER_ODILE) && !game.get_flag(FLAG_READER_EDDA));
    }
    CHECK(quest_status(QUEST_READER_OF_MARKS) == QUEST_NOT_STARTED && save_valid());

    // With the request made, the objective asks in Stonehaven, and the way there has no marker.
    quest_start(QUEST_READER_OF_MARKS);
    quest_select(QUEST_READER_OF_MARKS);
    CHECK(quest_status(QUEST_READER_OF_MARKS) == QUEST_ACTIVE && save_valid());
    CHECK(!strcmp(quest_objective(QUEST_READER_OF_MARKS),
                  dialog::reader_of_marks::objective_stonehaven()));
    for(uint8_t area : {AREA_OUTDOOR, AREA_VILLAGE_INTERIORS, AREA_STONEHAVEN_INTERIORS})
        CHECK(!quest_map_marker(area, marker));

    // Only Pell names Odile, and the marker leads to the inn and then to her. The others
    // name Edda, and the marker leads to the Archive and then to her.
    unsigned odile = 0, edda = 0;
    for(auto const& neighbor : NEIGHBORS) {
        game.clear_flag(FLAG_READER_ODILE);
        game.clear_flag(FLAG_READER_EDDA);
        talk(neighbor.id);
        CHECK(heard(neighbor));
        if(neighbor.names_odile) {
            ++odile;
            CHECK(game.get_flag(FLAG_READER_ODILE) && !game.get_flag(FLAG_READER_EDDA));
            CHECK(!strcmp(quest_objective(QUEST_READER_OF_MARKS), "Ask Odile at the village inn"));
            CHECK(quest_map_marker(AREA_OUTDOOR, marker) && marker == InnDoor);
            CHECK(quest_map_marker(AREA_VILLAGE_INTERIORS, marker) && marker == InnGuestPacing);
        } else {
            ++edda;
            CHECK(game.get_flag(FLAG_READER_EDDA) && !game.get_flag(FLAG_READER_ODILE));
            CHECK(!strcmp(quest_objective(QUEST_READER_OF_MARKS), "Find Edda at the Archive"));
            CHECK(quest_map_marker(AREA_OUTDOOR, marker) && marker == ArchiveDoor);
            CHECK(quest_map_marker(AREA_STONEHAVEN_INTERIORS, marker) && marker == EddaTable);
        }
        CHECK(save_valid());
    }
    CHECK(odile == 1 && edda == 5);

    // Odile, asked, names Edda; the Odile lead is replaced. Not asked, she has her usual words.
    game.clear_flag(FLAG_READER_EDDA);
    game.set_flag(FLAG_READER_ODILE);
    stand(beside(InnGuestPacing, 0, 1), NORTH);
    talk(NPC_ODILE);
    CHECK(spoke(dialog::reader_of_marks::odile) && game.get_flag(FLAG_READER_EDDA));
    CHECK(!strcmp(quest_objective(QUEST_READER_OF_MARKS), "Find Edda at the Archive"));
    Game const asking = game;
    game.clear_flag(FLAG_READER_ODILE);
    game.clear_flag(FLAG_READER_EDDA);
    game.clear_flag(FLAG_READER_STARTED);
    talk(NPC_ODILE);
    CHECK(spoke(dialog::inn::odile) && !game.get_flag(FLAG_READER_EDDA));
    game = asking;

    // The notice on the Town Hall's council table names Edda to a traveler who is asking.
    game.clear_flag(FLAG_READER_EDDA);
    line_count = 0;
    reader_of_marks_read_notice();
    // The other notice on the table is about the burglar.
    CHECK(line_count == 2 && said(1, NPC_NONE, dialog::backward_burglar::notice_after()) &&
          game.get_flag(FLAG_READER_EDDA));
    game.clear_flag(FLAG_READER_EDDA);
    game.clear_flag(FLAG_READER_STARTED);
    game.clear_flag(FLAG_READER_ODILE);
    line_count = 0;
    reader_of_marks_read_notice();
    CHECK(line_count == 2 && !game.get_flag(FLAG_READER_EDDA));

    // A lead without the request is not a save.
    game.set_flag(FLAG_READER_EDDA);
    CHECK(!save_valid());
    game = asking;

    // Edda greets the traveler, and the search is over: the reward, and then her offer.
    stand(beside(EddaTable, 0, 1), NORTH);
    frame();
    answer_yes = false;
    uint16_t const gold = game.gold;
    talk(NPC_EDDA);
    CHECK(spoke(dialog::rubbings::greeting, dialog::rubbings::offer, dialog::rubbings::decline));
    CHECK(lines_before_panels == length_of(dialog::rubbings::greeting));
    CHECK(quest_status(QUEST_READER_OF_MARKS) == QUEST_COMPLETED &&
          last_completed == QUEST_READER_OF_MARKS && last_experience == 15 && last_gold == 25 &&
          game.gold == gold + 25);
    CHECK(game.get_flag(FLAG_READER_REPORTED) && !quest_objective(QUEST_READER_OF_MARKS));
    CHECK(save_valid());
    talk(NPC_EDDA);
    CHECK(spoke(dialog::rubbings::offer, dialog::rubbings::decline) && game.gold == gold + 25);

    // A traveler who walks straight into the Archive starts and ends the quest in one visit.
    after_the_rat();
    stand(beside(EddaTable, 0, 1), NORTH);
    frame();
    last_started = last_completed = QUEST_NONE;
    talk(NPC_EDDA);
    CHECK(spoke(dialog::rubbings::greeting, dialog::rubbings::offer, dialog::rubbings::decline));
    CHECK(quest_status(QUEST_READER_OF_MARKS) == QUEST_COMPLETED && save_valid());

    // Bram's request, made afterward, has nothing to add: the quest stays done and untracked.
    line_count = 0;
    reader_of_marks_begin();
    CHECK(!line_count && quest_status(QUEST_READER_OF_MARKS) == QUEST_COMPLETED &&
          quest_selected() != QUEST_READER_OF_MARKS && save_valid());
}

// Every debug start plays the next interaction. Also exercise both routes through Iven's
// conversation, the return trip, and the encounter bits beyond the original forty slots.
static void beneath_stonehaven() {
    using namespace positions;
    namespace lines = dialog::beneath_stonehaven;
    namespace traps = handler_impl::undercroft;
    constexpr QUEST_ID quest = QUEST_BENEATH_STONEHAVEN;
    auto begin = [](DEBUG_START_POINT point) {
        game_new();
        debug_start_alone(point);
        update_visible_world(0, false);
        frame();
        CHECK(player_terrain_clear(game.player.x, game.player.y));
        CHECK(!story_locked_menu_items() && story_cutscene_due() == CUTSCENE_NONE);
        CHECK(game.get_flag(FLAG_FALLEN_REPORTED));
        CHECK(save_valid() == (game.area != AREA_UNDERCROFT));
        CHECK(quest_selected() == QUEST_BENEATH_STONEHAVEN);
        line_count = 0;
    };
    auto use = [] {
        line_count = 0;
        game_update(0, BTN_A);
    };
    TilePos marker;
    begin(DEBUG_START_BENEATH_EDDA);
    CHECK(quest_status(quest) == QUEST_ACTIVE && !game.get_flag(FLAG_ARCHIVE_OPEN));
    CHECK(quest_exploration_marker(marker) && marker == EddaTable);
    last_started = QUEST_NONE;
    press_from(beside(ArchiveVaultDoor, 0, 1), NORTH);
    CHECK(game.area == AREA_STONEHAVEN_INTERIORS && line_count == 1);
    talk(NPC_EDDA);
    CHECK(quest_status(quest) == QUEST_ACTIVE && quest_selected() == quest);
    CHECK(last_started == QUEST_NONE && game.get_flag(FLAG_ARCHIVE_OPEN));
    CHECK(quest_exploration_marker(marker) && marker == beside(ArchiveVaultDoor, 0, 1));
    reload();

    begin(DEBUG_START_BENEATH_VAULT_DOOR);
    use();
    CHECK(game.area == AREA_ARCHIVE_VAULT && game.player_is_on_tile(ArchiveVaultSpawn));
    begin(DEBUG_START_BENEATH_VAULT);
    CHECK(quest_exploration_marker(marker) && marker == ArchiveVaultCase);
    walk_out(BTN_DOWN);
    CHECK(game.area == AREA_STONEHAVEN_INTERIORS &&
          game.player_is_on_tile(beside(ArchiveVaultDoor, 0, 1)));

    begin(DEBUG_START_BENEATH_RECEIPT);
    use();
    CHECK(spoke(lines::receipt) && game.get_flag(FLAG_ARCHIVE_RECEIPT));
    CHECK(quest_exploration_marker(marker) && marker == ArchiveVaultExit);
    frame();
    use();
    CHECK(spoke(lines::empty));
    press_from(beside(UndercroftDoor, 0, 1), NORTH);
    CHECK(game.area == AREA_STONEHAVEN_FORTRESS && line_count == 1);

    for(auto point : {DEBUG_START_BENEATH_IVEN, DEBUG_START_BENEATH_BOOTS}) {
        begin(point);
        CHECK(at_site(NPC_IVEN, IvenOffice));
        CHECK(quest_exploration_marker(marker) && marker == IvenOffice);
        use();
        CHECK(game.get_flag(FLAG_UNDERCROFT_KEY));
        if(point == DEBUG_START_BENEATH_BOOTS)
            CHECK(spoke(lines::request, lines::boots, lines::key));
        else
            CHECK(spoke(lines::request, lines::key));
        CHECK(quest_map_marker(AREA_OUTDOOR, marker) && marker == KeepDoor);
        reload();
        talk(NPC_IVEN);
        CHECK(spoke(lines::waiting));
    }

    begin(DEBUG_START_BENEATH_ARMORY);
    CHECK(quest_exploration_marker(marker) && marker == UndercroftDoor);
    use();
    CHECK(game.area == AREA_UNDERCROFT && game.player_is_on_tile(UndercroftSpawn));
    begin(DEBUG_START_BENEATH_UNDERCROFT);
    CHECK(!scene_allows_saving() && quest_exploration_marker(marker) &&
          marker == UndercroftSouthStone);
    walk_out(BTN_DOWN);
    CHECK(game.area == AREA_STONEHAVEN_FORTRESS &&
          game.player_is_on_tile(beside(UndercroftDoor, 0, 1)));

    for(bool north : {false, true}) {
        begin(north ? DEBUG_START_BENEATH_NORTH : DEBUG_START_BENEATH_SOUTH);
        auto gate = north ? UndercroftNorthGate : UndercroftSouthGate;
        auto stone = north ? UndercroftNorthStone : UndercroftSouthStone;
        game.ticks = north ? 80 : 100;
        frame();
        CHECK(!traps::raised(north));
        use();
        CHECK(spoke(lines::bars) && !traps::sliding(north));
        while(!traps::raised(north))
            frame();
        use();
        CHECK(traps::sliding(north));
        quiet_frames(TILE + 1);
        CHECK(game.get_flag(traps::wedge(north)) && !traps::sliding(north));
        CHECK(cached_tile(stone) == DUNGEON_TILE_FLOOR_A);
        walk_to(gate.x, gate.y - 1);
        CHECK(!player_defeated());
    }

    begin(DEBUG_START_BENEATH_SPIKES);
    CHECK(game.player_is_on_tile(beside(UndercroftSouthTrap, 0, 1)));
    // Each of the 512 clock offsets repeats. Find a safe departure after every possible
    // arrival and replay a crossing in each direction from the start of the open window.
    for(auto trap : {UndercroftSouthTrap, UndercroftNorthTrap}) {
        uint8_t delay = trap == UndercroftSouthTrap ? traps::DELAY<UndercroftSouthTrap>
                                                    : traps::DELAY<UndercroftNorthTrap>;
        auto phase = [&](uint16_t tick) { return obstacle_clock(tick, traps::SPIKE_RATE, delay); };
        for(unsigned tick = 0; tick < 512; ++tick) {
            unsigned start = tick;
            while(start < tick + 512 &&
                  !(phase(start) >= SPIKE_RAISED_TICKS && phase(start - 1) < SPIKE_RAISED_TICKS))
                ++start;
            CHECK(start < tick + 512);
            for(unsigned t = start; t < start + 50 + 2 * TILE; ++t)
                CHECK(phase(t) >= SPIKE_RAISED_TICKS);
        }
        for(int dy : {1, -1}) {
            stand(beside(trap, 0, dy));
            game.ticks = 0;
            while(phase(game.ticks) != SPIKE_RAISED_TICKS &&
                  phase(game.ticks) != SPIKE_RAISED_TICKS + 1)
                ++game.ticks;
            walk_to(trap.x, trap.y - dy);
            CHECK(!player_defeated());
        }
        // The tips are safe for the whole warning. A thrust catches a stationary traveler.
        stand(trap);
        game.ticks = 0;
        while(!obstacle_clock_reaches(game.ticks, traps::SPIKE_RATE, delay, 208))
            ++game.ticks;
        sfx_stub_reset();
        for(unsigned t = 0; t < 32; ++t) {
            frame();
            CHECK(!player_defeated() && cached_tile(trap) == DUNGEON_TILE_TIMED_SPIKES_WARNING);
        }
        CHECK(sfx_stub_count() == 1 && sfx_stub_record(0).effect == SFX_SPIKE_RATTLE);
        uint16_t const rise = game.ticks;
        sfx_stub_reset();
        frame();
        CHECK(player_defeated() && game.ticks == rise);
        CHECK(sfx_stub_count() == 1 && sfx_stub_record(0).effect == SFX_SPIKE_THRUST);

        // Raised spikes allow entry and hit on the first pixel of foot overlap.
        stand(beside(trap, 0, 1), NORTH);
        game.ticks = rise;
        frame();
        CHECK(cached_tile(trap) == DUNGEON_TILE_TIMED_SPIKES_UP);
        for(unsigned t = 0; t < 32 && !player_defeated(); ++t)
            game_update(BTN_UP);
        CHECK(player_defeated() && game.player.y + FOOT_TOP == (trap.y + 1) * TILE - 1);
    }

    begin(DEBUG_START_BENEATH_STORES);
    press_from(beside(UndercroftCase, 0, 1), NORTH);
    CHECK(spoke(lines::guard) && !game.get_flag(FLAG_SEAL_MAP));
    story_stub_reset(BATTLE_VICTORY);
    fight_beside(beside(UndercroftGhost, 0, 1), &BATTLE_STORE_GHOST);
    CHECK(game.get_flag(enemy_defeated_flag_at(UNDERCROFT_GHOST_SPAWN)));
    CHECK(!game.get_flag(enemy_defeated_flag_at(UNDERCROFT_RAT_SPAWN)));
    fight_beside(beside(UndercroftRat, 0, 1), &BATTLE_STORE_RATS);
    CHECK(quest_exploration_marker(marker) && marker == UndercroftCase);

    begin(DEBUG_START_BENEATH_CASE);
    use();
    CHECK(spoke(lines::dry) && game.get_flag(FLAG_SEAL_MAP));
    CHECK(quest_exploration_marker(marker) && marker == UndercroftExit);
    stand(UndercroftSouthTrap);
    quiet_frames(180);
    CHECK(!player_defeated() && cached_tile(UndercroftSouthTrap) == DUNGEON_TILE_TIMED_SPIKES_DOWN);

    begin(DEBUG_START_BENEATH_REPORT);
    CHECK(quest_exploration_marker(marker) && marker == EddaTable);
    use();
    CHECK(spoke(lines::reading, lines::road));
    CHECK(quest_status(quest) == QUEST_COMPLETED && story_cutscene_due() == CUTSCENE_SLIME_AGAIN);
    take_notices();
    CHECK(quest_selected() == QUEST_FIFTH_SEAL && quest_listed(QUEST_SHORTER_ROAD));
    CHECK(play_due_scene() == CUTSCENE_SLIME_AGAIN);
    frame();
    CHECK(last_completed == quest && last_experience == 40 && last_gold == 80 && save_valid());
    uint16_t gold = game.gold;
    reload();
    talk(NPC_EDDA);
    CHECK(spoke(lines::road) && game.gold == gold && story_cutscene_due() == CUTSCENE_NONE);
    game.clear_flag(enemy_defeated_flag_at(UNDERCROFT_GHOST_SPAWN));
    CHECK(!save_valid());
}

static void fifth_seal() {
    using namespace positions;
    namespace road = dialog::shorter_road;
    namespace seal = dialog::fifth_seal;
    constexpr QUEST_ID main = QUEST_FIFTH_SEAL, side = QUEST_SHORTER_ROAD;
    auto begin = [](DEBUG_START_POINT point) {
        story_stub_reset(BATTLE_VICTORY);
        debug_start_alone(point);
        rumors_over();
        update_visible_world(0, false);
        frame();
        CHECK(player_terrain_clear(game.player.x, game.player.y) && save_valid());
        CHECK(story_cutscene_due() == CUTSCENE_NONE);
        line_count = 0;
    };
    auto use = [](bool yes = true) {
        answer_yes = yes;
        line_count = 0;
        game_update(0, BTN_A);
        take_notices();
    };
    TilePos marker;
    begin(DEBUG_START_BENEATH_REPORT);
    stand(EastLanding);
    frame();
    CHECK(!npc_find(NPC_TAMSIN) && !party_recruit(NPC_TAMSIN));
    CHECK(cached_tile(beside(EastLanding, -1, 0)) == TILE_WATER_RIGHT);
    CHECK(quest_status(side) == QUEST_NOT_STARTED && quest_status(main) == QUEST_NOT_STARTED);
    for(int i = DEBUG_START_ROAD_SIGN; i <= DEBUG_START_FIFTH_DIRECT; ++i)
        begin((DEBUG_START_POINT)i);

    begin(DEBUG_START_ROAD_EAST);
    CHECK(at_site(NPC_TAMSIN, TamsinYard));
    use(false);
    CHECK(spoke(road::offer_job, road::decline) && !game.get_flag(FLAG_BRIDGE_ACCEPTED));
    CHECK(quest_select(main));
    track_start_notices = false;
    use();
    track_start_notices = true;
    CHECK(game.get_flag(FLAG_BRIDGE_ACCEPTED) && last_started == side && quest_selected() == main);
    CHECK(quest_select(side));
    CHECK(quest_exploration_marker(marker) && marker == TimberBeetles);
    use();
    CHECK(spoke(road::bugs) && !game.get_flag(FLAG_PUNT_RETURN));
    press_from(beside(NorthRunnerRegion.origin, 0, -1), SOUTH);
    CHECK(!bridge::pushes(true));
    fight_beside(beside(TimberBeetles, 0, 1), &BATTLE_QUARRY_BEETLES);
    CHECK(game.get_flag(bridge::BEETLES));
    CHECK(quest_exploration_marker(marker) && marker == NorthRunnerRegion.origin);
    press_from(beside(NorthRunnerRegion.origin, 0, -1), SOUTH);
    CHECK(bridge::pushes(true) == 1);
    reload();
    CHECK(bridge::pushes(true) == 1);
    press_from(beside(RunnerLever, 0, 1), NORTH);
    CHECK(!bridge::pushes(true) && !bridge::pushes(false));
    for(int i = 0; i < 2; ++i) {
        press_from(beside(NorthRunnerRegion.origin, 1, i - 1), SOUTH);
        press_from(beside(SouthRunnerRegion.origin, 0, 3 - i), NORTH);
    }
    CHECK(bridge::aligned() && spoke(road::second));
    CHECK(quest_exploration_marker(marker) && marker == TamsinYard);
    press_from(beside(TamsinYard, 0, 1), NORTH);
    CHECK(game.get_flag(FLAG_HAULING_LINE) && game.player_is_on_tile(WestLanding));
    CHECK(quest_exploration_marker(marker) && marker == LinePost);
    press_from(beside(Windlass, 0, 1), NORTH);
    CHECK(!bridge::length());
    press_from(WestLanding, NORTH);
    CHECK(game.get_flag(FLAG_LINE_LOOPED));
    for(unsigned i = 1; i <= 3; ++i) {
        press_from(beside(Windlass, 0, 1), NORTH);
        CHECK(bridge::length() == i);
        if(i < 3) {
            reload();
            stand(EastLanding);
            frame();
            CHECK(cached_tile(beside(EastLanding, -1, 0)) == TILE_BRIDGE_EAST);
            CHECK(cached_tile(beside(EastLanding, -2, 0)) ==
                  (i == 2 ? TILE_BRIDGE_HORIZONTAL : TILE_WATER));
            CHECK(cached_tile(BridgeDeckRegion.origin) == TILE_WATER_LEFT);
        }
    }
    CHECK(play_due_scene() == CUTSCENE_BRIDGE);
    frame();
    CHECK(at_site(NPC_TAMSIN, TamsinWest));
    CHECK(quest_exploration_marker(marker) && marker == TamsinWest);
    uint16_t const gold = game.gold;
    press_from(beside(TamsinWest, 0, -1), SOUTH);
    CHECK(bridge::open() && game.gold == gold + 60 && last_completed == side);
    CHECK(quest_selected() == QUEST_NONE && party_contains(NPC_TAMSIN));
    CHECK(quest_select(main));
    CHECK(game.party.members[1].movement_class == MOVEMENT_VAULT &&
          game.party.members[1].attack_class == ATTACK_ARC);
    reload();
    // Follow the paving past the former work yard to the north road and back.
    constexpr TilePos north_road = beside(RoadEndSign, 1, 0);
    auto follow_road = [](TilePos here, TilePos previous, TilePos goal) {
        for(unsigned steps = 0; steps < 64 && here != goal; ++steps) {
            TilePos next{};
            for(auto cell : {beside(here, 1, 0), beside(here, -1, 0), beside(here, 0, 1),
                             beside(here, 0, -1)}) {
                // Stay on the village–Stonehaven road at the Venlor fork.
                if(cell == previous || (cached_tile(here) == TILE_ROAD_NEW && cell.y < here.y))
                    continue;
                switch(cached_tile(cell)) {
                    case TILE_ROAD_EW:
                    case TILE_ROAD_NS:
                    case TILE_ROAD_NE:
                    case TILE_ROAD_NW:
                    case TILE_ROAD_ES:
                    case TILE_ROAD_SW:
                    case TILE_ROAD_NEW:
                    case TILE_BRIDGE_EAST:
                    case TILE_BRIDGE_HORIZONTAL:
                    case TILE_BRIDGE_WEST:
                        CHECK(!next.area);
                        next = cell;
                }
            }
            CHECK(next.area);
            walk_to(next.x, next.y);
            previous = here;
            here = next;
        }
        CHECK(here == goal);
    };
    follow_road(beside(TamsinWest, 0, -1), beside(WestLanding, -2, 0), north_road);
    follow_road(north_road, beside(north_road, 0, 1), WestLanding);
    CHECK(cached_tile(beside(WestLanding, 1, 1)) == TILE_WATER_PILES_WEST);
    auto level = game.party.members[1].level;
    CHECK(party_dismiss(1));
    reload();
    press_from(beside(TamsinShop, 0, 1), NORTH);
    CHECK(party_contains(NPC_TAMSIN) && game.party.members[1].level == level &&
          game.gold == gold + 60);
    game.clear_flag(FLAG_LINE_LOOPED);
    CHECK(!save_valid());

    begin(DEBUG_START_ROAD_FULL);
    use();
    CHECK(bridge::open() && !party_contains(NPC_TAMSIN) && spoke(road::full));
    begin(DEBUG_START_ROAD_JOIN);
    use(false);
    CHECK(bridge::open() && !party_contains(NPC_TAMSIN) && spoke(road::recruit, road::stay));
    begin(DEBUG_START_ROAD_EARLY);
    use();
    CHECK(spoke(road::offer_job, road::early, road::instructions));
    begin(DEBUG_START_ROAD_WEST);
    use(false);
    CHECK(!game.get_flag(FLAG_BRIDGE_ACCEPTED));
    use();
    CHECK(game.player_is_on_tile(EastLanding) && game.get_flag(FLAG_BRIDGE_ACCEPTED));
    reload();
    CHECK(game.get_flag(FLAG_PUNT_RETURN));
    press_from(beside(TamsinYard, 0, 1), NORTH);
    CHECK(game.player_is_on_tile(WestLanding) && !game.get_flag(FLAG_HAULING_LINE));

    begin(DEBUG_START_FIFTH_WILLA);
    talk(NPC_WILLA);
    CHECK(spoke(seal::willa));
    stand(beside(RookCorner, 0, 1), NORTH);
    talk(NPC_ROOK);
    CHECK(spoke(seal::rook));
    stand(beside(ElizaGarden, 0, 1), NORTH);
    talk(NPC_ELIZA);
    CHECK(spoke(seal::eliza));
    stand(beside(BramBesideBridge, -1, 0), EAST);
    talk(NPC_BRAM);
    CHECK(spoke(seal::bram_mine));
    CHECK(!game.get_flag(FLAG_SELLA_MET) && !game.get_flag(FLAG_MINE_STAIR));
    CHECK(quest_exploration_marker(marker) && marker == SellaLake);
    press_from(beside(SellaLake, 0, -1), SOUTH);
    CHECK(spoke(seal::watch) && game.get_flag(FLAG_SELLA_MET));
    reload();
    CHECK(quest_exploration_marker(marker) && marker == MineTorch);
    press_from(beside(MineTorch, -1, 0), WEST);
    CHECK(spoke(seal::left) && !game.get_flag(FLAG_MINE_STAIR));
    press_from(beside(MineTorch, -1, 0), EAST);
    CHECK(spoke(seal::blue, seal::latch) && quest_status(main) == QUEST_COMPLETED);
    frame();
    CHECK(last_completed == main && last_experience == 45 && last_gold == 0);
    CHECK(cached_tile(MineTorch) == TILE_HOLE_LADDER);
    CHECK(quest_selected() == QUEST_HOLLOW_MOUNTAIN);
    reload();
    CHECK(bridge::open() && save_valid());
    begin(DEBUG_START_FIFTH_DIRECT);
    CHECK(at_site(NPC_SELLA, SellaMine));
    CHECK(quest_exploration_marker(marker) && marker == SellaMine);
    press_from(beside(MineTorch, -1, 0), WEST);
    CHECK(spoke(seal::left) && !game.get_flag(FLAG_SELLA_MET) && !game.get_flag(FLAG_MINE_STAIR));
    game.player.facing = EAST;
    use();
    CHECK(spoke(seal::shortcut, seal::blue, seal::latch) && quest_status(main) == QUEST_COMPLETED);
    CHECK(quest_status(side) == QUEST_ACTIVE && !game.get_flag(FLAG_BRIDGE_ACCEPTED));
    reload();
    last_completed = QUEST_NONE;
    use();
    CHECK(last_completed == QUEST_NONE && !bridge::open());
    press_from(beside(WorkBell, 0, 1), NORTH);
    take_notices();
    CHECK(game.player_is_on_tile(EastLanding) && quest_selected() == side);
}

static void operate_crystal(uint8_t bit) {
    using namespace positions;
    TilePos p = bit == 1   ? beside(SealWest, 1, 0)
                : bit == 2 ? beside(SealNorth, 0, 1)
                           : beside(SealEast, -1, 0);
    game.player = {(uint16_t)(p.x * TILE), (uint16_t)(p.y * TILE),
                   bit == 1   ? WEST
                   : bit == 2 ? NORTH
                              : EAST,
                   0};
    update_visible_world(0, false);
    game_update(0, BTN_A);
}

static void interrupt_spell(uint8_t first, uint8_t second) {
    uint8_t const third = (uint8_t)(7 ^ first ^ second);
    CHECK(play_due_scene() == CUTSCENE_SEAL_ARRIVAL);
    CHECK(!encounter_pending() && !seal::dark() && !game.get_flag(FLAG_VENLOR_KEY));
    update_visible_world(0, false);
    CHECK(!seal::phase() && npc_location(NPC_HOODED_FIGURE) == positions::SealChamberMalrec);
    // Approach north when its lane is clear.
    game.transient_bits.write_byte(seal::CLOCK, 160);
    operate_crystal(first);
    CHECK(seal::dark() == first && story_cutscene_due() == CUTSCENE_NONE);
    operate_crystal(first);
    CHECK(seal::dark() == first && !encounter_pending());
    operate_crystal(second);
    CHECK(seal::dark() == (first | second) && !encounter_pending());
    // Two dark crystals do not stop the spell.
    CHECK(story_cutscene_due() == CUTSCENE_NONE && seal::live());
    CHECK(seal::lit_count() == 1);
    operate_crystal(third);
    CHECK(seal::dark() == 7 && !encounter_pending());
    CHECK(play_due_scene() == CUTSCENE_KING_SLIME);
    CHECK(encounter_pending() && !game.get_flag(FLAG_VENLOR_KEY));
}

static void hollow_mountain() {
    using namespace positions;
    namespace lines = dialog::hollow_mountain;
    constexpr QUEST_ID quest = QUEST_HOLLOW_MOUNTAIN;
    auto begin = [](DEBUG_START_POINT start) {
        story_stub_reset(BATTLE_VICTORY);
        debug_start_alone(start);
        update_visible_world(0, false);
        frame();
        CHECK(player_terrain_clear(game.player.x, game.player.y));
        CHECK(quest_selected() == QUEST_HOLLOW_MOUNTAIN);
        CHECK(party_contains(NPC_TAMSIN) && party_contains(NPC_MATTHIAS));
        CHECK(save_valid() == (game.area == AREA_OUTDOOR));
        line_count = 0;
    };
    for(int i = DEBUG_START_HOLLOW_MOUNTAIN; i <= DEBUG_START_HOLLOW_BRAM; ++i)
        begin((DEBUG_START_POINT)i);

    story_stub_reset(BATTLE_VICTORY);
    debug_start_alone(DEBUG_START_FIFTH_DIRECT);
    update_visible_world(0, false);
    frame();
    game_update(0, BTN_A);
    frame();
    CHECK(quest_selected() == quest);
    reload();
    game_update(0, BTN_A);
    CHECK(game.player_is_on_tile(HollowSpawn) && !save_valid());
    TilePos marker;
    CHECK(quest_exploration_marker(marker) && marker == HollowPoints);

    // The foreman's crate in the northwest corner holds the Rage Axe for whoever looks, once, and
    // owning the axe by any other road empties it.
    CHECK(!equipment_owned(ITEM_RAGE_AXE));
    uint16_t const gold = game.gold;
    look_at(ForemanCrate);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::finds::foreman_crate_found()));
    CHECK(equipment_owned(ITEM_RAGE_AXE) && game.gold == gold);
    CHECK(sfx_stub_count() && sfx_stub_record(0).effect == SFX_CHEST_OPEN);
    look_at(ForemanCrate);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::finds::foreman_crate_empty()));
    CHECK(equipment_owned(ITEM_RAGE_AXE) && game.gold == gold);
    game.clear_flag(equipment_flag(ITEM_RAGE_AXE));
    look_at(ForemanCrate);
    CHECK(line_count == 1 && said(0, NPC_NONE, dialog::finds::foreman_crate_found()));
    press_from(beside(HollowCart, 0, 1), NORTH);
    quiet_frames(42);
    CHECK(!game.get_flag(FLAG_TIMBER_BROKEN));
    press_from(beside(HollowPoints, -1, 0), EAST);
    CHECK(game.get_flag(FLAG_MINE_POINTS));
    CHECK(quest_exploration_marker(marker) && marker == HollowCart);
    press_from(beside(HollowCart, 0, 1), NORTH);
    quiet_frames(42);
    CHECK(game.get_flag(FLAG_TIMBER_BROKEN));
    walk_to_tile(HollowCart);
    walk_to_tile(HollowTimber);
    CHECK(quest_exploration_marker(marker) && marker == HollowDrain);
    stand(beside(HollowFlood, 0, 1));
    CHECK(cached_tile(HollowFlood) == CAVE_TILE_POOL_BOTTOM);
    press_from(beside(HollowDrain, 0, 1), NORTH);
    CHECK(game.get_flag(FLAG_MINE_DRAINED));
    stand(beside(HollowFlood, 0, 1));
    // The whole pool is gone: the rails run up its middle, with floor on both sides.
    CHECK(cached_tile(HollowFlood) == CAVE_TILE_RAIL_VERTICAL);
    for(int8_t dy = 0; dy < 3; ++dy)
        for(int8_t dx = -1; dx <= 1; dx += 2)
            CHECK(cached_tile(TilePos{HollowFlood.area, (uint8_t)(HollowFlood.x + dx),
                                      (uint8_t)(HollowFlood.y - dy)}) >= CAVE_TILE_FLOOR_A &&
                  cached_tile(TilePos{HollowFlood.area, (uint8_t)(HollowFlood.x + dx),
                                      (uint8_t)(HollowFlood.y - dy)}) <= CAVE_TILE_FLOOR_C);
    walk_to(HollowFlood.x, HollowFlood.y - 3);
    stand(beside(HollowStoneA, 1, 0));
    game.ticks = 8;
    frame();
    walk_to(HollowStoneE.x - 1, HollowStoneE.y);
    CHECK(!player_defeated() && game.get_flag(FLAG_HOLLOW_SHORTCUT));
    CHECK(quest_exploration_marker(marker) && marker == HollowDoor);
    walk_to(HollowDoor.x, HollowDoor.y + 1);
    climb();
    frame();
    CHECK(game.player_is_on_tile(SealChamberSpawn));
    CHECK(play_due_scene() == CUTSCENE_SEAL_ARRIVAL);
    operate_crystal(1);
    CHECK(seal::dark() == 1);
    // The way back crosses the lanes, so the slimes are beaten first to walk it undisturbed.
    game.transient_bits.write_byte(seal::BEATEN, (1 << seal::PROJECTIONS) - 1);
    walk_to_tile(SealChamberSpawn);
    walk_out(BTN_DOWN);
    climb();
    frame();
    interrupt_spell(1, 4);
    update_visible_world(0, false);
    CHECK(story_cutscene_due() == CUTSCENE_NONE);
    CHECK(encounter_run() == PLAY_CONTINUE && story_stub_battles() == 1);
    CHECK(game.get_flag(FLAG_VENLOR_KEY));
    CHECK(play_due_scene() == CUTSCENE_BREAKOUT);
    frame();
    CHECK(story_cutscene_due() == CUTSCENE_NONE);
    CHECK(quest_exploration_marker(marker) && marker == SealChamberExit);
    walk_to_tile(SealChamberSpawn);
    walk_out(BTN_DOWN);
    CHECK(quest_exploration_marker(marker) && marker == HollowExit);
    climb();
    frame();
    CHECK(story_cutscene_due() == CUTSCENE_NONE && story_stub_battles() == 1);
    walk_out(BTN_DOWN);
    walk_to_tile(HollowSpawn);
    walk_out(BTN_DOWN);
    CHECK(game.player_is_on_tile(beside(MineTorch, -1, 0)) && save_valid());
    reload();
    CHECK(quest_exploration_marker(marker) && marker == BramBesideBridge);
    press_from(beside(BramBesideBridge, 0, 1), NORTH);
    CHECK(spoke(lines::alarm, dialog::last_crossing::orders) && quest_status(quest) == QUEST_COMPLETED);
    frame();
    CHECK(quest_selected() == QUEST_LAST_CROSSING);
    CHECK(last_completed == quest && last_experience == 60 && last_gold == 0);
    reload();
    talk(NPC_BRAM);
    CHECK(spoke(dialog::last_crossing::orders));
    game.clear_flag(FLAG_VENLOR_KEY);
    CHECK(!save_valid());

    for(uint8_t first : {1, 2, 4})
        for(uint8_t second : {1, 2, 4}) {
            if(first == second)
                continue;
            begin(DEBUG_START_SEAL_CHAMBER);
            story_stub_reset(BATTLE_DEFEAT);
            interrupt_spell(first, second);
            CHECK(encounter_run() == PLAY_GAME_OVER && !game.get_flag(FLAG_VENLOR_KEY));
        }
    begin(DEBUG_START_SEAL_CHAMBER);
    story_stub_reset(BATTLE_VICTORY);
    CHECK(play_due_scene() == CUTSCENE_SEAL_ARRIVAL);
    // A slime that touches the traveler starts a fight, and the crystal stays lit. The patrol waits
    // for it, and the beaten slime stays away for the rest of the visit.
    game.transient_bits.write_byte(seal::CLOCK, 10);
    operate_crystal(2);
    CHECK(!seal::dark() && encounter_pending() && seal::phase() == 10);
    unsigned const fought = story_stub_battles();
    CHECK(encounter_run() == PLAY_CONTINUE);
    CHECK(story_stub_battles() == fought + 1 && !encounter_pending());
    CHECK(seal::beaten(0) && game.transient_bits.read_byte(seal::BEATEN) == 1);
    quiet_frames(1);
    CHECK(!encounter_pending() && seal::phase() == 11);
    operate_crystal(2);
    CHECK(seal::dark() == 2);

    begin(DEBUG_START_HOLLOW_ESCAPE);
    CHECK(play_due_scene() == CUTSCENE_BREAKOUT);
    CHECK(game.get_flag(FLAG_VENLOR_KEY) && quest_selected() == quest);
    begin(DEBUG_START_HOLLOW_BRAM);
    game_update(0, BTN_A);
    CHECK(quest_status(quest) == QUEST_COMPLETED);

    begin(DEBUG_START_HOLLOW_RIVER);
    stand(HollowStoneA);
    game.ticks = 200;
    frame();
    CHECK(player_defeated());
}

static void last_crossing() {
    using namespace positions;
    namespace lines = dialog::last_crossing;
    constexpr QUEST_ID quest = QUEST_LAST_CROSSING;
    auto begin = [](DEBUG_START_POINT point) {
        story_stub_reset(BATTLE_VICTORY);
        debug_start_alone(point);
        update_visible_world(0, false);
        CHECK(player_terrain_clear(game.player.x, game.player.y) && save_valid());
        CHECK(quest_selected() == QUEST_LAST_CROSSING && story_cutscene_due() == CUTSCENE_NONE);
        line_count = 0;
    };
    auto use = [](bool yes = true) {
        answer_yes = yes;
        line_count = 0;
        game_update(0, BTN_A);
        take_notices();
    };
    auto fight = [](CUTSCENE scene, BattleEncounter const* battle) {
        CHECK(play_due_scene() == scene);
        update_visible_world(0, false);
        unsigned events = story_stub_count();
        line_count = 0;
        CHECK(encounter_run() == PLAY_CONTINUE && story_stub_event(events).encounter == battle);
        if(scene == CUTSCENE_GIANT) {
            CHECK(play_due_scene() == CUTSCENE_CROSSING_AFTER && !encounter_pending());
            CHECK(!game.get_flag(FLAG_EDDA_PLAN));
        }
        CHECK(story_cutscene_due() == CUTSCENE_NONE);
        frame();
    };
    TilePos marker;
    for(int i = DEBUG_START_CROSSING_LANE; i <= DEBUG_START_CROSSING_EDDA; ++i)
        begin((DEBUG_START_POINT)i);

    begin(DEBUG_START_CROSSING_HIDING);
    use();
    CHECK(spoke(lines::hidden) && !game.get_flag(FLAG_ROOK_SAFE));
    CHECK(quest_exploration_marker(marker) && marker == BarnExit);

    begin(DEBUG_START_CROSSING_LANE);
    CHECK(quest_exploration_marker(marker) && marker == BarnLaneBat);
    fight_beside(beside(BarnLaneBat, 0, 1), &crossing::LANE);
    CHECK(game.get_flag(FLAG_LANE_CLEAR));
    CHECK(quest_exploration_marker(marker) && marker == BarnDoor);
    reload();
    press_from(beside(BarnDoor, 0, 1), NORTH);
    CHECK(game.area == AREA_BARN);
    stand(beside(RookCrates, 0, -1), SOUTH);
    CHECK(quest_exploration_marker(marker) && marker == RookCrates);
    unsigned potions = supply_count(game.supplies, SUPPLY_POTION);
    use();
    CHECK(spoke(lines::found) && game.get_flag(FLAG_ROOK_SAFE));
    CHECK(supply_count(game.supplies, SUPPLY_POTION) == potions);
    CHECK(quest_exploration_marker(marker) && marker == BarnExit);
    frame();
    CHECK(npc_location(NPC_ROOK) == RookInn && npc_location(NPC_BRAM) == BramBesideBridge);
    reload();
    press_from(beside(RookInn, -1, 0), EAST);
    CHECK(spoke(lines::safe) && supply_count(game.supplies, SUPPLY_POTION) == potions);

    begin(DEBUG_START_CROSSING_ALONE);
    CHECK(game.party.count == 1 && quest_exploration_marker(marker) && marker == BramBesideBridge);
    using Topic = lines::TOPICS;
    story_stub_set_choice((uint8_t)Topic::HELP, (uint8_t)Topic::CANCEL);
    use();
    CHECK(spoke(lines::gathering, lines::inn_open, lines::pond_open, lines::duel,
                lines::smith_offer, lines::east_help, lines::wait));
    story_stub_set_choice((uint8_t)Topic::STATUS, (uint8_t)Topic::LEAVE);
    use();
    CHECK(spoke(lines::gathering, lines::always, lines::none_yet, lines::wait));
    story_stub_set_choice((uint8_t)Topic::STAND, (uint8_t)Topic::LEAVE);
    use(false);
    CHECK(spoke(lines::gathering, lines::defend, lines::wait));
    CHECK(story_cutscene_due() == CUTSCENE_NONE);
    story_stub_set_choice((uint8_t)Topic::STAND);
    // The player can still cross to Nessa, then head south to get help.
    walk_to_tile(beside(BramPost, 0, -2));
    walk_to_tile(beside(BramPost, 0, 2));
    walk_to_tile(beside(BramBesideBridge, -1, 0));
    use();
    CHECK(game.get_flag(FLAG_FALLEN_REPORTED) && !game.get_flag(FLAG_COLD_IRON_REPORTED));
    potions = supply_count(game.supplies, SUPPLY_POTION);
    fight(CUTSCENE_CROSSING, &crossing::WAVE);
    CHECK(spoke(lines::rumble) && supply_count(game.supplies, SUPPLY_POTION) == potions);
    CHECK(game.get_flag(FLAG_WAVE_HELD) && !game.get_flag(FLAG_GIANT_DEFEATED));
    reload();
    use(false);
    CHECK(spoke(lines::east_open, lines::ready, lines::wait));
    CHECK(story_cutscene_due() == CUTSCENE_NONE);
    use();
    fight(CUTSCENE_GIANT, &crossing::GIANT);
    CHECK(!line_count);
    reload();
    CHECK(story_cutscene_due() == CUTSCENE_NONE);
    CHECK(game.get_flag(FLAG_GIANT_DEFEATED) && npc_location(NPC_BRAM) == BramBesideBridge);
    CHECK(quest_exploration_marker(marker) && marker == EddaBridge);
    walk_to_tile(beside(BramPost, 0, -2));
    CHECK(npc_find(NPC_EDDA));
    walk_to_tile(beside(EddaBridge, 0, 1));
    game_update(BTN_UP);
    use();
    CHECK(spoke(lines::notebook) && quest_status(quest) == QUEST_COMPLETED);
    frame();
    CHECK(last_completed == quest && last_experience == 75 && last_gold == 0);
    CHECK(npc_location(NPC_EDDA) == EddaTable && npc_location(NPC_ROOK) == RookCorner);
    reload();
    game.clear_flag(FLAG_WAVE_HELD);
    CHECK(!save_valid());

    // Each job changes only its own part of the defense, even at the pack limits.
    constexpr FLAG jobs[] = {FLAG_MINE_QUEST_REPORTED, FLAG_EXPLORER_REPORTED,
                             FLAG_COLD_IRON_REPORTED, enemy_defeated_flag_at(VOSS_DUEL_SPAWN),
                             FLAG_BRIDGE_BUILT};
    constexpr BattleEncounter const* waves[] = {&crossing::WAVE, &crossing::INN_COVERED,
                                                &crossing::POND_COVERED, &crossing::BOTH_COVERED};
    for(unsigned mask = 0; mask < 32; ++mask) {
        begin(DEBUG_START_CROSSING_WATCH);
        for(unsigned bit = 0; bit < 5; ++bit)
            if(!(mask & (1 << bit)))
                game.clear_flag(jobs[bit]);
        CHECK(crossing::WaveHooks::select_battle(nullptr) == waves[mask & 3]);
        CHECK(crossing::GiantHooks::select_battle(nullptr) ==
              (mask & 16 ? &crossing::EAST_COVERED : &crossing::GIANT));
        for(unsigned count : {0u, SUPPLY_LIMIT - 1u, unsigned(SUPPLY_LIMIT)}) {
            line_count = 0;
            auto& traveler = game.party.members[0];
            traveler.hp = traveler.ap = 0;
            game.supplies.quantity[SUPPLY_POTION] = game.supplies.quantity[SUPPLY_REVIVE] = count;
            crossing::wave_won();
            unsigned room = SUPPLY_LIMIT - count;
            CHECK(supply_count(game.supplies, SUPPLY_POTION) ==
                  count + (mask & 4 ? (room < 2 ? room : 2) : 0));
            CHECK(supply_count(game.supplies, SUPPLY_REVIVE) == count + ((mask & 4) && room));
            CHECK(traveler.hp == (mask & 8 ? party_max_hp(traveler) : 0));
            CHECK(traveler.ap == (mask & 8 ? party_max_ap(traveler) : 0));
        }
    }

    // Completing the report between fights must still bring the east watch.
    begin(DEBUG_START_CROSSING_WATCH);
    withhold_bridge_report();
    story_stub_set_choice((uint8_t)Topic::STAND);
    use();
    fight(CUTSCENE_CROSSING, &crossing::BOTH_COVERED);
    reload();
    press_from(beside(TamsinWest, 0, -1), SOUTH);
    CHECK(game.get_flag(FLAG_BRIDGE_BUILT));
    reload();
    stand(beside(BramBesideBridge, -1, 0), EAST);
    use();
    fight(CUTSCENE_GIANT, &crossing::EAST_COVERED);

    begin(DEBUG_START_CROSSING_WATCH);
    potions = supply_count(game.supplies, SUPPLY_POTION);
    unsigned revives = supply_count(game.supplies, SUPPLY_REVIVE);
    game.clear_flag(FLAG_EXPLORER_REPORTED);
    CHECK(crossing::WaveHooks::select_battle(nullptr) == &crossing::INN_COVERED);
    game.set_flag(FLAG_EXPLORER_REPORTED);
    game.clear_flag(FLAG_MINE_QUEST_REPORTED);
    CHECK(crossing::WaveHooks::select_battle(nullptr) == &crossing::POND_COVERED);
    game.set_flag(FLAG_MINE_QUEST_REPORTED);
    game.party.members[0].hp = 1;
    story_stub_set_choice((uint8_t)Topic::STATUS, (uint8_t)Topic::CANCEL);
    use();
    CHECK(spoke(lines::gathering, lines::always, lines::both_held, lines::both_supplied,
                lines::wait));
    story_stub_set_choice((uint8_t)Topic::STAND);
    use();
    CHECK(spoke(lines::gathering, lines::defend));
    fight(CUTSCENE_CROSSING, &crossing::BOTH_COVERED);
    CHECK(spoke(lines::rumble, lines::supplies, lines::aid));
    CHECK(supply_count(game.supplies, SUPPLY_POTION) == potions + 2);
    CHECK(supply_count(game.supplies, SUPPLY_REVIVE) == revives + 1);
    CHECK(game.party.members[0].hp == party_max_hp(game.party.members[0]));
    use();
    CHECK(spoke(lines::east_guarded, lines::ready));
    fight(CUTSCENE_GIANT, &crossing::EAST_COVERED);
    CHECK(!line_count);

    begin(DEBUG_START_CROSSING_WATCH);
    story_stub_reset(BATTLE_DEFEAT);
    story_stub_set_choice((uint8_t)Topic::STAND);
    potions = supply_count(game.supplies, SUPPLY_POTION);
    revives = supply_count(game.supplies, SUPPLY_REVIVE);
    use();
    CHECK(play_due_scene() == CUTSCENE_CROSSING && encounter_run() == PLAY_GAME_OVER);
    CHECK(!game.get_flag(FLAG_WAVE_HELD) && supply_count(game.supplies, SUPPLY_POTION) == potions &&
          supply_count(game.supplies, SUPPLY_REVIVE) == revives);

    begin(DEBUG_START_CROSSING_GIANT_ALONE);
    story_stub_reset(BATTLE_DEFEAT);
    use();
    CHECK(play_due_scene() == CUTSCENE_GIANT && encounter_run() == PLAY_GAME_OVER);
    CHECK(!game.get_flag(FLAG_GIANT_DEFEATED));
    begin(DEBUG_START_CROSSING_EDDA);
    use();
    CHECK(quest_status(quest) == QUEST_COMPLETED);
}

static void malrecs_madness() {
    static_assert(area_zone(AREA_VENLOR) == ZONE_DREAD);
    static_assert(area_zone(AREA_RITUAL) == ZONE_DREAD);
    using namespace positions;
    namespace lines = dialog::madness;
    constexpr QUEST_ID quest = QUEST_MADNESS;
    auto begin = [](DEBUG_START_POINT point) {
        story_stub_reset(BATTLE_VICTORY);
        debug_start_alone(point);
        update_visible_world(0, false);
        CHECK(player_terrain_clear(game.player.x, game.player.y));
        CHECK(quest_selected() == QUEST_MADNESS && quest_saved_state_valid());
        CHECK(story_cutscene_due() == CUTSCENE_NONE);
        line_count = 0;
    };
    auto use = [](bool yes = true) {
        answer_yes = yes;
        line_count = 0;
        game_update(0, BTN_A);
        take_notices();
    };
    for(int i = DEBUG_START_VENLOR_DOOR; i <= DEBUG_START_PIE; ++i)
        begin((DEBUG_START_POINT)i);

    TilePos marker;
    for(auto point : {DEBUG_START_DRAGON, DEBUG_START_DRAGON_SOLO, DEBUG_START_DRAGON_ENRAGED,
                      DEBUG_START_DRAGON_BREATH}) {
        begin(point);
        CHECK(game.party.count == (point == DEBUG_START_DRAGON_SOLO ? 1 : 3));
        CHECK(game.get_flag(FLAG_MALREC_BEATEN) && !game.get_flag(FLAG_DRAGON_BEATEN));
        CHECK(quest_exploration_marker(marker) && marker == RitualCircle);
        CHECK(npc_find(NPC_HOODED_FIGURE) && npc_location(NPC_HOODED_FIGURE) == marker);
        use();
        CHECK(story_cutscene_due() == CUTSCENE_MADNESS);
    }
    debug_start_alone(DEBUG_START_CROSSING_EDDA);
    update_visible_world(0, false);
    CHECK(quest_status(quest) == QUEST_NOT_STARTED);
    use();
    CHECK(quest_selected() == quest && last_started == quest);
    CHECK(quest_exploration_marker(marker) && marker == VenlorDoor);
    reload();
    press_from(beside(VenlorDoor, 0, 1), NORTH);
    CHECK(game.area == AREA_VENLOR && game.get_flag(FLAG_VENLOR_OPEN));
    CHECK(quest_exploration_marker(marker) && marker == SouthIdol);
    CHECK(cached_tile(HallGate) != DUNGEON_TILE_ARCHWAY);
    for(TilePos idol : {SouthIdol, WestIdol, EastIdol}) {
        stand(beside(idol, 0, 1), NORTH);
        for(int press = 0; press < 3; ++press)
            use();
    }
    frame();
    CHECK(madness::open() && quest_saved_state_valid());
    CHECK(cached_tile(HallGate) == DUNGEON_TILE_ARCHWAY);
    CHECK(quest_exploration_marker(marker) && marker == BanquetRats);
    fight_beside(beside(BanquetRats, 0, 1), &madness::RATS);
    CHECK(game.get_flag(FLAG_BANQUET_CLEAR));
    auto aisle = beside(VenlorDrawing, 0, 1);
    press_from(aisle, NORTH);
    CHECK(said(0, NPC_NONE, lines::drawing()));
    CHECK(line_count == (party_contains(NPC_MATTHIAS) ? 4u : 1u));
    press_from(aisle, SOUTH);
    CHECK(line_count == 1 && said(0, NPC_NONE, "The Life"));
    press_from(beside(LifeOfMalrec, 0, 1), NORTH);
    CHECK(line_count == 1 && said(0, NPC_NONE, "The Life"));
    unsigned gold = game.gold;
    press_from(beside(RoyalChest, 0, 1), NORTH);
    CHECK(spoke(lines::treasure) && game.gold == gold + 1);
    use();
    CHECK(game.gold == gold + 1);
    fight_beside(beside(LooseMonsters, 0, 1), &madness::LOOSE);
    CHECK(game.get_flag(FLAG_CELLS_CLEAR));
    stand(beside(RitualDoor, 0, 1), NORTH);
    walk_out(BTN_UP);
    CHECK(game.area == AREA_RITUAL && scene_allows_saving());
    CHECK(quest_exploration_marker(marker) && marker == RitualCircle);
    walk_to_tile(beside(RitualCircle, 0, 1));
    game.set_flag(enemy_defeated_flag_at(CAMP_RATS_SPAWN));
    game.practice_timer = PRACTICE_DELAY_FRAMES;
    for(auto battle : {&madness::FIRST, &madness::SECOND, &madness::WIZARD, &madness::DRAGON}) {
        CHECK(npc_find(NPC_HOODED_FIGURE));
        CHECK(game.practice_timer ==
              (game.get_flag(FLAG_MALREC_BEATEN) ? 0 : PRACTICE_DELAY_FRAMES));
        use();
        CHECK(play_due_scene() == CUTSCENE_MADNESS);
        update_visible_world(0, false);
        unsigned events = story_stub_count();
        CHECK(encounter_run() == PLAY_CONTINUE && story_stub_event(events).encounter == battle);
        CHECK(story_cutscene_due() == CUTSCENE_NONE);
        frame();
        reload();
    }
    CHECK(!game.practice_timer && game.get_flag(enemy_defeated_flag_at(CAMP_RATS_SPAWN)));
    CHECK(game.get_flag(FLAG_DRAGON_BEATEN) && !game.get_flag(FLAG_CIRCLE_BROKEN));
    CHECK(!npc_find(NPC_HOODED_FIGURE));
    story_stub_set_choice(1);
    use();
    CHECK(spoke(lines::quiet, lines::sentence, lines::prison));
    CHECK(game.get_flag(FLAG_CIRCLE_BROKEN) && npc_location(NPC_HOODED_FIGURE) == MalrecCell);
    reload();
    CHECK(cached_tile(RitualCircle) == DUNGEON_TILE_FLOOR_CRACKED);
    CHECK(quest_exploration_marker(marker) && marker == RitualExit);
    walk_to_tile(beside(RitualExit, 0, -1));
    walk_out(BTN_DOWN);
    CHECK(quest_exploration_marker(marker) && marker == VenlorExit);
    stand(VenlorSpawn);
    walk_out(BTN_DOWN);
    CHECK(game.area == AREA_OUTDOOR && quest_exploration_marker(marker) && marker == AldenDoor);
    press_from(beside(MalrecBars, 0, 1), NORTH);
    CHECK(npc_find(NPC_HOODED_FIGURE));
    CHECK(spoke(lines::complaint));
    press_from(beside(ElizaAtAlden, -1, 0), EAST);
    frame();
    CHECK(quest_status(quest) == QUEST_COMPLETED);
    reload();
    // After the pie, Malrec's rat is the news instead.
    press_from(beside(MalrecBars, 0, 1), NORTH);
    CHECK(spoke(dialog::wizards_familiar::warning));

    begin(DEBUG_START_CIRCLE);
    story_stub_set_choice(0);
    use();
    CHECK(spoke(lines::quiet, lines::sentence, lines::abbey));
    CHECK(npc_location(NPC_HOODED_FIGURE) == MalrecAbbey);
    press_from(beside(MalrecAbbey, -1, 0), EAST);
    CHECK(spoke(lines::chores));
    reload();
    press_from(beside(ElizaAtAlden, -1, 0), EAST);
    CHECK(began_with(lines::pie) && quest_status(quest) == QUEST_COMPLETED);
    frame();
    CHECK(last_completed == quest && last_experience == 100);
    reload();
    use();
    CHECK(spoke(lines::after));
    stand(beside(GilbertTable, 1, 0), WEST);
    talk(NPC_GILBERT);
    CHECK(spoke(dialog::abbey::gilbert));

    // Return to the same shelf after the ending, with and without Matthias.
    CHECK(game.party.members[2].id == NPC_MATTHIAS && party_dismiss(2));
    reload();
    press_from(aisle, NORTH);
    CHECK(line_count == 1 && said(0, NPC_NONE, lines::drawing()));
    stand(beside(MatthiasPews, 1, 0), WEST);
    answer_yes = true;
    talk(NPC_MATTHIAS);
    CHECK(party_contains(NPC_MATTHIAS));
    press_from(aisle, NORTH);
    CHECK(line_count == 4 && said(0, NPC_NONE, lines::drawing()));
    CHECK(quest_status(quest) == QUEST_COMPLETED && save_valid());
    game.clear_flag(FLAG_MALREC_BEATEN);
    CHECK(!save_valid());
}

// Every piece of equipment in one game. The world is the one that the giant's fall leaves, the
// veteran party stripped of what the debug start gave it, and every quest is brought to the point
// where its giver has the thanks: the quests that the story had already told are left told, the
// others stand at the report. Then the traveler goes round the world once and takes each piece
// where it is, by the means that a player has (a look at a chest or a find, a word with a giver, a
// yes to a price), and the sixty-four are owned, each taken exactly where it was expected and no
// other way. The pieces from ITEM_LATE_FIRST are not placed in the world yet, so nothing may give
// one. The gold is what the story and the reports pay, and no battle's. `join` is the
// traveler's answer to every offer of a place in the party and to every price along the way; the
// prices are asked again at the end with a yes, so a refusal on the way costs nothing.
static uint64_t owned_pieces() {
    static_assert(ITEM_LATE_FIRST == 64);
    for(unsigned i = ITEM_LATE_FIRST; i < ITEM_DEFINED_COUNT; ++i)
        CHECK(!equipment_owned((ITEM_ID)i));
    uint64_t pieces = 0;
    for(unsigned i = 0; i < ITEM_LATE_FIRST; ++i)
        if(equipment_owned((ITEM_ID)i))
            pieces |= 1ull << i;
    return pieces;
}

// The six pieces that a seller asks gold for. A yes to a price along the way may buy one early, so
// the steps do not count them; the last pass asks for each that is left.
static constexpr uint64_t PRICED_PIECES = 1ull << ITEM_SOFT_BANDAGES | 1ull << ITEM_IRON_MAIL |
                                          1ull << ITEM_TRAVELERS_BOOTS | 1ull << ITEM_THORNMAIL |
                                          1ull << ITEM_VITAL_PENDANT | 1ull << ITEM_CLEAVER_AXE;

// Runs one way of taking pieces and checks that exactly these were new afterward.
template <class Take> static void takes(std::initializer_list<ITEM_ID> items, Take take) {
    uint64_t expected = 0;
    for(ITEM_ID item : items)
        expected |= 1ull << item;
    uint64_t const before = owned_pieces();
    CHECK(!(before & expected) && !(expected & PRICED_PIECES));
    take();
    CHECK((owned_pieces() & ~PRICED_PIECES) == ((before | expected) & ~PRICED_PIECES));
}

static void all_pieces(bool join) {
    using namespace positions;
    story_stub_reset(BATTLE_VICTORY);
    game_new();
    debug_start(DEBUG_START_CROSSING_GIANT_ALONE);
    game.set_flag(FLAG_GIANT_DEFEATED);

    // Nothing is owned: the veteran party's gear goes back to where it came from.
    for(uint8_t member = 0; member < game.party.count; ++member)
        for(EQUIPMENT_SLOT slot : {SLOT_WEAPON, SLOT_ARMOR, SLOT_RELIC})
            equipment_unequip(member, slot);
    for(unsigned i = 0; i < ITEM_DEFINED_COUNT; ++i)
        game.clear_flag(equipment_flag((ITEM_ID)i));
    CHECK(owned_pieces() == 0 && game.party.count == 2);
    // Every chest of the dungeons is shut again, and the three older quests that pay a piece stand
    // at the report.
    for(FLAG flag :
        {FLAG_SUNKEN_CHEST_LOOTED, FLAG_INSCRIPTION_SHRINE_LOOTED, FLAG_LASER_VAULT_LOOTED,
         FLAG_RUNIC_CAVE_LOOTED, FLAG_CRYSTAL_CAVE_LOOTED, FLAG_MINE_GOBLIN_CHEST_LOOTED,
         FLAG_MINE_LIGHTS_OUT_LOOTED, FLAG_LIGHTS_OUT_CAVE_LOOTED, FLAG_SOUTH_ROAD_CHEST_LOOTED})
        game.clear_flag(flag);
    for(FLAG flag : {FLAG_MINE_QUEST_STARTED,
                     enemy_defeated_flag_at(MINE_SKELETON_SPAWN),
                     enemy_defeated_flag_at(MINE_GOBLIN_SPAWN),
                     enemy_defeated_flag_at(MINE_RATS_SPAWN),
                     FLAG_EXPLORER_STARTED,
                     FLAG_SUNKEN_BLOCKS_SOLVED,
                     FLAG_SUNKEN_LIGHT_SOLVED,
                     FLAG_EXPLORER_FREED,
                     FLAG_EXPLORER_THANKED,
                     FLAG_EXPLORER_REPORTED,
                     FLAG_COLD_IRON_STARTED,
                     FLAG_COLD_IRON_ORE,
                     FLAG_COLD_IRON_FORGED,
                     FLAG_CHAINS_STARTED,
                     FLAG_CHAINS_CLEAR,
                     FLAG_MIRROR_STARTED,
                     FLAG_MIRROR_SOLVED,
                     FLAG_MOON_STARTED,
                     FLAG_MOON_CLEAR,
                     FLAG_FORD_STARTED,
                     FLAG_FORD_CLEAR,
                     FLAG_BRIAR_STARTED,
                     FLAG_BRIAR_CLEAR,
                     FLAG_BELL_STARTED,
                     FLAG_BELL_CLEAR,
                     FLAG_KNIGHT_STARTED,
                     FLAG_KNIGHT_CLEAR,
                     FLAG_HOUR_STARTED,
                     FLAG_HOUR_CLEAR,
                     FLAG_SHIP_STARTED,
                     FLAG_SHIP_CLEAR})
        game.set_flag(flag);
    // The base's purse is what Eliza, Bram and the watchtower paid. Nothing that the main line pays
    // after them is counted.
    CHECK(game.gold == 80 && save_valid());
    update_visible_world(0, false);
    frame();
    line_count = 0;
    answer_yes = join;
    story_stub_reset(BATTLE_VICTORY);

    // The chests that the dungeons keep behind their puzzles.
    takes({ITEM_FIRSTSTRIKE_SWORD}, [] { look_at(SunkenChest); });
    takes({ITEM_HUNTERS_BLADE}, [] { look_at(SouthRoadChest); });
    takes({ITEM_STONEBREAKER}, [] { look_at(RunicCaveChest); });
    takes({ITEM_MUD_SLING}, [] { look_at(SouthernMineGoblinChest); });
    takes({ITEM_GUARD_VEST}, [] { look_at(SouthernMineLightsOutChest); });
    takes({ITEM_BARN_FORK}, [] { look_at(BarnCellarChest); });
    takes({ITEM_LEATHER_JERKIN}, [] { look_at(LightsOutCaveChest); });
    takes({ITEM_ASH_CLOAK}, [] { look_at(InscriptionShrineChest); });
    takes({ITEM_SCOUT_SANDALS}, [] { look_at(CrystalCaveChest); });
    takes({ITEM_MOON_SHARD}, [] { look_at(LaserVaultChest); });

    // The finds for a traveler who looks, which wait for nothing.
    takes({ITEM_NEEDLE_SPEAR}, [] { look_at(BarnToolRack); });
    takes({ITEM_CRACKED_SABER}, [] { look_at(CampPot); });
    takes({ITEM_OAK_SHIELD}, [] { look_at(HollowLogWest); });
    takes({ITEM_WALLGUARD_ARMOR}, [] { look_at(RuinNiche); });
    takes({ITEM_JAGGED_HALBERD}, [] { look_at(QuarryTools); });
    takes({ITEM_SLUICE_TALLY}, [] { look_at(LakeshoreChest); });
    takes({ITEM_LEAD_BOOTS}, [] { look_at(PlateauChest); });
    takes({ITEM_SIEGE_HAMMER}, [] { look_at(QuarryFarChest); });
    takes({ITEM_BRASS_KNUCKLE}, [] { look_at(WatchtowerLocker); });
    takes({ITEM_SPLIT_BUTTON}, [] { look_at(InnMendingBox); });
    takes({ITEM_THORN_PIKE}, [] { look_at(OrchardRoots); });
    takes({ITEM_WOODCUT_AXE}, [] { look_at(OrchardBlock); });
    takes({ITEM_HOPPER_VEST}, [] { look_at(OrchardRack); });
    takes({ITEM_RAM_HORN}, [] { look_at(MeadowGateHorn); });
    takes({ITEM_RIVER_CLOAK}, [] { look_at(RiverChest); });
    takes({ITEM_HARE_BOOTS}, [] { look_at(OakBoots); });
    takes({ITEM_FIELD_ROBE}, [] { look_at(WorkshopBench); });
    takes({ITEM_CRAG_BOW}, [] { look_at(LookoutChest); });
    takes({ITEM_HERMITS_COIN}, [] { look_at(FarChest); });
    // The cooks' word makes room at Gilbert's table, and the room is looked at without leaving.
    takes({ITEM_SHARED_CUP}, [] {
        stand(beside(RefectorySparePlace, 0, 1), NORTH);
        frame();
        talk(NPC_HUGH);
        look_here_at(RefectorySparePlace);
    });
    takes({ITEM_RAGE_AXE}, [] { look_at(ForemanCrate); });

    // The older quests: the foreman's wick and the smith's fang.
    uint16_t gold = game.gold;
    takes({ITEM_LANTERN_WICK}, [] { talk(NPC_BRENNA); });
    CHECK(game.get_flag(FLAG_MINE_QUEST_REPORTED) && game.gold == gold + 40);
    gold = game.gold;
    takes({ITEM_IRON_FANG}, [] { talk(NPC_ULF); });
    CHECK(game.get_flag(FLAG_COLD_IRON_REPORTED) && game.gold >= gold + 40 - IRON_MAIL_PRICE);

    // The quarry: Hale's apron, the belt on the hook, and the locker.
    takes({ITEM_RIVETED_APRON}, [] { talk(NPC_HALE); });
    takes({ITEM_TETHER_BELT}, [] { look_at(QuarryHoist); });
    takes({ITEM_WINCH_HOOK}, [] { look_at(MinerLocker); });

    // The mirror, the wagon, the inn and the carriers' hall.
    takes({ITEM_MOONWEAVE_ROBE}, [] { talk(NPC_PETRA); });
    takes({ITEM_PACK_TOTEM}, [] {
        talk(NPC_DUNN);
        talk(NPC_DUNN);
    });
    takes({ITEM_PATHFINDERS_KNIFE}, [] { talk(NPC_ISOLDE); });
    takes({ITEM_PADDED_SHAWL}, [] { talk(NPC_ISOLDE); });
    takes({ITEM_SURVIVORS_RIBBON}, [] { talk(NPC_FENN); });

    // The ford and the orchard.
    takes({ITEM_FERRY_BEAD}, [] { talk(NPC_HAMLIN); });
    takes({ITEM_REED_ARMOR}, [] { look_at(FordBenchLog); });
    takes({ITEM_WOLF_FANG}, [] { talk(NPC_LOWEN); });
    takes({ITEM_TESSAS_ROSETTE}, [] { talk(NPC_TESSA); });
    takes({ITEM_THORN_RING}, [] { look_at(OrchardHollow); });

    // The abbey: Cuthbert's thanks, the knight's token, the infirmary's blade, the garden's tooth.
    takes({}, [] { talk(NPC_CUTHBERT); });
    takes({ITEM_GRAVE_TOKEN}, [] { look_at(OldestGrave); });
    takes({ITEM_MERCY_BLADE}, [] { talk(NPC_WILFRID); });
    takes({ITEM_SIPHON_TOOTH}, [] { bell_garden_won(); });

    // The gatehouse: the armor's rapier, Maud's crest, and the three finds the guard leaves.
    takes({ITEM_DUELISTS_RAPIER}, [] { look_at(ArmorStand); });
    takes({ITEM_GUARDIAN_CREST}, [] { talk(NPC_MAUD); });
    takes({ITEM_VANGUARD_LANCE}, [] { look_at(ArmoryRack); });
    takes({ITEM_TURNSHOE}, [] { look_at(ArmoryCrate); });
    takes({ITEM_SPARRING_MACE}, [] { look_at(GateYardRack); });

    // The clockmaker: Corin's pendant and the glass on his bench. The bakery's oven is lit.
    takes({ITEM_DAWN_PENDANT}, [] { talk(NPC_CORIN); });
    takes({ITEM_BALANCED_HOURGLASS}, [] { look_at(CorinBench); });

    // The headland: Pell's thanks, the compass, and the stove.
    takes({}, [] { talk(NPC_PELL); });
    takes({ITEM_LUNAR_DIAL}, [] { look_at(ShipCompass); });
    takes({ITEM_HEARTH_EMBER}, [] { look_at(HutStove); });

    // Every quest is told, whoever came along.
    for(QUEST_ID quest :
        {QUEST_CLEAR_THE_MINE, QUEST_COLD_IRON, QUEST_CHAINS_BELOW, QUEST_HUNGRY_MIRROR,
         QUEST_MOON_HUNT, QUEST_SERPENT_FORD, QUEST_BRIAR_QUEEN, QUEST_BELL_DEAD,
         QUEST_BLACK_KNIGHT, QUEST_STOLEN_HOUR, QUEST_GHOST_SHIP})
        CHECK(quest_status(quest) == QUEST_COMPLETED);
    CHECK(game.party.count == (join ? PARTY_CAPACITY : 2));

    // The six pieces that cost gold come last, each from the one who sells it, and the purse that
    // the reports and the chests have paid covers them. A seller whose price was refused or was
    // beyond the purse on the way asks again.
    struct Sale {
        NPC_ID seller;
        ITEM_ID item;
        uint8_t price;
    };

    answer_yes = true;
    unsigned wanted = 0;
    for(Sale const& sale : {Sale{NPC_MAREN, ITEM_SOFT_BANDAGES, BANDAGES_PRICE},
                            Sale{NPC_ULF, ITEM_IRON_MAIL, IRON_MAIL_PRICE},
                            Sale{NPC_DUNN, ITEM_TRAVELERS_BOOTS, BOOTS_PRICE},
                            Sale{NPC_TESSA, ITEM_THORNMAIL, THORNMAIL_PRICE},
                            Sale{NPC_ALYS, ITEM_VITAL_PENDANT, PENDANT_PRICE},
                            Sale{NPC_HESPER, ITEM_CLEAVER_AXE, 36}}) {
        wanted += sale.price;
        if(!equipment_owned(sale.item)) {
            unsigned const purse = game.gold;
            talk(sale.seller);
            CHECK(equipment_owned(sale.item) && game.gold == purse - sale.price);
        }
    }
    CHECK(wanted == 264);
    CHECK(owned_pieces() == ~0ull);

    // Everything that was taken is kept by a save, and the quests are all told, whoever came along.
    stand(beside(ElizaAtAlden, -1, 0), EAST);
    frame();
    CHECK(save_valid());
    reload();
    CHECK(owned_pieces() == ~0ull);
}

int main() {
    story_stub_set_panel_hook(show_panels);
    object_blocks_player();
    objects_stand_apart(std::make_index_sequence<NPC_ID_LIMIT - 1>{});
    way_home();
    giant_rat();
    boulders();
    houses();
    ways_out();
    own_marker();
    markers_lead_indoors();
    bram();
    trouble_close_to_home();
    missing_watchman();
    companions();
    companion_records();
    stone_guardian();
    wilderness_encounters();
    wilderness();
    practice_debug_start();
    malrec_ends_practice();
    lights_out_cave();
    laser_vault();
    residents();
    brothers_indoors();
    shop();
    inn();
    stonehaven_inn();
    free_beds();
    roadside_discoveries();
    inscription_shrine();
    barn_cellar();
    southern_mine();
    cold_iron();
    stonehaven_trades();
    chains_below();
    shared_cup();
    hungry_mirror();
    moon_hunt();
    moon_hunt_blanket();
    isolde_travels();
    serpent_of_the_ford();
    briar_queen();
    bell_of_the_dead();
    bell_afterwards();
    story_only_run();
    after_the_pie();
    soft_bandages();
    drink_samples();
    drink_shops();
    equipment_finds();
    reader_of_marks();
    rubbings();
    veteran();
    saving_areas();
    debug_starts();
    quest_debug_starts();
    rat_debug_starts();
    beneath_stonehaven();
    fifth_seal();
    hollow_mountain();
    last_crossing();
    malrecs_madness();
    guardian_debug_starts();
    mine_debug_start();
    veteran_party_starts();
    midway_starts();
    midway_armory_start();
    seal_projections();
    item_trial_starts();
    black_knight();
    stolen_hour();
    ghost_ship();
    vanishing_act();
    unbeatable();
    backward_burglar();
    wizards_familiar();
    homecoming();
    all_pieces(true);
    all_pieces(false);
    signs();
    faced_tile_first();
    printf("PASS story: %u checks\n", checks);
}
