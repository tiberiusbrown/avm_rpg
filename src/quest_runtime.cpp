#include "quest.h"
#include "quest_dispatch.h"
#include "runtime_workspace.h"

// The catalog is included once, here. Engine code reaches quests only through quest.h.
#ifndef RPG_QUEST_REGISTRY_HEADER
#define RPG_QUEST_REGISTRY_HEADER "quest_registry.h"
#endif
#include RPG_QUEST_REGISTRY_HEADER
// Every area's way out, for the arrow. ExitTable fails to build without one of them.
#include "logic/area_archive_vault.h"
#include "logic/area_barn_cellar.h"
#include "logic/area_crag_cave.h"
#include "logic/area_crystal_cave.h"
#include "logic/area_granary_vault.h"
#include "logic/area_hall_of_cabinets.h"
#include "logic/area_hollow_mountain.h"
#include "logic/area_inscription_shrine.h"
#include "logic/area_lake_store.h"
#include "logic/area_laser_vault.h"
#include "logic/area_malrec_cellar.h"
#include "logic/area_mill_cellar.h"
#include "logic/area_mirror_room.h"
#include "logic/area_old_fold.h"
#include "logic/area_quarry_store.h"
#include "logic/area_runic_cave.h"
#include "logic/area_seal_chamber.h"
#include "logic/area_southern_mine.h"
#include "logic/area_strand_cave.h"
#include "logic/area_sunken_hall.h"
#include "logic/area_tarn_cave.h"
#include "logic/area_tor_cave.h"
#include "logic/area_undercroft.h"
#include "logic/area_venlor.h"
#include "logic/area_village.h"
#include "logic/area_village_caves.h"
#include <string.h>

#ifndef RPG_AVM
unsigned quest_evaluations;
#endif

static_assert(AllQuests::valid, "invalid quest catalog");

