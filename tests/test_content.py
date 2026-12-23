"""Content checks: the village and forest clearing, the countryside south of the river with its
watchtower, the quarry and lowlands, the house interiors with the shop, the inn and the abandoned house, the boulder gate, the cave under the clearing, the laser vault, the
inscription shrine, the crystal cave, the ritual chamber and the tile semantics that
assets/maps/AUTHORING.md, AUTHORING_INTERIOR.md, AUTHORING_CAVE.md and AUTHORING_DUNGEON.md
describe."""

import copy
import re
import sys
import xml.etree.ElementTree as ET
from collections import deque
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from compile_dialog import load_scripts
from draw_building_tiles import draw_building_tiles
from generate_assets import (CHUNK_HEIGHT, CHUNK_WIDTH, collision_pixel_solid, load_world,
                             tileset, world_map_image)

maps, tiles, names = load_world(ROOT)
by_symbol = {m.symbol: m for m in maps}
assert set(by_symbol) == {
    "OUTDOOR", "VILLAGE_INTERIORS", "RITUAL", "VILLAGE_CAVES", "LASER_VAULT",
    "INSCRIPTION_SHRINE", "CRYSTAL_CAVE", "WATCHTOWER", "RUNIC_CAVE", "BARN", "BARN_CELLAR", "SOUTHERN_MINE",
    "SUNKEN_HALL", "ABBEY_INTERIORS", "STONEHAVEN_INTERIORS", "STONEHAVEN_FORTRESS", "MALREC_CELLAR",
    "ARCHIVE_VAULT", "UNDERCROFT", "HOLLOW_MOUNTAIN", "SEAL_CHAMBER", "VENLOR", "MIRROR_ROOM",
    "HALL_OF_CABINETS", "OLD_FOLD", "TARN_CAVE", "TOR_CAVE", "CRAG_CAVE", "STRAND_CAVE",
    "MILL_CELLAR", "LAKE_STORE", "QUARRY_STORE", "GRANARY_VAULT"}
m, interiors = by_symbol["OUTDOOR"], by_symbol["VILLAGE_INTERIORS"]
assert m.tileset == "world" and interiors.tileset == "house"
assert len(tiles) == 255 and 255 not in tiles and m.tiles is tiles
# Unpainted cells are the outside sentinel in every area.
for area in maps:
    area.tiles.setdefault(255, {"symbol": "OUTSIDE", "collision": 0xFFFF, "ambient": "none",
                                "phases": [None, None, None]})
start = names[m.spawn]["tx"], names[m.spawn]["ty"]
symbol = {tile["symbol"]: index for index, tile in tiles.items()}
symbol_index = dict(symbol)


def at(x, y):
    return m.data[y * m.width + x]


def position(name):
    return names[name]["tx"], names[name]["ty"]


def cells_of(name):
    return {(point["tx"], point["ty"]) for point in names[name]["points"]}


def adjacent(cell):
    x, y = cell
    return ((x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1))


def spread(seed, free, bits):
    """`seed`, grown along every run of set bits of `free` that it touches, in both directions. Each
    bit of an int is one pixel position of a row. The runs double in length with each step."""
    up, down, rise, fall = seed, seed, free, free
    shift = 1
    while shift < bits:
        up |= rise & (up << shift)
        down |= fall & (down >> shift)
        rise &= rise << shift
        fall &= fall >> shift
        shift <<= 1
    return up | down


class Ground:
    """Pixel-level walking over one map with the player's 8x8 foot box at (4, 8). Each pixel row of
    sprite positions is an int, one bit for each x, so that a walk fills whole runs at once."""

    def __init__(self, area, blocked=(), bodies=(), opened=()):
        self.width, self.height = area.width * 16, area.height * 16
        solid = bytearray(self.width * self.height)
        shapes = {}
        for ty in range(area.height):
            for tx in range(area.width):
                value = area.data[ty * area.width + tx]
                mask = 0xFFFF if (tx, ty) in blocked or value == 255 else area.tiles[value]["collision"]
                if not mask or (tx, ty) in opened:
                    continue
                if mask not in shapes:
                    shapes[mask] = [
                        bytes(1 if mask == 0xFFFF or collision_pixel_solid(mask, x, y) else 0 for x in range(16))
                        for y in range(16)
                    ]
                for y, row in enumerate(shapes[mask]):
                    offset = (ty * 16 + y) * self.width + tx * 16
                    solid[offset:offset + 16] = row
        # A position is clear when no solid pixel lies in columns 4 to 11 of rows 8 to 15 under it.
        digits = bytes.maketrans(b"\x00\x01", b"01")
        covered = []
        for y in range(self.height):
            row = int(solid[y * self.width:(y + 1) * self.width][::-1].translate(digits), 2)
            row |= row >> 1
            row |= row >> 2
            row |= row >> 4
            covered.append(row >> 4)
        pairs = [covered[y] | covered[y + 1] for y in range(self.height - 1)]
        quads = [pairs[y] | pairs[y + 2] for y in range(self.height - 3)]
        octets = [quads[y] | quads[y + 4] for y in range(self.height - 7)]
        columns = (1 << (self.width - 15)) - 1
        self.free = [~octets[y + 8] & columns for y in range(self.height - 15)]
        self.free += [0] * 15
        # Other actors, such as Bram, block with their own foot boxes at their sprite origins.
        for bx, by in ((x * 16, y * 16) for x, y in bodies):
            low = max(0, bx - 7)
            footprint = ((1 << (bx + 8)) - 1) ^ ((1 << low) - 1)
            for y in range(max(0, by - 7), min(self.height - 15, by + 8)):
                self.free[y] &= ~footprint

    def walk(self, cell, avoid=(), danger=None, check=True):
        """Every sprite position that the player can reach from standing on a tile, without the
        foot center ever entering a tile of `avoid`, or a position of `danger`, which is an int
        of x bits for each row. The start itself is never refused."""
        fx, fy = cell[0] * 16, cell[1] * 16
        assert not check or self.free[fy] >> fx & 1, cell
        rows = list(self.free)
        for ty, columns in foot_columns(avoid).items():
            for y in range(max(0, ty * 16 - 12), min(self.height, ty * 16 + 4)):
                rows[y] &= ~columns
        for y, columns in (danger or {}).items():
            rows[y] &= ~columns
        rows[fy] |= 1 << fx
        reach = [0] * self.height
        reach[fy] = spread(1 << fx, rows[fy], self.width)
        pending, queued = [fy], {fy}
        while pending:
            y = pending.pop()
            queued.discard(y)
            for ny in (y - 1, y + 1):
                if 0 <= ny < self.height:
                    entering = reach[y] & rows[ny]
                    if entering & ~reach[ny]:
                        reach[ny] = spread(reach[ny] | entering, rows[ny], self.width)
                        if ny not in queued:
                            queued.add(ny)
                            pending.append(ny)
        return Reach(reach, self.width)


def foot_columns(tiles):
    """For each tile row, the x bits of the positions whose foot center lies in one of `tiles`."""
    columns = {}
    for tx, ty in tiles:
        low = tx * 16 - 8
        bits = 0xFFFF << low if low >= 0 else 0xFFFF >> -low
        columns[ty] = columns.get(ty, 0) | bits
    return columns


