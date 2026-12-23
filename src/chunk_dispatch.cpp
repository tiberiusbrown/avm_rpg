#include "map_handler_catalog.h"
#include "runtime_workspace.h"
#include "logic/enemy_catalog.h"
#include <array>
#include <string.h>
#ifdef RPG_NPC_POLICY_HEADER
#include RPG_NPC_POLICY_HEADER
#endif

using EssentialSites = typename PolicyCatalog<std::make_index_sequence<NPC_ID_LIMIT - 1>>::sites;
using AllNpcSites = typename Join<EssentialSites, AuthoredEnemies::sites>::type;

template <typename LIST> inline constexpr bool sites_on_maps = false;

template <typename... SITES>
inline constexpr bool sites_on_maps<TypeList<SITES...>> = (valid_site(SITES::position) && ...);

// A chunk looks only through its own area's sites, so no chunk would check a site of an area that
// does not exist. Map sites come from the maps; the NPC sites are authored in C++.
static_assert(sites_on_maps<AllNpcSites>, "an NPC site lies outside the generated maps");

// The sites of one area, in their order.
template <typename... A, typename... B>
TypeList<A..., B...> operator+(TypeList<A...>, TypeList<B...>); // Only for decltype.

template <uint8_t AREA, typename LIST> struct SitesInArea;

template <uint8_t AREA, typename... SITES> struct SitesInArea<AREA, TypeList<SITES...>> {
    using type =
        decltype((TypeList<>{} + ... +
                  std::conditional_t<SITES::position.area == AREA, TypeList<SITES>, TypeList<>>{}));
};

// The chunks of every area share one table for each stage, so that selecting an area costs the
// same however many areas there are. An area's chunks follow those of the areas before it.
static constexpr unsigned AREA_COUNT = sizeof(STATIC_AREAS) / sizeof(STATIC_AREAS[0]);

struct ChunkStarts {
    uint32_t first[AREA_COUNT + 1];
};

static constexpr ChunkStarts CHUNK_STARTS = [] {
    ChunkStarts starts{};
    for(unsigned a = 0; a < AREA_COUNT; ++a)
        starts.first[a + 1] =
            starts.first[a] + (uint32_t)STATIC_AREAS[a].columns * STATIC_AREAS[a].rows;
    return starts;
}();

static constexpr unsigned TOTAL_CHUNKS = CHUNK_STARTS.first[AREA_COUNT];
static_assert(CHUNK_STARTS.first[AREA_COUNT] <= UINT16_MAX, "chunk numbers are 16 bits");
static_assert(
    [] {
        for(unsigned a = 0; a < AREA_COUNT; ++a)
            if(STATIC_AREAS[a].id != a + 1)
                return false;
        return true;
    }(),
    "areas are numbered from 1 in table order");

static constexpr unsigned area_of_chunk(unsigned chunk) {
    unsigned a = 0;
    while(chunk >= CHUNK_STARTS.first[a + 1])
        ++a;
    return a;
}

template <uint8_t AREA, HandlerStage STAGE>
using AreaSites = typename std::conditional_t<STAGE == STAGE_NPCS, SitesInArea<AREA, AllNpcSites>,
                                              MapHandlers<AREA>>::type;

// The grouped sites of one area and stage, under a name without the list in it.
template <uint8_t AREA, HandlerStage STAGE>
struct AreaStage : StageSites<AREA, STAGE, AreaSites<AREA, STAGE>> {};

// One chunk of area number A + 1, at INDEX in the area's row-major chunk grid.
template <unsigned A, unsigned INDEX, HandlerStage STAGE> struct StaticChunk {
    static constexpr auto area = STATIC_AREAS[A];
    using Work = ChunkSites<AreaStage<area.id, STAGE>, INDEX, STAGE>;

    static RPG_NOINLINE void run() {
        using Calls = typename Work::Calls;
        Calls::run();
    }

    static constexpr ChunkFunction function() {
        return &run;
    }
};