namespace {

// Settle passes per frame. A quest whose evaluation keeps notifying itself stays pending across
// frames, so a cycle cannot stall the frame and no notification is dropped.
constexpr uint8_t SETTLE_PASSES = 4;

using StatusFn = QUEST_STATUS (*)();
using TextFn = char const PROGMEM* (*)();
using MarkerFn = bool (*)(uint8_t, TilePos&);
using BoolFn = bool (*)();
using VoidFn = void (*)();
using TalkFn = void (*)();

template <QUEST_ID ID> bool active_marker(uint8_t area, TilePos& out) {
    return QuestOps<ID>::status() == QUEST_ACTIVE && QuestOps<ID>::marker(area, out);
}

// One table per operation, indexed by QUEST_ID. Entry 0 is QUEST_NONE, which has no quest.
template <typename SEQUENCE> struct QuestTables;

template <std::size_t... I> struct QuestTables<std::index_sequence<I...>> {
    static constexpr StatusFn PROGMEM status[] = {nullptr, &QuestOps<(QUEST_ID)(I + 1)>::status...};
    static constexpr TextFn PROGMEM title[] = {nullptr, &QuestOps<(QUEST_ID)(I + 1)>::title...};
    static constexpr TextFn PROGMEM summary[] = {nullptr, &QuestOps<(QUEST_ID)(I + 1)>::summary...};
    static constexpr TextFn PROGMEM objective[] = {nullptr,
                                                   &QuestOps<(QUEST_ID)(I + 1)>::objective...};
    static constexpr MarkerFn PROGMEM marker[] = {nullptr, &active_marker<(QUEST_ID)(I + 1)>...};
    static constexpr BoolFn PROGMEM start[] = {nullptr, &QuestOps<(QUEST_ID)(I + 1)>::start...};
    static constexpr BoolFn PROGMEM consistent[] = {nullptr,
                                                    &QuestOps<(QUEST_ID)(I + 1)>::consistent...};
    static constexpr VoidFn PROGMEM evaluate[] = {nullptr, &QuestOps<(QUEST_ID)(I + 1)>::evaluate...};
};

using Tables = QuestTables<std::make_index_sequence<QUEST_ID_LIMIT - 1>>;

// For each flag, the quests whose FlagChanged subscriptions name it. A flag that no quest watches
// has an all-zero row, so its notification touches nothing.
struct FlagWatchTable {
    uint8_t bits[FLAG_COUNT][QUEST_BYTES];
};

template <QUEST_ID ID> constexpr void mark_flag_watchers(FlagWatchTable& table) {
    for(uint16_t flag = 0; flag < FLAG_COUNT; ++flag)
        if(WatchOf<ID>::watches_flag((FLAG)flag))
            table.bits[flag][ID / 8] = (uint8_t)(table.bits[flag][ID / 8] | (1u << (ID % 8)));
}

template <std::size_t... I> constexpr FlagWatchTable make_flag_watch_table(std::index_sequence<I...>) {
    FlagWatchTable table{};
    (mark_flag_watchers<(QUEST_ID)(I + 1)>(table), ...);
    return table;
}

constexpr FlagWatchTable PROGMEM FLAG_WATCHERS =
    make_flag_watch_table(std::make_index_sequence<QUEST_ID_LIMIT - 1>{});

// The quests that any flag notifies: what every flag changing at once would leave pending. It lets
// a scene or a battle that overwrote the quest workspace ask for everything again in one pass over
// the quests, not one pass over the flags for each, which grows with every flag that is added.
struct WatchedQuests {
    uint8_t bits[QUEST_BYTES];
};

constexpr WatchedQuests make_watched_quests() {
    WatchedQuests watched{};
    for(uint16_t flag = 0; flag < FLAG_COUNT; ++flag)
        for(uint8_t i = 0; i < QUEST_BYTES; ++i)
            watched.bits[i] = (uint8_t)(watched.bits[i] | FLAG_WATCHERS.bits[flag][i]);
    return watched;
}

constexpr WatchedQuests PROGMEM WATCHED_QUESTS = make_watched_quests();

// A conversation calls only the quests whose Watch names that NPC. Each NPC's delivery is a fixed
// sequence of direct calls, so an event never scans the catalog for subscribers at run time.
template <NPC_ID NPC, QUEST_ID ID> void deliver_talk_to() {
    if constexpr(watches_npc<WatchOf<ID>, NPC>)
        Quest<ID>::on(NpcTalked<NPC>{});
}

template <NPC_ID NPC, std::size_t... I> void deliver_talk_all(std::index_sequence<I...>) {
    (deliver_talk_to<NPC, (QUEST_ID)(I + 1)>(), ...);
}

template <NPC_ID NPC> void deliver_talk() {
    deliver_talk_all<NPC>(std::make_index_sequence<QUEST_ID_LIMIT - 1>{});
}

template <typename SEQUENCE> struct TalkTable;

template <std::size_t... N> struct TalkTable<std::index_sequence<N...>> {
    static constexpr TalkFn PROGMEM entries[] = {nullptr, &deliver_talk<(NPC_ID)(N + 1)>...};
};

using Talks = TalkTable<std::make_index_sequence<NPC_ID_LIMIT - 1>>;

bool valid_quest(QUEST_ID id) {
    return id > QUEST_NONE && id < QUEST_ID_LIMIT;
}

bool valid_npc(NPC_ID id) {
    return id > NPC_NONE && id < NPC_ID_LIMIT;
}

bool pending_any() {
    for(uint8_t i = 0; i < QUEST_BYTES; ++i)
        if(quest_workspace.pending[i])
            return true;
    return false;
}

// A panel only informs: with the queue full, an update goes unannounced.
void queue_notice(QuestNotice const& notice) {
    if(quest_workspace.notice_count < QUEST_NOTICE_CAPACITY)
        quest_workspace.notices[quest_workspace.notice_count++] = notice;
}

// A tracked quest that is no longer active, such as one that just completed, stops being tracked.
void validate_selection() {
    if(game.selected_quest != QUEST_NONE && quest_status(game.selected_quest) != QUEST_ACTIVE)
        game.selected_quest = QUEST_NONE;
}

// A shared area's regions identify which exit serves each interior.
struct Room {
    TileRegion floor;
    TilePos way_out;
};

// Each area has one exit, a range of regional exits, or neither.
template <auto const&... LINKS> struct ExitTable {
    static constexpr unsigned COUNT = [] {
        unsigned count = 0;
        auto add = [&](auto const& links) {
            for(auto const& link : links)
                count += link.rooms.origin.area != 0;
        };
        (add(LINKS), ...);
        return count;
    }();
    static_assert(COUNT <= UINT8_MAX, "byte room numbers");

    struct Table {
        // Area number A holds the rooms from first[A] up to first[A + 1].
        uint8_t first[NUM_AREAS + 2];
        Room rooms[COUNT];
        TilePos area_exit[NUM_AREAS + 1];
    };

    template <size_t... AREAS> static consteval Table build(std::index_sequence<AREAS...>) {
        Table t{{}, {}, {handler_impl::AREA_EXIT<AREAS>...}};
        uint8_t count = 0;
        for(unsigned area = 1; area <= NUM_AREAS; ++area) {
            t.first[area] = count;
            auto add = [&](auto const& links) {
                for(auto const& link : links)
                    if(link.rooms.origin.area == area)
                        t.rooms[count++] = {link.rooms, link.exit};
            };
            (add(LINKS), ...);
        }
        t.first[NUM_AREAS + 1] = count;
        return t;
    }

    static constexpr Table PROGMEM table = build(std::make_index_sequence<NUM_AREAS + 1>{});
    static_assert(table.first[NUM_AREAS + 1] == COUNT, "a link's rooms lie outside every area");

    static_assert([] {
        for(unsigned area = 1; area <= NUM_AREAS; ++area) {
            uint8_t const exit_area = table.area_exit[area].area;
            if(exit_area && (exit_area != area || table.first[area] != table.first[area + 1]))
                return false;
        }
        return true;
    }(), "an area exit must be in its area and cannot share it with regional exits");
    // The arrow vanishes in an area that this table has no way out of. A new area either sets its
    // AREA_EXIT or has its rooms in HOUSE_LINKS or CAVE_LINKS, in a header that is included above.
    // The compiler prints the number of the area that is missing (generated/area_ids.h).
    static constexpr unsigned AREA_WITHOUT_EXIT = [] {
        for(unsigned area = 1; area <= NUM_AREAS; ++area)
            if(area != AREA_OUTDOOR && !table.area_exit[area].area &&
               table.first[area] == table.first[area + 1])
                return area;
        return 0u;
    }();
    // The arrow keeps the traveler's room, and takes an objective elsewhere to be behind another
    // exit.
    static_assert(
        [] {
            Table const t = build(std::make_index_sequence<NUM_AREAS + 1>{});
            for(unsigned i = 0; i < COUNT; ++i) {
                Room const& a = t.rooms[i];
                if(a.way_out.area != a.floor.origin.area || !a.floor.width || !a.floor.height)
                    return false;
                for(unsigned j = 0; j < i; ++j) {
                    TileRegion const &m = a.floor, &n = t.rooms[j].floor;
                    if(a.way_out == t.rooms[j].way_out ||
                       (m.origin.area == n.origin.area && m.origin.x < n.origin.x + n.width &&
                        n.origin.x < m.origin.x + m.width && m.origin.y < n.origin.y + n.height &&
                        n.origin.y < m.origin.y + m.height))
                        return false;
                }
            }
            return true;
        }(),
        "each room needs an exit of its own in its area, and rooms cannot overlap");
    static_assert(AREA_WITHOUT_EXIT == 0, "an indoor area has no way out in the exit table");
};

using Exits = ExitTable<handler_impl::HOUSE_LINKS, handler_impl::CAVE_LINKS>;
constexpr bool OUTDOOR_HAS_EXITS = Exits::table.area_exit[AREA_OUTDOOR].area ||
                                   Exits::table.first[AREA_OUTDOOR] !=
                                       Exits::table.first[AREA_OUTDOOR + 1];

// Finds the traveler's room and its way out. Out of line, so that a frame that is still in the room
// pays for none of it.
RPG_NOINLINE void find_room(QuestWorkspace& quests, TilePos tile) {
    quests.room_area = tile.area;
    quests.room_x = quests.room_y = quests.room_width = quests.room_height = 0;
    uint8_t const end = Exits::table.first[tile.area + 1];
    uint8_t i = Exits::table.first[tile.area];
    if(i == end) {
        TilePos exit;
        memcpy_P(&exit, &Exits::table.area_exit[tile.area], sizeof(exit));
        if(exit.area) {
            quests.room_width = quests.room_height = UINT8_MAX;
            quests.exit_x = exit.x;
            quests.exit_y = exit.y;
        }
        return;
    }
    for(; i < end; ++i) {
        Room room;
        memcpy_P(&room, &Exits::table.rooms[i], sizeof(room));
        if(room.floor.contains(tile)) {
            quests.room_x = room.floor.origin.x;
            quests.room_y = room.floor.origin.y;
            quests.room_width = room.floor.width;
            quests.room_height = room.floor.height;
            quests.exit_x = room.way_out.x;
            quests.exit_y = room.way_out.y;
            return;
        }
    }
}

} // namespace

