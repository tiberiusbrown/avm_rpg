#ifndef CHUNK_LIMIT_H
#define CHUNK_LIMIT_H

#include <stdint.h>

// THE LIMIT IS SIX, AND IT STAYS SIX.
//
// For any one handler stage, no block of three by three chunks (24x12 tiles) of any map may hold
// more than six chunks with a handler, which is then the most that one cache window can collect.
// This is a limit that maps are authored around, not an engine setting. Never raise it to make a
// map fit. Arrange the map instead: stand complex mechanisms apart, and mind where they fall on the
// 8x4 chunk grid (assets/maps/AUTHORING.md#performance, docs/chunk_world.md).
inline constexpr uint8_t CHUNK_PLAN_CAPACITY = 6;
static_assert(CHUNK_PLAN_CAPACITY == 6,
              "the chunk limit is six: arrange the map around it, and never raise it");

// A block of three by three chunks that holds more than the limit, or a count of zero.
struct CrowdedBlock {
    unsigned column, row, count;
};

// The first crowded block of a map of `columns` by `rows` chunks, by its north-west chunk.
// `occupied(column, row)` says whether that chunk has a handler.
template <typename Occupied>
constexpr CrowdedBlock crowded_block(unsigned columns, unsigned rows, Occupied occupied) {
    for(unsigned row = 0; row < rows; ++row)
        for(unsigned column = 0; column < columns; ++column) {
            unsigned count = 0;
            for(unsigned y = row; y < row + 3 && y < rows; ++y)
                for(unsigned x = column; x < column + 3 && x < columns; ++x)
                    count += occupied(x, y);
            if(count > CHUNK_PLAN_CAPACITY)
                return {column, row, count};
        }
    return {0, 0, 0};
}

// Compiles only for a block within the limit. For one that is not, the compiler's error names these
// arguments: the area, the handler stage, the column and row of the block's north-west chunk, and
// how many of its chunks have handlers.
template <unsigned AREA, unsigned STAGE, unsigned COLUMN, unsigned ROW, unsigned COUNT>
struct WithinChunkLimit {
    static_assert(COUNT <= CHUNK_PLAN_CAPACITY,
                  "a map has more than six chunks with handlers in a 3x3 block of chunks (see "
                  "WithinChunkLimit<area, stage, chunk column, chunk row, count>): rearrange the "
                  "map, and never raise the limit");
    static constexpr bool value = true;
};

#endif