// Read occupancy from the grouped site ranges before forming the handler specializations.
template <HandlerStage STAGE, std::size_t... A>
static constexpr auto stage_occupancy(std::index_sequence<A...>) {
    std::array<bool, TOTAL_CHUNKS> bits{};
    (
        [&] {
            constexpr uint8_t id = STATIC_AREAS[A].id;
            using Group = AreaStage<id, STAGE>;
            auto const& first = Group::by_chunk.first;
            for(unsigned i = 0; i < Group::CHUNK_COUNT; ++i)
                bits[CHUNK_STARTS.first[A] + i] = first[i] != first[i + 1];
        }(),
        ...);
    return bits;
}

struct EmptyChunk {
    static constexpr ChunkFunction function() {
        return nullptr;
    }
};

template <HandlerStage STAGE, typename SEQUENCE> struct ChunkTable;

template <HandlerStage STAGE, std::size_t... C>
struct ChunkTable<STAGE, std::index_sequence<C...>> {
    template <std::size_t CHUNK>
    using Chunk =
        StaticChunk<area_of_chunk(CHUNK), CHUNK - CHUNK_STARTS.first[area_of_chunk(CHUNK)], STAGE>;

    static constexpr auto occupied = stage_occupancy<STAGE>(std::make_index_sequence<AREA_COUNT>{});

    static constexpr ChunkFunction PROGMEM functions[] = {
        std::conditional_t<occupied[C], Chunk<C>, EmptyChunk>::function()...};
};

template <HandlerStage STAGE>
using StageTable = ChunkTable<STAGE, std::make_index_sequence<TOTAL_CHUNKS>>;

// A cache window intersects at most the three-by-three block at its first chunk, so every such
// block of every map keeps to the limit in every stage (chunk_limit.h). A map that does not is to
// be rearranged: the limit is never raised.
template <unsigned A, HandlerStage STAGE> static consteval bool area_within_limit() {
    constexpr CrowdedBlock block = crowded_block(
        STATIC_AREAS[A].columns, STATIC_AREAS[A].rows, [](unsigned column, unsigned row) {
            return StageTable<STAGE>::occupied[CHUNK_STARTS.first[A] +
                                               row * STATIC_AREAS[A].columns + column];
        });
    return WithinChunkLimit<STATIC_AREAS[A].id, STAGE, block.column, block.row, block.count>::value;
}

template <std::size_t... A> static consteval bool areas_within_limit(std::index_sequence<A...>) {
    return ((area_within_limit<A, STAGE_GAMEPLAY>() && area_within_limit<A, STAGE_TILES>() &&
             area_within_limit<A, STAGE_DIALOG>() && area_within_limit<A, STAGE_NPCS>()) &&
            ...);
}

static_assert(areas_within_limit(std::make_index_sequence<AREA_COUNT>{}));

// The same cache origin can reach two or three chunk rows and columns. Resolve each
// occupied window to one callable, with direct calls to its chunks in stage order.
template <HandlerStage STAGE, unsigned... CHUNKS> struct WindowHandler {
    static void run() {
        if constexpr(STAGE == STAGE_GAMEPLAY || STAGE == STAGE_DIALOG) {
            (void)((StageTable<STAGE>::template Chunk<CHUNKS>::run(), teleported) || ...);
        } else {
            (StageTable<STAGE>::template Chunk<CHUNKS>::run(), ...);
        }
    }

    static consteval ChunkFunction function() {
        if constexpr(sizeof...(CHUNKS) == 0)
            return nullptr;
        else if constexpr(sizeof...(CHUNKS) == 1)
            return (StageTable<STAGE>::template Chunk<CHUNKS>::function(), ...);
        else
            return &run;
    }
};

// The chunks with a handler that one window reaches, in row-major order.
struct WindowChunks {
    uint16_t chunks[CHUNK_PLAN_CAPACITY];
    uint8_t count;
};

static constexpr unsigned TOTAL_WINDOWS = TOTAL_CHUNKS * 4;

