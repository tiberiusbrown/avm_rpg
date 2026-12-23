#ifndef STATIC_CHUNK_DISPATCH_H
#define STATIC_CHUNK_DISPATCH_H

#include "chunk.h"
#include "world_assets.h"
#include <array>
#include <utility>
#include <type_traits>

template <typename... T> struct TypeList {};

// The map handler sites of one area, in the order that its map authors them. The generated
// catalog specializes this for each area that has any, so that a chunk looks through its own
// area's sites alone.
template <uint8_t AREA> struct MapHandlers {
    using type = TypeList<>;
};

template <TilePos POS, typename OP> struct MapSite {
    static constexpr TilePos position = POS;
    template <HandlerStage STAGE>
    static constexpr bool implemented = OP::template implemented<POS, STAGE>;

    template <HandlerStage STAGE> static void run() {
#ifndef RPG_AVM
        ++feature_trace_count[STAGE];
#endif
        OP::template run<POS, STAGE>();
    }
};

constexpr bool valid_site(TilePos pos) {
    for(auto area : STATIC_AREAS)
        if(area.id == pos.area)
            return pos.x < area.width && pos.y < area.height;
    return false;
}

// The type at one place of a long list, found as the base class with that number. GCC before 14
// works out std::tuple_element by peeling the list a few types at a time, afresh for each place,
// which took gigabytes for a map with a thousand sites.
template <typename T> struct TypeName {
    using type = T;
};

template <std::size_t I, typename T> struct IndexedType {};

template <typename SEQUENCE, typename... T> struct IndexedTypes;

template <std::size_t... I, typename... T>
struct IndexedTypes<std::index_sequence<I...>, T...> : IndexedType<I, T>... {};

template <std::size_t I, typename T> TypeName<T> indexed_type(IndexedType<I, T>*); // For decltype.

template <uint8_t AREA, HandlerStage STAGE, typename LIST> struct StageSites;

template <uint8_t AREA, HandlerStage STAGE, typename... SITES>
struct StageSites<AREA, STAGE, TypeList<SITES...>> {
    static constexpr auto area = STATIC_AREAS[AREA - 1];
    static constexpr unsigned CHUNK_COUNT = (unsigned)area.columns * area.rows;

    static_assert((valid_site(SITES::position) && ...), "site outside generated map dimensions");

    static constexpr unsigned chunk(TilePos pos) {
        return pos.area == AREA
                   ? (unsigned)(pos.y / CHUNK_HEIGHT) * area.columns + pos.x / CHUNK_WIDTH
                   : CHUNK_COUNT;
    }

    // Group the active site indices once per area and stage. Each chunk gets a slice in authored
    // order, so choosing its handler types never revisits the other chunks' sites.
    static constexpr auto by_chunk = [] {
        constexpr std::array<unsigned, sizeof...(SITES)> chunks{
            (SITES::template implemented<STAGE> ? chunk(SITES::position) : CHUNK_COUNT)...};
        struct Index {
            unsigned first[CHUNK_COUNT + 1];
            std::array<unsigned, sizeof...(SITES)> sites;
        } index{};
        for(unsigned c : chunks)
            if(c != CHUNK_COUNT)
                ++index.first[c];
        for(unsigned c = 0; c < CHUNK_COUNT; ++c)
            index.first[c + 1] += index.first[c];
        // Prefix sums give each chunk's end. Fill backward so each one keeps its site order.
        for(unsigned i = chunks.size(); i != 0; --i) {
            unsigned const c = chunks[i - 1];
            if(c != CHUNK_COUNT)
                index.sites[--index.first[c]] = i - 1;
        }
        return index;
    }();

    using Indexed = IndexedTypes<std::index_sequence_for<SITES...>, SITES...>;
    template <unsigned I>
    using Site = typename decltype(indexed_type<I>(static_cast<Indexed*>(nullptr)))::type;
};

// The emitted call helpers are specialized on this chunk's selected sites.
template <HandlerStage STAGE, typename... SITES> struct ChunkCalls {
    template <typename SITE> static void one() {
        if constexpr(STAGE == STAGE_GAMEPLAY || STAGE == STAGE_DIALOG)
            if(teleported)
                return;
        SITE::template run<STAGE>();
    }

    static void run() {
        (one<SITES>(), ...);
    }
};

// The calls of one chunk, from the StageSites that a short name SITES stands for. A list of a map's
// sites is over a thousand types long, so it must not be part of the name of anything that is made
// for each chunk: GCC spends most of its time and gigabytes of memory on such names.
template <typename SITES, HandlerStage STAGE, unsigned FIRST, typename SEQUENCE> struct SelectCalls;

template <typename SITES, HandlerStage STAGE, unsigned FIRST, std::size_t... I>
struct SelectCalls<SITES, STAGE, FIRST, std::index_sequence<I...>> {
    using type =
        ChunkCalls<STAGE, typename SITES::template Site<SITES::by_chunk.sites[FIRST + I]>...>;
};

template <typename SITES, unsigned CHUNK, HandlerStage STAGE> struct ChunkSites {
    static constexpr unsigned FIRST = SITES::by_chunk.first[CHUNK];
    static constexpr unsigned COUNT = SITES::by_chunk.first[CHUNK + 1] - FIRST;
    using Calls = typename SelectCalls<SITES, STAGE, FIRST, std::make_index_sequence<COUNT>>::type;
};

#endif