class Reach:
    """The sprite positions that a walk reaches: an int of x bits for each pixel row."""

    def __init__(self, rows, width):
        self.rows, self.width = rows, width

    def tiles(self):
        """The tiles that hold the player's foot center at some reachable position."""
        by_row = {}
        for y, row in enumerate(self.rows):
            if row:
                by_row[(y + 12) >> 4] = by_row.get((y + 12) >> 4, 0) | row
        found = set()
        for ty, row in by_row.items():
            row <<= 8
            row |= row >> 1
            row |= row >> 2
            row |= row >> 4
            row |= row >> 8
            found |= {(tx, ty) for tx in range((row.bit_length() + 15) // 16) if row >> (tx * 16) & 1}
        return found

    def within(self, tiles):
        """The positions whose foot center lies in one of `tiles`."""
        columns = foot_columns(tiles)
        for y, row in enumerate(self.rows):
            row &= columns.get((y + 12) >> 4, 0)
            while row:
                low = row & -row
                yield low.bit_length() - 1, y
                row ^= low

    def reaches_edge(self, height):
        """Whether the sprite can stand against an edge of a map `height` pixels tall."""
        every = 0
        for row in self.rows:
            every |= row
        return bool(every & 1 or every >> (self.width - 16) & 1 or self.rows[0] or self.rows[height - 16])


def standing_tiles(reach):
    """The tiles that hold the player's foot center at some reachable position."""
    return reach.tiles()


def clear_tiles(area):
    """The fully walkable tiles painted in a map."""
    return {
        (i % area.width, i // area.width)
        for i, tile in enumerate(area.data)
        if tile != 255 and area.tiles[tile]["collision"] == 0
    }


def check_ladder_wall_tops(area):
    """Give a ladder on an interior wall a full cell above its opening for the wall top."""
    for y in range(area.height):
        for x in range(area.width):
            if area.tiles[area.data[y * area.width + x]]["symbol"] != "LADDER_UP":
                continue
            assert y > 0, f"{area.symbol}: ladder at {(x, y)} has no wall top"
            above = area.data[(y - 1) * area.width + x]
            cap = area.tiles[above]
            assert above == 255 or (cap["symbol"].startswith("EDGE_") and cap["collision"] == 0xFFFF), (
                f"{area.symbol}: ladder at {(x, y)} needs a one-cell wall top above it"
            )


for area in maps:
    # The void is unpainted. Cell 0x00 is blank until a tileset names it, so no map paints it.
    if area.tiles[0]["symbol"] == "ATLAS_00":
        assert 0 not in area.data, f"{area.symbol} paints the blank cell 0x00; leave the void unpainted"
    if area.tileset != "world":
        check_ladder_wall_tops(area)


def check_barn():
    def tile_on(area, cell):
        x, y = cell
        return area.tiles[area.data[y * area.width + x]]

    barn = by_symbol["BARN"]
    cellar = by_symbol["BARN_CELLAR"]
    assert barn.tileset == "house" and cellar.tileset == "dungeon"
    assert names["BarnDoor"]["handler"] == "enter_house"
    assert names["BarnExit"]["handler"] == "leave_house"
    hatch, aside = position("BarnHatch"), position("BarnCrateAside")
    push_from = (hatch[0] - 1, hatch[1])
    assert aside == (hatch[0] + 1, hatch[1])
    assert tile_on(barn, hatch)["symbol"] == "CRATE"
    entered = standing_tiles(Ground(barn).walk(position("BarnSpawn")))
    # The tool rack hangs on the back wall, in an alcove between the crates and a loose sack.
    rack = position("BarnToolRack")
    assert names["BarnToolRack"]["handler"] == "take_find"
    assert tile_on(barn, rack)["symbol"] == "WEAPONS" and rack[1] == 0
    assert (rack[0], rack[1] + 1) in entered, "the tool rack cannot be faced"
    assert tile_on(barn, (rack[0] + 1, rack[1] + 1))["symbol"] == "SACK"
    possible_pushes = {
        (dx, dy) for dx, dy in ((0, -1), (1, 0), (0, 1), (-1, 0))
        if tile_on(barn, (hatch[0] + dx, hatch[1] + dy))["collision"] == 0
        and (hatch[0] - dx, hatch[1] - dy) in entered
    }
    # The east pocket has no entrance of its own, so it cannot be used to push west.
    assert all(tile_on(barn, cell)["collision"] == 0xFFFF
               for cell in adjacent(aside) if cell != hatch)
    assert possible_pushes == {(1, 0)}
    assert push_from in entered and aside not in entered
    returned = (hatch[0], hatch[1] + 1)
    revealed = standing_tiles(Ground(barn, opened={hatch}, blocked={aside}).walk(returned))
    assert position("BarnExit") in revealed and hatch in revealed

    gate, plate, chest = (position("BarnCellar" + name) for name in ("Gate", "Plate", "Chest"))
    entrance = position("BarnCellarSpawn")
    assert tile_on(cellar, gate)["symbol"] == "GATE_FRONT"
    assert tile_on(cellar, plate)["symbol"] == "PRESSURE_PLATE"
    assert plate == (gate[0], gate[1] - 1)
    assert all(tile_on(cellar, (gate[0] + dx, gate[1]))["collision"] == 0xFFFF for dx in (-1, 1))
    route = standing_tiles(Ground(cellar).walk(entrance))
    assert plate in route and any(cell in route for cell in adjacent(chest))
    # Every rail cuts all routes to the reward until the return gate opens.
    rails = (("South", "Top", "Bottom"), ("East", "West", "East"),
             ("Neck", "West", "East"), ("North", "Top", "Bottom"))
    for name, start, end in rails:
        x1, y1 = position(f"BarnCellar{name}Rail{start}")
        x2, y2 = position(f"BarnCellar{name}Rail{end}")
        track = {(x, y) for x in range(x1, x2 + 1) for y in range(y1, y2 + 1)}
        assert all(tile_on(cellar, cell)["symbol"].startswith("SAW_RAIL_") for cell in track)
        blocked = standing_tiles(Ground(cellar, blocked=track).walk(entrance))
        assert plate not in blocked and not any(cell in blocked for cell in adjacent(chest))
    all_tracks = {(x, y) for y in range(cellar.height) for x in range(cellar.width)
                  if tile_on(cellar, (x, y))["symbol"].startswith("SAW_RAIL_")}
    shortcut = standing_tiles(Ground(cellar, opened={gate}, blocked=all_tracks).walk(entrance))
    assert plate in shortcut and any(cell in shortcut for cell in adjacent(chest))


check_barn()

# Every named world tile and its collision mask. Quadrant bits are TL 0-3, TR 4-7,
# BL 8-11, BR 12-15.
for index, name, mask in (
    (0x01, "TREE_PLUS_NORTH", 0xFF00),
    (0x02, "TREE_ROUND", 0x93FF), (0x03, "TREE_CLUMP_TOP_LEFT", 0xFFF0),
    (0x04, "TREE_CLUMP_TOP_RIGHT", 0xFF0F), (0x06, "GRASS_06", 0x0000),
    (0x07, "GRASS_07", 0x0000), (0x08, "GRASS_08", 0x0000),
    (0x09, "GRASS_09", 0x0000), (0x0A, "GRASS_0A", 0x0000),
    (0x0B, "HOLE_LADDER", 0x0000), (0x0C, "ROCK_FLAT", 0xFF00),
    (0x0D, "BOULDER_TALL", 0xFFFF), (0x0E, "ROCK_PILE", 0xFFFF),
    (0x10, "TREE_PLUS_WEST", 0xF0F0), (0x11, "TREE_PLUS_CENTER", 0xFFFF),
    (0x12, "TREE_PLUS_EAST", 0x0F0F), (0x13, "TREE_CLUMP_BOTTOM_LEFT", 0xF0FF),
    (0x14, "TREE_CLUMP_BOTTOM_RIGHT", 0x0FFF), (0x16, "GRASS_16", 0x0000),
    (0x17, "GRASS_17", 0x0000), (0x18, "WATER_TOP_LEFT", 0xFFFF),
    (0x19, "WATER_TOP", 0xFFFF), (0x1A, "WATER_TOP_RIGHT", 0xFFFF),
    (0x1B, "WATER_INNER_BOTTOM_RIGHT", 0xFFFF), (0x1C, "WATER_INNER_BOTTOM_LEFT", 0xFFFF),
    (0x1D, "WATER_TOP_INNER_BOTTOM_LEFT", 0xFFFF), (0x1E, "WATER_TOP_INNER_BOTTOM_RIGHT", 0xFFFF),
    (0x1F, "WATER_INNER_TOP_RIGHT_BOTTOM_LEFT", 0xFFFF), (0x20, "TREE", 0xFFC6),
    (0x21, "TREE_PLUS_SOUTH", 0x00FF), (0x23, "TREE_SPLIT_HORIZONTAL", 0xFFFF),
    (0x24, "TREE_SPLIT_VERTICAL", 0xFFFF), (0x26, "FLOWERS_26", 0x0000),
    (0x27, "FLOWERS_27", 0x0000), (0x28, "WATER_LEFT", 0xFFFF),
    (0x29, "WATER", 0xFFFF), (0x2A, "WATER_RIGHT", 0xFFFF),
    (0x2B, "WATER_INNER_TOP_RIGHT", 0xFFFF), (0x2C, "WATER_INNER_TOP_LEFT", 0xFFFF),
    (0x2D, "WATER_BOTTOM_INNER_TOP_LEFT", 0xFFFF), (0x2E, "WATER_BOTTOM_INNER_TOP_RIGHT", 0xFFFF),
    (0x2F, "WATER_INNER_TOP_LEFT_BOTTOM_RIGHT", 0xFFFF),
    (0x32, "POT", 0xFFC6),
    (0x33, "POT_BROKEN", 0xFF00), (0x34, "ROCK_SMALL", 0xFF00),
    (0x35, "ROCKS", 0xFFFF), (0x36, "BOULDER", 0xFFFF),
    (0x37, "BOULDER_CRACKED", 0xFFFF), (0x38, "WATER_BOTTOM_LEFT", 0xFFFF),
    (0x39, "WATER_BOTTOM", 0xFFFF), (0x3A, "WATER_BOTTOM_RIGHT", 0xFFFF),
    (0x3B, "WATER_LEFT_INNER_TOP_RIGHT", 0xFFFF), (0x3C, "WATER_LEFT_INNER_BOTTOM_RIGHT", 0xFFFF),
    (0x3D, "WATER_RIGHT_INNER_TOP_LEFT", 0xFFFF), (0x3E, "WATER_RIGHT_INNER_BOTTOM_LEFT", 0xFFFF),
    (0x3F, "WATER_CALM", 0xFFFF),
    (0x41, "SIGN", 0xFFFF), (0x42, "CHEST_CLOSED", 0xFFC6),
    (0x43, "CHEST_OPEN", 0xFFC6), (0x44, "ROAD_PATCH", 0x0000),
    (0x45, "ROAD_N", 0x0000), (0x46, "ROAD_E", 0x0000),
    (0x47, "ROAD_NE", 0x0000), (0x48, "CLIFF_TOP_LEFT", 0x0FFF),
    (0x49, "CLIFF_TOP", 0x00FF), (0x4A, "CLIFF_TOP_RIGHT", 0xF0FF),
    (0x4B, "CLIFF_INNER_TOP_LEFT", 0x000F), (0x4C, "CLIFF_INNER_TOP_RIGHT", 0x00F0),
    (0x4E, "ROOF_FLAT_CHIMNEY", 0xFFFF), (0x4F, "ROOF_SLOPE_CHIMNEY", 0xCF0C),
    (0x50, "ROAD_INNER_NW", 0x0000),
    (0x51, "ROAD_INNER_NE", 0x0000), (0x52, "ROAD_INNER_SW", 0x0000),
    (0x53, "ROAD_INNER_SE", 0x0000), (0x54, "ROAD_S", 0x0000),
    (0x55, "ROAD_NS", 0x0000), (0x56, "ROAD_ES", 0x0000),
    (0x57, "ROAD_NES", 0x0000), (0x58, "CLIFF_LEFT", 0x0F0F),
    (0x59, "GRASS_59", 0x0000), (0x5A, "CLIFF_RIGHT", 0xF0F0),
    (0x60, "BRIDGE_WEST", 0x0000), (0x61, "BRIDGE_HORIZONTAL", 0x0000),
    (0x62, "BRIDGE_EAST", 0x0000), (0x64, "ROAD_W", 0x0000),
    (0x65, "ROAD_NW", 0x0000), (0x66, "ROAD_EW", 0x0000),
    (0x67, "ROAD_NEW", 0x0000), (0x68, "CLIFF_WALL_LEFT", 0xFFFF),
    (0x69, "CLIFF_WALL", 0xFFFF), (0x6A, "CLIFF_WALL_RIGHT", 0xFFFF),
    (0x6B, "CLIFF_WALL_ALT", 0xFFFF), (0x6E, "BOULDER_BIG_TOP_LEFT", 0xFFFF),
    (0x6F, "BOULDER_BIG_TOP_RIGHT", 0xFFFF),
    (0x71, "BRIDGE_VERTICAL", 0x0000),
    (0x74, "ROAD_SW", 0x0000), (0x75, "ROAD_NSW", 0x0000),
    (0x76, "ROAD_ESW", 0x0000), (0x77, "ROAD_NESW", 0x0000),
    (0x78, "CLIFF_RAMP", 0x0000), (0x79, "CLIFF_CAVE", 0x0000),
    (0x7A, "CLIFF_MINE", 0x0000), (0x7E, "BOULDER_BIG_BOTTOM_LEFT", 0xFFFF),
    (0x7F, "BOULDER_BIG_BOTTOM_RIGHT", 0xFFFF), (0x88, "FENCE_HORIZONTAL", 0xFF00),
    (0x89, "FENCE_VERTICAL", 0x0F0F), (0x8A, "FENCE_END_WEST", 0xFF00),
    (0x8B, "FENCE_END_EAST", 0xFF00), (0x8C, "FENCE_END_NORTH", 0x0F00),
    (0x8D, "FENCE_END_SOUTH", 0x0F0F), (0x98, "FENCE_TOP_LEFT", 0xFF00),
    (0x99, "FENCE_TOP_RIGHT", 0x0F00), (0xA8, "FENCE_BOTTOM_LEFT", 0xFF0F),
    (0xA9, "FENCE_BOTTOM_RIGHT", 0x0F0F), (0xAB, "PARAPET_LEFT", 0xFFFF),
    (0xAC, "PARAPET", 0xFFFF), (0xAD, "PARAPET_RIGHT", 0xFFFF),
    (0x82, "ROOF_SLOPE_FILL_LEFT", 0xFFFF), (0x83, "ROOF_SLOPE_FILL_RIGHT", 0xFFFF),
    (0x95, "ROOF_RAKE_LEFT", 0xFFFF), (0x96, "ROOF_RAKE_RIGHT", 0xFFFF),
    (0xBC, "WALL_SLIT", 0xFFFF),
    (0xCC, "DOOR_ARCHED", 0xFFFF),
    (0xD7, "RUIN_PILLAR", 0xFFC6), (0xD8, "RUIN_PILLAR_BROKEN", 0xFF00),
    (0xD9, "RUIN_WALL", 0xFFFF), (0xDA, "RUIN_BLOCK", 0xFFC6),
    # The abandoned quarry and the lowlands beyond it.
    (0x05, "RUNNER_LEVER", 0xFFFF),
    (0x5D, "STUMP", 0xFF00), (0x63, "LOG_LEFT", 0xFF00), (0x6C, "TREE_OAK_TOP_LEFT", 0xFFF0),
    (0x6D, "TREE_OAK_TOP_RIGHT", 0xFF0F), (0x73, "LOG_RIGHT", 0xFF00), (0x7C, "TREE_OAK_BOTTOM_LEFT", 0xF0FF),
    (0x7D, "TREE_OAK_BOTTOM_RIGHT", 0x0FFF), (0x9D, "CUT_BLOCK", 0xFFC6),
    (0x9E, "CUT_BLOCKS", 0xFFC6), (0x9F, "QUARRY_TOOLS", 0xFF00),
    (0xAE, "MINECART_LOADED", 0xFFC6), (0xAF, "MINECART_TIPPED", 0xFFC6),
    (0xBA, "HOIST_TOP", 0x0F0F),
    (0xBF, "MINECART", 0xFFC6), (0xCB, "MINECART_CROOKED", 0xFFC6),
    (0x5E, "STUMP_HORSE", 0xFF00),
    (0xCA, "HOIST_BASE", 0xFFFF),
    (0xCE, "PATH_BROKEN", 0x0000), (0xDB, "RAIL_HORIZONTAL", 0x0000),
    (0xDC, "RAIL_VERTICAL", 0x0000), (0xDD, "STONE_FLOOR_A", 0x0000), (0xDE, "STONE_FLOOR_B", 0x0000),
    # The abbey.
    (0x93, "BELFRY", 0xFFFF), (0x97, "ROSE_WINDOW", 0xFFFF), (0xA7, "ROOF_FINIAL", 0xC600),
    (0xB8, "FOUNTAIN_TOP_LEFT", 0xFF00), (0xB9, "FOUNTAIN_TOP_RIGHT", 0xFF00),
    (0xC8, "FOUNTAIN_BOTTOM_LEFT", 0xFFFF), (0xC9, "FOUNTAIN_BOTTOM_RIGHT", 0xFFFF),
    (0xBB, "BEEHIVE", 0xFFC6), (0xBD, "VEGETABLE_BED", 0xFFFF), (0xBE, "GRAVESTONE", 0xFF00),
):
    assert tiles[index]["symbol"] == name and tiles[index]["collision"] == mask, name
    assert not tiles[index]["portal"]
assert sum(not t["symbol"].startswith("ATLAS_") for index, t in tiles.items() if index != 255) == 188
# Unnamed cells are solid, except the shaped roof pieces.
SHAPED_UNNAMED = {0x81: 0xC600, 0x90: 0xF660, 0x92: 0xCF0C}
for index, tile in tiles.items():
    if tile["symbol"].startswith("ATLAS_"):
        assert tile["collision"] == SHAPED_UNNAMED.get(index, 0xFFFF), tile["symbol"]
# Road pieces: one per set of connected sides, at 0x44 + the side bits (N 1, E 2, S 4, W 8).
for bits in range(16):
    sides = "".join(c for c, bit in zip("NESW", (1, 2, 4, 8)) if bits & bit) or "PATCH"
    assert symbol["ROAD_" + sides] == 0x44 + (bits // 4) * 16 + bits % 4
ROADS = {index for name, index in symbol.items() if name.startswith("ROAD_")}
BRIDGES = {index for name, index in symbol.items() if name.startswith("BRIDGE_")}
WATER = {index for name, index in symbol.items() if name.startswith(("WATER", "SHOAL"))}


TREE_SEAMS = {
    0x02: (None, None, None, None),
    0x23: ("H", "H", None, None),
    0x24: (None, None, "V", "V"),
    0x03: (None, "H", None, "V"),
    0x04: ("H", None, None, "V"),
    0x13: (None, "H", "V", None),
    0x14: ("H", None, "V", None),
    0x01: (None, None, None, "V"),
    0x10: (None, "H", None, None),
    0x11: ("H", "H", "V", "V"),
    0x12: ("H", None, None, None),
    0x21: (None, None, "V", None),
}
SIDES = {0: (-1, 0), 1: (1, 0), 2: (0, -1), 3: (0, 1)}
OPPOSITE = {0: 1, 1: 0, 2: 3, 3: 2}


def seam(value, side):
    return TREE_SEAMS[value][side] if value in TREE_SEAMS else None


def check_terrain(area):
    """The road, water, bridge and tree rules of AUTHORING.md, for an outdoor map."""
    def at(x, y):
        return area.data[y * area.width + x]

    def road_like(x, y):
        return 0 <= x < area.width and 0 <= y < area.height and at(x, y) in ROADS | BRIDGES

    def wet(x, y):
        # Bridges stand in water, and water continues beyond the map edge.
        return not (0 <= x < area.width and 0 <= y < area.height) or at(x, y) in WATER | BRIDGES

    m = area
    for y in range(m.height):
        for x in range(m.width):
            value = at(x, y)
            if value in ROADS and 0x44 <= value <= 0x77 and value % 16 in (4, 5, 6, 7):
                bits = (value - 0x44) // 16 * 4 + value % 16 - 4
                want = (
                    road_like(x, y - 1)
                    | road_like(x + 1, y) << 1
                    | road_like(x, y + 1) << 2
                    | road_like(x - 1, y) << 3
                )
                assert bits == want, f"road piece at {(x, y)} does not match its neighbors"
            if value in WATER | BRIDGES:
                assert any(
                    all(wet(x + ox + i, y + oy + j) for i in (0, 1) for j in (0, 1))
                    for ox in (-1, 0)
                    for oy in (-1, 0)
                ), f"water at {(x, y)} is one tile wide"
            if value in BRIDGES:
                name = tiles[value]["symbol"]
                if name in ("BRIDGE_WEST", "BRIDGE_HORIZONTAL", "BRIDGE_EAST"):
                    assert wet(x, y - 1) and wet(x, y + 1), f"bridge at {(x, y)} is not over water"
                else:
                    assert wet(x - 1, y) and wet(x + 1, y), f"bridge at {(x, y)} is not over water"
    assert ROADS & set(m.data) and WATER & set(m.data)
    # The piles of an east-to-west bridge stand in the water cell below each of its deck cells, and
    # nowhere else. They are water: solid, and part of the river for the pieces around them.
    PILES = {"BRIDGE_WEST": "WATER_PILES_WEST", "BRIDGE_HORIZONTAL": "WATER_PILES", "BRIDGE_EAST": "WATER_PILES_EAST"}
    pile_tiles = {symbol_index[name] for name in PILES.values()}
    assert all(tiles[index]["collision"] == 0xFFFF for index in pile_tiles)
    for y in range(m.height):
        for x in range(m.width):
            deck = tiles[at(x, y)]["symbol"]
            if deck in PILES:
                assert at(x, y + 1) == symbol_index[PILES[deck]], f"no piles under the bridge at {(x, y)}"
            if at(x, y) in pile_tiles:
                above = tiles[at(x, y - 1)]["symbol"]
                assert PILES.get(above) == tiles[at(x, y)]["symbol"], f"piles at {(x, y)} stand under no bridge"
    round_trees = {
        (x, y) for y in range(m.height) for x in range(m.width) if at(x, y) == 0x02
    }
    for x, y in round_trees:
        for nx, ny in ((x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1)):
            assert (nx, ny) not in round_trees, f"TREE_ROUND at {(x, y)} touches another"
    # Tree seams: each side of a tree piece is empty, H or V. Neighbors must match. The map
    # edge matches anything, because the forest continues beyond it. Mirrors AUTHORING.md.
    for y in range(m.height):
        for x in range(m.width):
            value = at(x, y)
            for side, (dx, dy) in SIDES.items():
                nx, ny = x + dx, y + dy
                if not (0 <= nx < m.width and 0 <= ny < m.height) or 255 in (value, at(nx, ny)):
                    continue
                assert seam(value, side) == seam(at(nx, ny), OPPOSITE[side]), (
                    f"tree seam mismatch at {(x, y)} side {side}"
                )


check_terrain(m)
assert BRIDGES & set(m.data)


def wet(x, y):
    # Bridges stand in water, and water continues beyond the map edge.
    return not (0 <= x < m.width and 0 <= y < m.height) or at(x, y) in WATER | BRIDGES


def connected_tiles(origin, allowed):
    """All tiles connected to the origin through the given terrain types."""
    assert at(*origin) in allowed
    reached, queue = {origin}, deque([origin])
    while queue:
        for x, y in adjacent(queue.popleft()):
            if (0 <= x < m.width and 0 <= y < m.height and (x, y) not in reached
                    and at(x, y) in allowed):
                reached.add((x, y))
                queue.append((x, y))
    return reached


def perimeter(cells):
    return {step for cell in cells for step in adjacent(cell) if step not in cells}


sea = connected_tiles((m.width - 1, 0), WATER | BRIDGES)
open_sea = {cell for cell in sea if at(*cell) in WATER}
islet_tiles = {index for index, tile in tiles.items() if tile["symbol"].startswith("GRASS_")}
islet_tiles.add(symbol["TREE_ROUND"])


def check_ground(area, origin):
    """The rules of an outdoor map's ground: the player kept off the edge, every
    marker reached, no walled-off play space and uncrowded scenery. Returns the tiles that the player
    can stand on."""
    def at(x, y):
        return area.data[y * area.width + x]

    assert {0x06, 0x07, 0x16, 0x17} <= set(area.data), "outdoor floors vary across grass"
    assert {0x08, 0x09, 0x0A, 0x59} <= set(area.data), "outdoor floors use sparse grass too"
    assert 255 not in area.data, "the outdoor map has unpainted ground"

    # The player cannot reach the edge of the map, and every marker is reachable.
    ground = Ground(area)
    # A cave mouth or a mine door takes the player away as they step onto it, so no walk goes
    # through one to the raised ground behind it.
    passages = {position(name) for name, o in names.items()
                if o["area"] == area.area and o["handler"] in ("take_passage", "burglar_door")}
    walked = ground.walk(origin, avoid=passages)
    assert not walked.reaches_edge(ground.height), "the player can reach the edge of the map"
    seen = standing_tiles(walked)
    # The showman's hats take the traveler to the river's islets and back (test_trade_board.cpp).
    board = min(names["RiverBoard"]["points"], key=lambda point: (point["ty"], point["tx"]))
    islets = [(board["tx"] + dx, board["ty"] + 3) for dx in (7, 13)]
    for islet in islets:
        assert islet not in seen, f"the islet at {islet} can be walked to"
        seen |= standing_tiles(ground.walk(islet))
    for name, o in names.items():
        if o["area"] == area.area and len(o["points"]) == 1:
            cell = position(name)
            assert cell in seen or any(step in seen for step in adjacent(cell)), f"{name} cannot be reached"
    # Unreachable floor can be part of a plateau, a tiny forest gap or a grassy sea islet.
    cliff_outline = {
        index for index, tile in tiles.items() if tile["symbol"].startswith("CLIFF_") and tile["collision"]
    }
    accessible = seen | passages
    unreached = {
        (x, y) for y in range(area.height) for x in range(area.width)
        if tiles[at(x, y)]["collision"] == 0 and (x, y) not in accessible
    }
    while unreached:
        first = unreached.pop()
        pocket, queue = {first}, deque([first])
        while queue:
            for step in adjacent(queue.popleft()):
                if step in unreached:
                    unreached.remove(step)
                    pocket.add(step)
                    queue.append(step)
        if len(pocket) <= 2:
            continue
        rim = perimeter(pocket)
        map_rim = {(x, y) for x, y in rim if 0 <= x < area.width and 0 <= y < area.height}
        # Raised ground behind a border cliff can continue off the map.
        if rim - map_rim and any(at(*cell) in cliff_outline for cell in map_rim):
            continue
        if at(*first) in islet_tiles and rim & open_sea:
            islet = connected_tiles(first, islet_tiles)
            if len(islet) <= CHUNK_WIDTH * CHUNK_HEIGHT and perimeter(islet) <= open_sea:
                continue
        outline, queue = set(pocket), deque(pocket)
        while queue:
            for x, y in adjacent(queue.popleft()):
                if (0 <= x < area.width and 0 <= y < area.height and (x, y) not in outline
                        and (x, y) not in passages and at(x, y) != 255 and at(x, y) not in cliff_outline):
                    assert (x, y) not in seen, f"walled-off ground near {first}"
                    outline.add((x, y))
                    queue.append((x, y))
    # Open ground stays between the barriers' trees and rocks.
    scenery = {index for index, tile in tiles.items()
               if tile["symbol"].startswith(("TREE", "ROCK", "BOULDER"))}
    for top in range(area.height - 7):
        for left in range(area.width - 7):
            count = sum(at(left + x, top + y) in scenery for x in range(8) for y in range(8))
            assert count <= 40, f"trees and rocks crowd the 8x8 block at {(left, top)}: {count}"
    # Stands of trees take natural shapes: lone four-tree clumps never repeat close together.
    clumps = [(x, y) for y in range(area.height - 1) for x in range(area.width - 1)
              if (at(x, y), at(x + 1, y), at(x, y + 1), at(x + 1, y + 1)) == (0x03, 0x04, 0x13, 0x14)]
    for i, (x, y) in enumerate(clumps):
        for u, v in clumps[i + 1:]:
            assert max(abs(u - x), abs(v - y)) > 6, f"repeated tree clumps at {(x, y)} and {(u, v)}"
    return seen


QUARTERS = ("north_west", "north_east", "south_west", "south_east")
RAIL_DECOR = ("rail_end_north", "rail_end_south", "rail_end_east", "rail_end_west", "rail_east_north")
assert {o["handler"] for o in m.objects if o["handler"]} == {
    "stone_rest", "oak_cut", "quarry_brake", "quarry_runoff", "meadow_survey", "meadow_ash",
    "mine_warning",
    "mine_spill", "mine_trail",
    "venlor_door", "venlor_notice", "soles_board",
    "camp_trail", "decor_camp_footprints", "decor_camp_bootprints", "crooked_cart", "decor_wheel_rut",
    "quarry_hoist",
    "bridge_deck", "runner", "mine_torch", "bridge_work", "ford_float", "ford_rod",
    "baker_door", "carriers_hall_door", "clockmaker_door", "enter_house", "garrick_door", "gatehouse_door", "landslide", "lights_out_cave_entrance",
    "moon_pennant", "moon_road", "moon_road_north",
    "nessa_call", "open_chest", "show_message", "take_find",
    "take_passage", "rose_hall_door", "rose_board", "rose_bridge_figure", "rose_field", "rose_fold_door",
    "rose_green", "rose_river_note", "rose_stool", "weaver_door",
    "bertram_plaque", "bertram_shore", "bertram_thread",
    "bess_door", "burglar_cart", "burglar_cart_region", "burglar_door", "burglar_square_sack",
    "burglar_stakeout", "granary_door"} | {
    f"decor_{name}" for name in RAIL_DECOR} | {
    f"{kind}_{quarter}" for kind in ("decor_scorch", "mine_mark") for quarter in QUARTERS}
# The cells that a handler lays an overlay decoration on, by handler.
decor = {}
for o in m.objects:
    if (o["handler"] or "").startswith(("decor_", "mine_mark_")):
        for point in o["points"]:
            cell = point["tx"], point["ty"]
            assert cell not in decor, f"two decorations on {cell}"
            decor[cell] = o["handler"]
# A decoration lies on open ground, and plays as that ground does.
assert all(tiles[at(*cell)]["collision"] == 0 for cell in decor)
assert {o["handler"] for o in interiors.objects if o["handler"]} == {
    "alden_bed", "bertram_ballad", "rat_table", "rat_hall", "rat_wreck",
    "abandoned_house_mirror", "inn_bed", "inn_counter", "inn_mending_box", "inn_taken_bed",
    "leave_house", "open_chest", "shop_counter", "take_find", "take_passage"}
# The stone guardian lies across the road south as fallen rock. Its header lists the ground that
# shows once the rocks have left, which is the map that the ground rules judge: everything must be
# reachable once it has fallen.
guardian_ground = re.search(r"LANDSLIDE_GROUND\[.*?= \{(.*?)\n\};",
                            (ROOT / "src/logic/stone_guardian.h").read_text(), re.DOTALL).group(1)
landslide = sorted(cells_of("Landslide"), key=lambda cell: (cell[1], cell[0]))
opened_data = list(m.data)
entries = re.findall(r"LANDSLIDE_KEEP|TILE_\w+", guardian_ground)
assert len(entries) == len(landslide) == 16
for (x, y), name in zip(landslide, entries):
    if name != "LANDSLIDE_KEEP":
        opened_data[y * m.width + x] = symbol[name.removeprefix("TILE_")]
open_road = copy.copy(m)
open_road.data = opened_data
check_terrain(open_road)
opened_seen = check_ground(open_road, start)
# While the rocks lie there, the ground reached from the spawn is held to the same edge rule, and
# it ends above them.
closed = Ground(m).walk(start, avoid={position(name) for name, o in names.items()
                                      if o["area"] == m.area and o["handler"] == "take_passage"})
seen = standing_tiles(closed)
assert seen <= opened_seen

# The ford and the orchard (docs/game_logic.md, 2.22 and 2.23). The causeway reaches from
# the south bank to the rock where the rod jams. The river is three tiles deep west of the rock
# and two tiles deep above it, so the bridge is the only crossing.
rock = position("FordRock")
slabs = {symbol_index["STONE_FLOOR_A"], symbol_index["STONE_FLOOR_B"]}
assert at(*rock) in slabs
assert at(rock[0] + 1, rock[1]) in slabs
assert at(rock[0] - 1, rock[1] + 1) in slabs
for dx in (0, 1):
    assert at(rock[0] + dx, rock[1] + 1) not in WATER | BRIDGES
    assert at(rock[0] + dx, rock[1] - 1) in WATER and at(rock[0] + dx, rock[1] - 2) in WATER
assert all(at(rock[0] - 1, rock[1] + dy) in WATER for dy in (-2, -1, 0))
bench = position("FordBench")
assert at(rock[0] + 3, rock[1]) in WATER and at(bench[0], bench[1] + 1) in WATER
# Water around the causeway draws its south bank and joins the river's bends.
for dx, dy, name in (
    (-3, -2, "WATER_TOP_LEFT"),
    (-3, -1, "WATER_INNER_TOP_LEFT"),
    (-2, 0, "WATER_INNER_BOTTOM_RIGHT"),
    (-1, -1, "WATER_INNER_BOTTOM_RIGHT"),
    (-1, 0, "WATER_BOTTOM_RIGHT"),
    (0, -1, "WATER_BOTTOM"),
    (1, -1, "WATER_BOTTOM"),
    (2, -1, "WATER_INNER_TOP_RIGHT_BOTTOM_LEFT"),
    (2, 0, "WATER_BOTTOM_LEFT"),
):
    assert at(rock[0] + dx, rock[1] + dy) == symbol_index[name]
# The ferryman's bench, the cloak's chest and both quests' people stand on ground that holds them,
# and everything that a traveler takes, examines or talks to has a reachable side. The float and
# the rod are in the water, one beside the bank and one beside the causeway's rock.
for name in ("FordRock", "FordCoil", "FordBench", "TessaPost", "OrchardHeart", "HamlinBank"):
    cell = position(name)
    assert tiles[at(*cell)]["collision"] == 0 and cell in opened_seen, name
for name in ("FordFloat", "FordRodSnag", "FordBenchLog", "RiverChest", "OrchardRoots",
             "OrchardHollow", "OrchardBlock",
             "OrchardRack", "MeadowGateHorn"):
    cell = position(name)
    assert tiles[at(*cell)]["collision"] != 0, f"{name} must stand on a solid thing"
    assert any(side in opened_seen for side in adjacent(cell)), f"{name} cannot be reached"
# Tessa waits outside the orchard's fence, east of the gap that is its gate, with the road behind
# her. The gate is the one way through the fence, and the orchard inside is open ground.
heart, post = position("OrchardHeart"), position("TessaPost")
assert post[0] > heart[0] and post in opened_seen and heart in opened_seen
fence_x = post[0] - 1
gap = [y for y in range(heart[1] - 4, heart[1] + 4) if tiles[at(fence_x, y)]["collision"] == 0]
assert gap and post[1] in gap and len(gap) == 2, "the fence's gate must be a gap two tiles tall"
south = cells_of("SouthClearing")
assert len(seen & south) > 80, "the southern clearing is not open"

# The Bell of the Dead (docs/game_logic.md, 2.24). The oldest grave and the hare-boots oak are
# solid things with a reachable side. The graveyard region holds the grave and the tile in front of
# it, where the traveler stands, and the honor guard's and the garden ghost's places are open ground
# that the traveler reaches.
grave = position("OldestGrave")
grave_cells = cells_of("Grave")
assert grave in grave_cells and (grave[0], grave[1] + 1) in grave_cells & opened_seen
assert names["OldestGrave"]["handler"] == names["OakBoots"]["handler"] == "take_find"
for name in ("OldestGrave", "OakBoots"):
    cell = position(name)
    assert tiles[at(*cell)]["collision"] != 0, f"{name} must stand on a solid thing"
    assert any(side in opened_seen for side in adjacent(cell)), f"{name} cannot be reached"
for name in ("BellGuard", "GardenGhost"):
    cell = position(name)
    assert tiles[at(*cell)]["collision"] == 0 and cell in opened_seen, name
# The scene walks the honor guard in from the east along the grave's row and raises the ghost one
# tile north of the grave, so that row and the tiles above the grave are open ground.
guard = position("BellGuard")
assert guard[1] == grave[1] and guard[0] > grave[0]
assert all(tiles[at(x, grave[1])]["collision"] == 0 for x in range(grave[0] + 1, guard[0] + 1))
assert tiles[at(grave[0], grave[1] - 1)]["collision"] == 0

# The boulder gate. The boulders are the only thing between the clearing and the village, and no
# order of pushes can ever trap the player in the clearing.
gate = cells_of("BoulderGate")
boulders = frozenset(position(f"Boulder{letter}") for letter in "ABCD")
assert boulders <= gate
spawn_side, village_side = position("GateMouth"), position("ClearingExit")
assert not (gate & {spawn_side, village_side})
# A boulder stays in the chunk of its site, and a chunk's boulders unload together. The whole
# gate lies in one chunk, so walking away restores the opening arrangement, never a part of it.
assert len({(x // CHUNK_WIDTH, y // CHUNK_HEIGHT) for x, y in gate}) == 1
for x, y in gate:
    for nx, ny in ((x + dx, y + dy) for dx in (-1, 0, 1) for dy in (-1, 0, 1)):
        # Whole or empty cells make the gate behave exactly as a grid puzzle.
        assert tiles[at(nx, ny)]["collision"] in (0, 0xFFFF), f"partial tile beside the gate at {(nx, ny)}"
assert all(tiles[at(*cell)]["collision"] == 0 for cell in boulders)
sealed = standing_tiles(Ground(m, blocked=gate).walk(start))
assert village_side not in sealed and not any(
    cell in sealed for cell in cells_of("PathEast")
), "the clearing has a way out around the boulders"
# Each clearing has its own way to the village: neither leads to the other.
assert not sealed & south, "the southern clearing opens off the starting clearing"
beside = standing_tiles(Ground(m, blocked=gate).walk(village_side))
assert len(beside & south) > 80 and start not in beside, (
    "the southern clearing is not reached from the village alone"
)
assert village_side not in standing_tiles(Ground(m, blocked=boulders).walk(start)), "the boulders do not block the way"

floor = {(x, y) for y in range(m.height) for x in range(m.width) if tiles[at(x, y)]["collision"] == 0}


# Only the boulders' gate changes as they are pushed. The floor outside it is searched a piece at a
# time: each connected piece is one node, known by its number, beside the gate cells that touch it.
piece_of, piece_low, piece_gates, gate_pieces = {}, [], [], {}
for first in sorted(floor - gate):
    if first in piece_of:
        continue
    piece_of[first] = len(piece_low)
    piece_low.append(first)
    piece_gates.append(set())
    queue = deque([first])
    while queue:
        for step in adjacent(queue.popleft()):
            if step in gate and step in floor:
                piece_gates[-1].add(step)
                gate_pieces.setdefault(step, set()).add(piece_of[first])
            elif step in floor and step not in piece_of:
                piece_of[step] = piece_of[first]
                queue.append(step)


def region_from(cell, stones):
    """The floor that the player reaches from `cell` around `stones`: the gate cells and the
    numbers of the pieces of outside floor."""
    assert cell in floor, cell
    first = piece_of[cell] if cell in piece_of else cell
    seen, stack = {first}, [first]
    while stack:
        node = stack.pop()
        if isinstance(node, int):
            links = piece_gates[node]
        else:
            links = gate_pieces.get(node, set()) | {step for step in adjacent(node) if step in gate and step in floor}
        for link in links:
            if link not in seen and link not in stones:
                seen.add(link)
                stack.append(link)
    return seen


def region_holds(region, cell):
    return (piece_of[cell] if cell in piece_of else cell) in region


def region_low(region):
    """The smallest cell of a region, which names it."""
    return min(piece_low[node] if isinstance(node, int) else node for node in region)


def push_states(cell, stones):
    """Every arrangement of boulders and player region reachable by pushing, as a graph."""
    first = (stones, region_low(region_from(cell, stones)))
    index, states, edges, depth = {first: 0}, [first], [], [0]
    i = 0
    while i < len(states):
        stones, anchor = states[i]
        reach = region_from(anchor, stones)
        out = []
        for stone in stones:
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                behind = (stone[0] - dx, stone[1] - dy)
                ahead = (stone[0] + dx, stone[1] + dy)
                if not region_holds(reach, behind) or ahead not in gate or ahead not in floor or ahead in stones:
                    continue
                moved = (stones - {stone}) | {ahead}
                key = (moved, region_low(region_from(stone, moved)))
                if key not in index:
                    index[key] = len(states)
                    states.append(key)
                    depth.append(depth[i] + 1)
                out.append(index[key])
        edges.append(out)
        i += 1
    return states, edges, depth


def every_state_escapes(cell):
    """Fewest pushes to the village side, asserting that no push can remove that way out."""
    states, edges, depth = push_states(cell, boulders)
    goal = [region_holds(region_from(anchor, stones), village_side) for stones, anchor in states]
    back = [[] for _ in states]
    for i, out in enumerate(edges):
        for j in out:
            back[j].append(i)
    good, queue = list(goal), deque(i for i, found in enumerate(goal) if found)
    while queue:
        j = queue.popleft()
        for i in back[j]:
            if not good[i]:
                good[i] = True
                queue.append(i)
    assert all(good), f"the boulders can trap the player who starts at {cell}"
    return min(depth[i] for i, found in enumerate(goal) if found), len(states)


pushes, states = every_state_escapes(start)
assert 4 <= pushes <= 8 and states > 50, ("the puzzle should be simple but not trivial", pushes, states)
# The boulders restart with the player outside the gate on either side: after a load, which moves
# a player in the gate to a mouth, or after walking away. From the village side too, the player
# can push a way into the clearing and back out.
every_state_escapes(spawn_side)
every_state_escapes(village_side)
returning, _, _ = push_states(village_side, boulders)
assert any(region_holds(region_from(anchor, stones), spawn_side) for stones, anchor in returning), (
    "the clearing cannot be entered from the village side"
)

# The traveler remarks on the boulders only when one can be seen while the words show. The
# dialog leaves the top of the screen, centered on the player, and a portrait and name cover its
# left half. Wherever the remark can fire, a boulder stands there with at least three quarters of
# its height showing, and nobody gets next to a boulder without passing that way.
DIALOG_VIEW_HEIGHT = 64 - 31
sight = cells_of("BoulderSight")
fired = 0
for x, y in Ground(m).walk(start).within(sight):
    fired += 1
    left = min(max(x - (128 - 16) // 2, 0), m.width * 16 - 128)
    top = min(max(y - (DIALOG_VIEW_HEIGHT - 16) // 2, 0), m.height * 16 - DIALOG_VIEW_HEIGHT)
    assert any(left + 64 <= bx * 16 <= left + 128 - 16
               and min(by * 16 + 16, top + DIALOG_VIEW_HEIGHT) - max(by * 16, top) >= 12
               for bx, by in boulders), f"no boulder in view from {(x, y)}"
assert fired, "the boulder remark cannot fire"
unnoticed = standing_tiles(Ground(m).walk(start, avoid=sight))
assert not any(step in unnoticed for boulder in boulders for step in adjacent(boulder)), (
    "a boulder can be reached without the remark"
)

# A fence beside a solid barrier closes nothing. No fence runs more than two cells with a barrier
# along one side. A vertical fence stands on the left half of its cells, so a barrier on its east
# leaves ground showing between them, and is allowed.
FENCE_CORNERS = ("TOP_LEFT", "TOP_RIGHT", "BOTTOM_LEFT", "BOTTOM_RIGHT")
FENCE_LINES = (
    # The pieces of a run, the step along it, and the sides where a barrier makes it redundant.
    (("HORIZONTAL", "END_WEST", "END_EAST") + FENCE_CORNERS, (1, 0), ((0, -1), (0, 1))),
    (("VERTICAL", "END_NORTH", "END_SOUTH") + FENCE_CORNERS, (0, 1), ((-1, 0),)),
)


def redundant_fences(area):
    def piece(x, y):
        if not (0 <= x < area.width and 0 <= y < area.height):
            return None
        tile = area.tiles.get(area.data[y * area.width + x])
        return tile["symbol"] if tile else None

    def barrier(x, y):
        if not (0 <= x < area.width and 0 <= y < area.height):
            return True
        name = piece(x, y)
        return bool(name and not name.startswith("FENCE_")
                    and area.tiles[area.data[y * area.width + x]]["collision"])

    found = []
    for ends, (dx, dy), sides in FENCE_LINES:
        names_of_run = {"FENCE_" + end for end in ends}
        for side_x, side_y in sides:
            for y in range(area.height):
                for x in range(area.width):
                    run = [(x + dx * i, y + dy * i) for i in range(3)]
                    if all(piece(cx, cy) in names_of_run and barrier(cx + side_x, cy + side_y)
                           for cx, cy in run):
                        found.append((run[0], (side_x, side_y)))
    return found


for area in maps:
    assert not redundant_fences(area), (
        f"{area.symbol}: fence beside a barrier (first cell, barrier side): {redundant_fences(area)}"
    )

# Bram stands in the middle of the bridge, the only way south out of the village.
bram = position("BramPost")
assert tiles[at(*bram)]["symbol"] == "BRIDGE_VERTICAL"
assert all(tiles[at(bram[0] + dx, bram[1])]["symbol"].startswith("WATER") for dx in (-1, 1))
open_gate = Ground(m, bodies=[bram])
beyond = standing_tiles(open_gate.walk(start))
assert not any(y > bram[1] and abs(x - bram[0]) <= 4 for x, y in beyond), "Bram can be passed"
assert (bram[0], bram[1] + 1) in standing_tiles(Ground(m).walk(start))

# Once Bram stands aside, they and Garrick beside the bridge close no way: the traveler still gets
# across the river and everywhere else.
for site in ("BramBesideBridge", "GarrickBesideBridge"):
    assert tiles[at(*position(site))]["symbol"].startswith("GRASS_"), site
aside = Ground(m, bodies=[position("BramBesideBridge"), position("GarrickBesideBridge")])
passed = standing_tiles(aside.walk(start))
south_bank = bram[0], bram[1] + 6
assert south_bank in passed, "the bridge stays shut"
assert seen - passed <= {position("BramBesideBridge"), position("GarrickBesideBridge")} | {
    step for site in ("BramBesideBridge", "GarrickBesideBridge") for step in adjacent(position(site))}

# Every building has a sign beside its door.
buildings = ("Alden", "Eliza", "Bram", "Shop", "Inn", "Garrick", "AbandonedHouse", "Barn", "Jory")
door_tiles = {0x84, 0x85, symbol["DOOR_ARCHED"]}
for name in buildings:
    door, sign = position(f"{name}Door"), position(f"{name}Sign")
    assert at(*door) in door_tiles, f"{name}Door is not on a door tile"
    assert at(*sign) == symbol["SIGN"] and names[f"{name}Sign"]["handler"] == "show_message"
    assert abs(door[0] - sign[0]) <= 1 and sign[1] - door[1] == 1, f"{name}Sign is not by the door"
    assert (door[0], door[1] + 1) in seen, f"the ground in front of {name}Door is not reachable"

# The miners' dwelling is a plain door without a sign: the rails of the yard run past it. The hut on
# the headland path is another, whose path runs past its door.
dwellings = ("MinerDwelling", "Hut")
for name in dwellings:
    door = position(f"{name}Door")
    assert at(*door) in door_tiles, f"{name}Door is not on a door tile"
    assert (door[0], door[1] + 1) in seen, f"the ground in front of {name}Door is not reachable"

# Houses. Each enterable door pairs with an interior exit of the same name. The player enters
# by activating the door and leaves by walking onto the exit. Other doors only answer.
house = interiors.tiles
house_symbol = {tile["symbol"]: index for index, tile in house.items()}


def inside(x, y):
    return interiors.data[y * interiors.width + x]


# Flat roof pieces have an open seam on each side that continues over the next tile.
# Horizontal joins share a row profile, and vertical joins share a column profile.
flat_seams = {
    0xA4 + 16 * row + col: (
        row if col > 0 else None,
        row if col < 2 else None,
        col if row > 0 else None,
        col if row < 2 else None,
    )
    for row in range(3)
    for col in range(3)
}
flat_seams[0x4E] = flat_seams[0xB5]
for col in range(3):
    flat_seams[0xAB + col] = flat_seams[0xC4 + col]


# A slope's cross section is the same at every width. Back edge, optional rows
# of shingles, then the front rake. The outermost column carries the verge.
roof_below = {0x81: (0x91, 0xA1, 0xA3, 0xB3), 0x91: (0x91, 0xA1), 0xA3: (0xA3, 0xB3)}
# The abbey's finial is a peak with an emblem, and joins as one.
ROOF_FINIAL = 0xA7
roof_below[ROOF_FINIAL] = roof_below[0x81]
up_diagonal = {}
down_diagonal = {0xA1: ((-1, (0x95, 0xB0)), (1, (0x96, 0xB2)))}
for inward, back, fill, verge, rake, eave, deck_back, deck_front in (
    (1, (0x90,), 0x82, 0xA0, 0x95, 0xB0, 0xA4, (0xC4, 0xAB)),
    (-1, (0x92, 0x4F), 0x83, 0xA2, 0x96, 0xB2, 0xA6, (0xC6, 0xAD)),
):
    # Even spans join the opposite pitch on the same row. A flat-topped span
    # meets the deck's back corner on this row and its front corner one row up.
    opposite_back = (0x92, 0x4F) if inward == 1 else (0x90,)
    opposite_rake = (0x96, 0xB2) if inward == 1 else (0x95, 0xB0)
    for piece in back:
        roof_below[piece] = (fill, verge, rake, eave)
        up_diagonal[piece] = (inward, (*back, 0x81, ROOF_FINIAL), (*opposite_back, deck_back))
    roof_below[fill] = (fill, rake)
    roof_below[verge] = (verge, eave)
    up_diagonal[rake] = up_diagonal[eave] = (inward, (rake, 0xA1, *deck_front), opposite_rake)
    down_diagonal[rake] = ((-inward, (rake, eave)),)
roof_above = {}
for upper, choices in roof_below.items():
    for lower in choices:
        roof_above.setdefault(lower, set()).add(upper)


def check_roof_joins(data, width, height):
    def cell(x, y):
        return data[y * width + x] if 0 <= x < width and 0 <= y < height else None

    assert len(data) == width * height
    for index, tile in enumerate(data):
        y, x = divmod(index, width)
        if tile in roof_below:
            assert cell(x, y + 1) in roof_below[tile], f"unfinished roof at {(x, y)}"
        if tile in roof_above:
            assert cell(x, y - 1) in roof_above[tile], f"missing roof above {(x, y)}"
        if tile in up_diagonal:
            dx, higher, level = up_diagonal[tile]
            assert cell(x + dx, y - 1) in higher or cell(x + dx, y) in level, (
                f"open diagonal above {(x, y)}"
            )
        for dx, choices in down_diagonal.get(tile, ()):
            assert cell(x + dx, y + 1) in choices, f"broken gable edge below {(x, y)}"
        if tile == 0xA1:
            assert cell(x, y + 1) in (0x80, 0xB1), f"missing gable face at {(x, y)}"
        for side, profile in enumerate(flat_seams.get(tile, ())):
            if profile is not None:
                dx, dy = SIDES[side]
                other = flat_seams.get(cell(x + dx, y + dy))
                assert other is not None and other[OPPOSITE[side]] == profile, (
                    f"broken flat roof join at {(x, y)} toward {(dx, dy)}"
                )


check_roof_joins(m.data, m.width, m.height)
stamps = ET.parse(ROOT / "assets/tilesets/building_stamps.tmx").getroot()
assert stamps.find("tileset").get("source") == "world.tsx" and stamps.find("tileset").get("firstgid") == "1"
stamp_cells = [int(gid) - 1 for gid in stamps.findtext("layer/data").split(",")]
check_roof_joins(stamp_cells, int(stamps.get("width")), int(stamps.get("height")))

houses = sorted(name for name in buildings + dwellings
                if f"{name}Exit" in names and names[f"{name}Exit"]["area"] == interiors.area)
assert houses == ["AbandonedHouse", "Alden", "Eliza", "Garrick", "Hut", "Inn", "Jory",
                  "MinerDwelling", "Shop"]
exits = sorted(name[:-4] for name, o in names.items() if name.endswith("Exit") and o["area"] == interiors.area)
assert houses == exits, (houses, exits)
# With each run of white space as one space, so a row may wrap.
logic = " ".join((ROOT / "src/logic/area_village.h").read_text().split())
for name in buildings:
    if name not in houses and f"{name}Exit" not in names:
        assert names[f"{name}Door"]["handler"] == "show_message"
        assert f"positions::{name}Door" in logic


def check_house_rooms(area, houses):
    """Each house of a shared interior map: its linked exit, floor that is all reachable, and no
    other house on screen. Returns the cells the player stands on in each, and each painted cell's
    house."""
    def cell(x, y):
        return area.data[y * area.width + x]

    room_cells = {}
    for name in houses:
        way_out = names[name + "Exit"]
        assert way_out["handler"] == "leave_house" and way_out["area"] == area.area
        x, y = way_out["tx"], way_out["ty"]
        assert cell(x, y) == house_symbol["EDGE_TOP_EXIT"]
        assert area.tiles[cell(x, y - 1)]["collision"] == 0
        assert f"positions::{name}Door, positions::{name}Exit, positions::{name}RoomsRegion" in logic, (
            f"{name} is missing from HOUSE_LINKS"
        )
        # The room: every cell the player's feet can stand on from the exit, and the floor they
        # must reach. Furniture never walls off floor.
        room = standing_tiles(Ground(area).walk((x, y - 1)))
        room_cells[name] = room
        region = cells_of(f"{name}Rooms")
        for inner in region:
            if area.tiles[cell(*inner)]["collision"] == 0:
                assert inner in room, f"{name}: the floor at {inner} is walled off"
        assert room - {(x, y)} <= region, f"{name}Rooms does not cover the house"
    assert len({frozenset(room) for room in room_cells.values()}) == len(houses), "two houses share a room"
    # No other interior is on screen from anywhere the player can stand. The view is 8x4
    # tiles around the player, and up to 9x5 when the camera is between tiles.
    painted = {(x, y) for y in range(area.height) for x in range(area.width) if cell(x, y) != 255}
    owner = {}
    for name, room in room_cells.items():
        queue = deque(room)
        while queue:
            x, y = queue.popleft()
            if (x, y) in owner or (x, y) not in painted:
                continue
            owner[(x, y)] = name
            queue.extend((x + dx, y + dy) for dx in (-1, 0, 1) for dy in (-1, 0, 1))
    assert set(owner) == painted, "an interior cell belongs to no house"
    for name, room in room_cells.items():
        for x, y in room:
            for dx in range(-5, 6):
                for dy in range(-3, 4):
                    assert owner.get((x + dx, y + dy), name) == name, f"{name} can see another interior"
    return room_cells, owner


room_cells, owner = check_house_rooms(interiors, houses)
# Eliza's home is a kitchen and living room, with a bedroom for the rat.
bedroom = cells_of("ElizaBedroom")
assert bedroom <= cells_of("ElizaRooms") and position("RatNest") in bedroom & room_cells["Eliza"]
for person, room in (("ElizaAtAlden", "Alden"), ("RatNest", "Eliza"),
                     ("GarrickHomeSite", "Garrick"), ("JoryHomeSite", "Jory")):
    assert position(person) in room_cells[room] and house[inside(*position(person))]["collision"] == 0
spawn = names[interiors.spawn]
assert house[inside(spawn["tx"], spawn["ty"])]["collision"] == 0
garden = position("ElizaGarden")
assert garden in seen and tiles[at(*garden)]["collision"] == 0
# Villagers stand on open ground that the traveler reaches, clear of every door's way in.
doorsteps = {(position(f"{name}Door")[0], position(f"{name}Door")[1] + 1) for name in buildings + dwellings}
for site in ("TildaSquare", "RookCorner", "WillaPath", "HamlinBank", "PetraLane",
             "MinerTobinPost", "MinerHalePost"):
    cell = position(site)
    assert cell in seen and tiles[at(*cell)]["collision"] == 0 and cell not in doorsteps, site

# Villagers hold their ground, so none can close a way: with every tile that a villager's leash
# reaches blocked, the traveler still gets everywhere else.
village_logic = " ".join((ROOT / "src/logic/area_village.h").read_text().split())
VILLAGERS = {"TILDA": "TildaSquare", "ROOK": "RookCorner", "WILLA": "WillaPath",
             "HAMLIN": "HamlinBank", "PETRA": "PetraLane", "TOBIN": "MinerTobinPost",
             "HALE": "MinerHalePost"}
roamed = set()
for villager, site in VILLAGERS.items():
    found = re.search(rf"Resident<NPC_{villager}, \d+(?:, NPC_WANDER, (\d+), (\d+))?>", village_logic)
    assert found, f"{villager} is not a resident"
    leash_x, leash_y = (int(value or 0) for value in found.groups())
    x, y = position(site)
    roamed |= {((x * 16 + dx + 8) >> 4, (y * 16 + dy + 12) >> 4)
               for dx in range(-leash_x, leash_x + 1) for dy in range(-leash_y, leash_y + 1)}
# Nessa holds their ground too, along the pace outside the barn and at the spot by the bridge.
nessa = position("NessaPost")
assert names["NessaCaller"]["area"] == m.area
assert names["NessaCaller"]["handler"] == "nessa_call"
assert tiles[at(*position("NessaCaller"))]["collision"] == 0
for cell in [(nessa[0], nessa[1] + dy) for dy in (-1, 0, 1)] + [position("NessaByRoad")]:
    assert tiles[at(*cell)]["collision"] == 0, f"Nessa stands in something at {cell}"
    roamed.add(cell)
assert position("NessaByRoad")[0] != bram[0], "Nessa waits beside the road, not on it"
open_village = standing_tiles(Ground(m, blocked=gate).walk(village_side))
beside_villagers = standing_tiles(Ground(m, blocked=gate | roamed).walk(village_side))
lost = open_village - roamed - beside_villagers
assert not lost, f"a villager closes a way to {sorted(lost)[:8]}"

# The brothers of the abbey hold their ground too: with every tile that one of them can reach
# blocked, along Linus's walk as well, the traveler still gets everywhere else.
abbey_logic = " ".join((ROOT / "src/logic/area_abbey.h").read_text().split())
BROTHERS = {"OSWIN": ("OswinChurchDoor",), "PERRIN": ("PerrinCourt",), "HOLLIS": ("HollisGarden",),
            "WENDEL": ("WendelHives",), "COLM": ("ColmKitchen",), "LINUS": ("LinusWestWalk", "LinusEastWalk"),
            "BENET": ("BenetHomes",), "AMBROSE": ("AmbroseGraves",)}
cloistered = set()
for brother, sites in BROTHERS.items():
    # A resident may wander; a watcher stands facing one way.
    found = re.search(
        rf"(?:Resident|Watcher)<NPC_{brother}, \d+(?:, NPC_WANDER, (\d+), (\d+)|, [A-Z]+)?>", abbey_logic)
    assert found, f"{brother} is not placed"
    leash_x, leash_y = (int(value or 0) for value in found.groups())
    for site in sites:
        x, y = position(site)
        assert tiles[at(x, y)]["collision"] == 0, f"{site} is in something"
        cloistered |= {((x * 16 + dx + 8) >> 4, (y * 16 + dy + 12) >> 4)
                       for dx in range(-leash_x, leash_x + 1) for dy in range(-leash_y, leash_y + 1)}
# Linus walks straight from one end of the path to the other over open ground.
(west_x, walk_y), (east_x, east_y) = position("LinusWestWalk"), position("LinusEastWalk")
assert walk_y == east_y and west_x < east_x
walk = {(x, walk_y) for x in range(west_x, east_x + 1)}
assert all(tiles[at(*cell)]["collision"] == 0 for cell in walk), "something stands on Linus's walk"
cloistered |= walk
# Of the cells that they reach, only open floor can be closed to the traveler.
cloistered = {cell for cell in cloistered if tiles[at(*cell)]["collision"] == 0}
open_abbey = standing_tiles(Ground(m).walk(start))
beside_brothers = standing_tiles(Ground(m, blocked=cloistered).walk(start))
# A bare corner of a hive or a tree is no way anywhere, so only open floor counts.
lost = {cell for cell in open_abbey - cloistered - beside_brothers if tiles[at(*cell)]["collision"] == 0}
assert not lost, f"a brother closes a way to {sorted(lost)[:8]}"

# The abbey's buildings share a map. Each has its door on the outdoor map, with open ground in
# front of it, and follows the same room rules as the village's houses.
abbey = by_symbol["ABBEY_INTERIORS"]
ABBEY_BUILDINGS = ("Church", "Dormitory", "GuestHouse", "Infirmary", "Refectory", "Scriptorium", "Workshop")
assert abbey.tileset == "house"
assert sorted(name[:-4] for name, o in names.items()
              if name.endswith("Exit") and o["area"] == abbey.area) == sorted(ABBEY_BUILDINGS)
for name in ABBEY_BUILDINGS:
    door = position(f"{name}Door")
    assert names[f"{name}Door"]["area"] == m.area and names[f"{name}Door"]["handler"] == "enter_house"
    assert at(*door) in door_tiles, f"{name}Door is not on a door tile"
    assert (door[0], door[1] + 1) in open_abbey, f"the ground in front of {name}Door is not reachable"
    assert (door[0], door[1] + 1) not in cloistered, f"a brother stands in the way into {name}"
abbey_rooms, abbey_owner = check_house_rooms(abbey, ABBEY_BUILDINGS)
spawn = names[abbey.spawn]
assert abbey.tiles[abbey.data[spawn["ty"] * abbey.width + spawn["tx"]]]["collision"] == 0
# The brothers indoors stand in their own rooms, and close no way there either: with every open
# floor cell that one can reach blocked, the traveler still gets to all the rest.
INDOORS = {"SIMEON": ("Church", "SimeonAltar"), "MATTHIAS": ("Church", "MatthiasPews"),
           "ODO": ("Church", "OdoBellRope"), "GILBERT": ("Refectory", "GilbertTable"),
           "HUGH": ("Refectory", "HughKitchen"), "FABIAN": ("Dormitory", "FabianDormitory"),
           "ANSELM": ("Scriptorium", "AnselmDesk"), "BEDE": ("Scriptorium", "BedeShelves"),
           "CUTHBERT": ("Infirmary", "CuthbertInfirmary"), "JEROME": ("Workshop", "JeromeWorkshop"),
           "WILFRID": ("Infirmary", "WilfridCabinet")}
occupied = {name: set() for name in ABBEY_BUILDINGS}
for brother, (building, site) in INDOORS.items():
    found = re.search(
        rf"(?:(?:Resident|Watcher)<NPC_{brother}, (?:\d+|{brother}_ROW)"
        rf"(?:, NPC_WANDER, (\d+), (\d+)|, [A-Z]+)?>|NpcContent<NPC_{brother}> : Keeper<\d+>)", abbey_logic)
    assert found, f"{brother} is not placed"
    leash_x, leash_y = (int(value or 0) for value in found.groups())
    x, y = position(site)
    assert names[site]["area"] == abbey.area and (x, y) in abbey_rooms[building], site
    assert abbey.tiles[abbey.data[y * abbey.width + x]]["collision"] == 0, f"{site} is in something"
    occupied[building] |= {((x * 16 + dx + 8) >> 4, (y * 16 + dy + 12) >> 4)
                           for dx in range(-leash_x, leash_x + 1) for dy in range(-leash_y, leash_y + 1)}
for building, taken in occupied.items():
    floor_cells = {cell for cell in abbey_rooms[building]
                   if abbey.tiles[abbey.data[cell[1] * abbey.width + cell[0]]]["collision"] == 0}
    way_out = position(f"{building}Exit")
    taken &= floor_cells
    assert (way_out[0], way_out[1] - 1) not in taken, f"a brother stands before the exit of {building}"
    reach = standing_tiles(Ground(abbey, blocked=taken).walk((way_out[0], way_out[1] - 1)))
    lost = floor_cells - taken - reach
    assert not lost, f"a brother closes a way in {building} to {sorted(lost)}"
# The workshop's bench and the guest house's pillow are solid things with a reachable side in their
# own rooms. The counter is the table two rows in front of Jerome, with a side that the traveler can
# stand on.
for site, building in (("WorkshopBench", "Workshop"), ("GuestPillow", "GuestHouse")):
    x, y = position(site)
    assert names[site]["area"] == abbey.area and (x, y) in abbey_owner and abbey_owner[(x, y)] == building
    assert abbey.tiles[abbey.data[y * abbey.width + x]]["collision"] != 0, f"{site} must stand on a solid thing"
    assert any(side in abbey_rooms[building] for side in adjacent((x, y))), f"{site} cannot be reached"
counter = cells_of("WorkshopCounter")
assert names["WorkshopCounter"]["handler"] == "workshop_counter"
assert counter and counter <= abbey_rooms["Workshop"] | {c for c in abbey_owner if abbey_owner[c] == "Workshop"}
keeper = position("JeromeWorkshop")
assert (keeper[0], keeper[1] + 2) in counter, "Jerome does not stand behind the counter"
assert all(abbey.tiles[abbey.data[y * abbey.width + x]]["collision"] != 0 for x, y in counter), (
    "the counter is not a table"
)
assert any(side in abbey_rooms["Workshop"] for x, y in counter for side in adjacent((x, y))), (
    "the counter cannot be reached"
)
# Every room has something that moves and some bare floor, and the abbey's own pieces are all used.
abbey_animated = {index for index, tile in abbey.tiles.items()
                  if any(rows is not None for rows in tile["phases"])}
for name in ABBEY_BUILDINGS:
    cells = [cell for cell, owned in abbey_owner.items() if owned == name]
    assert any(abbey.data[y * abbey.width + x] in abbey_animated for x, y in cells), f"{name} is still"
    assert any(abbey.tiles[abbey.data[y * abbey.width + x]]["ambient"] == "floor"
               for x, y in abbey_rooms[name]), f"{name} has no bare floor"
used = {abbey.tiles[value]["symbol"] for value in abbey.data}
for symbol, moves in (("PEW_LEFT", False), ("PEW_RIGHT", False), ("ALTAR_LEFT", True),
                      ("ALTAR_MIDDLE", False), ("ALTAR_RIGHT", True), ("LECTERN", False),
                      ("STAINED_GLASS", True), ("HERBS", True), ("BELL_ROPE", True),
                      ("WRITING_DESK", False)):
    assert symbol in used, f"the abbey has no {symbol}"
    assert (house_symbol[symbol] in abbey_animated) == moves, symbol
    assert house[house_symbol[symbol]]["collision"] != 0, symbol

# Stonehaven's twenty-four doors: seventeen open onto the rooms of one shared map (the carriers' hall
# only once the trader has been heard, the gatehouse and the baker's once the giant is beaten, the
# clockmaker's once the hour has stopped, the weaver's once it is broken in, and Bess's house and
# the granary as The Backward Burglar comes to them), the keep opens onto a map of its own, and the
# other six stay locked and only answer. The buildings that serve the traveler have a sign beside
# the door, and a signpost stands where the old road comes in.
stonehaven = by_symbol["STONEHAVEN_INTERIORS"]
keep_map = by_symbol["STONEHAVEN_FORTRESS"]
assert stonehaven.tileset == "house" and keep_map.tileset == "house"
STONEHAVEN_BUILDINGS = ("Apothecary", "Archive", "Baker", "CarriersHall", "Clockmaker", "Cooper",
                        "Fisher", "Gatehouse", "Granary", "Scholar", "Smithy", "StonehavenInn",
                        "Tollkeeper", "TownHall", "Veteran", "Weaver", "Widow")
STONEHAVEN_GATED = {"CarriersHall": "carriers_hall_door", "Gatehouse": "gatehouse_door",
                    "Baker": "baker_door", "Clockmaker": "clockmaker_door", "Weaver": "weaver_door",
                    "Widow": "bess_door", "Granary": "granary_door"}
STONEHAVEN_SIGNED = ("Apothecary", "Archive", "CarriersHall", "Cooper", "Gatehouse", "Scholar", "Smithy",
                     "StonehavenInn", "Tollkeeper", "TownHall", "Veteran")
STONEHAVEN_LOCKED = ("Boatwright", "Carter", "Chandler", "Ferryman", "Shepherd",
                     "Undertaker")
# One of the shut doors carries a notice of its own. The others only say that they are locked.
STONEHAVEN_NOTICES = {"Ferryman": "ferryman_closed"}
assert sorted(name[:-4] for name, o in names.items()
              if name.endswith("Exit") and o["area"] == stonehaven.area) == sorted(STONEHAVEN_BUILDINGS)
assert [name for name, o in names.items() if name.endswith("Exit") and o["area"] == keep_map.area] == ["KeepExit"]
settlement_doors = {(x, y) for y in range(80, 122) for x in range(76, 125) if at(x, y) in door_tiles}
stonehaven_doors = [f"{name}Door" for name in STONEHAVEN_BUILDINGS + STONEHAVEN_LOCKED] + ["KeepDoor"]
assert {position(name) for name in stonehaven_doors} == settlement_doors, "a settlement door is unaccounted for"
assert len(stonehaven_doors) == len(settlement_doors) == 24
for name in STONEHAVEN_BUILDINGS + ("Keep",):
    door = position(f"{name}Door")
    assert names[f"{name}Door"]["area"] == m.area and names[f"{name}Door"]["handler"] == (
        STONEHAVEN_GATED.get(name, "enter_house"))
    assert at(*door) in door_tiles, f"{name}Door is not on a door tile"
    assert (door[0], door[1] + 1) in open_abbey, f"the ground in front of {name}Door is not reachable"
for name in STONEHAVEN_LOCKED:
    door = position(f"{name}Door")
    assert names[f"{name}Door"]["handler"] == "show_message" and f"{name}Exit" not in names
    notice = STONEHAVEN_NOTICES.get(name, "locked_door")
    assert f"positions::{name}Door, dialog::signs::{notice}()" in logic, f"{name}Door does not answer"
    assert at(*door) in door_tiles and (door[0], door[1] + 1) in open_abbey, name
for name in STONEHAVEN_SIGNED:
    door, sign = position(f"{name}Door"), position(f"{name}Sign")
    assert at(*sign) == symbol_index["SIGN"] and names[f"{name}Sign"]["handler"] == "show_message"
    assert abs(door[0] - sign[0]) == 1 and sign[1] - door[1] == 1, f"{name}Sign is not by the door"
gate = position("StonehavenGateSign")
assert at(*gate) == symbol_index["SIGN"] and names["StonehavenGateSign"]["handler"] == "show_message"
assert any(step in open_abbey for step in adjacent(gate)), "the gate sign cannot be read"
assert "AREA_EXIT<AREA_STONEHAVEN_FORTRESS> = positions::KeepExit;" in logic
assert "{positions::KeepDoor, positions::KeepExit}" in logic
stonehaven_rooms, stonehaven_owner = check_house_rooms(stonehaven, STONEHAVEN_BUILDINGS)
spawn = names[stonehaven.spawn]
assert stonehaven.tiles[stonehaven.data[spawn["ty"] * stonehaven.width + spawn["tx"]]]["collision"] == 0
# The keep is one connected interior: every cell of floor can be reached from the exit.
way_out = position("KeepExit")
assert keep_map.data[way_out[1] * keep_map.width + way_out[0]] == house_symbol["EDGE_TOP_EXIT"]
assert names["KeepExit"]["handler"] == "leave_house"
keep_reach = standing_tiles(Ground(keep_map).walk((way_out[0], way_out[1] - 1)))
keep_floor = {(x, y) for y in range(keep_map.height) for x in range(keep_map.width)
              if keep_map.tiles[keep_map.data[y * keep_map.width + x]]["collision"] == 0} - {way_out}
assert keep_floor and not keep_floor - keep_reach, f"the keep walls off {sorted(keep_floor - keep_reach)[:6]}"
# Every room has something that moves and some bare floor.
stonehaven_animated = {index for index, tile in stonehaven.tiles.items()
                       if any(rows is not None for rows in tile["phases"])}
for name in STONEHAVEN_BUILDINGS:
    cells = [cell for cell, owned in stonehaven_owner.items() if owned == name]
    assert any(stonehaven.data[y * stonehaven.width + x] in stonehaven_animated for x, y in cells), f"{name} is still"
    assert any(stonehaven.tiles[stonehaven.data[y * stonehaven.width + x]]["ambient"] == "floor"
               for x, y in stonehaven_rooms[name]), f"{name} has no bare floor"
# The smith stands behind the smithy's counter, which a traveler faces from the south. The veteran
# stands in his rooms, off the way from the door, and with him in place every other cell of floor is
# still reached.
ulf = position("UlfForge")
voss = position("VossQuarters")
assert ulf in stonehaven_rooms["Smithy"] and voss in stonehaven_rooms["Veteran"]
counter_below = (ulf[0], ulf[1] + 1)
assert stonehaven.tiles[stonehaven.data[counter_below[1] * stonehaven.width + counter_below[0]]]["symbol"].startswith("COUNTER_")
assert (ulf[0], ulf[1] + 2) in stonehaven_rooms["Smithy"], "the smith's counter cannot be faced"
veteran_way_out = position("VeteranExit")
approach = (veteran_way_out[0], veteran_way_out[1] - 1)
assert max(abs(voss[0] - approach[0]), abs(voss[1] - approach[1])) >= 2, "the veteran stands at the door"
assert stonehaven.tiles[stonehaven.data[voss[1] * stonehaven.width + voss[0]]]["collision"] == 0
veteran_seen, veteran_queue = {approach}, deque([approach])
while veteran_queue:
    for step in adjacent(veteran_queue.popleft()):
        if step in stonehaven_rooms["Veteran"] and step != voss and step not in veteran_seen:
            veteran_seen.add(step)
            veteran_queue.append(step)
assert stonehaven_rooms["Veteran"] - {voss} <= veteran_seen, "the veteran walls off part of his room"

# The cooper, the apothecary and the scholar each stand in their room, off the way from the door,
# with every other cell of floor still reached. The apothecary stands behind her counter, whose
# cells ask her to serve and are faced from the floor in front of it. The cooper and the scholar
# are faced from a cell of floor beside them.
for resident, room in (("NimBench", "Cooper"), ("AlysPost", "Apothecary"), ("OrrinDesk", "Scholar")):
    spot = position(resident)
    assert names[resident]["handler"] is None, resident
    way_out = position(f"{room}Exit")
    approach = (way_out[0], way_out[1] - 1)
    assert spot in stonehaven_rooms[room] and max(abs(spot[0] - approach[0]), abs(spot[1] - approach[1])) >= 2, resident
    room_seen, room_queue = {approach}, deque([approach])
    while room_queue:
        for step in adjacent(room_queue.popleft()):
            if step in stonehaven_rooms[room] and step != spot and step not in room_seen:
                room_seen.add(step)
                room_queue.append(step)
    assert stonehaven_rooms[room] - {spot} <= room_seen, f"{resident} walls off part of the {room}"
    if resident != "AlysPost":
        assert any(step in room_seen for step in adjacent(spot)), f"{resident} cannot be faced"
alys = position("AlysPost")
counter = cells_of("ApothecaryCounter")
assert names["ApothecaryCounter"]["handler"] == "apothecary_counter"
assert len({y for _, y in counter}) == 1 and alys[1] == next(iter(counter))[1] - 1
assert alys[0] in {x for x, _ in counter}
for x, y in counter:
    assert stonehaven.tiles[stonehaven.data[y * stonehaven.width + x]]["symbol"].startswith("COUNTER_"), (x, y)
    assert (x, y + 1) in stonehaven_rooms["Apothecary"], f"the counter cell {(x, y)} cannot be faced"

# The signposts that point the way about Stonehaven and the abbey, and the two abbey doors that a
# traveler needs a bed or a bandage from, can each be read from open ground.
for name in ("StonehavenDirectorySign", "AbbeySign", "GuestHouseSign", "ScriptoriumSign", "VeteranSign",
             "WorkshopSign", "InfirmarySign"):
    sign = position(name)
    assert at(*sign) == symbol_index["SIGN"] and names[name]["handler"] == "show_message", name
    assert any(step in open_abbey for step in adjacent(sign)), f"{name} cannot be read"

# Stonehaven's inn: the keeper behind the counter, and two halls of four rooms each, every room
# behind an archway of its own with one bed. One bed is the traveler's to rent; the rest only answer.
inn_cells = stonehaven_rooms["StonehavenInn"]
inn_symbol = lambda cell: stonehaven.tiles[stonehaven.data[cell[1] * stonehaven.width + cell[0]]]["symbol"]
greta = position("GretaPost")
counter = cells_of("StonehavenInnCounter")
assert names["StonehavenInnCounter"]["handler"] == "stonehaven_inn_counter"
assert greta in inn_cells and greta[1] == next(iter(counter))[1] - 1 and greta[0] in {x for x, _ in counter}
for x, y in counter:
    assert inn_symbol((x, y)).startswith("COUNTER_") and (x, y + 1) in inn_cells, (x, y)
archways = {cell for cell in cells_of("StonehavenInnRooms") if inn_symbol(cell) == "ARCHWAY"}
assert len(archways) == 8
beds = ["StonehavenInnBed"] + [f"StonehavenInnBed{letter}" for letter in "ABCDEFG"]
assert [names[bed]["handler"] for bed in beds] == ["stonehaven_inn_bed"] + 7 * ["stonehaven_inn_taken_bed"]
for bed in beds:
    head, foot = sorted(cells_of(bed), key=lambda cell: cell[1])
    assert (inn_symbol(head), inn_symbol(foot)) == ("BED_HEAD", "BED_FOOT"), bed
# No two beds share a room: with the archways shut, each room holds exactly one.
rooms_of = []
for x, y in archways:
    room, queue = {(x, y - 1)}, deque([(x, y - 1)])
    while queue:
        for step in adjacent(queue.popleft()):
            if step in inn_cells and step not in archways and step not in room:
                room.add(step)
                queue.append(step)
    rooms_of.append([bed for bed in beds
                     if any(step in room for cell in cells_of(bed) for step in adjacent(cell))])
assert sorted(found for owned in rooms_of for found in owned) == sorted(beds)
assert all(len(owned) == 1 for owned in rooms_of), rooms_of

# Alden's bed at home, and the abbey guest house's other bed, which is made up for travelers.
for area_map, bed, handler in ((interiors, "AldenBed", "alden_bed"),
                               (by_symbol["ABBEY_INTERIORS"], "GuestBed", "guest_bed")):
    head, foot = sorted(cells_of(bed), key=lambda cell: cell[1])
    symbols = [area_map.tiles[area_map.data[y * area_map.width + x]]["symbol"] for x, y in (head, foot)]
    assert symbols == ["BED_HEAD", "BED_FOOT"] and names[bed]["handler"] == handler, bed

keep_animated = {index for index, tile in keep_map.tiles.items() if any(rows is not None for rows in tile["phases"])}
assert any(value in keep_animated for value in keep_map.data), "the keep is still"
assert any(keep_map.tiles[keep_map.data[y * keep_map.width + x]]["ambient"] == "floor" for x, y in keep_reach)

# The shop's counter stands across the room with floor behind it, reached round its end. The
# keeper stands behind it, and every cell of it can be faced from the south.
counter = cells_of("ShopCounter")
keeper = position("ShopkeeperPost")
shop_floor = room_cells["Shop"]
assert len({y for _, y in counter}) == 1 and keeper[1] == next(iter(counter))[1] - 1
assert keeper[0] in {x for x, _ in counter} and keeper in shop_floor
for x, y in counter:
    assert house[inside(x, y)]["symbol"].startswith("COUNTER_") and (x, y + 1) in shop_floor, (x, y)
assert names["ShopCounter"]["handler"] == "shop_counter"

# The inn: the keeper behind the counter, and a hall with four rooms north of it, each behind an
# archway of its own with one bed. Three rooms have a guest and their beds only answer; the other
# is the free room, whose bed the traveler sleeps in.
counter = cells_of("InnCounter")
keeper = position("InnkeeperPost")
inn_floor = room_cells["Inn"]
assert keeper[1] == next(iter(counter))[1] - 1 and keeper[0] in {x for x, _ in counter}
assert names["InnCounter"]["handler"] == "inn_counter"
for x, y in counter:
    assert house[inside(x, y)]["symbol"].startswith("COUNTER_") and (x, y + 1) in inn_floor, (x, y)
box = position("InnMendingBox")
assert house[inside(*box)]["symbol"] == "MENDING_BOX"
assert names["InnMendingBox"]["handler"] == "inn_mending_box"
assert any(step in inn_floor for step in adjacent(box))
archways = {cell for cell in cells_of("InnRooms") if house[inside(*cell)]["symbol"] == "ARCHWAY"}
assert len(archways) == 4


def room_beyond(door):
    """The floor north of a doorway, which only the doorway joins to the rest of the inn."""
    found, queue = {(door[0], door[1] - 1)}, deque([(door[0], door[1] - 1)])
    while queue:
        for step in adjacent(queue.popleft()):
            if step != door and step not in found and house[inside(*step)]["collision"] != 0xFFFF:
                found.add(step)
                queue.append(step)
    return found


guest_rooms = [room_beyond(door) for door in sorted(archways)]
assert sum(len(room) for room in guest_rooms) == len(set().union(*guest_rooms)), "inn rooms join"
beds = {name: cells_of(name) for name, o in names.items() if name.startswith("InnBed")}
assert sorted(beds) == ["InnBed", "InnBedA", "InnBedB", "InnBedC"]
for name, bed in beds.items():
    assert names[name]["handler"] == ("inn_bed" if name == "InnBed" else "inn_taken_bed")
    head, foot = sorted(bed, key=lambda cell: cell[1])
    assert [house[inside(*cell)]["symbol"] for cell in (head, foot)] == ["BED_HEAD", "BED_FOOT"]
    assert any(step in inn_floor for cell in bed for step in adjacent(cell)), f"{name} cannot be faced"
sites = {name: position(name) for name in
         ("InnGuestStanding", "InnGuestWandering", "InnGuestPacing")}
for room in guest_rooms:
    in_room = [name for name, bed in beds.items()
               if any(step in room for cell in bed for step in adjacent(cell))]
    guests = [name for name, site in sites.items() if site in room]
    assert len(in_room) == 1 and len(guests) == (0 if in_room == ["InnBed"] else 1), (in_room, guests)
assert all(site in inn_floor and house[inside(*site)]["collision"] == 0 for site in sites.values())
route = next(r for r in interiors.routes if r["name"] == "InnGuestPace")
pacing = next(room for room in guest_rooms if sites["InnGuestPacing"] in room)
assert route["points"][0] == sites["InnGuestPacing"]
xs, ys = zip(*route["points"])
assert all(house[inside(x, y)]["collision"] == 0 and (x, y) in pacing
           for x in range(min(xs), max(xs) + 1) for y in range(min(ys), max(ys) + 1))
# Guests hold their ground too, and none leaves their own room to stand in the hall.
found = re.search(r"Resident<NPC_FENN, \d+, NPC_WANDER, (\d+), (\d+)>", village_logic)
assert found
leash_x, leash_y = map(int, found.groups())
x, y = sites["InnGuestWandering"]
wandering = next(room for room in guest_rooms if (x, y) in room)
reached = {((x * 16 + dx + 8) >> 4, (y * 16 + dy + 12) >> 4)
           for dx in range(-leash_x, leash_x + 1) for dy in range(-leash_y, leash_y + 1)}
assert all(cell in wandering or house[inside(*cell)]["collision"] == 0xFFFF for cell in reached)

# The abandoned house's dresser stands on the trapdoor. Its one way to roll is east, into the
# scratched cell, and a push from the west moves it there; from its other sides it cannot move,
# and once aside it can never be pushed back.
trapdoor, aside = position("AbandonedHouseTrapdoor"), position("AbandonedHouseDresserAside")
slide = cells_of("AbandonedHouseDresserSlide")
assert slide == {trapdoor, aside} and aside == (trapdoor[0] + 1, trapdoor[1])
assert len({(x // CHUNK_WIDTH, y // CHUNK_HEIGHT) for x, y in slide}) == 1
assert house[inside(*trapdoor)]["symbol"] == "TRAPDOOR"
assert house[inside(*aside)]["symbol"] == "FLOOR_SCRATCHES"
assert names["AbandonedHouseTrapdoor"]["handler"] == "take_passage"
assert house[inside(aside[0] + 1, aside[1])]["collision"] == 0xFFFF, "the dresser could be pushed back"
way_in = position("AbandonedHouseExit")
way_in = way_in[0], way_in[1] - 1
covered = standing_tiles(Ground(interiors, blocked={trapdoor}).walk(way_in))
west = trapdoor[0] - 1, trapdoor[1]
assert west in covered and trapdoor not in covered
uncovered = standing_tiles(Ground(interiors, blocked={aside}).walk(way_in))
assert trapdoor in uncovered and (trapdoor[0], trapdoor[1] + 1) in uncovered

# The corner chest holds the first Clearbell Tea and nothing else. It stands on a cell that the
# visitor can face, with the dresser either way.
tea_chest = position("AbandonedHouseChest")
assert house[inside(*tea_chest)]["symbol"] == "CHEST_CLOSED"
assert names["AbandonedHouseChest"]["handler"] == "open_chest"
assert tea_chest in cells_of("AbandonedHouseRooms")
for shut in ({trapdoor}, {aside}):
    reachable = standing_tiles(Ground(interiors, blocked=shut).walk(way_in))
    assert any(step in reachable for step in adjacent(tea_chest)), "the chest cannot be faced"


def walk_length(first, last):
    """The fewest steps between two cells of the open outdoor ground."""
    length, queue = {first: 0}, deque([first])
    while queue:
        cell = queue.popleft()
        for step in adjacent(cell):
            if step in floor and step not in length:
                length[step] = length[cell] + 1
                queue.append(step)
    return length[last]


# Eliza lives across the village from Alden, so her quest leads through it.
fronts = {name: (position(f"{name}Door")[0], position(f"{name}Door")[1] + 1) for name in ("Alden", "Eliza")}
assert walk_length(village_side, fronts["Eliza"]) >= 2 * walk_length(village_side, fronts["Alden"])
assert walk_length(fronts["Alden"], fronts["Eliza"]) >= 20


def check_rugs(area):
    """Every rug or carpet of several cells is a complete rectangle of at least 2x2 pieces,
    each in its place. Only furniture inside its outline may hide a piece."""
    sheet = area.tiles
    places = {"TOP_LEFT": (0, 0), "TOP": (1, 0), "TOP_RIGHT": (2, 0), "LEFT": (0, 1),
              "CENTER": (1, 1), "CENTER_PLAIN": (1, 1), "RIGHT": (2, 1), "BOTTOM_LEFT": (0, 2),
              "BOTTOM": (1, 2), "BOTTOM_RIGHT": (2, 2)}
    pieces = {}
    for index, tile in sheet.items():
        for prefix in ("RUG_", "CARPET_"):
            name = tile["symbol"]
            if name.startswith(prefix) and name[len(prefix):] in places:
                pieces[index] = places[name[len(prefix):]]
    cells = {
        (x, y): pieces[area.data[y * area.width + x]]
        for y in range(area.height) for x in range(area.width)
        if area.data[y * area.width + x] in pieces
    }
    remaining = set(cells)
    while remaining:
        queue = deque([min(remaining)])
        remaining.remove(queue[0])
        rug = set(queue)
        while queue:
            for step in adjacent(queue.popleft()):
                if step in remaining:
                    remaining.remove(step)
                    rug.add(step)
                    queue.append(step)
        left, right = min(x for x, _ in rug), max(x for x, _ in rug)
        top, bottom = min(y for _, y in rug), max(y for _, y in rug)
        where = f"{area.symbol}: rug at {(left, top)}"
        assert right > left and bottom > top, f"{where} is narrower than 2x2"
        for y in range(top, bottom + 1):
            for x in range(left, right + 1):
                want = (0 if x == left else 2 if x == right else 1,
                        0 if y == top else 2 if y == bottom else 1)
                if (x, y) in rug:
                    assert cells[x, y] == want, f"{where}: the piece at {(x, y)} is out of place"
                else:
                    value = area.data[y * area.width + x]
                    assert want == (1, 1) and sheet[value]["collision"] != 0, f"{where}: gap at {(x, y)}"


# The room model's walls, by tileset: the cells of the north wall row, which show a wall face
# from the front, and the edge pieces around a room.
WALL_ROWS = {
    "house": set(range(0x10, 0x1C)) | set(range(0x20, 0x30)) | set(range(0x30, 0x3B)) | {0x3E, 0x81, 0x86, 0x87},
    "cave": set(range(0x10, 0x20)) - {0x1C},
    "dungeon": (set(range(0x10, 0x24)) | set(range(0x40, 0x4A)) | {0x7B, 0x7E, 0xB8, 0xBB, 0xBC}) - {0x1C, 0x44},
}
EDGE_CELLS = set(range(0x01, 0x0E))


def check_north_walls(area):
    """In the 3/4 view the north side of every floor shows a wall. A floor or furniture cell has
    another one above it or a wall row cell, never an edge or the void. This holds for passages
    that run east and west too; only the exit in a south wall is an edge that the player walks
    onto."""
    walls = WALL_ROWS[area.tileset]

    def cell(x, y):
        return area.data[y * area.width + x] if y >= 0 else 255

    def room(value):
        return value != 255 and value not in walls and value not in EDGE_CELLS

    for y in range(area.height):
        for x in range(area.width):
            value = cell(x, y)
            if not room(value):
                continue
            above = cell(x, y - 1)
            assert room(above) or above in walls, (
                f"{area.symbol}: {area.tiles[value]['symbol']} at {(x, y)} has no wall to its north"
            )


def check_wall_tops(area):
    """A wall face with floor directly above it has no top of its own. That reads only as a wall
    between two rooms, which runs into more wall at both ends. Where an end of it stands open to
    floor, as at a one-cell jog in a passage, it is a wall with no top. A hollow cabinet set into the
    wall fills its gap, and is as tall."""
    walls = WALL_ROWS[area.tileset]

    def cell(x, y):
        return area.data[y * area.width + x] if 0 <= x < area.width and y >= 0 else 255

    def room(value):
        return value != 255 and value not in walls and value not in EDGE_CELLS

    def open_end(value):
        return room(value) and area.tiles[value]["symbol"] != "CABINET_HOLLOW"

    for y in range(1, area.height):
        for x in range(area.width):
            if cell(x, y) not in walls or not room(cell(x, y - 1)):
                continue
            assert not open_end(cell(x - 1, y)) and not open_end(cell(x + 1, y)), (
                f"{area.symbol}: the wall at {(x, y)} has no top: floor lies above it and beside it"
            )


for area in maps:
    if area.tileset in WALL_ROWS:
        check_north_walls(area)
        check_wall_tops(area)
    check_rugs(area)
assert any(tile["symbol"].startswith("RUG_") for tile in (house[v] for v in interiors.data))

# Animation. Something moves wherever the player goes: every house has an animated light and
# a floor for moths, and outdoors every grass, flowers, water and tree cell takes an ambient effect.
def world_symbol_of(symbol):
    return next(index for index, tile in m.tiles.items() if tile["symbol"] == symbol)


animated_house = {index for index, tile in house.items() if any(rows is not None for rows in tile["phases"])}
for name in houses:
    cells = {cell for cell, owned in owner.items() if owned == name}
    assert any(inside(x, y) in animated_house for x, y in cells), f"{name} has no animated tile"
    assert any(house[inside(x, y)]["ambient"] == "floor" for x, y in room_cells[name]), f"{name} has no bare floor"
ambient_of = {index: tile["ambient"] for index, tile in m.tiles.items()}
# A bird lands on tall solid scenery whose top is near the top of its cell.
PERCHES = {
    "SIGN", "BOULDER_TALL", "ROCK_PILE", "ROCKS", "BOULDER", "BOULDER_CRACKED",
}
for index, tile in m.tiles.items():
    symbol = tile["symbol"]
    expected = (
        "water" if symbol.startswith("WATER")
        else "grass" if symbol.startswith("GRASS_")
        else "flowers" if symbol.startswith("FLOWERS_")
        else "tree" if symbol.startswith("TREE")
        else "road" if symbol.startswith("ROAD_")
        else "perch" if symbol in PERCHES
        else "steam" if symbol in ("ROOF_FLAT_CHIMNEY", "ROOF_SLOPE_CHIMNEY", "CAMPFIRE")
        else "none"
    )
    assert ambient_of[index] == expected, f"{symbol} has ambient class {ambient_of[index]}"
    if expected == "water":
        assert any(rows is not None for rows in tile["phases"]), f"{symbol} does not animate"
    if expected in ("perch", "tree"):
        assert tile["collision"] != 0, f"{symbol} is walkable, so an actor could stand under its bird"
# The animated scenery tiles. Each is on the map, animates, and blocks as its art suggests.
for symbol, solid in (("TORCH_POST", True), ("CAMPFIRE", True), ("FLAG", True), ("SCARECROW", True), ("REEDS", False),
                      ("BELFRY", True), ("ROSE_WINDOW", True), ("FOUNTAIN_TOP_LEFT", True),
                      ("FOUNTAIN_TOP_RIGHT", True), ("FOUNTAIN_BOTTOM_LEFT", True),
                      ("FOUNTAIN_BOTTOM_RIGHT", True), ("BEEHIVE", True), ("VEGETABLE_BED", True)):
    index = world_symbol_of(symbol)
    tile = m.tiles[index]
    assert (tile["collision"] != 0) == solid, symbol
    assert any(rows is not None for rows in tile["phases"]), f"{symbol} does not animate"
    assert index in m.data, f"the map has no {symbol}"
# Reeds grow on the bank: every one touches water.
REEDS = world_symbol_of("REEDS")
for y in range(m.height):
    for x in range(m.width):
        if at(x, y) == REEDS:
            assert any(wet(x + dx, y + dy) for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1))), (x, y)
house_ambient = {tile["symbol"]: tile["ambient"] for tile in house.values()}
assert house_ambient["STOVE"] == house_ambient["CAULDRON"] == "steam"
# A chimney replaces a roof piece with the same collision, and every chimney smokes.
world_symbol = {tile["symbol"]: index for index, tile in m.tiles.items()}
for chimney, roof in (("ROOF_FLAT_CHIMNEY", 0xB5), ("ROOF_SLOPE_CHIMNEY", 0x92)):
    tile = m.tiles[world_symbol[chimney]]
    assert tile["collision"] == m.tiles[roof]["collision"]
    assert all(rows is not None for rows in tile["phases"])
    assert world_symbol[chimney] in m.data, f"no house uses {chimney}"

# Interior tileset semantics from assets/maps/AUTHORING_INTERIOR.md, AUTHORING_CAVE.md and
# AUTHORING_DUNGEON.md. The three tilesets share their room pieces, cell for cell.
INTERIOR_TILESETS = {
    "house": {
        "named": 139,
        "walkable": {
            "ARCHWAY", "DEBRIS", "FLOOR_SCRATCHES", "DOORMAT", "DOOR_OPEN", "EDGE_TOP_EXIT",
            "FLOOR_CHECKER",
            "FLOOR_PLAIN_A", "FLOOR_PLAIN_B", "FLOOR_STONE_A", "FLOOR_STONE_B",
            "FLOOR_TILE_A", "FLOOR_TILE_B", "FLOOR_WOOD_A", "FLOOR_WOOD_B",
            "FLOOR_WOOD_C", "FLOOR_WOOD_D", "HOLE_LADDER", "LADDER_UP", "RUG_BOTTOM",
            "RUG_BOTTOM_LEFT", "RUG_BOTTOM_RIGHT", "RUG_CENTER", "RUG_CENTER_PLAIN",
            "RUG_LEFT", "RUG_RIGHT", "RUG_SMALL", "RUG_TOP",
            "RUG_TOP_LEFT", "RUG_TOP_RIGHT", "STAIRS_DOWN", "STAIRS_UP",
            "TRAPDOOR", "BRASS_KEY", "WREN_TRAPDOOR",
        },
    },
    "cave": {
        "named": 127,
        "walkable": {
            "BONES", "BRIDGE_HORIZONTAL", "BRIDGE_VERTICAL", "EDGE_TOP_EXIT", "FLOOR_A",
            "FLOOR_B", "FLOOR_C", "FLOOR_MOSS", "GATE_FRONT_OPEN",
            "BURIAL_FLOOR", "BURIAL_RUNE_WEST", "BURIAL_RUNE_EAST",
            "GATE_SIDE_OPEN", "LADDER_DOWN", "LADDER_UP", "PRESSURE_PLATE",
            "PRESSURE_PLATE_DOWN", "PUDDLE", "RAIL_EAST_NORTH", "RAIL_EAST_SOUTH",
            "RAIL_HORIZONTAL", "RAIL_VERTICAL", "RAIL_WEST_NORTH", "RAIL_WEST_SOUTH",
            "SPIKES_DOWN", "SPIKES_UP", "SPIKES_WARNING", "STONE_CRACKING", "STONE_FIXED",
            "STONE_PHASING", "TUNNEL", "VENT",
        },
    },
    "dungeon": {
        "named": 199,
        "walkable": {
            "ARCHWAY", "BARS_DOOR_OPEN", "BLOCK_LOWERED", "BONES",
            "CARPET_BOTTOM", "CARPET_BOTTOM_LEFT", "CARPET_BOTTOM_RIGHT", "CARPET_CENTER",
            "CARPET_LEFT", "CARPET_RIGHT", "CARPET_TOP", "CARPET_TOP_LEFT",
            "CARPET_TOP_RIGHT", "DUNGEON_DOOR_OPEN", "EDGE_TOP_EXIT", "FLOOR_A", "FLOOR_B",
            "FLOOR_CRACKED", "FLOOR_GRATE", "GATE_FRONT_OPEN", "GATE_SIDE_OPEN",
            "LADDER_UP", "PRESSURE_PLATE", "PRESSURE_PLATE_DOWN", "PUDDLE",
            "RUNE", "RUNE_LIT", "SAW_RAIL_EAST", "SAW_RAIL_HORIZONTAL", "SAW_RAIL_NORTH",
            "SAW_RAIL_SOUTH", "SAW_RAIL_VERTICAL", "SAW_RAIL_WEST", "SPIKES_DOWN", "STAIRS_DOWN",
            "STAIRS_UP", "TIMED_SPIKES_DOWN", "TIMED_SPIKES_UP", "TIMED_SPIKES_WARNING",
            "TRAPDOOR", "RAFT",
        }
        | {f"{piece}_{mark}" for piece in ("LOCK_PLATE", "PIN_DOWN")
           for mark in ("CIRCLE", "DIAMOND", "SQUARE", "TRIANGLE")}
        # The ritual circle is flat paint on the floor. Its four corner cells are plain floor.
        | {f"RITUAL_R{row}C{col}" for row in range(5) for col in range(7)
           if (row, col) not in ((0, 0), (0, 6), (4, 0), (4, 6))},
    },
}
SHARED = [
    "EDGE_TOP", "EDGE_LEFT", "EDGE_RIGHT", "EDGE_TOP_LEFT", "EDGE_TOP_RIGHT", "EDGE_LEFT_RIGHT",
    "EDGE_TOP_LEFT_RIGHT", "EDGE_DOT_LEFT", "EDGE_DOT_RIGHT", "EDGE_DOT_BOTH", "EDGE_LEFT_DOT_RIGHT",
    "EDGE_RIGHT_DOT_LEFT", "EDGE_TOP_EXIT",
    "WALL", "WALL_END_LEFT", "WALL_END_RIGHT", "WALL_PILLAR",
]
# The one walkable edge: the way out through a south wall.
EXITS = {"EDGE_TOP_EXIT"}
interior_records = {}
for name, expected in INTERIOR_TILESETS.items():
    records = tileset(ROOT / f"assets/tilesets/{name}.tsx")
    interior_records[name] = records
    assert len(records) == 255 and all(index == tile["runtime"] for index, tile in records.items())
    masks = {tile["symbol"]: tile["collision"] for tile in records.values()}
    index_of = {tile["symbol"]: index for index, tile in records.items()}
    assert [index_of[piece] for piece in SHARED] == [*range(0x01, 0x0E), *range(0x10, 0x14)], name
    # A side opening would lack the wall face that the 3/4 view needs on its north side, so no
    # piece opens an east or west wall. A passage that way is floor under a wall face.
    assert not any(s.startswith("EDGE_") and s.endswith("_EXIT") and s not in EXITS for s in masks), name
    assert {s for s, mask in masks.items() if mask == 0} == expected["walkable"], name
    # The room's structure blocks its whole cell. Everything that stands on the floor blocks
    # where its art is, and it always blocks somewhere.
    for piece in SHARED:
        assert masks[piece] == (0 if piece in EXITS else 0xFFFF), (name, piece)
    assert all(s.startswith("ATLAS_") is False or mask == 0xFFFF for s, mask in masks.items())
    assert sum(not s.startswith("ATLAS_") for s in masks) == expected["named"], name
    assert not any(tile["portal"] for tile in records.values())
    for solid in ("CHEST_CLOSED", "CHEST_OPEN", "POT", "POT_BROKEN", "BARREL", "CRATE"):
        assert masks[solid] != 0, (name, solid)
    # A gate that crosses a passage blocks the whole way across while it is closed.
    if name != "house":
        assert masks["GATE_FRONT"] == 0xFFFF and masks["GATE_SIDE"] == 0x0F0F
        assert masks["GATE_FRONT_OPEN"] == masks["GATE_SIDE_OPEN"] == 0
        assert masks["PRESSURE_PLATE"] == masks["PRESSURE_PLATE_DOWN"] == 0
assert tileset(ROOT / "assets/tilesets/house.tsx") == {t["frame"]: t for k, t in house.items() if k != 255}


# Collision shapes. A mask follows its art roughly, as one of a few simple convex shapes: the
# whole cell, a half, a quadrant, the diamond, the cell with two corners cut, or a half diamond.
CONVEX = {
    0xFFFF, 0x00FF, 0xFF00, 0x0F0F, 0xF0F0, 0x000F, 0x00F0, 0x0F00, 0xF000, 0x93C6,
    0xFFC6, 0x93FF, 0xF3F6, 0x9FCF, 0xC600, 0x0093, 0x090C, 0x3060,
}
# Terrain that crosses cell corners is the exception: three quadrants of a tree clump, a cliff
# corner or a fence corner, and the two roof slopes.
TERRAIN_SHAPES = {0xFFF0, 0xFF0F, 0xF0FF, 0x0FFF, 0xF660, 0xCF0C}
world_records = tileset(ROOT / "assets/tilesets/world.tsx")
for name, records in {**interior_records, "world": world_records}.items():
    for tile in records.values():
        allowed = CONVEX | {0} | (TERRAIN_SHAPES if name == "world" else set())
        assert tile["collision"] in allowed, (name, tile["symbol"], hex(tile["collision"]))
# States and pieces of one thing block alike, in every tileset that has them.
ALIKE = (
    ("SWITCH_LEFT", "SWITCH_RIGHT"), ("CHEST_CLOSED", "CHEST_OPEN"), ("BARREL", "CRATE"),
    ("MINECART", "MINECART_FULL"), ("STATUE", "STATUE_BROKEN"),
    ("PEDESTAL", "ORB_DARK", "ORB_LIT", "LANTERN_PEDESTAL", "SEAL_DIAMOND", "SEAL_CIRCLE",
     "SEAL_TRIANGLE", "SEAL_SQUARE"),
    ("TABLE", "TABLE_SET", "TABLE_CANDLE", "TABLE_LEFT", "TABLE_MIDDLE", "TABLE_RIGHT",
     "TABLE_WORKSHOP_RECORD", "TABLE_SURVEY_NOTES"),
    ("COUNTER_LEFT", "COUNTER_MIDDLE", "COUNTER_RIGHT", "COUNTER_SINK"),
    ("CHAIR_SOUTH", "CHAIR_NORTH", "CHAIR_EAST", "CHAIR_WEST"),
    ("ROCK_SMALL", "ROCK_FLAT"), ("TORCH_POST", "FLAG"),
    ("PRESSURE_PLATE", "PRESSURE_PLATE_DOWN"),
    ("MIRROR_SLASH", "MIRROR_BACKSLASH"),
    ("SPIKES_DOWN", "SPIKES_WARNING", "SPIKES_UP"),
    ("TIMED_SPIKES_DOWN", "TIMED_SPIKES_WARNING", "TIMED_SPIKES_UP"),
    ("PULSE_CRYSTAL", "PULSE_CRYSTAL_CHARGING"),
    ("STONE_FIXED", "STONE_PHASING", "STONE_CRACKING"),
)
shared_masks = {}
for name, records in {**interior_records, "world": world_records}.items():
    masks = {tile["symbol"]: tile["collision"] for tile in records.values()}
    for group in ALIKE:
        found = {masks[member] for member in group if member in masks}
        assert len(found) <= 1, (name, group)
    for member in ("POT", "POT_BROKEN", "CHEST_CLOSED", "BARREL", "CRATE", "SWITCH_LEFT", "CANDELABRA", "RUBBLE"):
        if member in masks:
            assert shared_masks.setdefault(member, masks[member]) == masks[member], (name, member)
# An obstacle is not fully solid when its art leaves much of the cell bare.
for name, records in interior_records.items():
    masks = {tile["symbol"]: tile["collision"] for tile in records.values()}
    for member in ("POT", "POT_BROKEN", "CHEST_CLOSED", "SWITCH_LEFT", "STOOL", "PLANT", "LANTERN", "BRAZIER", "URN"):
        assert masks.get(member, 1) != 0xFFFF, (name, member)

with Image.open(ROOT / "assets/images/tiles16.png") as art:
    roof_atlas = art.convert("RGBA")
    authored_pixels = roof_atlas.tobytes()
    draw_building_tiles(roof_atlas)
    assert roof_atlas.tobytes() == authored_pixels, "run tools/draw_building_tiles.py"

# No tile holds a block of checkerboard stipple, in any frame: it flickers when the view scrolls
# one pixel at a time. Shade is a second line inside a rim or a few hatch strokes.
for path in sorted((ROOT / "assets/images").glob("*.png")):
    if not path.name.startswith(("tiles16", "ambient16", "overlay16")) or "collision" in path.name:
        continue
    pixels = Image.open(path).convert("RGBA")
    data = pixels.load()
    for top in range(0, pixels.height, 16):
        for left in range(0, pixels.width, 16):
            for y in range(top, top + 13):
                for x in range(left, left + 13):
                    first = data[x, y]
                    assert not all(
                        data[x + i, y + j][3] and (data[x + i, y + j][0] > 127) == ((first[0] > 127) ^ ((i + j) & 1 == 1))
                        for j in range(4)
                        for i in range(4)
                    ), f"{path.name}: checkerboard stipple in cell {(left // 16, top // 16)}"

# The opening and the finale share a chamber. These checks keep the
# scene whole: one closed room whose floor can all be reached, the circle laid out around its
# center marker, and something that moves on every screen.
ritual = by_symbol["RITUAL"]
assert ritual.tileset == "dungeon"


def chamber(x, y):
    return ritual.tiles[ritual.data[y * ritual.width + x]]


circle_x, circle_y = position("RitualCircle")
for row in range(5):
    for col in range(7):
        here = chamber(circle_x - 3 + col, circle_y - 2 + row)["symbol"]
        if (row, col) in ((0, 0), (0, 6), (4, 0), (4, 6)):
            assert here.startswith("FLOOR_"), (row, col, here)
        else:
            assert here == f"RITUAL_R{row}C{col}", (row, col, here)
reached = standing_tiles(Ground(ritual).walk(position(ritual.spawn)))
for y in range(ritual.height):
    for x in range(ritual.width):
        tile = chamber(x, y)
        if tile["collision"] == 0:
            assert (x, y) in reached, f"the ritual chamber floor at {(x, y)} is walled off"
        if tile["symbol"].startswith("FLOOR_"):
            assert any(
                any(rows is not None for rows in chamber(x + dx, y + dy)["phases"])
                for dx in range(-5, 6) for dy in range(-3, 4)
                if 0 <= x + dx < ritual.width and 0 <= y + dy < ritual.height
            ), f"nothing moves in sight of {(x, y)}"
for name in ("RitualPanStart", "RitualReveal", "RitualAltar", "RitualCircle"):
    assert names[name]["area"] == ritual.area, name

# The lights-out cave. A boulder in a niche of the northern clearing hides its entrance: on the
# entrance it closes the niche, and its one way to roll uncovers the way down.
entrance, aside = position("LightsOutCaveEntrance"), position("LightsOutCaveBoulderAside")
niche = cells_of("LightsOutCaveAlcove")
assert niche == {entrance, aside} and aside == (entrance[0], entrance[1] - 1)
assert len({(x // CHUNK_WIDTH, y // CHUNK_HEIGHT) for x, y in niche}) == 1, "the boulder leaves its chunk"
assert tiles[at(*entrance)]["symbol"] == "HOLE_LADDER"
assert tiles[at(*aside)]["symbol"].startswith("GRASS_")
for x, y in niche:
    assert all(tiles[at(x + dx, y)]["collision"] == 0xFFFF for dx in (-1, 1)), "the niche has a side way"
assert tiles[at(aside[0], aside[1] - 1)]["collision"] == 0xFFFF
below = entrance[0], entrance[1] + 1
assert below in seen
covered = standing_tiles(Ground(m, blocked={entrance}).walk(below))
assert not niche & covered, "the boulder does not close the niche"
assert entrance in standing_tiles(Ground(m, blocked={aside}).walk(below))

caves = by_symbol["VILLAGE_CAVES"]
assert caves.tileset == "cave"
assert {o["handler"] for o in caves.objects if o["handler"]} == {
    "lights_out_cave_plate", "open_chest", "show_state", "take_passage"}


def cave_tile(x, y):
    return caves.tiles[caves.data[y * caves.width + x]]


ladder, gate, chest = (position(f"LightsOutCave{name}") for name in ("Ladder", "Gate", "Chest"))
plates, rooms = cells_of("LightsOutCavePlates"), cells_of("LightsOutCaveRooms")
assert cave_tile(*ladder)["symbol"] == "LADDER_UP" and cave_tile(*gate)["symbol"] == "GATE_SIDE"
assert cave_tile(*chest)["symbol"] == "CHEST_CLOSED"
assert all(cave_tile(*cell)["symbol"] == "PRESSURE_PLATE" for cell in plates)
# The plates touch in a 3x3 board, with the gate east of its middle row.
west, north = min(plates)
assert plates == {(west + x, north + y) for x in range(3) for y in range(3)}
assert gate == (west + 3, north + 1)
arrival = ladder[0], ladder[1] + 1
shut = standing_tiles(Ground(caves).walk(arrival))
opened = standing_tiles(Ground(caves, opened={gate}).walk(arrival))
assert plates <= shut and not any(step in shut for step in adjacent(chest)), "the gate holds nothing shut"
assert any(step in opened for step in adjacent(chest)), "the chest cannot be reached"
assert opened - {ladder} <= rooms, "LightsOutCaveRooms does not cover the cave"
for cell in rooms:
    if cave_tile(*cell)["collision"] == 0:
        assert cell in opened, f"the cave floor at {cell} is walled off"
# The gate is on screen from anywhere on the board: its whole width, and at least three quarters
# of its height.
for x, y in Ground(caves).walk(arrival).within(plates):
    left = min(max(x - (128 - 16) // 2, 0), caves.width * 16 - 128)
    top = min(max(y - (64 - 16) // 2, 0), caves.height * 16 - 64)
    assert left <= gate[0] * 16 <= left + 128 - 16, (x, y)
    assert min(gate[1] * 16 + 16, top + 64) - max(gate[1] * 16, top) >= 12, (x, y)
# Lights Out, walked on this floor: each step onto a plate toggles it and the plates beside it.
# Every arrangement that the traveler can make can still be solved, so nobody is ever stuck.
bits = {cell: 1 << i for i, cell in enumerate(sorted(plates, key=lambda c: (c[1], c[0])))}
toggles = {cell: bits[cell] | sum(bits.get(step, 0) for step in adjacent(cell)) for cell in plates}
solved = sum(bits.values())
first = arrival, 0
came_from, queue = {first: []}, deque([first])
while queue:
    cell, down = queue.popleft()
    if down == solved:
        continue
    for step in adjacent(cell):
        if step not in shut or step == gate:
            continue
        state = step, down ^ toggles.get(step, 0)
        if state not in came_from:
            came_from[state] = []
            queue.append(state)
        came_from[state].append((cell, down))
good = {state for state in came_from if state[1] == solved}
assert good, "the plates cannot all be lowered"
queue = deque(good)
while queue:
    for state in came_from[queue.popleft()]:
        if state not in good:
            good.add(state)
            queue.append(state)
assert len(good) == len(came_from), "the walker can reach an arrangement with no way to the solution"
# Something moves in sight of every floor cell, and every chunk with floor has an ambient effect.
for x, y in opened:
    assert any(
        any(rows is not None for rows in cave_tile(x + dx, y + dy)["phases"])
        for dx in range(-5, 6) for dy in range(-3, 4)
        if 0 <= x + dx < caves.width and 0 <= y + dy < caves.height
    ), f"nothing moves in sight of {(x, y)}"
    chunk_x, chunk_y = x // CHUNK_WIDTH * CHUNK_WIDTH, y // CHUNK_HEIGHT * CHUNK_HEIGHT
    assert any(
        cave_tile(cx, cy)["ambient"] != "none"
        for cx in range(chunk_x, min(chunk_x + CHUNK_WIDTH, caves.width))
        for cy in range(chunk_y, min(chunk_y + CHUNK_HEIGHT, caves.height))
    ), f"no ambient tile in the chunk of {(x, y)}"
# No other cave of the shared map is on screen from anywhere the traveler can stand.
cave_rooms = {name: cells_of(name) for name, o in names.items()
              if o["area"] == caves.area and name.endswith("Rooms")}
for name, room in cave_rooms.items():
    for x, y in room:
        if cave_tile(x, y)["collision"] == 0:
            seen_cells = {(x + dx, y + dy) for dx in range(-5, 6) for dy in range(-3, 4)}
            assert not any(seen_cells & other for key, other in cave_rooms.items() if key != name), (name, x, y)

# The southern mine. Its entrance is in the quarry's cliff, flanked by torches and closed from the
# north by a boulder, and its four chambers lie along one route.
southern_mine = by_symbol["SOUTHERN_MINE"]
assert southern_mine.tileset == "cave"
assert {o["handler"] for o in southern_mine.objects if o["handler"]} == {
    "mine_lights_out_plate", "open_chest", "press_plate", "show_state", "take_passage"}
mine_entrance = position("MineEntrance")
assert tiles[at(*mine_entrance)]["symbol"] == "CLIFF_MINE" and names["MineEntrance"]["handler"] == "take_passage"
mine_mouth = mine_entrance[0], mine_entrance[1] + 1
assert mine_mouth in seen
assert [tiles[at(mine_entrance[0] + dx, mine_mouth[1])]["symbol"] for dx in (-1, 1)] == ["TORCH_POST"] * 2
assert tiles[at(mine_entrance[0], mine_entrance[1] - 1)]["symbol"] == "BOULDER"


def mine_tile(x, y):
    return southern_mine.tiles[southern_mine.data[y * southern_mine.width + x]]


mine_exit = position("SouthernMineExit")
assert mine_tile(*mine_exit)["symbol"] == "EDGE_TOP_EXIT" and names["SouthernMineExit"]["handler"] == "take_passage"
mine_arrival = mine_exit[0], mine_exit[1] - 1
shortcut_gate, shortcut_plate = position("SouthernMineShortcutGate"), position("SouthernMineShortcutPlate")
lights_gate = position("SouthernMineLightsOutGate")
goblin_chest, lights_chest = position("SouthernMineGoblinChest"), position("SouthernMineLightsOutChest")
board = cells_of("SouthernMineLightsOutPlates")
assert mine_tile(*shortcut_gate)["symbol"] == "GATE_FRONT" and mine_tile(*lights_gate)["symbol"] == "GATE_SIDE"
assert mine_tile(*shortcut_plate)["symbol"] == "PRESSURE_PLATE"
assert mine_tile(*goblin_chest)["symbol"] == mine_tile(*lights_chest)["symbol"] == "CHEST_CLOSED"
assert all(mine_tile(*cell)["symbol"] == "PRESSURE_PLATE" for cell in board)
# The plate lies right in front of its gate, on the side of the rats' chamber.
assert shortcut_plate == (shortcut_gate[0], shortcut_gate[1] - 1)
# A 4x4 board of touching plates, with the gate east of its rows.
board_west, board_north = min(board)
assert board == {(board_west + x, board_north + y) for x in range(4) for y in range(4)}
assert board_north <= lights_gate[1] < board_north + 4 and lights_gate[0] > board_west + 3
shut_mine = standing_tiles(Ground(southern_mine).walk(mine_arrival))
shortcut_open = standing_tiles(Ground(southern_mine, opened={shortcut_gate}).walk(mine_arrival))
open_mine = standing_tiles(Ground(southern_mine, opened={shortcut_gate, lights_gate}).walk(mine_arrival))
assert shortcut_plate in shut_mine and board <= shut_mine
assert any(step in shut_mine for step in adjacent(goblin_chest))
assert not any(step in shut_mine for step in adjacent(lights_chest)), "the gate holds nothing shut"
assert any(step in open_mine for step in adjacent(lights_chest)), "the second chest cannot be reached"
assert clear_tiles(southern_mine) <= open_mine, "the mine has walled-off floor"
# Every creature stands on open floor, and the goblins hold the mouth of the chest's nook: with
# their post blocked, nobody walks up to the chest.
for post in ("MineSkeleton", "MineGoblins", "MineRats"):
    assert position(post) in shut_mine and names[post]["handler"] is None, post
# The scenes of The Chains Below borrow the rats' chamber: the cage lands on open floor, and Marit
# sits four tiles above it with open floor between, for the traveler to walk up.
chains_cage, chains_cell = position("ChainsCage"), position("ChainsCell")
assert chains_cage == (chains_cell[0], chains_cell[1] + 4)
assert all((chains_cell[0], chains_cell[1] + dy) in shut_mine for dy in range(5))
assert names["ChainsCage"]["handler"] is None and names["ChainsCell"]["handler"] is None
nook = standing_tiles(Ground(southern_mine, bodies=[position("MineGoblins")]).walk(mine_arrival))
assert not any(step in nook for step in adjacent(goblin_chest)), "the goblins do not guard the chest"
# Lights Out, walked on this floor, as in the lights-out cave. No arrangement is a dead end.
mine_bits = {cell: 1 << i for i, cell in enumerate(sorted(board, key=lambda c: (c[1], c[0])))}
mine_toggles = {cell: mine_bits[cell] | sum(mine_bits.get(step, 0) for step in adjacent(cell)) for cell in board}
mine_solved = sum(mine_bits.values())
# Only the chamber of the board matters: the state is clear on every entry, and walking anywhere
# else leaves it as it is. The walk starts where the passage meets the chamber.
mine_chamber = {cell for cell in shortcut_open if board_west - 3 <= cell[0] < lights_gate[0]}
mine_first = (board_west - 2, lights_gate[1]), 0
assert mine_first[0] in mine_chamber
mine_from, mine_queue = {mine_first: []}, deque([mine_first])
while mine_queue:
    cell, down = mine_queue.popleft()
    if down == mine_solved:
        continue
    for step in adjacent(cell):
        if step not in mine_chamber:
            continue
        state = step, down ^ mine_toggles.get(step, 0)
        if state not in mine_from:
            mine_from[state] = []
            mine_queue.append(state)
        mine_from[state].append((cell, down))
mine_good = {state for state in mine_from if state[1] == mine_solved}
assert mine_good, "the mine's plates cannot all be lowered"
mine_queue = deque(mine_good)
while mine_queue:
    for state in mine_from[mine_queue.popleft()]:
        if state not in mine_good:
            mine_good.add(state)
            mine_queue.append(state)
assert len(mine_good) == len(mine_from), "the walker can reach an arrangement with no way to the solution"
# Something moves in sight of every floor cell, and every chunk with floor has an ambient effect.
for x, y in open_mine - {mine_exit}:
    assert any(
        any(rows is not None for rows in mine_tile(x + dx, y + dy)["phases"])
        for dx in range(-5, 6) for dy in range(-3, 4)
        if 0 <= x + dx < southern_mine.width and 0 <= y + dy < southern_mine.height
    ), f"nothing moves in sight of {(x, y)}"
    chunk_x, chunk_y = x // CHUNK_WIDTH * CHUNK_WIDTH, y // CHUNK_HEIGHT * CHUNK_HEIGHT
    assert any(
        mine_tile(cx, cy)["ambient"] != "none"
        for cx in range(chunk_x, min(chunk_x + CHUNK_WIDTH, southern_mine.width))
        for cy in range(chunk_y, min(chunk_y + CHUNK_HEIGHT, southern_mine.height))
    ), f"no ambient tile in the chunk of {(x, y)}"
# The miners' dwelling stands by the entrance, and its door leads to the foreman.
dwelling_door = position("MinerDwellingDoor")
assert names["MinerDwellingDoor"]["handler"] == "enter_house"
for site in ("MinerTobinPost", "MinerHalePost"):
    cell = position(site)
    assert cell in seen and tiles[at(*cell)]["collision"] == 0, site
    assert cell != (dwelling_door[0], dwelling_door[1] + 1)
assert position("BrennaPost") in room_cells["MinerDwelling"]

# The laser vault. The mine door in the southern clearing leads in, and from the clearing only.
mine, vault_exit = position("LaserVaultEntrance"), position("LaserVaultExit")
assert mine in south and tiles[at(*mine)]["symbol"] == "CLIFF_MINE"
assert names["LaserVaultEntrance"]["handler"] == "take_passage"
mouth = mine[0], mine[1] + 1
assert mouth in seen & standing_tiles(Ground(m, blocked=gate).walk(village_side))
# Torches mark the way in, clear of the approach.
assert [tiles[at(mine[0] + dx, mouth[1])]["symbol"] for dx in (-1, 1)] == ["TORCH_POST"] * 2
# The whole mine door is walked through, and the player is back below it on the way out.
assert mine in standing_tiles(Ground(m).walk(mouth))

dungeons = by_symbol["LASER_VAULT"]
assert dungeons.tileset == "dungeon"
assert {o["handler"] for o in dungeons.objects if o["handler"]} == {
    "laser_vault_beam", "laser_vault_mirror", "open_chest", "show_message", "show_state",
    "take_passage"}


def dungeon_tile(x, y):
    if not (0 <= x < dungeons.width and 0 <= y < dungeons.height):
        return None
    return dungeons.tiles[dungeons.data[y * dungeons.width + x]]


# Even with the bars raised, the stone on their approach is a barrier. Neither that
# stone nor a single raised spike tile can be skirted by a partial-tile sidestep.
crypt = by_symbol["UNDERCROFT"]
crypt_spawn = position("UndercroftSpawn")
crypt_goal = position("UndercroftCase")
crypt_goal = (crypt_goal[0], crypt_goal[1] + 1)
passage = {position("Undercroft" + name) for name in
           ("SouthGate", "NorthGate", "SouthStone", "NorthStone")}
assert crypt_goal in standing_tiles(Ground(crypt, opened=passage).walk(crypt_spawn))
for name in ("SouthStone", "NorthStone", "SouthTrap", "NorthTrap"):
    blocked = {position("Undercroft" + name)}
    route = Ground(crypt, opened=passage - blocked, blocked=blocked)
    assert crypt_goal not in standing_tiles(route.walk(crypt_spawn)), name
vault_room = by_symbol["ARCHIVE_VAULT"]
vx, vy = position("ArchiveVaultCase")
assert (vx, vy + 1) in standing_tiles(Ground(vault_room).walk(position("ArchiveVaultSpawn")))

def check_cave_edges(area):
    """Exposed wall ends and corner dots must close the outline, even at passage mouths."""
    walls = WALL_ROWS["cave"]
    room = {(i % area.width, i // area.width) for i, tile in enumerate(area.data)
            if tile != 255 and tile not in walls and tile not in EDGE_CELLS}
    interior = room | {(x, y - 1) for x, y in room}
    for i, tile in enumerate(area.data):
        x, y = i % area.width, i // area.width
        if (x, y) in room:
            continue
        if (x, y) in interior:
            ends = ((x - 1, y) in room) + 2 * ((x + 1, y) in room)
            if not ends and tile in walls and tile not in (0x11, 0x12, 0x13):
                continue
            expected = 0x10 + ends
        else:
            left, right = (x - 1, y) in interior, (x + 1, y) in interior
            if (x, y - 1) in room:
                expected = (0x01, 0x04, 0x05, 0x07)[left + 2 * right]
            elif left and right:
                expected = 0x06
            elif left:
                expected = 0x0B if (x + 1, y - 1) in room else 0x02
            elif right:
                expected = 0x0C if (x - 1, y - 1) in room else 0x03
            else:
                dots = ((x - 1, y - 1) in room) + 2 * ((x + 1, y - 1) in room)
                expected = (255, 0x08, 0x09, 0x0A)[dots]
        assert (0x01 if tile == 0x0D else tile) == expected, (
            f"{area.symbol} {(x, y)}: expected edge or wall {expected:#04x}, got {tile:#04x}")


for cave_name in ("CRYSTAL_CAVE", "HOLLOW_MOUNTAIN"):
    check_cave_edges(by_symbol[cave_name])


# The old mine is a loop. Each obstacle cuts the long route at pixel precision,
# and the opened gate lets a returning player avoid the entire river.
def check_hollow():
    mine = by_symbol["HOLLOW_MOUNTAIN"]
    spawn = position("HollowSpawn")
    door = position("HollowDoor")
    gate = position("HollowGate")
    rail = {position("HollowCart"), position("HollowTimber")}
    x, y = position("HollowFlood")
    drain = {(x + dx, y - dy) for dx in (-1, 0, 1) for dy in range(3)}
    stones = {position("HollowStone" + c) for c in "ABCDE"}

    def reachable(opened, avoid=()):
        return standing_tiles(Ground(mine, opened=opened).walk(spawn, avoid=avoid))

    start = reachable(set())
    for target in ("HollowPoints", "HollowCart", "HollowMeal", "HollowTimber"):
        assert start.intersection(adjacent(position(target)))
    assert reachable(rail).intersection(adjacent(position("HollowCount")))
    assert not start.intersection(adjacent(position("HollowDrain")))
    assert reachable(rail).intersection(adjacent(position("HollowDrain")))
    assert door not in reachable(rail | stones)
    assert door not in reachable(rail | drain)
    assert door in reachable(rail | drain | stones)
    assert door not in reachable(rail | drain | stones, {position("HollowLanding")})
    assert door in reachable(rail | {gate}, stones)


check_hollow()

# The wizard and all three fittings remain solid throughout the interruption.
chamber = by_symbol["SEAL_CHAMBER"]
orbs = {position(name) for name in ("SealWest", "SealNorth", "SealEast")}
assert all(chamber.tiles[chamber.data[y * chamber.width + x]]["symbol"] == "ORB_LIT" for x, y in orbs)
floor = standing_tiles(Ground(chamber, blocked=orbs, bodies=[position("SealChamberMalrec")])
                       .walk(position("SealChamberSpawn")))
assert position("SealChamberExit") in floor
for x, y in orbs:
    assert (x + (1 if x < 5 else -1 if x > 5 else 0), y + (x == 5)) in floor

castle = by_symbol["VENLOR"]
aisle = set(adjacent(position("VenlorDrawing"))).intersection(adjacent(position("LifeOfMalrec")))
assert aisle.intersection(standing_tiles(Ground(castle, opened={position("HallGate")})
                                        .walk(position("VenlorSpawn"))))
kitchen = Ground(interiors, bodies=[position("RatNest")]).walk(position("RatHall"))
assert standing_tiles(kitchen).intersection(adjacent(position("ElizaTable")))

# Both cellar rooms, including the arch between them, can be traversed before the lock opens.
lab = by_symbol["MALREC_CELLAR"]
assert lab.tileset == "dungeon"
lab_floor = standing_tiles(Ground(lab).walk(position("MalrecCellarSpawn")))
assert clear_tiles(lab) <= lab_floor
for note in ("CellarPondNote", "CellarCageNote", "CellarRoomNote"):
    assert lab_floor.intersection(adjacent(position(note))), note
for marker in ("Desk", "Notes", "MirrorA", "MirrorB", "MirrorC", "MirrorD"):
    x, y = position("MalrecCellar" + marker)
    assert any(cell in lab_floor for cell in ((x-1, y), (x+1, y), (x, y-1), (x, y+1))), marker

# The puzzle's geometry as the C++ declares it, which the beam is worked out from.
vault_logic = (ROOT / "src/logic/laser_vault.h").read_text()


for marker, facing in re.findall(r"\{positions::(MalrecCellarMirror\w+), MIRROR_(SLASH|BACKSLASH)\}", vault_logic):
    x, y = position(marker)
    assert lab.tiles[lab.data[y * lab.width + x]]["symbol"] == f"MIRROR_{facing}", marker


def declared(name):
    body = re.search(rf"{name}\[\] = \{{(.*?)\}};", vault_logic, re.DOTALL).group(1)
    return [position(marker) for marker in re.findall(r"positions::(\w+)", body)]


turning = [(position(marker), facing) for marker, facing in
           re.findall(r"\{positions::(LaserVaultMirror\w+), MIRROR_(SLASH|BACKSLASH)\}", vault_logic)]
mirrors = [cell for cell, _ in turning]
fixed, blockers = declared("LASER_VAULT_FIXED"), declared("LASER_VAULT_BLOCKERS")
source, receptor = position("LaserVaultSource"), position("LaserVaultReceptor")
gate_cell, chest = position("LaserVaultGate"), position("LaserVaultChest")
plaque = position("LaserVaultPlaque")
assert len(turning) == 4 and mirrors == [position(f"LaserVaultMirror{k}") for k in "ABCD"]
for cell, facing in turning:
    assert dungeon_tile(*cell)["symbol"] == f"MIRROR_{facing}", cell
    assert names[next(n for n in names if position(n) == cell and n.startswith("LaserVaultMirror"))][
        "handler"] == "laser_vault_mirror"
for cells, symbol_name in ((fixed, "MIRROR_FIXED"), (blockers, "BRAZIER"), ([source], "LASER_SOURCE"),
                           ([receptor], "RECEPTOR"), ([gate_cell], "GATE_SIDE"),
                           ([chest], "CHEST_CLOSED"), ([plaque], "PLAQUE")):
    assert cells and all(dungeon_tile(*cell)["symbol"] == symbol_name for cell in cells), symbol_name

floor_cells, beam_cells = cells_of("LaserVaultFloor"), cells_of("LaserVaultBeam")
# Everything solid on the puzzle floor is something that the beam knows of, and nothing else is.
objects_on_floor = {source, receptor, *mirrors, *fixed, *blockers}
assert objects_on_floor <= floor_cells
assert {cell for cell in floor_cells if dungeon_tile(*cell)["collision"]} == objects_on_floor
# The beam's region is the floor with the walls around it, and it spans several chunks.
assert beam_cells == {(x + dx, y + dy) for x, y in floor_cells for dx in (-1, 0, 1) for dy in (-1, 0, 1)}
assert names["LaserVaultBeam"]["handler"] == "laser_vault_beam"
assert len({x // CHUNK_WIDTH for x, y in beam_cells}) > 1
assert len({y // CHUNK_HEIGHT for x, y in beam_cells}) > 1

vault_exit = position("LaserVaultExit")
assert dungeon_tile(*vault_exit)["symbol"] == "EDGE_TOP_EXIT"
assert names["LaserVaultExit"]["handler"] == "take_passage"
# The mine door and the exit are the two ends of one passage, listed in the area's table.
dungeon_logic = (ROOT / "src/logic/area_laser_vault.h").read_text()
assert "{positions::LaserVaultEntrance, positions::LaserVaultExit, -1}" in dungeon_logic
assert "AREA_EXIT<AREA_LASER_VAULT> = positions::LaserVaultExit;" in dungeon_logic

arrival = vault_exit[0], vault_exit[1] - 1
assert arrival not in {position(n) for n, o in names.items()
                       if o["handler"] and o["area"] == dungeons.area and len(o["points"]) == 1}
shut = standing_tiles(Ground(dungeons).walk(arrival))
opened = standing_tiles(Ground(dungeons, opened={gate_cell}).walk(arrival))
assert not any(step in shut for step in adjacent(chest)), "the gate holds nothing shut"
assert any(step in opened for step in adjacent(chest)), "the chest cannot be reached"
assert clear_tiles(dungeons) <= opened, "the vault has walled-off floor"
# Everything that is turned or read can be faced from a cell the player reaches while it matters.
# Turning a mirror never changes the ground, so no arrangement can shut the player out of one.
for cell in (*mirrors, *fixed, plaque):
    assert any(step in shut for step in adjacent(cell)), f"{cell} cannot be faced"


def beam(state):
    """The cells that the beam crosses with the mirrors of `state` turned, and whether it ends in
    the receptor. Mirrors the walk in src/logic/laser_vault.cpp."""
    facing = {cell: (rest == "BACKSLASH") ^ (state >> i & 1) for i, (cell, rest) in enumerate(turning)}
    facing.update({cell: 0 for cell in fixed})
    x, y = source
    dx, dy = 1, 0
    cells = []
    for _ in range(2 * len(floor_cells)):
        x, y = x + dx, y + dy
        cells.append((x, y))
        assert (x, y) in beam_cells, (state, x, y)
        if (x, y) == receptor:
            return cells, True
        if (x, y) in facing:
            assert cells.count((x, y)) == 1, f"arrangement {state} meets a mirror twice"
            # "/" turns east to north; "\\" turns east to south.
            dx, dy = (dy, dx) if facing[x, y] else (-dy, -dx)
        elif (x, y) not in floor_cells or (x, y) in blockers or (x, y) == source:
            return cells, False
    raise AssertionError("the beam does not end")


states = {state: beam(state) for state in range(1 << len(turning))}
solving = [state for state, (_, lit) in states.items() if lit]
assert len(solving) == 1, solving
solution = solving[0]
# The puzzle starts unsolved, and it needs three of the four mirrors turned: turning them all fails.
assert bin(solution).count("1") == 3, solution
for state, (cells, lit) in states.items():
    if not lit:
        # A beam that misses strikes something solid, never an open doorway or the gate.
        assert dungeon_tile(*cells[-1])["collision"] != 0 and cells[-1] != gate_cell, (state, cells[-1])
# The light leads the way: from rest, turning the next mirror of the solution that the beam meets
# lengthens its run through the solving mirrors, until the crystal lights.
state = 0
while state != solution:
    met = [mirrors.index(cell) for cell in states[state][0] if cell in mirrors]
    wrong = [i for i in met if (solution >> i & 1) and not (state >> i & 1)]
    assert wrong, f"the beam of arrangement {state} reaches no mirror to turn"
    longer = state | 1 << wrong[0]
    assert len(states[longer][0]) > len(states[state][0]) or longer == solution, (state, longer)
    state = longer
# Some wrong arrangements lead the light far before it fails, and the solved beam crosses itself.
assert sum(not lit and sum(cell in mirrors for cell in cells) >= 3 for cells, lit in states.values()) >= 2
assert len(set(states[solution][0])) < len(states[solution][0]), "the beam crosses"
assert len({(x // CHUNK_WIDTH, y // CHUNK_HEIGHT) for x, y in states[solution][0]}) >= 4

# Something moves in sight of every floor cell, and every chunk with floor has an ambient effect.
for x, y in opened:
    assert any(
        (tile := dungeon_tile(x + dx, y + dy)) and any(rows is not None for rows in tile["phases"])
        for dx in range(-5, 6) for dy in range(-3, 4)
    ), f"nothing moves in sight of {(x, y)}"
    chunk_x, chunk_y = x // CHUNK_WIDTH * CHUNK_WIDTH, y // CHUNK_HEIGHT * CHUNK_HEIGHT
    assert any(
        (tile := dungeon_tile(cx, cy)) and tile["ambient"] != "none"
        for cx in range(chunk_x, chunk_x + CHUNK_WIDTH)
        for cy in range(chunk_y, chunk_y + CHUNK_HEIGHT)
    ), f"no ambient tile in the chunk of {(x, y)}"

# The mirror room, behind the glass of the abandoned house: five turning mirrors, a fixed one, a pane
# of smoked glass that splits the beam, three plates and four blocks that the plates raise and
# lower. One arrangement of the eight toggles lights both crystals.
mirror_room = by_symbol["MIRROR_ROOM"]
assert mirror_room.tileset == "dungeon" and (mirror_room.width, mirror_room.height) == (16, 12)
assert {o["handler"] for o in mirror_room.objects if o["handler"]} == {
    "mirror_room_beam", "mirror_room_mirror", "mirror_room_plate", "show_message", "take_passage"}
mirror_logic = (ROOT / "src/logic/mirror_room.h").read_text()
mirror_area = " ".join((ROOT / "src/logic/area_mirror_room.h").read_text().split())
assert "{positions::AbandonedHouseMirror, positions::MirrorRoomExit, -1}" in mirror_area
assert "AREA_EXIT<AREA_MIRROR_ROOM> = positions::MirrorRoomExit;" in mirror_area
assert names["AbandonedHouseMirror"]["handler"] == "abandoned_house_mirror"
assert names["MirrorRoomExit"]["handler"] == "take_passage"


def mirror_tile(x, y):
    if not (0 <= x < mirror_room.width and 0 <= y < mirror_room.height):
        return None
    return mirror_room.tiles[mirror_room.data[y * mirror_room.width + x]]


# The geometry as the C++ declares it.
m_turning = [(position(name), backslash == "true") for name, backslash in
             re.findall(r"\{positions::(MirrorRoomMirror\w+), (true|false)\}", mirror_logic)]
m_plates = [position(name) for name in re.findall(r"positions::(MirrorRoomPlate\w)", mirror_logic)]
m_pillars = [(position(name), int(mask, 2), int(lowered)) for name, mask, lowered in
             re.findall(r"\{positions::(MirrorRoomPillar\w), 0b([01]+), (\d)\}", mirror_logic)]
assert len(m_turning) == 5 and len(m_plates) == 3 and len(m_pillars) == 4
assert [cell for cell, _ in m_turning] == [position(f"MirrorRoomMirror{k}") for k in "ABCDE"]
m_source, m_splitter, m_fixed = (position(f"MirrorRoom{k}") for k in ("Source", "Splitter", "FixedMirror"))
m_crystals = [position("MirrorRoomCrystalNorth"), position("MirrorRoomCrystalSouth")]
m_girl, m_plaque, m_exit = position("MirrorRoomGirl"), position("MirrorRoomPlaque"), position("MirrorRoomExit")
m_floor, m_beam = cells_of("MirrorRoomFloor"), cells_of("MirrorRoomBeam")
for cell, backslash in m_turning:
    assert mirror_tile(*cell)["symbol"] == ("MIRROR_BACKSLASH" if backslash else "MIRROR_SLASH"), cell
    assert names[next(n for n in names if position(n) == cell and n.startswith("MirrorRoomMirror"))][
        "handler"] == "mirror_room_mirror"
for cells, symbol_name in (([m_fixed], "MIRROR_FIXED"), ([m_splitter], "SPLITTER"), ([m_source], "LASER_SOURCE"),
                           (m_crystals, "RECEPTOR"), (m_plates, "PRESSURE_PLATE"),
                           ([m_plaque], "PLAQUE"), ([m_exit], "EDGE_TOP_EXIT")):
    assert cells and all(mirror_tile(*cell)["symbol"] == symbol_name for cell in cells), symbol_name
assert all(names[f"MirrorRoomPlate{k}"]["handler"] == "mirror_room_plate" for k in "ABC")
assert names["MirrorRoomBeam"]["handler"] == "mirror_room_beam"
assert len({x // CHUNK_WIDTH for x, y in m_beam}) > 1 and len({y // CHUNK_HEIGHT for x, y in m_beam}) > 1
# The girl stands in her niche between the crystals, which the beam does not reach.
assert m_girl == (m_crystals[0][0], (m_crystals[0][1] + m_crystals[1][1]) // 2)
assert mirror_tile(*m_girl)["collision"] == 0
# The east wall holds the crystals, with the girl's niche between them. A brazier stands in each
# corner and a column on either side of the niche, solid things on which the beam ends, so that
# every cell has a wall or another thing north of it (see check_north_walls).
m_east = {(m_crystals[0][0], y): symbol_name for y, symbol_name in
          ((m_crystals[0][1] - 1, "BRAZIER"), (m_crystals[0][1] + 1, "COLUMN"),
           (m_crystals[1][1] - 1, "COLUMN"), (m_crystals[1][1] + 1, "BRAZIER"))}
assert all(mirror_tile(*cell)["symbol"] == symbol_name and mirror_tile(*cell)["collision"] != 0
           for cell, symbol_name in m_east.items())
assert all(cell in m_beam and cell not in m_floor for cell in (*m_east, *m_crystals, m_girl))
# Nothing solid stands on the floor but what the beam and the traveler know of.
m_things = {m_source, m_splitter, m_fixed, *(cell for cell, _ in m_turning),
            *(cell for cell, _, _ in m_pillars)}
assert m_things <= m_floor
assert {cell for cell in m_floor if mirror_tile(*cell)["collision"]} == m_things - {
    cell for cell, _, _ in m_pillars if mirror_tile(*cell)["symbol"] == "BLOCK_LOWERED"}
# The beam's region is the floor with the walls around it, so that it ends on a wall in view.
assert m_beam == {(x + dx, y + dy) for x, y in m_floor for dx in (-1, 0, 1) for dy in (-1, 0, 1)
                  if 0 <= y + dy < 9}


def m_raised(state, i):
    """Whether block `i` is raised with the plates of `state` (bits 5 to 7) as they are."""
    _, mask, lowered = m_pillars[i]
    return bin((state >> 5) & mask).count("1") % 2 != lowered


# The map shows the blocks as the resting plates have them, which the tile pass redraws.
for i, (cell, _, _) in enumerate(m_pillars):
    assert mirror_tile(*cell)["symbol"] == ("BLOCK_RAISED" if m_raised(0, i) else "BLOCK_LOWERED"), cell


def m_beam_lit(state):
    """The crystals that the beams light in arrangement `state`, and the cells that they cross."""
    def reflect(direction, backslash):
        return 3 - direction if backslash else direction ^ 1

    step = {0: (0, -1), 1: (1, 0), 2: (0, 1), 3: (-1, 0)}
    branches, lit, crossed = [(m_source, 1)], set(), set()
    while branches:
        (x, y), direction = branches.pop()
        for _ in range(2 * len(m_floor)):
            x, y = x + step[direction][0], y + step[direction][1]
            if (x, y) not in m_beam:
                break
            if (x, y) in m_crystals:
                lit.add((x, y))
                break
            turn = next((i for i, (cell, _) in enumerate(m_turning) if cell == (x, y)), None)
            if turn is not None:
                direction = reflect(direction, m_turning[turn][1] != bool(state >> turn & 1))
                crossed.add((x, y))
                continue
            if (x, y) == m_fixed:
                direction = reflect(direction, False)
                crossed.add((x, y))
                continue
            if (x, y) == m_splitter:
                branches.append(((x, y), reflect(direction, True)))
                continue
            if (x, y) not in m_floor or (x, y) == m_source or any(
                    (x, y) == cell and m_raised(state, i) for i, (cell, _, _) in enumerate(m_pillars)):
                break
            crossed.add((x, y))
        else:
            raise AssertionError(f"the beam of arrangement {state} does not end")
    return lit, crossed


m_states = {state: m_beam_lit(state) for state in range(256)}
m_solving = [state for state, (lit, _) in m_states.items() if len(lit) == 2]
assert len(m_solving) == 1 and m_solving[0] != 0, m_solving
m_solution = m_solving[0]
# The puzzle is not a matter of a few turns: the answer differs from rest in at least six of the
# eight toggles, so that no arrangement within five toggles of the start lights both crystals.
assert bin(m_solution).count("1") >= 6, m_solution
# Wrong arrangements light one crystal and not the other, and the splitter alone lights some.
assert sum(len(lit) == 1 for lit, _ in m_states.values()) >= 32
assert not m_states[0][0]

# The room never traps the traveler, whatever the plates are down. Every arrangement of the plates
# leaves the whole floor in one piece, every plate and mirror within reach of it, and the way out.
m_arrival = m_exit[0], m_exit[1] - 1
assert m_arrival not in {position(n) for n, o in names.items()
                         if o["handler"] and o["area"] == mirror_room.area and len(o["points"]) == 1}
for plates in range(8):
    lowered = {cell for i, (cell, _, _) in enumerate(m_pillars) if not m_raised(plates << 5, i)}
    raised = {cell for cell, _, _ in m_pillars} - lowered
    reach = standing_tiles(Ground(mirror_room, blocked=raised, opened=lowered).walk(m_arrival))
    assert (clear_tiles(mirror_room) | lowered) - raised - {m_girl} <= reach, f"plates {plates:03b}: walled-off floor"
    assert all(cell in reach for cell in m_plates), plates
    for cell in (*(cell for cell, _ in m_turning), m_fixed, m_splitter):
        assert any(step in reach for step in adjacent(cell)), (plates, cell)
    assert (m_plaque[0], m_plaque[1] + 1) in reach
# A plate is never beside a block that rises under the traveler's feet, so no step onto one moves
# the ground from under it.
for cell in m_plates:
    assert all(abs(cell[0] - b[0]) + abs(cell[1] - b[1]) > 1 for b, _, _ in m_pillars), cell
# Each plate answers for at least one block, so that none is a decoration, and the three plates
# and the blocks are tied together: no block follows a single plate alone.
assert all(any(mask >> i & 1 for _, mask, _ in m_pillars) for i in range(3))
assert all(bin(mask).count("1") >= 1 for _, mask, _ in m_pillars)
assert any(bin(mask).count("1") >= 2 for _, mask, _ in m_pillars)

# The inscription shrine, under the abandoned house. The trapdoor and the ladder are its passage.
shrine = by_symbol["INSCRIPTION_SHRINE"]
assert shrine.tileset == "dungeon"
assert {o["handler"] for o in shrine.objects if o["handler"]} == {
    "inscription_shrine_cursed_floor", "inscription_shrine_hidden_wall",
    "inscription_shrine_ladder", "inscription_shrine_pedestal", "inscription_shrine_rune",
    "inscription_shrine_seal", "open_chest", "show_message", "show_state"}
shrine_logic = " ".join((ROOT / "src/logic/area_inscription_shrine.h").read_text().split())
assert "{positions::AbandonedHouseTrapdoor, positions::InscriptionShrineLadder, 1}" in shrine_logic
assert "AREA_EXIT<AREA_INSCRIPTION_SHRINE> = positions::InscriptionShrineLadder;" in shrine_logic


def shrine_tile(x, y):
    if not (0 <= x < shrine.width and 0 <= y < shrine.height):
        return None
    return shrine.tiles[shrine.data[y * shrine.width + x]]


def part(name):
    return position(f"InscriptionShrine{name}")


SEALS = ("Diamond", "Circle", "Triangle", "Square")
ladder, pedestal, hidden = part("Ladder"), part("Pedestal"), part("HiddenWall")
sealed_gate, shortcut, chest = part("VaultGate"), part("Shortcut"), part("Chest")
for cell, symbol_name in ((ladder, "LADDER_UP"), (pedestal, "LANTERN_PEDESTAL"), (hidden, "WALL"),
                          (sealed_gate, "GATE_SIDE"), (shortcut, "GATE_FRONT"),
                          (chest, "CHEST_CLOSED"), (part("EntrancePlaque"), "PLAQUE"),
                          (part("SealPlaque"), "PLAQUE"),
                          *((part(f"{seal}Seal"), f"SEAL_{seal.upper()}") for seal in SEALS)):
    assert shrine_tile(*cell)["symbol"] == symbol_name, (cell, symbol_name)

# The cursed floor is ordinary flagstones across the whole width of its chamber. Its safe path
# crosses it from south to north, and no two tiles of the path touch unless one follows the other.
cursed = cells_of("InscriptionShrineCursedFloor")
assert len(cursed) == 25
assert all(shrine_tile(*cell)["symbol"].startswith("FLOOR_") for cell in cursed)
assert all(shrine_tile(x, y)["collision"] == 0xFFFF for x, y in
           {(min(x for x, _ in cursed) - 1, y) for _, y in cursed}
           | {(max(x for x, _ in cursed) + 1, y) for _, y in cursed})
path = [part(f"Path{letter}") for letter in "ABCDEFGHIJ"]
assert set(path) <= cursed
assert path[0][1] == max(y for _, y in cursed) and path[-1][1] == min(y for _, y in cursed)
for i, a in enumerate(path):
    for j, b in enumerate(path):
        assert (abs(a[0] - b[0]) + abs(a[1] - b[1]) == 1) == (abs(i - j) == 1), (i, j)

# The trail starts beside the pedestal, goes on tile by tile and ends under the hidden wall.
trail = [part(f"Trail{letter}") for letter in "ABCDE"]
assert trail[0] in adjacent(pedestal) and hidden == (trail[-1][0], trail[-1][1] - 1)
assert all(b in adjacent(a) for a, b in zip(trail, trail[1:]))

# Closed, the hidden wall holds the traveler in the lantern's chamber. Open, the way north starts
# below the cursed floor, and only its path reaches the hall: no seal can be faced around it.
arrival = ladder[0], ladder[1] + 1
shut = standing_tiles(Ground(shrine).walk(arrival))
assert (hidden[0], hidden[1] + 1) in shut and any(step in shut for step in adjacent(pedestal))
assert not cursed & shut
through = standing_tiles(Ground(shrine, opened={hidden}).walk(arrival))
back = part("CurseReturn")
assert back in through and back not in cursed and back[1] == path[0][1] + 1
around = standing_tiles(Ground(shrine, opened={hidden}, blocked=cursed).walk(arrival))
across = standing_tiles(Ground(shrine, opened={hidden}, blocked=cursed - set(path)).walk(arrival))
for seal in SEALS:
    cell = part(f"{seal}Seal")
    assert not any(step in around for step in adjacent(cell)), seal
    assert any(step in across for step in adjacent(cell)), seal
assert not any(step in across for step in adjacent(chest)), "the sealed chamber is open"
# Solved, the sealed chamber opens, and the shortcut leads from the hall to the first chamber
# without the cursed floor.
solved = standing_tiles(Ground(shrine, opened={sealed_gate, shortcut}, blocked=cursed).walk(arrival))
assert any(step in solved for step in adjacent(chest))
assert all(any(step in solved for step in adjacent(part(f"{seal}Seal"))) for seal in SEALS)
everywhere = standing_tiles(Ground(shrine, opened={hidden, sealed_gate, shortcut}).walk(arrival))
assert clear_tiles(shrine) <= everywhere, "the shrine has walled-off floor"
for plaque in (part("EntrancePlaque"), part("SealPlaque")):
    assert (plaque[0], plaque[1] + 1) in everywhere, plaque

# The lantern shows what lies within two tiles. From the landing the path's first tile shows, and
# never the whole path at once. Every clue is a symbol with its number east of it, shows whole from
# somewhere in the hall, and never with another whole clue.
LANTERN_REACH = 2


def lit(cell, mark):
    return abs(cell[0] - mark[0]) + abs(cell[1] - mark[1]) <= LANTERN_REACH


assert any(lit((x, back[1]), path[0]) for x, y in through if y == back[1])
assert not any(all(lit(cell, step) for step in path) for cell in everywhere)
hall = across - around - cursed
clues = {seal: sorted(cells_of(f"InscriptionShrine{seal}Clue")) for seal in SEALS}
for seal, (first, second) in clues.items():
    assert second == (first[0] + 1, first[1]), seal
    assert any(lit(cell, first) and lit(cell, second) for cell in hall), seal
for cell in hall:
    assert sum(all(lit(cell, mark) for mark in clue) for clue in clues.values()) <= 1, cell

# Something moves in sight of every floor cell, and every chunk with floor has an ambient effect.
for x, y in everywhere:
    assert any(
        (tile := shrine_tile(x + dx, y + dy)) and any(rows is not None for rows in tile["phases"])
        for dx in range(-5, 6) for dy in range(-3, 4)
    ), f"nothing moves in sight of {(x, y)}"
    chunk_x, chunk_y = x // CHUNK_WIDTH * CHUNK_WIDTH, y // CHUNK_HEIGHT * CHUNK_HEIGHT
    assert any(
        (tile := shrine_tile(cx, cy)) and tile["ambient"] != "none"
        for cx in range(chunk_x, chunk_x + CHUNK_WIDTH)
        for cy in range(chunk_y, chunk_y + CHUNK_HEIGHT)
    ), f"no ambient tile in the chunk of {(x, y)}"

# The crystal cave, behind a cave mouth in the cliffs north of Eliza's house.
mouth_cell = position("CrystalCaveEntrance")
assert tiles[at(*mouth_cell)]["symbol"] == "CLIFF_CAVE"
assert names["CrystalCaveEntrance"]["handler"] == "take_passage"
eliza_door = position("ElizaDoor")
assert abs(mouth_cell[0] - eliza_door[0]) <= 2 and mouth_cell[1] < eliza_door[1] - 3
below_mouth = mouth_cell[0], mouth_cell[1] + 1
assert below_mouth in seen & standing_tiles(Ground(m, blocked=gate).walk(village_side))
assert mouth_cell in standing_tiles(Ground(m).walk(below_mouth))

cave = by_symbol["CRYSTAL_CAVE"]
assert cave.tileset == "cave"
assert {o["handler"] for o in cave.objects if o["handler"]} == {
    "crystal_cave_pulse_crystal", "crystal_cave_shockwaves", "crystal_cave_spikes",
    "crystal_cave_stone", "open_chest", "press_plate", "show_state", "take_passage"}
cave_logic = " ".join((ROOT / "src/logic/area_crystal_cave.h").read_text().split())
assert "{positions::CrystalCaveEntrance, positions::CrystalCaveExit, -1}" in cave_logic
assert "AREA_EXIT<AREA_CRYSTAL_CAVE> = positions::CrystalCaveExit;" in cave_logic
for kind, marker in (("PLATE", "Plate"), ("GATE", "Shortcut"), ("CHEST", "Chest")):
    assert f"{{MECHANISM_{kind}, one_cell(positions::CrystalCave{marker})," in cave_logic, marker
rules = (ROOT / "src/logic/crystal_cave.h").read_text()


def crystal_tile(x, y):
    if not (0 <= x < cave.width and 0 <= y < cave.height):
        return None
    return cave.tiles[cave.data[y * cave.width + x]]


def listed(name):
    """The markers that an array of crystal_cave.h lists, in its order."""
    body = re.search(rf"{name}\[\] = \{{(.*?)\}};", rules, re.DOTALL).group(1)
    return [marker.removesuffix("Region") for marker in re.findall(r"positions::(\w+)", body)]


def handled(handler):
    return {n for n, o in names.items() if o["area"] == cave.area and o["handler"] == handler}


# The cave has one way in and out, and nothing else looks like another.
way_out = position("CrystalCaveExit")
assert handled("take_passage") == {"CrystalCaveExit"}
placed = [crystal_tile(x, y)["symbol"] for y in range(cave.height) for x in range(cave.width)]
assert placed.count("EDGE_TOP_EXIT") == 1 and crystal_tile(*way_out)["symbol"] == "EDGE_TOP_EXIT"
assert not {"TUNNEL", "TUNNEL_BARRED", "LADDER_UP", "LADDER_DOWN"} & set(placed)
arrival = way_out[0], way_out[1] - 1
marked = {position(n) for n, o in names.items() if o["handler"] and o["area"] == cave.area
          and len(o["points"]) == 1}
assert arrival not in marked

# The vault's chest, and the shortcut: a gate that fills a short passage, with its plate between it
# and the vault.
chest, plate = position("CrystalCaveChest"), position("CrystalCavePlate")
gate_cell = position("CrystalCaveShortcut")
assert handled("open_chest") == {"CrystalCaveChest"} and handled("press_plate") == {"CrystalCavePlate"}
assert handled("show_state") == {"CrystalCaveShortcut"}
for cell, symbol_name in ((chest, "CHEST_CLOSED"), (plate, "PRESSURE_PLATE"),
                          (gate_cell, "GATE_FRONT")):
    assert crystal_tile(*cell)["symbol"] == symbol_name, (cell, symbol_name)
assert plate == (gate_cell[0], gate_cell[1] - 1)
assert all(crystal_tile(gate_cell[0] + side, gate_cell[1])["collision"] == 0xFFFF
           for side in (-1, 1))

# Every obstacle that the rules name is on the map with its handler, and no other is.
fields = listed("SPIKE_FIELDS")
assert set(fields) == handled("crystal_cave_spikes") and len(fields) == 4
crystals = listed("PULSE_CRYSTALS")
assert set(crystals) == handled("crystal_cave_pulse_crystal") and len(crystals) == 2
stones = listed("STEPPING_STONES")
assert set(stones) == handled("crystal_cave_stone") and len(stones) == 12
assert handled("crystal_cave_shockwaves") == {"CrystalCaveShockwaves"}

# Each spike field is a band across the whole gallery, so no way leads round it, and at least two
# columns of safe floor lie between one field and the next.
columns = []
for name in fields:
    cells = cells_of(name)
    assert all(crystal_tile(*cell)["symbol"] == "SPIKES_DOWN" for cell in cells), name
    left, right = min(x for x, _ in cells), max(x for x, _ in cells)
    top, bottom = min(y for _, y in cells), max(y for _, y in cells)
    assert cells == {(x, y) for x in range(left, right + 1) for y in range(top, bottom + 1)}
    for x in range(left, right + 1):
        assert crystal_tile(x, top - 1)["collision"] and crystal_tile(x, bottom + 1)["collision"], name
    columns.append((left, right))
assert all(b[0] - a[1] - 1 >= 2 for a, b in zip(columns, columns[1:])), "fields too close"

# The grotto's rock and crystals are exactly what stops a wave: every other cell of its floor is
# open ground.
grotto = cells_of("CrystalCaveShockwaves")
rock_names = listed("SHOCKWAVE_ROCKS")
rock_cells = set().union(*(cells_of(name) for name in rock_names))
assert all(n in names for n in rock_names) and len(rock_names) == len(
    [n for n in names if re.fullmatch(r"CrystalCaveRock[A-Z]", n)])
crystal_cells = {position(name) for name in crystals}
assert rock_cells | crystal_cells <= grotto and not rock_cells & crystal_cells
for cell in grotto:
    tile = crystal_tile(*cell)
    assert (tile["collision"] != 0) == (cell in rock_cells or cell in crystal_cells), cell
assert all(crystal_tile(*cell)["symbol"] == "PULSE_CRYSTAL" for cell in crystal_cells)

# The chasm: the map shows no phasing stone, and the way over runs from the east bank, stone by
# stone in the rules' order, with a permanent stone between each group of three and the next.
stone_cells = [position(name) for name in stones]
for cell in stone_cells:
    assert crystal_tile(*cell)["symbol"].startswith("CHASM"), cell
fixed = {(x, y) for y in range(cave.height) for x in range(cave.width)
         if crystal_tile(x, y)["symbol"] == "STONE_FIXED"}
assert len(fixed) == 3
crossing = []
rests = []
for group in range(4):
    chain = stone_cells[group * 3:group * 3 + 3]
    assert all(b in adjacent(a) for a, b in zip(chain, chain[1:])), group
    crossing += chain
    if group < 3:
        rest = [cell for cell in fixed if cell in adjacent(chain[-1])
                and cell in adjacent(stone_cells[group * 3 + 3])]
        assert len(rest) == 1, group
        rests += rest
        crossing += rest
assert set(rests) == fixed
bank = crossing[0][0] + 1, crossing[0][1]
far_bank = crossing[-1][0] - 1, crossing[-1][1]
assert all(crystal_tile(*cell)["symbol"].startswith("FLOOR_") for cell in (bank, far_bank))
# No cell of the way touches another except the one before and after it, so the order holds.
for i, a in enumerate(crossing):
    for j, b in enumerate(crossing):
        assert (b in adjacent(a)) == (abs(i - j) == 1), (i, j)

# With the shortcut shut, the vault lies beyond the chasm alone. Over the stones the traveler
# reaches the chest and the plate, and the open shortcut then leads straight between the vault and
# the first chamber.
front = chest[0], chest[1] + 1
shut = standing_tiles(Ground(cave).walk(arrival))
standing = standing_tiles(Ground(cave, opened=set(stone_cells)).walk(arrival))
assert bank in shut and far_bank not in shut, "the chasm can be crossed without the stones"
assert not {front, plate} & shut, "the vault can be entered without the obstacles"
assert {far_bank, front, plate} <= standing, "the vault cannot be reached"
shortcut = standing_tiles(Ground(cave, opened={gate_cell}).walk(arrival))
assert {front, plate, far_bank} <= shortcut and bank in shortcut
without = standing_tiles(Ground(cave, opened={gate_cell}, blocked={bank}).walk(arrival))
assert front in without, "the shortcut does not lead to the vault"
everywhere_below = standing_tiles(Ground(cave, opened=set(stone_cells) | {gate_cell}).walk(arrival))
assert clear_tiles(cave) <= everywhere_below, "the cave has walled-off floor"
for x, y in everywhere_below:
    assert any(
        (tile := crystal_tile(x + dx, y + dy)) and any(rows is not None for rows in tile["phases"])
        for dx in range(-5, 6) for dy in range(-3, 4)
    ), f"nothing moves in sight of {(x, y)}"
    chunk_x, chunk_y = x // CHUNK_WIDTH * CHUNK_WIDTH, y // CHUNK_HEIGHT * CHUNK_HEIGHT
    assert any(
        (tile := crystal_tile(cx, cy)) and tile["ambient"] != "none"
        for cx in range(chunk_x, chunk_x + CHUNK_WIDTH)
        for cy in range(chunk_y, chunk_y + CHUNK_HEIGHT)
    ), f"no ambient tile in the chunk of {(x, y)}"

# The overlay's turned mirrors are the dungeon tiles themselves in every phase.
overlay_names = re.search(r"enum OVERLAY_FRAME : uint8_t \{(.*?)\};",
                          (ROOT / "src/overlay.h").read_text(), re.DOTALL).group(1)
overlay_index = {name: i for i, name in enumerate(re.findall(r"OVERLAY_\w+", overlay_names))}
atlas = Image.open(ROOT / "assets/images/tiles16_dungeon.png").convert("RGBA")
dungeon_symbols = {tile["symbol"]: i for i, tile in interior_records["dungeon"].items()}
for phase in range(4):
    sheet = Image.open(ROOT / f"assets/images/overlay16{f'_phase{phase}' if phase else ''}.png")
    sheet = sheet.convert("RGBA")
    for facing in ("SLASH", "BACKSLASH"):
        tile = dungeon_symbols[f"MIRROR_{facing}"]
        frame = overlay_index[f"OVERLAY_MIRROR_{facing}"]
        assert sheet.crop((frame % 8 * 16, frame // 8 * 16, frame % 8 * 16 + 16, frame // 8 * 16 + 16)).tobytes() \
            == atlas.crop((tile % 16 * 16, tile // 16 * 16, tile % 16 * 16 + 16, tile // 16 * 16 + 16)).tobytes(), (
            phase, facing)

# The clearing's mark is noticed only where a part of it shows beside the dialog, which covers the
# lower rows and, with its portrait, much of the left half.
MARK = ("MineMarking", "MineMarkingNorthEast", "MineMarkingSouthWest", "MineMarkingSouthEast")
mark_cells = [position(name) for name in MARK]
corner = position("MineMarking")
assert set(mark_cells) == {(corner[0] + x, corner[1] + y) for x in range(2) for y in range(2)}
assert all(tiles[at(*cell)]["collision"] == 0 for cell in mark_cells)
assert [names[name]["handler"] for name in MARK] == [
    f"mine_mark_{quarter}" for quarter in QUARTERS]


def marks_in_view(area, sight, marks):
    """Every position inside `sight` from which dialog shows at least one marked tile clear of the
    portrait, with at least three quarters of its height showing. Returns how many were checked."""
    checked = 0
    for x, y in Ground(area).walk(position(area.spawn)).within(sight):
        checked += 1
        left = min(max(x - (128 - 16) // 2, 0), area.width * 16 - 128)
        top = min(max(y - (DIALOG_VIEW_HEIGHT - 16) // 2, 0), area.height * 16 - DIALOG_VIEW_HEIGHT)
        assert any(left + 64 <= bx * 16 <= left + 128 - 8
                   and min(by * 16 + 16, top + DIALOG_VIEW_HEIGHT) - max(by * 16, top) >= 12
                   for bx, by in marks), f"no mark in view from {(x, y)} in {area.symbol}"
    return checked


assert marks_in_view(m, cells_of("MineMarkingSight"), mark_cells)
mine_creatures = [position("MineBat"), position("MineRat")]
for cell in mine_creatures:
    assert cell in seen and tiles[at(*cell)]["collision"] == 0, cell

# The countryside south of the river, with the quarry and the lowlands below it. Bram on the bridge
# keeps the traveler out of all of it.
COUNTRYSIDE = 32  # The first row below the village's.
SOUTHLANDS = 64  # The first row below the watchtower's countryside.
assert (m.width, m.height) == (128, 128) and COUNTRYSIDE < position("WatchtowerDoor")[1] < SOUTHLANDS
assert not any(y >= COUNTRYSIDE for _, y in beyond), "the countryside opens before Bram stands aside"
door = position("WatchtowerDoor")
front = door[0], door[1] + 1
# The western road forks toward the tower and the new river landing.
paving = {(x, y) for y in range(bram[1] + 2, position("LandslideNorth")[1] + 1)
          for x in range(m.width // 2) if at(x, y) in ROADS}
degrees = {cell: sum(step in paving for step in adjacent(cell)) for cell in paving}
assert {cell for cell, degree in degrees.items() if degree == 1} == {
    (bram[0], bram[1] + 2), front, position("LandslideNorth"), position("WestLanding")}
forks = {cell for cell, degree in degrees.items() if degree == 3}
assert (bram[0], position("WestLanding")[1]) in forks
fork, = forks - {(bram[0], position("WestLanding")[1])}
assert position("WestLanding") == (60, 34) and position("EastLanding") == (64, 34)
assert [at(x, 34) for x in range(61, 64)] == [0x60, 0x61, 0x62]
assert [at(x, 35) for x in range(61, 64)] == [0x9A, 0x9B, 0x9C]
assert all(1 <= degree <= 3 for degree in degrees.values()), degrees
assert tiles[at(*fork)]["symbol"] == "ROAD_NSW"
sign = position("SouthRoadForkSign")
assert sign in adjacent(fork) and at(*sign) == symbol_index["SIGN"]
paved_reached, queue = {fork}, deque([fork])
while queue:
    for step in adjacent(queue.popleft()):
        if step in paving and step not in paved_reached:
            paved_reached.add(step)
            queue.append(step)
assert paved_reached == paving, "unconnected paved road"
# Trace the tower from its working door across the wall and flat roof modules.
tower_tiles = set(flat_seams) | door_tiles | {0xC0, 0xC1, 0xC2, 0x94, 0xBC}
assert at(*door) in door_tiles
tower, queue = {door}, deque([door])
while queue:
    for cell in adjacent(queue.popleft()):
        if cell not in tower and at(*cell) in tower_tiles:
            tower.add(cell)
            queue.append(cell)
assert any(at(*cell) in (0xAB, 0xAC, 0xAD) for cell in tower), "tower has no battlements"
assert any(at(*cell) in (0xA4, 0xA5, 0xA6) for cell in tower), "tower has no roof deck"
assert tiles[at(*position("SouthRoadChest"))]["symbol"] == "CHEST_CLOSED"
# The countryside and the quarry hold equipment for a traveler who looks (src/logic/finds.h). Each
# lies on the tile that shows it, within reach of a walk, and none stands beside another, so no
# viewport shows two of them.
FINDS = {"CampPot": ("POT", "take_find"), "HollowLogWest": ("LOG_LEFT", "take_find"),
         "HollowLogEast": ("LOG_RIGHT", "take_find"), "RuinNiche": ("RUIN_WALL", "take_find"),
         "QuarryTools": ("QUARRY_TOOLS", "take_find"), "LakeshoreChest": ("CHEST_CLOSED", "open_chest"),
         "PlateauChest": ("CHEST_CLOSED", "open_chest"), "QuarryFarChest": ("CHEST_CLOSED", "open_chest"),
         "QuarryShedChest": ("CHEST_CLOSED", "open_chest")}
for name, (find_symbol, find_handler) in FINDS.items():
    find = position(name)
    assert tiles[at(*find)]["symbol"] == find_symbol and names[name]["handler"] == find_handler, name
    assert any(step in seen and tiles[at(*step)]["collision"] == 0 for step in adjacent(find)), (
        f"nothing reaches {name}")
for first, second in ((a, b) for a in FINDS for b in FINDS if a < b and {a, b} != {"HollowLogWest", "HollowLogEast"}):
    (ax, ay), (bx, by) = position(first), position(second)
    assert abs(ax - bx) > 7 or abs(ay - by) > 3, f"{first} and {second} share a view"
assert position("HollowLogEast") == (position("HollowLogWest")[0] + 1, position("HollowLogWest")[1])
# The far terrace is reached by a ramp in the south face of the quarry, and by no other way. The
# ramp comes out beside the chest, which stands on the terrace's front row.
far = position("QuarryFarChest")
ramp = far[0] - 1, far[1] + 1
assert tiles[at(*ramp)]["symbol"] == "CLIFF_RAMP" and ramp in seen
assert (far[0] - 1, far[1]) in seen
corner = position("RuinsMark")
ruin_marks = [cell for cell, handler in decor.items() if handler.startswith("decor_scorch_")
              and 0 <= cell[0] - corner[0] < 2 and 0 <= cell[1] - corner[1] < 2]
assert any(tiles[at(x, corner[1])]["symbol"].startswith(("TREE", "CLIFF_"))
           for x in range(corner[0] + 2, corner[0] + 9)), "the ruin should back onto the wooded ridge"
assert sorted((x - corner[0], y - corner[1], decor[x, y]) for x, y in ruin_marks) == sorted(
    (dx, dy, f"decor_scorch_{quarter}")
    for (dx, dy), quarter in zip(((0, 0), (1, 0), (0, 1), (1, 1)), QUARTERS))
# Rubbings copies four marks: the ruin's, and three more that the traveler is sent to. Each is a
# block of four scorch cells on plain grass, within one 8x4 chunk where it can be, with its
# creatures beside it. Every scorch cell on the map belongs to one of the four.
RUBBING_MARKS = {"Ruins": "RuinsMark", "Oak": "OakMark", "Quarry": "QuarryMark", "East": "EastMark"}
for site, name in RUBBING_MARKS.items():
    corner = position(name)
    cells = {(corner[0] + dx, corner[1] + dy): quarter
             for (dx, dy), quarter in zip(((0, 0), (1, 0), (0, 1), (1, 1)), QUARTERS)}
    for cell, quarter in cells.items():
        assert decor.get(cell) == f"decor_scorch_{quarter}", (site, cell)
        assert tiles[at(*cell)]["symbol"].startswith("GRASS") or site == "Ruins", (site, cell)
        assert cell in seen, (site, cell)
assert {cell for cell, handler in decor.items() if handler.startswith("decor_scorch_")} == {
    (position(name)[0] + dx, position(name)[1] + dy) for name in RUBBING_MARKS.values()
    for dx in range(2) for dy in range(2)}, "a scorch outside the four marks of Rubbings"
for name in ("OakMark", "QuarryMark", "EastMark"):
    x, y = position(name)
    assert x % 8 < 7 and y % 4 < 3, f"{name} straddles a chunk"
ash = {position(o["name"]) for o in m.objects if o["handler"] == "meadow_ash"}
assert len(ash) == 8
assert ash == {(position(name)[0] + dx, position(name)[1] + dy)
               for name in ("MeadowAshWest", "MeadowAshEast") for dx in range(2) for dy in range(2)}
assert ash <= seen and not ash.intersection(decor)
assert all(not tiles[at(*cell)]["collision"] for cell in ash)
for name in ("MineSpill", "MineTrail", "MeadowSurvey", "OakOldCut", "QuarryBrake"):
    assert seen.intersection(adjacent(position(name))), name
assert position("RuinStoneRest") in seen and position("QuarryRunoff") in seen
assert all(mouth in adjacent(position(name)) for name in ("MineWarningTorch", "MineTorch"))
# The new marks' creatures stand beside them on open ground.
for guard, mark in (("OakSpiders", "OakMark"), ("QuarryGhost", "QuarryMark"),
                    ("EastMarkCreatures", "EastMark")):
    gx, gy = position(guard)
    mx, my = position(mark)
    assert abs(gx - mx) <= 3 and abs(gy - my) <= 3, f"{guard} is not beside {mark}"
    assert tiles[at(gx, gy)]["collision"] == 0 and (gx, gy) in seen, guard
# Stonehaven's archivist stands beside the Archive's writing desk, with every other cell still reached.
edda = position("EddaTable")
assert edda in stonehaven_rooms["Archive"]
assert (edda[0], edda[1] + 1) in stonehaven_rooms["Archive"], "the archivist cannot be faced"
archive_exit = position("ArchiveExit")
archive_approach = (archive_exit[0], archive_exit[1] - 1)
archive_seen, archive_queue = {archive_approach}, deque([archive_approach])
while archive_queue:
    for step in adjacent(archive_queue.popleft()):
        if step in stonehaven_rooms["Archive"] and step != edda and step not in archive_seen:
            archive_seen.add(step)
            archive_queue.append(step)
assert stonehaven_rooms["Archive"] - {edda} <= archive_seen, ("the archivist walls off part of the Archive", sorted(stonehaven_rooms["Archive"] - {edda} - archive_seen), edda, archive_approach)
assert edda != archive_approach

# The world map outlines the whole watchtower with a gap at its entrance.
overview = world_map_image(ROOT)
scale = overview.width // m.width
door_x, door_y = (tile * scale for tile in door)
for x in range(door_x, door_x + scale):
    assert not overview.getpixel((x, door_y + scale - 1))
wall_y = door_y - scale
assert overview.getpixel((min(x for x, _ in tower) * scale, wall_y))
assert overview.getpixel(((max(x for x, _ in tower) + 1) * scale - 1, wall_y))
assert not overview.getpixel((door_x, wall_y)), "the tower interior should read as hollow"
assert marks_in_view(m, cells_of("RuinsSight"), ruin_marks)
# The creatures stand on open ground. The traveler can reach the tower's door without coming
# within reach of any of them, so every fight on the way there can be avoided.
ROAD_SPAWNS = {"TowerSkeleton": (16, 8), "TowerBat": (16, 8), "RoadSnake": (32, 16),
               "RoadSlime": (32, 16), "RoadSpider": (48, 48), "RoadWolf": (48, 48)}
logic_south = (ROOT / "src/logic/south_road.h").read_text()


def wilderness_spawns(group):
    entries = logic_south.split(f"using {group} = TypeList<", 1)[1].split(">;", 1)[0]
    return {name: chase for name, chase in re.findall(
        r"WildernessSpawn<positions::(\w+),\s*&\w+,\s*\d+,\s*\w+(,\s*ENEMY_CHASE)?", entries)}


north_spawns = wilderness_spawns("CountrysideEnemies")
south_spawns = wilderness_spawns("LowlandEnemies")
assert north_spawns and south_spawns
ROAD_SPAWNS.update({name: (48, 48) if chase else (16, 16)
                    for name, chase in north_spawns.items()})
for name, (reach_x, reach_y) in ROAD_SPAWNS.items():
    assert f"positions::{name}," in logic_south
    cell = position(name)
    assert cell in seen and tiles[at(*cell)]["collision"] == 0, name
# Contact reaches 16 pixels beyond a wandering creature's range, and a hunter notices a traveler
# within three tiles.
safe = Ground(m)
danger = {}  # For each row of positions, the x bits that a creature's range reaches.
for name, (reach_x, reach_y) in ROAD_SPAWNS.items():
    sx, sy = (value * 16 for value in position(name))
    left, right = max(0, sx - reach_x - 16), min(safe.width, sx + reach_x + 17)
    columns = ((1 << right) - 1) ^ ((1 << left) - 1)
    for y in range(max(0, sy - reach_y - 16), min(safe.height, sy + reach_y + 17)):
        danger[y] = danger.get(y, 0) | columns
safe_sites = standing_tiles(safe.walk(south_bank, danger=danger, check=False))
assert front in safe_sites, "no way to the watchtower avoids the creatures"
assert position("LandslideNorth") in safe_sites, "no way to the landslide avoids the creatures"
# Garrick's walk runs along open ground in straight legs from outside the tower to the ruin, and no
# creature's range reaches it.
route = next(r for r in m.routes if r["name"] == "GarrickToRuins")
points = route["points"]
assert points[0] == position("GarrickOutsideTower") and points[-1] == position("GarrickRuins")
walk_cells = []
for (x0, y0), (x1, y1) in zip(points, points[1:]):
    assert x0 == x1 or y0 == y1, "Garrick's route has a diagonal leg"
    walk_cells += [(x, y) for x in range(min(x0, x1), max(x0, x1) + 1)
                   for y in range(min(y0, y1), max(y0, y1) + 1)]
for cell in walk_cells:
    assert tiles[at(*cell)]["collision"] == 0, f"Garrick's way is blocked at {cell}"
    assert not danger.get(cell[1] * 16, 0) >> (cell[0] * 16) & 1, cell

# The other walks that stand in for a character appearing elsewhere. Each runs in straight legs
# over open ground between the places the story names, clear of everyone who stands in the way.
front_of_home = position("GarrickDoor")[0], position("GarrickDoor")[1] + 1
RESIDENTS = ("TildaSquare", "RookCorner", "WillaPath", "HamlinBank", "PetraLane", "BramBesideBridge")
for area, name, ends in (
        (m, "BramStepsAside", (position("BramPost"), position("BramBesideBridge"))),
        (m, "GarrickToBridge", (position("GarrickRuins"), position("GarrickBesideBridge"))),
        (m, "GarrickWalksHome", (position("GarrickBesideBridge"), front_of_home)),
        (by_symbol["WATCHTOWER"], "GarrickLeavesTower",
         (position("GarrickShelter"), position("WatchtowerExit")))):
    points = next(r for r in area.routes if r["name"] == name)["points"]
    assert (points[0], points[-1]) == ends, name
    for (x0, y0), (x1, y1) in zip(points, points[1:]):
        assert x0 == x1 or y0 == y1, f"{name} has a diagonal leg"
        for cell in ((x, y) for x in range(min(x0, x1), max(x0, x1) + 1)
                     for y in range(min(y0, y1), max(y0, y1) + 1)):
            assert area.tiles[area.data[cell[1] * area.width + cell[0]]]["collision"] == 0, (
                f"{name} is blocked at {cell}")
            if area is m:
                assert all(cell != position(site) for site in RESIDENTS if cell not in ends), (
                    f"{name} runs into a resident at {cell}")
# The traveler reports from the road beside Bram, and does not stand in Garrick's way home.
beside_bram = position("BramBesideBridge")[0] - 1, position("BramBesideBridge")[1]
assert tiles[at(*beside_bram)]["collision"] == 0

# The watchtower's one room, with Garrick and the cot.
watchtower = by_symbol["WATCHTOWER"]
assert watchtower.tileset == "house"
assert {o["handler"] for o in watchtower.objects if o["handler"]} == {
    "leave_house", "open_chest", "watchtower_cot", "watch_log"}
exit_cell = position("WatchtowerExit")
room = standing_tiles(Ground(watchtower).walk((exit_cell[0], exit_cell[1] - 1)))
assert position("GarrickShelter") in room and clear_tiles(watchtower) <= room
shelter = Ground(watchtower, bodies=[position("GarrickShelter")])
beside_garrick = standing_tiles(shelter.walk((exit_cell[0], exit_cell[1] - 1)))
assert beside_garrick.intersection(adjacent(position("WatchLog")))
cot = cells_of("WatchtowerCot")
assert [watchtower.tiles[watchtower.data[y * watchtower.width + x]]["symbol"]
        for x, y in sorted(cot, key=lambda c: c[1])] == ["BED_HEAD", "BED_FOOT"]
assert any(step in beside_garrick for cell in cot for step in adjacent(cell)), "the cot cannot be faced"
assert any(step in beside_garrick for step in adjacent(position("GarrickShelter")))
# Garrick's locker stands in the room, and the traveler can face it while Garrick shelters beside it.
locker = position("WatchtowerLocker")
assert watchtower.tiles[watchtower.data[locker[1] * watchtower.width + locker[0]]]["symbol"] == "CHEST_CLOSED"
assert any(step in beside_garrick for step in adjacent(locker)), "the locker cannot be faced"

# The rocks close the paved road until the guardian falls. The hidden bypass reaches its far side.
slide_left, slide_top = landslide[0]
slide_north, slide_south = (slide_left, slide_top), (slide_left, slide_top + 7)
assert slide_south[1] > SOUTHLANDS > slide_north[1]
assert position("StoneGuardian") == (slide_left, slide_top + 1)
rocks = [cell for cell in landslide if slide_top < cell[1] < slide_south[1]]
assert all(tiles[at(*cell)]["collision"] for cell in rocks)
assert all(tiles[at(slide_left + dx, slide_top)]["collision"] == 0 and (slide_left + dx, slide_top) in seen
           for dx in range(2)), "the rocks cannot be faced from the north"
road_edges = perimeter(set(landslide))
closed_road = standing_tiles(Ground(m).walk(slide_north, avoid=road_edges))
assert slide_south not in closed_road, "the landslide can be crossed on the road before victory"
assert slide_south in seen, "the hidden bypass does not reach the south side of the landslide"
clear_road = standing_tiles(Ground(open_road).walk(slide_north, avoid=road_edges))
assert slide_south in clear_road, "the road through the landslide is still blocked after victory"
for y in range(slide_north[1], slide_south[1] + 1):
    cell = open_road.data[y * m.width + slide_left]
    assert tiles[cell]["symbol"] == "ROAD_NS" and (slide_left, y) in opened_seen, (slide_left, y)
# The working yard is a whole chunk of open floor, where a puzzle's objects could unload together.
yard = cells_of("QuarryWorkYard")
yard_left, yard_top = min(yard)
assert yard_left % CHUNK_WIDTH == 0 and yard_top % CHUNK_HEIGHT == 0
assert len(yard) == CHUNK_WIDTH * CHUNK_HEIGHT and yard <= opened_seen
assert all(tiles[at(*cell)]["collision"] == 0 for cell in yard)


# Follow the paving from the lowland road into the settlement.
east_road = (61, 79)
assert at(*east_road) == symbol_index["ROAD_EW"] and east_road in opened_seen
streets = connected_tiles(east_road, ROADS | BRIDGES)
# The finished crossing links the north road to Bram through the gap between the runners.
assert {(90, 39), position("EastLanding"), position("WestLanding"), bram} <= streets
assert all(at(x, 34) in ROADS for x in range(72, 74))
southeast_doors = {(x, y) for y in range(m.height // 2, m.height)
                   for x in range(m.width // 2, m.width) if at(x, y) in door_tiles}
assert len(southeast_doors) > len(buildings)
# The headland's hut is the only other door in the northeast.
northeast_doors = {(x, y) for y in range(m.height // 2)
                   for x in range(m.width // 2, m.width) if at(x, y) in door_tiles} - {position("HutDoor")}
assert northeast_doors, "the northeast fortress has no entrance"
sign_x, sign_y = position("VenlorForkSign")
assert at(sign_x, sign_y) == symbol_index["SIGN"]
assert at(sign_x - 1, sign_y + 1) == symbol_index["ROAD_NEW"]
door_x, door_y = position("VenlorDoor")
assert (door_x, door_y + 1) in streets, "the main road must run all the way to Venlor"

# Sea surrounds the fortress even if every building and cliff is treated as dry ground.
island = connected_tiles(min(northeast_doors), set(m.data) - WATER - BRIDGES)
shore = perimeter(island)
assert shore <= sea, "the fortress island must be surrounded by the northeastern sea"
landings = {cell for cell in shore if at(*cell) in BRIDGES}
assert len(landings) == 1, "the island must have one bridge landing"
landing, = landings
assert at(*landing) == symbol_index["BRIDGE_EAST"] and (landing[0] + 1, landing[1]) in island
fortress_bridge = connected_tiles(landing, BRIDGES)
assert all(y == landing[1] for _, y in fortress_bridge)
west_x, west_y = min(fortress_bridge)
assert at(west_x, west_y) == symbol_index["BRIDGE_WEST"] and at(west_x - 1, west_y) in ROADS


def wider_than_bridge(y):
    span = {(x, y) for x, _ in fortress_bridge}
    return span <= sea and ((west_x - 1, y) in sea or (landing[0] + 1, y) in sea)


# The water widens into a cove on either side of the crossing.
for direction in (-1, 1):
    assert any(wider_than_bridge(west_y + direction * step) for step in range(1, CHUNK_HEIGHT + 1))
fortress_road = connected_tiles((west_x - 1, west_y), ROADS | BRIDGES)
for x, y in southeast_doors | northeast_doors:
    doorstep = (x, y + 1)
    approach = fortress_road if (x, y) in northeast_doors else streets
    assert at(*doorstep) == symbol_index["ROAD_S"] and doorstep in approach and doorstep in opened_seen, (
        f"missing paved approach at {(x, y)}"
    )

# The south road continues past the old rockfall into the open southwestern meadow.
assert any(x < 64 and y >= 96 for x, y in streets & opened_seen), "the south road stops before the meadow"

# Follow the water under Bram's bridge, the settlement bridges and the upstream road crossing.
river = connected_tiles(bram, WATER | BRIDGES)
town_decks = {cell for cell in streets - fortress_bridge if cell[0] >= 64 and at(*cell) in BRIDGES}
assert any(y < SOUTHLANDS for _, y in town_decks), "the north road must reach the upstream crossing"
assert town_decks <= river, "the settlement bridges must span the village river"
assert any(x >= 64 and y == m.height - 1 for x, y in river), "the village river has no southern outlet"

# Ordinary wilderness encounters favor the open ground off the roads. The quarry work yard and
# the southwestern stream's bridge decks lie outside the southern enemies' movement.
stream_decks = {(x, y) for y in range(SOUTHLANDS, 96) for x in range(64) if at(x, y) in BRIDGES}
south_paving = {(x, y) for y in range(SOUTHLANDS, m.height) for x in range(m.width)
                if tiles[open_road.data[y * m.width + x]]["symbol"].startswith(("ROAD_", "BRIDGE_"))}


def tile_distance(a, b):
    return abs(a[0] - b[0]) + abs(a[1] - b[1])


for spawns, roads in ((north_spawns, paving), (south_spawns, south_paving)):
    assert sum(min(tile_distance(position(name), road) for road in roads) >= 3
               for name in spawns) * 4 >= len(spawns) * 3
protected_cells = yard | stream_decks
for name, chase in south_spawns.items():
    cell = position(name)
    assert cell in opened_seen and tiles[at(*cell)]["collision"] == 0, name
    for protected in protected_cells:
        if chase:
            assert tile_distance(cell, protected) > 6, (name, protected)
        else:
            assert tile_distance(cell, protected) > 2, (name, protected)


# The trail runs from the camp south to the horse. It can be followed on foot.
steps = position("CampFootprints")
boots = position("CampBootprints")
horse = position("CampHorse")
assert steps in adjacent(position("CampRemains")) and decor[steps] == "decor_camp_footprints"
assert boots == (steps[0], steps[1] + 1) and decor[boots] == "decor_camp_bootprints"
assert horse == (boots[0], boots[1] + 1) and at(*horse) == world_symbol["STUMP_HORSE"]
assert names["CampHorse"]["handler"] == names["CampRemains"]["handler"] == "camp_trail"
assert at(*position("QuarryCrookedCart")) == world_symbol["MINECART_CROOKED"]
assert names["QuarryCrookedCart"]["handler"] == "crooked_cart"
# The quarry hoist is the cage that The Chains Below rides: its handler stands on the hoist's base.
assert at(*position("QuarryHoist")) == world_symbol["HOIST_BASE"]
assert names["QuarryHoist"]["handler"] == "quarry_hoist"

# Track joins: every arm of a rail meets an arm in the next cell. A cart stands on east-west track.
RAIL_ARMS = {
    "RAIL_HORIZONTAL": "EW", "RAIL_VERTICAL": "NS", "RAIL_EAST_NORTH": "EN", "RAIL_END_WEST": "E",
    "RAIL_END_EAST": "W", "MINECART_CROOKED": "EW",
    "RAIL_END_NORTH": "S", "RAIL_END_SOUTH": "N", "MINECART": "EW", "MINECART_LOADED": "EW",
}
RAIL_STEPS = {"N": (0, -1, "S"), "E": (1, 0, "W"), "S": (0, 1, "N"), "W": (-1, 0, "E")}


def track_arms(x, y):
    """The arms of the track on a cell, whether it is a tile or lies on the overlay. The trader's
    wagon on the south road reuses the loaded cart's picture and stands on no track."""
    if (x, y) == position("MoonWagon"):
        return ""
    handler = decor.get((x, y), "")
    return RAIL_ARMS.get(handler.removeprefix("decor_").upper() if handler.startswith("decor_rail")
                         else tiles[at(x, y)]["symbol"], "")


track = 0
for y in range(m.height):
    for x in range(m.width):
        for arm in track_arms(x, y):
            track += 1
            dx, dy, facing = RAIL_STEPS[arm]
            # One line runs in at the door of the store in the cliff.
            assert facing in track_arms(x + dx, y + dy) or (
                (x + dx, y + dy) == position("QuarryStoreDoor")), f"the track breaks off at {(x, y)}"
assert track

# Scenery drawn across several cells stands whole.
for pieces in (
        (("TREE_OAK_TOP_LEFT", "TREE_OAK_TOP_RIGHT"), ("TREE_OAK_BOTTOM_LEFT", "TREE_OAK_BOTTOM_RIGHT")),
        (("HOIST_TOP",), ("HOIST_BASE",)), (("LOG_LEFT", "LOG_RIGHT"),)):
    placed_at = [[(x, y) for y in range(m.height) for x in range(m.width)
                  if tiles[at(x, y)]["symbol"] == name] for row in pieces for name in row]
    offsets = [(dx, dy) for dy, row in enumerate(pieces) for dx in range(len(row))]
    corners = {(x - dx, y - dy) for cells, (dx, dy) in zip(placed_at, offsets) for x, y in cells}
    assert corners, f"the map has no {pieces[0][0]}"
    for (dx, dy), cells in zip(offsets, placed_at):
        assert set(cells) == {(x + dx, y + dy) for x, y in corners}, f"a broken {pieces[0][0]}"

# A talking portrait drops its jaw and keeps its shoulders: in every pair of the sheet, assigned or
# not, the closed and open frames match beside the neck.
faces = Image.open(ROOT / "assets/images/faces32.png").convert("L")
for row in range(faces.height // 32):
    for pair in range(faces.width // 64):
        closed, talking = (faces.crop((64 * pair + 32 * i, 32 * row, 64 * pair + 32 * i + 32, 32 * row + 32))
                           for i in range(2))
        # One column nearer the neck is compared below row 27, where the jaw's outline ends.
        for box in ((0, 27, 7, 32), (25, 27, 32, 32), (0, 28, 8, 32), (24, 28, 32, 32)):
            assert closed.crop(box).tobytes() == talking.crop(box).tobytes(), (
                f"the shoulders move in portrait row {row}, pair {pair}")

for path in (ROOT / "assets/maps").glob("*.tmx"):
    node = ET.parse(path).getroot()
    ids = [int(o.get("id")) for o in node.findall(".//object")]
    assert (
        len(ids) == len(set(ids))
        and min(ids) > 0
        and int(node.get("nextobjectid")) > max(ids)
    )
for path in (ROOT / "src").rglob("*.cpp"):
    assert not re.search(r"\b(malloc|calloc|realloc|free)\s*\(", path.read_text())
npc_core = (ROOT / "src/npc.cpp").read_text()
assert not re.search(
    r"\bFLAG_\w+|\bNPC_(?:VILLAGER|WANDERER)\b|\bpositions::|\broutes::", npc_core
)
assert "#define PROGMEM" in (ROOT / "src/rpg.h").read_text()

# The wilderness (docs/game_logic.md, 6.3): creatures roam the whole of the outdoor map outside the
# three towns, and the nearer the traveler goes to Venlor the more of them there are.
wild_text = (ROOT / "src/logic/wilderness.h").read_text()
wild_count = int(re.search(r"ENEMY_DEFEAT_WILD_COUNT = (\d+)", (ROOT / "src/flags.h").read_text()).group(1))
wild = re.findall(
    r"EnemySpawn<positions::(\w+),\s*&BATTLE_(\w+),\s*(\d+),\s*(ENEMY_\w+),\s*(SPEED_\w+),\s*"
    r"([\w:]+),\s*(RESPAWN_\w+),\s*(\w+),\s*(\w+)>", wild_text)
assert len(wild) == wild_count == 66, "one defeat bit for each creature of the wilderness"
wild_names = [entry[0] for entry in wild]
# The last fifteen are the ring around Venlor's castle, which stands as thick as any ground on the
# map: parties of four, the hardest groups, on both sides of the bridge.
ring_names = set(wild_names[51:])
assert "CastleGateWest" in ring_names and "WestBankEyes" in ring_names and len(ring_names) == 15
assert len(set(wild_names)) == len(wild_names)
logic_places = {name: (o["tx"], o["ty"]) for name, o in names.items() if o["area"] == m.area}
earlier = {name for name in logic_places if name in (
    "MineBat", "MineRat", "TowerSkeleton", "TowerBat", "RoadSnake", "RoadSlime", "RoadSpider", "RoadWolf")}
sites = {}
for name, battle, row, mode, speed, route, respawn, hooks, settings in wild:
    assert name in logic_places and "wander_x" not in name
    cell = sites[name] = logic_places[name]
    assert cell in opened_seen and tiles[at(*cell)]["collision"] == 0, f"{name} stands on blocked ground"
    # A creature does not stand in a doorway, beside a sign or on top of a quest's place.
    for other, place in logic_places.items():
        if other in sites or other in wild_names:
            continue
        kind = names[other]["handler"] or ""
        reach = 2 if name.endswith("Guard") or name in ("TollBridgeGuard", "PlateauGate", "CastleGateWest", "CastleGateEast") else 3
        assert abs(place[0] - cell[0]) + abs(place[1] - cell[1]) > reach or other.endswith("Chest") or kind in ("", "none"), (
            f"{name} is too close to {other}")
    # No creature of the wilderness leaves the towns' squares or the fortress's gate unquiet.
    for door in ("AldenDoor", "ElizaDoor", "ShopDoor", "InnDoor", "GatehouseDoor", "ChurchDoor", "VenlorDoor"):
        px, py = position(door)
        assert abs(px - cell[0]) + abs(py - cell[1]) >= (5 if name in ring_names and door == "VenlorDoor" else 8), (
            f"{name} stands by the {door}")
    if mode == "ENEMY_ROUTE":
        points = next(r for r in m.routes if r["name"] == route.removeprefix("routes::"))["points"]
        assert points[0] == cell, f"{name}'s patrol begins at its site"
        for (x0, y0), (x1, y1) in zip(points, points[1:]):
            assert x0 == x1 or y0 == y1, f"{name}'s patrol has a diagonal leg"
            for cx in range(min(x0, x1), max(x0, x1) + 1):
                for cy in range(min(y0, y1), max(y0, y1) + 1):
                    assert tiles[at(cx, cy)]["collision"] == 0 and (cx, cy) in opened_seen, f"{name}'s patrol is blocked at {(cx, cy)}"
    else:
        assert route == "0"
for a in wild_names:
    for b in wild_names:
        if a < b:
            ax, ay = sites[a]
            bx, by = sites[b]
            assert abs(ax - bx) + abs(ay - by) >= (4 if a in ring_names or b in ring_names else 7), (
                f"{a} and {b} are on top of each other")
# The creatures that came before them keep their distance as well, but for the cluster that guards
# the quarry's far chest, whose neighbor is a creature that wanders the work yard.
for name, (x, y) in sites.items():
    for other in (set(logic_places) - set(wild_names)):
        if names[other]["handler"] is None and other in (
                "TimberBeetles", "CampRats", "ForkSnakes", "MeadowBat", "EastMeadowBeetle", "WestBankBat",
                "HillsideSkeleton", "PondSpiders", "RidgeBrute", "QuarryBeetles", "QuarryBrute", "QuarryGhost",
                "LowlandMushroom", "OakSpiders", "StreamBeetle", "EastRoadGoblin", "CragSkeleton",
                "WestMeadowWolves", "SouthMeadowWolf", "FarBankMushroom", "EastLowlandBrute", "BarnLaneBat",
                "RoadSnake", "RoadSlime", "RoadSpider", "RoadWolf", "MineBat", "MineRat", "TowerBat", "TowerSkeleton"):
            ox, oy = logic_places[other]
            assert abs(x - ox) + abs(y - oy) >= 4 or name == "QuarryTerraceGuard", f"{name} stands by {other}"
# Two crossings cannot be passed without touching a creature: the road to Venlor runs over a bridge
# one tile wide, and the plateau's pass is as narrow. Their guards stand in them.
portal_cells = {position(name) for name, o in names.items() if o["area"] == m.area and o["handler"] == "take_passage"}
venlor_gate = position("VenlorDoor")[0], position("VenlorDoor")[1] + 1
def contact_zone(cell):
    """The rows of x bits in which a creature that stands on `cell` touches the traveler."""
    sx, sy = cell[0] * 16, cell[1] * 16
    left, right = max(0, sx - 16), min(safe.width, sx + 17)
    columns = ((1 << right) - 1) ^ ((1 << left) - 1)
    return {y: columns for y in range(max(0, sy - 16), min(safe.height, sy + 17))}


for guard, goal in (("TollBridgeGuard", venlor_gate),
                    ("PlateauGate", (position("PlateauChest")[0], position("PlateauChest")[1] + 1))):
    everywhere = standing_tiles(safe.walk(start, avoid=portal_cells))
    around = standing_tiles(safe.walk(start, avoid=portal_cells, danger=contact_zone(sites[guard]), check=False))
    assert goal in everywhere and goal not in around, f"{guard} does not close the way to {goal}"
assert next(e for e in wild if e[0] == "TollBridgeGuard")[6] == "RESPAWN_NEVER"
assert next(e for e in wild if e[0] == "TollBridgeGuard")[4] == "SPEED_NORMAL"
# The debug starts (docs/content_authoring.md, "Midway starts") begin at least seven tiles from every
# creature of the wilderness, the ends of its patrols included, so that the first seconds are quiet.
creature_cells = list(sites.values())
for name, battle, row, mode, speed, route, respawn, hooks, settings in wild:
    if mode == "ENEMY_ROUTE":
        creature_cells += next(r for r in m.routes if r["name"] == route.removeprefix("routes::"))["points"]
for name, cell in logic_places.items():
    if name.startswith("Midway"):
        assert min(abs(cell[0] - x) + abs(cell[1] - y) for x, y in creature_cells) >= 7, (
            f"{name} starts too close to a creature")
# Chests of equipment that are guarded by a creature within eight tiles, which hunts.
for guard, chest in (("PlateauChestGuard", "PlateauChest"), ("LakeChestGuard", "LakeshoreChest"),
                     ("QuarryTerraceGuard", "QuarryFarChest"), ("HeadlandRoadGhost", "LookoutChest")):
    gx, gy = sites[guard]
    cx, cy = position(chest)
    assert abs(gx - cx) + abs(gy - cy) <= 8, f"{guard} is too far from the {chest}"
    assert next(e for e in wild if e[0] == guard)[3] == "ENEMY_CHASE", f"{guard} should hunt"
# Danger rises toward Venlor: the northeast quarter holds the most creatures and the hardest groups.
venlor = position("VenlorDoor")
tough = {"ENEMY_DIRE_MANTICORE", "ENEMY_DREAD_GARGOYLE", "ENEMY_SENTINEL", "ENEMY_WRAITH", "ENEMY_SEER"}
hard = tough | {"ENEMY_MANTICORE", "ENEMY_GOLEM", "ENEMY_FLOATING_EYE", "ENEMY_GARGOYLE"}
battle_enemies = {b: set(re.findall(r"ENEMY_\w+", body)) for b, body in re.findall(
    r"BATTLE_(\w+) =\s*battle_encounter\(([^)]*)\)", wild_text)}
near_venlor = [n for n, (x, y) in sites.items() if abs(x - venlor[0]) + abs(y - venlor[1]) <= 50]
far_away = [n for n, (x, y) in sites.items() if abs(x - venlor[0]) + abs(y - venlor[1]) >= 90]
assert len(near_venlor) >= 15 and len(far_away) >= 8
battle_of = {e[0]: e[1] for e in wild}
assert sum(bool(battle_enemies[battle_of[n]] & hard) for n in near_venlor) >= 7
assert not any(battle_enemies[battle_of[n]] & hard for n in far_away)
# The ring around the castle holds the strongest parties of the map: every group of it has four
# creatures, at least two of them hard, and no group elsewhere has more than three. The castle's own
# ground (the courtyard and the gates) fields the tougher kin that nothing else on the map does.
battle_sizes = {b: len(re.findall(r"ENEMY_\w+", body)) for b, body in re.findall(
    r"BATTLE_(\w+) =\s*battle_encounter\(([^)]*)\)", wild_text)}
for name in wild_names:
    size = battle_sizes[battle_of[name]]
    if name in ring_names:
        hard_count = sum(1 for e in re.findall(r"ENEMY_\w+", re.search(
            rf"BATTLE_{battle_of[name]} =\s*battle_encounter\(([^)]*)\)", wild_text).group(1)) if e in hard)
        assert size == 4 and hard_count >= 2, f"{name} is not a strong party"
    else:
        assert size <= 3 and not battle_enemies[battle_of[name]] & tough, f"{name} outdoes the ring"
assert sum(bool(battle_enemies[battle_of[n]] & tough) for n in ring_names) >= 12
for name in ("CastleGateWest", "CastleGateEast", "CourtyardPatrol", "CourtyardHunters"):
    assert len(battle_enemies[battle_of[name]] & tough) >= 2, f"{name} guards the castle with kin"
# Venlor has the densest cover: more creatures stand within twenty-five tiles of the castle's
# ground than within the same distance of any other place, and the lead is wide.
def crowd(cx, cy):
    return sum(abs(x - cx) + abs(y - cy) <= 25 for x, y in sites.values())
bridge_x, bridge_y = sites["TollBridgeGuard"]
at_venlor = max(crowd(x, y) for x in range(0, 128, 2) for y in range(0, 128, 2)
                if abs(x - bridge_x) + abs(y - bridge_y) <= 30)
elsewhere = max(crowd(x, y) for x in range(0, 128, 2) for y in range(0, 128, 2)
                if abs(x - bridge_x) + abs(y - bridge_y) >= 45)
assert at_venlor >= 18 and at_venlor >= elsewhere + 4, (at_venlor, elsewhere)
# The ring adds no second wall to the road: the fixed guards of the castle's gates leave the way
# from the bridge's east end to the keep door open, so the toll guard stays the only mandatory fight.
ring_guards = [e[0] for e in wild if e[0] in ring_names and e[8] == "WILD_GUARD"]
assert {"CastleGateWest", "CastleGateEast"} <= set(ring_guards)
zones = {}
for guard in ring_guards:
    for y, columns in contact_zone(sites[guard]).items():
        zones[y] = zones.get(y, 0) | columns
bridge_east = (sites["TollBridgeGuard"][0] + 4, sites["TollBridgeGuard"][1])
assert venlor_gate in standing_tiles(safe.walk(bridge_east, avoid=portal_cells, danger=zones, check=False)), (
    "the castle's gate guards close the way to the keep door")

# Every sound effect is a one-shot score that the game plays: a score that nothing asks for is dead
# weight in flash, and a score without the `sfx` setting would compile as music.
code = "".join(
    path.read_text() for path in (ROOT / "src").rglob("*") if path.suffix in {".h", ".cpp"}
)
scores = sorted((ROOT / "assets/sfx").glob("*.avms"))
assert len(scores) > 50
for path in scores:
    assert re.search(r"^sfx$", path.read_text(), re.MULTILINE), f"{path.name} lacks the sfx setting"
    symbol = "SFX_" + re.sub(r"[^A-Za-z0-9_]", "_", path.stem).upper()
    assert re.search(rf"\b{symbol}\b", code), f"{symbol} is never played"
# Every beat and text of the dialog scripts is used. An unused one is dead weight in flash, and
# usually a call that was forgotten or renamed.
for script, entries in load_scripts(ROOT):
    for entry in entries:
        assert re.search(rf"\bdialog::{script}::{entry.name}\(\)", code), (
            f"dialog::{script}::{entry.name} is never used"
        )
print(
    "PASS village and clearings, trap-free boulder gate, sealed border and open southern clearing, "
    "linked houses, roof and rug joins, the shop, the inn, the abandoned house, the countryside "
    "and watchtower, the stone guardian's road, the quarry and lowlands, the lights-out "
    "cave, the laser vault, the inscription shrine, the crystal cave, tile semantics, no guest "
    "allocations and only played sound effects and spoken dialog"
)