// Every window of every map: four extents for each first chunk, with a third column in bit 0 and a
// third row in bit 1. A plain loop works them out, and templates are formed only for the windows
// that hold something. A recursive template for every window took most of this file's compile time.
template <HandlerStage STAGE>
static constexpr auto WINDOWS = [] {
    std::array<WindowChunks, TOTAL_WINDOWS> windows{};
    for(unsigned a = 0; a < AREA_COUNT; ++a) {
        unsigned const columns = STATIC_AREAS[a].columns, rows = STATIC_AREAS[a].rows;
        for(unsigned index = 0; index < columns * rows; ++index) {
            unsigned const first = CHUNK_STARTS.first[a] + index;
            for(unsigned cell = 0; cell < 9; ++cell) {
                unsigned const row = cell / 3, column = cell % 3;
                if(index % columns + column >= columns || index / columns + row >= rows)
                    continue;
                unsigned const chunk = first + row * columns + column;
                if(!StageTable<STAGE>::occupied[chunk])
                    continue;
                for(unsigned extent = 0; extent < 4; ++extent) {
                    WindowChunks& window = windows[4 * first + extent];
                    // areas_within_limit reports a window with too many.
                    if((column < 2 || (extent & 1)) && (row < 2 || (extent & 2)) &&
                       window.count < CHUNK_PLAN_CAPACITY)
                        window.chunks[window.count++] = (uint16_t)chunk;
                }
            }
        }
    }
    return windows;
}();

template <HandlerStage STAGE>
static constexpr unsigned USED_WINDOWS = [] {
    unsigned used = 0;
    for(WindowChunks const& window : WINDOWS<STAGE>)
        used += window.count != 0;
    return used;
}();

template <HandlerStage STAGE>
static constexpr auto USED_WINDOW = [] {
    std::array<uint16_t, USED_WINDOWS<STAGE>> used{};
    unsigned next = 0;
    for(unsigned i = 0; i < TOTAL_WINDOWS; ++i)
        if(WINDOWS<STAGE>[i].count)
            used[next++] = (uint16_t)i;
    return used;
}();

template <HandlerStage STAGE, unsigned WINDOW, std::size_t... N>
static consteval ChunkFunction window_function(std::index_sequence<N...>) {
    return WindowHandler<STAGE, WINDOWS<STAGE>[WINDOW].chunks[N]...>::function();
}

// Not a std::array, whose functions cannot read flash on the guest.
struct WindowFunctions {
    ChunkFunction at[TOTAL_WINDOWS];
};

template <HandlerStage STAGE, std::size_t... U>
static consteval WindowFunctions window_functions(std::index_sequence<U...>) {
    constexpr ChunkFunction used[] = {window_function<STAGE, USED_WINDOW<STAGE>[U]>(
        std::make_index_sequence<WINDOWS<STAGE>[USED_WINDOW<STAGE>[U]].count>{})...};
    WindowFunctions functions{};
    for(unsigned i = 0; i < sizeof...(U); ++i)
        functions.at[USED_WINDOW<STAGE>[i]] = used[i];
    return functions;
}

// One value, not a list of initializers that each read the result: that took GCC 17 seconds.
template <HandlerStage STAGE>
static constexpr WindowFunctions PROGMEM WINDOW_TABLE =
    window_functions<STAGE>(std::make_index_sequence<USED_WINDOWS<STAGE>>{});

struct ChunkArea {
    uint16_t first;
    uint8_t columns, rows;
};

template <typename SEQUENCE> struct ChunkAreas;

template <std::size_t... A> struct ChunkAreas<std::index_sequence<A...>> {
    static constexpr ChunkArea PROGMEM records[] = {
        {(uint16_t)CHUNK_STARTS.first[A], STATIC_AREAS[A].columns, STATIC_AREAS[A].rows}...
    };
};

using Areas = ChunkAreas<std::make_index_sequence<AREA_COUNT>>;