// Keep table loads at these entry points so the guest linker can resolve their call targets.
RPG_NOINLINE QUEST_STATUS quest_status(QUEST_ID id) {
    return valid_quest(id) ? Tables::status[id]() : QUEST_NOT_STARTED;
}

static void announce_start(QUEST_ID id) {
    queue_notice({id, true, quest_objective(id), 0, 0});
}

void quest_announce_start(QUEST_ID id) {
    if(quest_status(id) == QUEST_ACTIVE)
        announce_start(id);
}

bool quest_start(QUEST_ID id) {
    // start() runs only for a not-started quest, so a second request changes nothing.
    if(!valid_quest(id) || Tables::status[id]() != QUEST_NOT_STARTED || !Tables::start[id]())
        return false;
    if(Tables::status[id]() != QUEST_ACTIVE)
        return false;
    announce_start(id);
    return true;
}

RPG_NOINLINE char const PROGMEM* quest_title(QUEST_ID id) {
    return valid_quest(id) ? Tables::title[id]() : F("");
}

RPG_NOINLINE char const PROGMEM* quest_summary(QUEST_ID id) {
    return valid_quest(id) ? Tables::summary[id]() : F("");
}

RPG_NOINLINE char const PROGMEM* quest_objective(QUEST_ID id) {
    return valid_quest(id) ? Tables::objective[id]() : nullptr;
}

