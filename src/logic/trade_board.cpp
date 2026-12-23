#include "logic/trade_board.h"

#include "dialog.h"
#include "hazard.h"
#include "logic/sliding_blocks.h"
#include "logic/story.h"
#include "npc.h"
#include "sfx.h"
#include "tile_ids.h"
#include <string.h>

#ifdef RPG_AVM
#include <avm.h>
#endif

// Declared and never defined. A layout that breaks its board's rules reaches this call while the
// boards are worked out at compile time, which fails to compile.
void trade_board_layout_is_wrong();

namespace trade_board {

namespace {

// The boards, as the maps draw them (tests/test_trade_board.cpp compares the two):
//   # solid            . floor                 , floor that takes no scarecrow
//   A-C scarecrows     a-c posts with the same hats
//   o hollow cabinet   v current to the south  > shoal, which carries to the east
//   1-2 plates         x-y gates that the plates hold up
//   G the board's goal, which takes no scarecrow
// The fold's lower room teaches the rest: a scarecrow stands in the way in, a cabinet is the only
// way through the wall, and its hat hangs on both sides of it.
constexpr char const* FOLD[] = {
    "...#...G#", "...o.....", "...#..b..", "...###o##", "b..#.a..A",
    "...oB...a", "#,#######", "......###", ".....c###", "####o####", "......###",
    "..C..c###", "##,######",
};
constexpr char const* RIVER[] = {
    ",,,,############", ",...vv...vv..###", ",...vva..vv...##", ",b..>>...>>.b.G#",
    ",...vv...vv.a.##", ",...>>...>>..###", ",A.B##...#######", ",,,,############",
};
constexpr char const* HALL_ONE[] = {
    "A..#..x..G", "...x..####", "...#.b#..a", "a..o..y...", "2.B#1.#...", "#,########",
};
constexpr char const* HALL_TWO[] = {
    "..C#...x..G.", ".c.o...#####", "...#...y....", "...##o##.B..",
    "........o...", "...#x####...", "...#.1a.#.b2", "...#..A.o...",
};

template <unsigned ROWS>
constexpr Board read_board(TileRegion region, char const* const (&layout)[ROWS]) {
    Board board{};
    board.area = region.origin.area;
    board.x = region.origin.x;
    board.y = region.origin.y;
    if(ROWS != region.height || region.width > 16 || ROWS > BOARD_ROWS)
        trade_board_layout_is_wrong();
    for(uint8_t& cell : board.start)
        cell = NO_CELL;
    for(uint8_t& cell : board.post)
        cell = NO_CELL;
    for(uint8_t& cell : board.plate)
        cell = NO_CELL;
    for(uint8_t& cell : board.gate)
        cell = NO_CELL;
    uint8_t posts = 0, gates = 0;
    for(uint8_t y = 0; y < ROWS; ++y)
        for(uint8_t x = 0; x < region.width; ++x) {
            char const mark = layout[y][x];
            uint8_t const cell = (uint8_t)(y << 4 | x);
            uint16_t const bit = (uint16_t)(1u << x);
            if(mark >= 'A' && mark <= 'C') {
                board.start[mark - 'A'] = cell;
                ++board.pieces;
            } else if(mark >= 'a' && mark <= 'c') {
                board.post[posts] = cell;
                board.post_piece[posts++] = (uint8_t)(mark - 'a');
            } else if(mark == '1' || mark == '2') {
                board.plate[mark - '1'] = cell;
            } else if(mark == 'x' || mark == 'y') {
                board.gate[gates] = cell;
                board.gate_plate[gates++] = (uint8_t)(mark - 'x');
            }
            if(mark == '.' || (mark >= 'A' && mark <= 'C') || mark == '1' || mark == '2')
                board.rest[y] |= bit;
            else if(mark == 'o')
                board.creep[y] |= bit;
            else if(mark == 'v')
                board.south[y] |= bit;
            else if(mark == '>')
                board.east[y] |= bit;
            else if(!mark)
                trade_board_layout_is_wrong();
        }
    return board;
}

// In transient_bits. A visit starts with every byte clear, so a scarecrow's cell is kept as its
// difference from where the map puts it. Outdoors, other quests use the first three bytes.
constexpr uint8_t PIECE_BYTE = 3;
constexpr uint8_t MOVE_BYTE = 6; // Low half: 1 + 4 * piece + direction. High half: pixels gone.
constexpr uint8_t ACTOR_BYTE =
    7; // Low six bits: 1 + the moving body. High two: whose the pieces are.
static_assert(RPG_TRANSIENT_BITS >= 8 * (ACTOR_BYTE + 1) && MOVE_BYTE == PIECE_BYTE + PIECE_LIMIT);
static_assert(1 + 4 * (PIECE_LIMIT - 1) + WEST < 16 && NPC_MANUAL_END - NPC_MANUAL_FIRST < 64);

constexpr uint8_t PROGMEM PIECES[] = {
    DUNGEON_TILE_TRADE_SCARECROW_A, DUNGEON_TILE_TRADE_SCARECROW_B, DUNGEON_TILE_TRADE_SCARECROW_C};
static_assert(NPC_STATIC_TRADE_SCARECROW_B == NPC_STATIC_TRADE_SCARECROW_A + 1 &&
              NPC_STATIC_TRADE_SCARECROW_C == NPC_STATIC_TRADE_SCARECROW_A + 2);

// How long the screen stays white when a hat takes the traveler, in frames.
[[maybe_unused]] constexpr uint8_t TRADE_FLASH_FRAMES = 4;

uint8_t state_byte(uint8_t index) {
    return game.transient_bits.read_byte(index);
}

void write_state(uint8_t index, uint8_t value) {
    game.transient_bits.write_byte(index, value);
}

uint8_t owner() {
    return (uint8_t)(state_byte(ACTOR_BYTE) >> 6);
}

// The first change on a board puts the last board's scarecrows back.
void claim(uint8_t board) {
    if(owner() == board)
        return;
    for(uint8_t i = 0; i < PIECE_LIMIT; ++i)
        write_state((uint8_t)(PIECE_BYTE + i), 0);
    write_state(ACTOR_BYTE, (uint8_t)(board << 6));
}

void put_piece(uint8_t board, uint8_t piece, uint8_t cell) {
    write_state((uint8_t)(PIECE_BYTE + piece), (uint8_t)(cell ^ BOARDS[board].start[piece]));
}

bool marked(uint16_t const PROGMEM* rows, uint8_t cell) {
    return (rows[cell >> 4] >> (cell & 15) & 1) != 0;
}

TilePos tile_at(uint8_t board, uint8_t cell) {
    return {BOARDS[board].area, (uint8_t)(BOARDS[board].x + (cell & 15)),
            (uint8_t)(BOARDS[board].y + (cell >> 4))};
}

// The board's cell of a tile, or NO_CELL outside the board.
uint8_t cell_at(uint8_t board, TilePos tile) {
    uint8_t const x = (uint8_t)(tile.x - BOARDS[board].x), y = (uint8_t)(tile.y - BOARDS[board].y);
    return x < 16 && y < BOARD_ROWS ? (uint8_t)(y << 4 | x) : NO_CELL;
}

uint8_t foot_cell(uint8_t board) {
    return cell_at(board, {game.area, (uint8_t)((game.player.x + FOOT_CENTER_X) >> TILE_SHIFT),
                           (uint8_t)((game.player.y + FOOT_CENTER_Y) >> TILE_SHIFT)});
}

uint8_t piece_on(uint8_t board, uint8_t cell) {
    uint8_t const count = BOARDS[board].pieces;
    uint8_t piece = 0;
    while(piece < count && piece_cell(board, piece) != cell)
        ++piece;
    return piece < count ? piece : PIECE_LIMIT;
}

uint8_t beyond(uint8_t cell, DIRECTION dir) {
    if(dir == NORTH)
        return cell < 16 ? NO_CELL : (uint8_t)(cell - 16);
    if(dir == SOUTH)
        return (cell >> 4) == BOARD_ROWS - 1 ? NO_CELL : (uint8_t)(cell + 16);
    if(dir == EAST)
        return (cell & 15) == 15 ? NO_CELL : (uint8_t)(cell + 1);
    return (cell & 15) ? (uint8_t)(cell - 1) : NO_CELL;
}

// Which way a scarecrow leaves a cell where it cannot stay, or STILL where it stays.
DIRECTION carried(uint8_t board, uint8_t cell, DIRECTION dir) {
    if(marked(BOARDS[board].creep, cell))
        return dir;
    if(marked(BOARDS[board].south, cell))
        return SOUTH;
    return marked(BOARDS[board].east, cell) ? EAST : STILL;
}

PixelPos pixels(TilePos tile) {
    return {(uint16_t)(tile.x * TILE), (uint16_t)(tile.y * TILE)};
}

// A brief white screen. Host tests show nothing.
void trade_flash() {
#ifdef RPG_AVM
    for(uint8_t frame = 0; frame < TRADE_FLASH_FRAMES; ++frame) {
        input_wait_frame();
        avm_draw_filled_rect_white(0, 0, 128, 64);
        avm_display(false);
    }
#endif
}

// The hat takes Alden to the scarecrow's cell and the scarecrow to his. This moves him within the
// visit, as the shrine's curse does (inscription_shrine.cpp), and reports a teleport, so that the
// frame takes no step and fades the board back in.
RPG_NOINLINE void trade(uint8_t board, uint8_t piece) {
    uint8_t const from = foot_cell(board), to = piece_cell(board, piece);
    if(from == NO_CELL || !marked(BOARDS[board].rest, from)) {
        sfx_play(SFX_ERROR);
        return;
    }
    claim(board);
    put_piece(board, piece, from);
    sfx_play(SFX_ARCANE_SURGE);
    trade_flash();
    TilePos const at = tile_at(board, to);
    game.player.x = (uint16_t)(at.x * TILE);
    game.player.y = (uint16_t)(at.y * TILE);
    game.player.walking = 0;
    game.previous_player_tile = at;
    game.can_interact = false;
    frame_pressed = 0;
    teleported = true;
}

RPG_NOINLINE void push(uint8_t board, uint8_t piece) {
    DIRECTION const dir = game.player.facing;
    uint8_t const to = landing(board, piece_cell(board, piece), dir);
    if(to == NO_CELL || to == foot_cell(board) ||
       player_foot_overlaps({tile_at(board, to), 1, 1}) ||
       npc_square_occupied(pixels(tile_at(board, to)))) {
        sfx_play(SFX_ERROR);
        return;
    }
    claim(board);
    write_state(MOVE_BYTE, (uint8_t)(1 + 4 * piece + dir));
}

void finish(uint8_t board, uint8_t piece, uint8_t cell) {
    put_piece(board, piece, cell);
    write_state(MOVE_BYTE, 0);
    write_state(ACTOR_BYTE, (uint8_t)(board << 6));
    for(uint8_t i = 0; i < PLATE_LIMIT; ++i)
        if(BOARDS[board].plate[i] == cell)
            sfx_play(SFX_PLATE_DOWN, SFX_GRIND_OPEN);
}

bool solved(uint8_t board) {
    if(board == BOARD_HALL_ONE)
        return game.get_flag(FLAG_ROSE_HALL_ONE);
    return board == BOARD_HALL_TWO && game.get_flag(FLAG_ROSE_HALL_TWO);
}

} // namespace

constexpr Board PROGMEM BOARDS[BOARD_COUNT] = {
    read_board(REGIONS[BOARD_FOLD], FOLD), read_board(REGIONS[BOARD_RIVER], RIVER),
    read_board(REGIONS[BOARD_HALL_ONE], HALL_ONE), read_board(REGIONS[BOARD_HALL_TWO], HALL_TWO)};

uint8_t piece_cell(uint8_t board, uint8_t piece) {
    uint8_t const start = BOARDS[board].start[piece];
    return owner() == board ? (uint8_t)(state_byte((uint8_t)(PIECE_BYTE + piece)) ^ start) : start;
}

uint8_t landing(uint8_t board, uint8_t cell, DIRECTION dir) {
    // No cabinet or current runs in a circle, so the walk ends within the board.
    for(;;) {
        cell = beyond(cell, dir);
        if(cell == NO_CELL || piece_on(board, cell) != PIECE_LIMIT)
            return NO_CELL;
        if(marked(BOARDS[board].rest, cell))
            return cell;
        dir = carried(board, cell, dir);
        if(dir == STILL)
            return NO_CELL;
    }
}

bool plate_held(uint8_t board, uint8_t plate) {
    uint8_t const cell = BOARDS[board].plate[plate];
    if(cell == NO_CELL)
        return false;
    uint8_t const on = piece_on(board, cell);
    return on != PIECE_LIMIT || foot_cell(board) == cell;
}

RPG_NOINLINE void show(uint8_t board) {
    // This runs in every frame with a board in view, so it reads the flash and the state once.
    BoardProps props;
    memcpy_P(&props, &BOARDS[board], sizeof(props));
    auto draw = [&](uint8_t cell, uint8_t tile) {
        set_tile({props.area, (uint8_t)(props.x + (cell & 15)), (uint8_t)(props.y + (cell >> 4))},
                 tile);
    };

    uint8_t moving = PIECE_LIMIT;
    if(owner() == board) {
        for(uint8_t i = 0; i < props.pieces; ++i)
            props.start[i] ^= state_byte((uint8_t)(PIECE_BYTE + i));
        uint8_t const move = state_byte(MOVE_BYTE) & 15;
        if(move && (state_byte(ACTOR_BYTE) & 63))
            moving = (uint8_t)((move - 1) / 4);
    }
    // From here `start` holds where each scarecrow is.
    if(board >= BOARD_HALL_ONE) {
        uint8_t held = solved(board) ? 0xFF : 0;
        uint8_t const foot_x =
            (uint8_t)(((game.player.x + FOOT_CENTER_X) >> TILE_SHIFT) - props.x);
        uint8_t const foot_y =
            (uint8_t)(((game.player.y + FOOT_CENTER_Y) >> TILE_SHIFT) - props.y);
        uint8_t const foot =
            foot_x < 16 && foot_y < BOARD_ROWS ? (uint8_t)(foot_y << 4 | foot_x) : NO_CELL;
        for(uint8_t i = 0; i < PLATE_LIMIT; ++i) {
            uint8_t const plate = props.plate[i];
            if(plate == NO_CELL)
                continue;
            bool down = foot == plate;
            for(uint8_t j = 0; j < props.pieces; ++j)
                down |= props.start[j] == plate;
            if(down) {
                held |= (uint8_t)(1 << i);
                draw(plate, DUNGEON_TILE_PRESSURE_PLATE_DOWN);
            }
        }
        for(uint8_t i = 0; held && i < GATE_LIMIT; ++i) {
            uint8_t const cell = props.gate[i];
            if(cell == NO_CELL || !(held >> props.gate_plate[i] & 1))
                continue;
            draw(cell, cached_tile(tile_at(board, cell)) == DUNGEON_TILE_GATE_FRONT
                           ? DUNGEON_TILE_GATE_FRONT_OPEN
                           : DUNGEON_TILE_GATE_SIDE_OPEN);
        }
    }
    for(uint8_t i = 0; i < props.pieces; ++i)
        if(i != moving)
            draw(props.start[i], board != BOARD_RIVER ? PIECES[i]
                                 : i                  ? (uint8_t)TILE_TRADE_SCARECROW_B
                                                      : (uint8_t)TILE_TRADE_SCARECROW_A);
}

RPG_NOINLINE void interact(uint8_t board) {
    uint8_t const faced = cell_at(board, faced_cell());
    if(faced == NO_CELL)
        return;
    uint8_t post = 0;
    while(post < POST_LIMIT && BOARDS[board].post[post] != faced)
        ++post;
    uint8_t const piece =
        post < POST_LIMIT ? BOARDS[board].post_piece[post] : piece_on(board, faced);
    if(piece == PIECE_LIMIT)
        return;
    game.can_interact = true;
    if(!(frame_pressed & BTN_A))
        return;
    frame_pressed &= (uint8_t)~BTN_A;
    if(!rose_carried())
        dialog_show(post < POST_LIMIT ? dialog::vanishing_act::hat_quiet()
                                      : dialog::vanishing_act::scarecrow_quiet());
    else if(pushing())
        sfx_play(SFX_ERROR);
    else if(post < POST_LIMIT)
        trade(board, piece);
    else
        push(board, piece);
}

// Slides the pushed scarecrow a pixel each frame, through whatever carries it on, to its landing.
RPG_NOINLINE void advance_push() {
    uint8_t const state = state_byte(MOVE_BYTE), move = state & 15;
    if(!move)
        return;
    uint8_t const board = owner(), piece = (uint8_t)((move - 1) / 4);
    DIRECTION dir = (DIRECTION)((move - 1) & 3);
    uint8_t cell = piece_cell(board, piece);
    uint8_t const body = state_byte(ACTOR_BYTE) & 63;
    NPC_ID actor = (NPC_ID)(NPC_MANUAL_FIRST + body - 1);
    if(!body || !npc_find(actor)) {
        uint8_t const to = landing(board, cell, dir);
        // A full pool, or a fight that broke in on the push, leaves no body to show: the
        // scarecrow is simply there.
        actor = body ? NPC_NONE
                     : npc_static_spawn({pixels(tile_at(board, cell)),
                                         (uint8_t)(NPC_STATIC_TRADE_SCARECROW_A + piece)});
        if(!actor) {
            finish(board, piece, to == NO_CELL ? cell : to);
            return;
        }
        npc_static_reserve(actor, pixels(tile_at(board, to)));
        write_state(ACTOR_BYTE, (uint8_t)(board << 6 | (actor - NPC_MANUAL_FIRST + 1)));
        sfx_play(SFX_BOULDER_ROLL);
    }

    uint8_t elapsed = (uint8_t)((state >> 4) + 1);
    if(elapsed == TILE) {
        cell = beyond(cell, dir);
        if(marked(BOARDS[board].rest, cell)) {
            npc_static_retire(actor);
            finish(board, piece, cell);
            return;
        }
        put_piece(board, piece, cell);
        dir = carried(board, cell, dir);
        elapsed = 0;
    }
    write_state(MOVE_BYTE, (uint8_t)(elapsed << 4 | (1 + 4 * piece + dir)));
    PixelPos at = pixels(tile_at(board, cell));
    if(dir == NORTH)
        at.y -= elapsed;
    else if(dir == EAST)
        at.x += elapsed;
    else if(dir == SOUTH)
        at.y += elapsed;
    else
        at.x -= elapsed;
    npc_static_place(actor, at);
}

RPG_NOINLINE void step(uint8_t board) {
    uint8_t const now = foot_cell(board), before = cell_at(board, game.previous_player_tile);
    if(now == before || solved(board))
        return;
    for(uint8_t i = 0; i < PLATE_LIMIT; ++i) {
        uint8_t const plate = BOARDS[board].plate[i];
        if(plate == NO_CELL)
            continue;
        if(plate == now)
            sfx_play(SFX_PLATE_DOWN, SFX_GRIND_OPEN);
        else if(plate == before)
            sfx_play(SFX_PLATE_UP, SFX_GRIND_CLOSE);
    }
}

} // namespace trade_board