#ifndef RPG_AVM
// The chunks that a cache window with this origin intersects: columns from left_chunk up to
// end_chunk, and rows top_chunk through bottom_chunk. A cache window past a map edge still fits in
// byte-sized coordinates.
struct ChunkWindow {
    uint8_t left_chunk, end_chunk, top_chunk, bottom_chunk;
};

static ChunkWindow chunk_window(StaticArea area, uint8_t left, uint8_t top) {
    static_assert(MAX_MAP_WIDTH + CACHE_WIDTH <= 256 && MAX_MAP_HEIGHT + CACHE_HEIGHT <= 256);
    uint8_t right = (uint8_t)(left + CACHE_WIDTH - 1);
    uint8_t bottom = (uint8_t)(top + CACHE_HEIGHT - 1);
    if(right >= area.width)
        right = area.width - 1;
    if(bottom >= area.height)
        bottom = area.height - 1;
    return {(uint8_t)(left / CHUNK_WIDTH), (uint8_t)(right / CHUNK_WIDTH + 1),
            (uint8_t)(top / CHUNK_HEIGHT), (uint8_t)(bottom / CHUNK_HEIGHT)};
}
#endif

// A window reaches a second chunk column and row wherever it starts, and a third column or row
// when its first tile is far enough into its own chunk: for the 11 by 7 window and 8 by 4 chunks,
// from the sixth tile of a chunk's eight columns and the third of its four rows.
static constexpr uint8_t THIRD_COLUMN_FROM = 2 * CHUNK_WIDTH - (CACHE_WIDTH - 1);
static constexpr uint8_t THIRD_ROW_FROM = 2 * CHUNK_HEIGHT - (CACHE_HEIGHT - 1);
static_assert(CACHE_WIDTH - 1 >= CHUNK_WIDTH && CACHE_HEIGHT - 1 >= CHUNK_HEIGHT &&
                  CHUNK_WIDTH - 1 + CACHE_WIDTH - 1 < 3 * CHUNK_WIDTH &&
                  CHUNK_HEIGHT - 1 + CACHE_HEIGHT - 1 < 3 * CHUNK_HEIGHT,
              "chunk plans assume windows of two or three chunks each way");

// Find the first chunk of a window. Moving within that chunk only changes which
// of its four window extents to dispatch.
RPG_NOINLINE static void plan_window(uint8_t left, uint8_t top) {
    ChunkPlan& plan = chunk_plan;
    uint8_t const area = game.area;
    uint8_t const chunk_left = left / CHUNK_WIDTH, chunk_top = top / CHUNK_HEIGHT;
    uint16_t first = plan.window_index / 4;
    if(plan.area != area || plan.left / CHUNK_WIDTH != chunk_left ||
       plan.top / CHUNK_HEIGHT != chunk_top) {
        ChunkArea record;
        memcpy_P(&record, &Areas::records[(uint8_t)(area - 1)], sizeof(record));
        first = (uint16_t)(record.first + (uint16_t)chunk_top * record.columns + chunk_left);
        plan.area = area;
    }
    plan.left = left;
    plan.top = top;
    uint8_t const extent = (uint8_t)((left % CHUNK_WIDTH >= THIRD_COLUMN_FROM ? 1 : 0) |
                                     (top % CHUNK_HEIGHT >= THIRD_ROW_FROM ? 2 : 0));
    static_assert(4ul * TOTAL_CHUNKS <= UINT16_MAX, "window indices fit in one word");
    plan.window_index = (uint16_t)(4 * first + extent);
}