bool quest_marker(QUEST_ID id, uint8_t area, TilePos& out) {
    if(!valid_quest(id) || !Tables::marker[id](area, out))
        return false;
    // A marker must name the requested area and lie inside it, whatever the quest computed. The
    // game holds the size of the player's area, which the exploration arrow asks about each frame.
    MapDimensions size = game.dimensions;
    if(area != game.area) {
        Area const PROGMEM* a = world_area(area);
        if(!a)
            return false;
        size = {a->width, a->height};
    }
    return out.area == area && out.x < size.width_tiles && out.y < size.height_tiles;
}

QUEST_ID quest_selected() {
    return game.selected_quest;
}

bool quest_select(QUEST_ID id) {
    if(!valid_quest(id) || quest_status(id) != QUEST_ACTIVE)
        return false;
    game.selected_quest = id;
    game.custom_marker = 0;
    return true;
}

void quest_deselect() {
    game.selected_quest = QUEST_NONE;
}

static_assert((uint32_t)OUTDOOR_WIDTH * OUTDOOR_HEIGHT < UINT16_MAX,
              "the player's marker holds a tile index in 16 bits");

void place_custom_marker(uint8_t x, uint8_t y) {
    game.custom_marker = (uint16_t)((uint16_t)y * OUTDOOR_WIDTH + x + 1);
    game.selected_quest = QUEST_NONE;
}

void remove_custom_marker() {
    game.custom_marker = 0;
}

bool quest_map_marker(uint8_t area, TilePos& out) {
    if(!game.custom_marker)
        return quest_marker(game.selected_quest, area, out);
    if(area != AREA_OUTDOOR)
        return false;
    uint16_t const tile = game.custom_marker - 1;
    out = {AREA_OUTDOOR, (uint8_t)(tile % OUTDOOR_WIDTH), (uint8_t)(tile / OUTDOOR_WIDTH)};
    return true;
}