template <HandlerStage STAGE> void process_all_chunks() {
    // A number that names no area has no chunks.
    if((uint8_t)(game.area - 1) >= AREA_COUNT)
        return;

    // Gameplay precedes the reload. The later stages already have the exact cache window.
    uint8_t left, top;
    if constexpr(STAGE == STAGE_GAMEPLAY) {
        Camera shown = game_camera();
        uint8_t view_x = (uint8_t)(shown.x >> TILE_SHIFT);
        uint8_t view_y = (uint8_t)(shown.y >> TILE_SHIFT);
        left = view_x >= CACHE_MARGIN ? (uint8_t)(view_x - CACHE_MARGIN) : 0;
        top = view_y >= CACHE_MARGIN ? (uint8_t)(view_y - CACHE_MARGIN) : 0;
    } else {
        left = cache.origin_tx;
        top = cache.origin_ty;
    }

#ifndef RPG_AVM
    // Native instrumentation describes the requested cache window, including empty chunks.
    StaticArea const traced = STATIC_AREAS[game.area - 1];
    ChunkWindow window = chunk_window(traced, left, top);
    for(uint8_t cy = window.top_chunk; cy <= window.bottom_chunk; ++cy)
        for(uint8_t cx = window.left_chunk; cx < window.end_chunk; ++cx)
            if(chunk_trace_count[STAGE] < CHUNK_TRACE_CAPACITY)
                chunk_trace[STAGE][chunk_trace_count[STAGE]++] = (uint16_t)cy * traced.columns + cx;
#endif

    ChunkPlan& plan = chunk_plan;
    if(plan.area != game.area || plan.left != left || plan.top != top)
        plan_window(left, top);

    if(auto function = WINDOW_TABLE<STAGE>.at[plan.window_index])
        function();
}

template void process_all_chunks<STAGE_GAMEPLAY>();
template void process_all_chunks<STAGE_TILES>();
template void process_all_chunks<STAGE_DIALOG>();
template void process_all_chunks<STAGE_NPCS>();

template <HandlerStage STAGE> RPG_NOINLINE void run_chunk(uint8_t area, uint8_t x, uint8_t y) {
#ifndef RPG_AVM
    auto dimensions = world_area(area);
    if(dimensions && x < dimensions->chunk_columns && y < dimensions->chunk_rows &&
       chunk_trace_count[STAGE] < CHUNK_TRACE_CAPACITY)
        chunk_trace[STAGE][chunk_trace_count[STAGE]++] =
            (uint16_t)y * dimensions->chunk_columns + x;
#endif
    uint8_t const index = (uint8_t)(area - 1);
    if(index >= AREA_COUNT)
        return;
    ChunkArea record;
    memcpy_P(&record, &Areas::records[index], sizeof(record));
    if(x >= record.columns || y >= record.rows)
        return;
    if(auto function =
           StageTable<STAGE>::functions[record.first + (uint16_t)y * record.columns + x])
        function();
}

template void run_chunk<STAGE_GAMEPLAY>(uint8_t, uint8_t, uint8_t);
template void run_chunk<STAGE_TILES>(uint8_t, uint8_t, uint8_t);
template void run_chunk<STAGE_DIALOG>(uint8_t, uint8_t, uint8_t);
template void run_chunk<STAGE_NPCS>(uint8_t, uint8_t, uint8_t);

namespace {
template <typename> struct Resolvers;

template <std::size_t... I> struct Resolvers<std::index_sequence<I...>> {
    static constexpr TilePos (*const PROGMEM functions[])() = {&npc_location<(NPC_ID)(I + 1)>...};
    static constexpr bool PROGMEM fixed[] = {
        (sizeof(LocationPolicy<(NPC_ID)(I + 1)>::locations) == sizeof(TilePos))...};
};
} // namespace

RPG_NOINLINE TilePos npc_location(NPC_ID id) {
    if(npc_is_enemy(id))
        return AuthoredEnemies::location(id);
    if(id <= NPC_NONE || id >= NPC_ID_LIMIT)
        return NO_LOCATION;
    return Resolvers<std::make_index_sequence<NPC_ID_LIMIT - 1>>::functions[id - 1]();
}

bool npc_location_is_fixed(NPC_ID id) {
    return id > NPC_NONE && id < NPC_ID_LIMIT &&
           Resolvers<std::make_index_sequence<NPC_ID_LIMIT - 1>>::fixed[id - 1];
}