bool quest_exploration_marker(TilePos& out) {
    if(game.selected_quest == QUEST_NONE && !game.custom_marker)
        return false;

    uint8_t const area = game.area;
    bool const local = quest_map_marker(area, out);
    if(!OUTDOOR_HAS_EXITS && area == AREA_OUTDOOR)
        return local;

    if(!area || area > NUM_AREAS)
        return local;
    QuestWorkspace& quests = quest_workspace;
    TilePos const player{area, (uint8_t)((game.player.x + FOOT_CENTER_X) >> TILE_SHIFT),
                         (uint8_t)((game.player.y + FOOT_CENTER_Y) >> TILE_SHIFT)};
    if(area != quests.room_area || !quests.in_room(player.x, player.y))
        find_room(quests, player);
    // Without a room there is no way out to show, and in the objective's room no need of it.
    if(!quests.room_width || (local && quests.in_room(out.x, out.y)))
        return local;
    if(!local && !quest_map_marker(AREA_OUTDOOR, out))
        return false;
    out = {area, quests.exit_x, quests.exit_y};
    return true;
}

bool quest_listed(QUEST_ID id) {
    return valid_quest(id) && quest_status(id) != QUEST_NOT_STARTED;
}

RPG_NOINLINE bool QuestJournal::Build::step(QuestJournal& journal) {
    constexpr uint8_t BATCH = 40;
    static_assert(QUEST_NOT_STARTED == 0 && QUEST_ACTIVE == 1 &&
                  QUEST_COMPLETED == 2 && QUEST_FAILED == 3);
    if(scanned == 0)
        journal = {};

    for(uint8_t left = BATCH; left && scanned < QUEST_ID_LIMIT - 1; --left, ++scanned) {
        QUEST_STATUS state = quest_status((QUEST_ID)(scanned + 1));
        if(state == QUEST_NOT_STARTED)
            continue;
        uint8_t bit = (uint8_t)(1u << (scanned & 7));
        if(state & 1)
            journal.low[scanned >> 3] |= bit;
        if(state & 2)
            journal.high[scanned >> 3] |= bit;
        ++journal.counts[state];
        ++journal.count;
    }
    return scanned == QUEST_ID_LIMIT - 1;
}

QUEST_STATUS QuestJournal::status(QUEST_ID id) const {
    if(!valid_quest(id))
        return QUEST_NOT_STARTED;
    uint8_t index = id - 1;
    uint8_t bit = (uint8_t)(1u << (index & 7));
    return (QUEST_STATUS)((bool)(low[index >> 3] & bit) | ((bool)(high[index >> 3] & bit) << 1));
}

uint8_t QuestJournal::group_bits(uint8_t group, uint8_t byte) const {
    uint8_t lo = low[byte], hi = high[byte];
    switch(group) {
        case QUEST_ACTIVE:
            return lo & ~hi;
        case QUEST_COMPLETED:
            return hi & ~lo;
        default:
            return lo & hi;
    }
}

static uint8_t count_bits(uint8_t bits) {
    bits -= (bits >> 1) & 0x55;
    bits = (bits & 0x33) + ((bits >> 2) & 0x33);
    return (bits + (bits >> 4)) & 0x0f;
}

RPG_NOINLINE void QuestJournal::rows(uint8_t first, QUEST_ID* output, uint8_t capacity) const {
    QUEST_ID tracked = quest_selected();
    bool has_tracked = status(tracked) == QUEST_ACTIVE;
    if(has_tracked && capacity) {
        if(first) {
            --first;
        } else {
            *output++ = tracked;
            --capacity;
        }
    }
    uint8_t tracked_index = (uint8_t)(tracked - 1);
    for(uint8_t group = QUEST_ACTIVE; capacity && group <= QUEST_FAILED; ++group) {
        bool omit_tracked = has_tracked && group == QUEST_ACTIVE;
        uint8_t group_count = counts[group] - omit_tracked;
        if(first >= group_count) {
            first -= group_count;
            continue;
        }

        for(uint8_t byte = STATUS_BYTES; capacity && byte;) {
            --byte;
            uint8_t bits = group_bits(group, byte);
            if(omit_tracked && byte == tracked_index >> 3)
                bits &= (uint8_t)~(1u << (tracked_index & 7));
            if(!bits)
                continue;
            if(first) {
                uint8_t matches = count_bits(bits);
                if(first >= matches) {
                    first -= matches;
                    continue;
                }
            }
            uint8_t index = byte * 8 + 7;
            for(uint8_t bit = 0x80; capacity && bit; bit >>= 1, --index) {
                if(!(bits & bit))
                    continue;
                if(first) {
                    --first;
                } else {
                    *output++ = (QUEST_ID)(index + 1);
                    --capacity;
                }
            }
        }
    }
    while(capacity) {
        *output++ = QUEST_NONE;
        --capacity;
    }
}

uint8_t QuestJournal::active_row(QUEST_ID id) const {
    uint8_t index = id - 1;
    uint8_t first_byte = index >> 3;
    uint8_t row = count_bits(group_bits(QUEST_ACTIVE, first_byte) &
                             (uint8_t)(0xfeu << (index & 7)));
    for(uint8_t byte = first_byte + 1; byte < STATUS_BYTES; ++byte)
        row += count_bits(group_bits(QUEST_ACTIVE, byte));
    return row;
}

void quest_flag_changed(FLAG flag) {
    if(flag >= FLAG_COUNT)
        return;
    for(uint8_t i = 0; i < QUEST_BYTES; ++i)
        quest_workspace.pending[i] |= FLAG_WATCHERS.bits[flag][i];
}

void quest_npc_talked(NPC_ID id) {
    if(valid_npc(id))
        Talks::entries[id]();
    validate_selection();
}

// Keep the catalog-sized pending snapshot out of the world frame that also runs dialog.
RPG_NOINLINE void quest_settle() {
    for(uint8_t pass = 0; pass < SETTLE_PASSES && pending_any(); ++pass) {
        // Notifications raised while a pass runs belong to the next pass, so the snapshot is taken
        // and cleared first.
        uint8_t work[QUEST_BYTES];
        for(uint8_t i = 0; i < QUEST_BYTES; ++i) {
            work[i] = quest_workspace.pending[i];
            quest_workspace.pending[i] = 0;
        }
        for(uint8_t id = 1; id < QUEST_ID_LIMIT; ++id) {
            if(!(work[id / 8] & (1u << (id % 8))))
                continue;
            // Only active quests progress. A quest that is not active has nothing to advance.
            if(Tables::status[id]() != QUEST_ACTIVE)
                continue;
#ifndef RPG_AVM
            ++quest_evaluations;
#endif
            Tables::evaluate[id]();
        }
    }
    validate_selection();
}

void quest_award_reward(QUEST_ID quest, uint8_t experience, uint8_t gold) {
    uint16_t room = UINT16_MAX - game.gold;
    uint8_t credited = gold < room ? gold : (uint8_t)room;
    game.gold += credited;
    for(uint8_t i = 0; i < game.party.count; ++i)
        quest_workspace.level_ups.award(game.party, i, experience);
    queue_notice({quest, false, nullptr, experience, credited});
}

bool quest_take_notice(QuestNotice& out) {
    if(!quest_workspace.notice_count)
        return false;
    out = quest_workspace.notices[0];
    --quest_workspace.notice_count;
    for(uint8_t i = 0; i < quest_workspace.notice_count; ++i)
        quest_workspace.notices[i] = quest_workspace.notices[i + 1];
    return true;
}

LevelUpNotice quest_take_level_ups() {
    LevelUpNotice notice = quest_workspace.level_ups;
    quest_workspace.level_ups = {};
    return notice;
}

void quest_reset() {
    quest_workspace = {};
}

void quest_resume_after_battle() {
    quest_reset();
    for(uint8_t i = 0; i < QUEST_BYTES; ++i)
        quest_workspace.pending[i] |= WATCHED_QUESTS.bits[i];
}

bool quest_saved_state_valid() {
    if(game.selected_quest >= QUEST_ID_LIMIT)
        return false;
    // The player's marker is a tile of the outdoor map, and never stands beside a tracked quest.
    if(game.custom_marker > (uint16_t)OUTDOOR_WIDTH * OUTDOOR_HEIGHT ||
       (game.custom_marker && game.selected_quest != QUEST_NONE))
        return false;
    for(uint8_t id = 1; id < QUEST_ID_LIMIT; ++id)
        if(!Tables::consistent[id]())
            return false;
    return true;
}

void quest_restore() {
    quest_reset();
    validate_selection();
}
