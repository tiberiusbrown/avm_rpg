# Map and tile authoring guide

This guide tells agents what each tile means and how to build maps that play and
look right. The file format itself (TMX/TSX rules, CSV layout, exporter errors) is
specified in `docs/tiled_pipeline.md`. Read that first when you need an exact rule.

This guide covers the world tileset and outdoor maps. Houses, caves and dungeons each
have their own tileset. [AUTHORING_INTERIOR.md](AUTHORING_INTERIOR.md) describes the room
model that all three share, and the house tileset. [AUTHORING_CAVE.md](AUTHORING_CAVE.md)
and [AUTHORING_DUNGEON.md](AUTHORING_DUNGEON.md) describe caves and dungeons.

## Files

- `assets/maps/*.tmx`: one finite orthogonal Tiled map per area. `outdoor.tmx` is the
  whole overworld: the forest clearings, the village and, south of the river, the countryside with
  the abandoned quarry, southern lowlands and southeastern fortress settlement. Across the river
  to the northeast are open meadows and an island fortress reached by a bridge from the west.
  `village_interiors.tmx` holds the inside of every village house,
  `watchtower.tmx` the watchtower's room, `village_caves.tmx` the lights-out cave,
  `crystal_cave.tmx` the crystal cave, `southern_mine.tmx` the southern mine, `laser_vault.tmx`
  and `inscription_shrine.tmx` the two dungeons, `sunken_hall.tmx` the sunken hall, and `ritual.tmx`
  the ritual chamber. `barn.tmx` is the village storehouse and `barn_cellar.tmx` is the saw cellar
  below it. Each area with logic of its own has a map of its
  own; only trivial interiors, such as the houses, share one.
- **Each map uses exactly one terrain tileset**, and the game draws and collides each area with
  the tileset of its map. Outdoor maps use `world.tsx`. Tile IDs belong to a tileset, so
  the same ID is a different tile in another tileset.
- `assets/tilesets/world.tsx`: metadata for every atlas cell (symbol, collision, portal).
- `assets/images/tiles16.png`: the 256x256 monochrome atlas.
- `assets/images/tiles16_collision.png`: the atlas with solid collision pixels tinted red, for
  checking shapes. The generator writes it on every run, so open it after changing a mask.
- `assets/images/preview_<name>.png` holds a 1x preview drawn from the atlas, with `<name>`
  set to the lowercase map symbol. Open
  it to check the whole layout at once.
- **Keep atlases compact.** Draw a new tile in a free cell among the ones in use, since every
  atlas row up to the highest named tile is exported with its animation phases.
- After any change, run `python tools/generate_assets.py`, then `tests/test_pipeline.py`
  and `tests/test_content.py`. The generator writes `generated/`, including
  `tile_ids.h` and `map_positions.h`.

## Tile IDs

- A tile's runtime ID is its atlas cell index: `row * 16 + column`. The top-left
  cell is `0x00`, and `0x41` is the sign.
- In the TMX Ground layer, each CSV value is the runtime ID plus one (`firstgid=1`).
  GID `1` is runtime ID `0x00`, and GID `66` is `SIGN` (`0x41`).
- `0x00` is an ordinary cell, like any other. It is blank and free in every tileset.
- **Unpainted cells are outside.** An empty CSV cell (GID `0`) becomes the sentinel `0xFF`.
  Leave unfinished outdoor terrain and interior void unpainted.
- Cell `0xFF` (255) is reserved as the outside sentinel. It is never drawn and never
  walkable. Do not paint it as art.
- Named cells use their symbol. Unnamed cells are `ATLAS_XX`, with two hex digits,
  such as `ATLAS_25`. The generator emits `TILE_<symbol>` constants.

## Named tiles

| Hex | ID | Symbol | Passable | Meaning |
| --- | --- | --- | --- | --- |
| `0x01` | 1 | `TREE_PLUS_NORTH` | partly | Top arm of the round-tree plus. Solid on the bottom half. |
| `0x02` | 2 | `TREE_ROUND` | partly | One isolated round tree. Do not clump it. Blocks its cell without the bottom corners. |
| `0x03` | 3 | `TREE_CLUMP_TOP_LEFT` | partly | Clump piece. The tree continues down and to the right. The top-left quadrant is open. |
| `0x04` | 4 | `TREE_CLUMP_TOP_RIGHT` | partly | Clump piece. The tree continues left and down. The top-right quadrant is open. |
| `0x06` | 6 | `GRASS_06` | yes | Grass floor. Mix it with the other grass cells. |
| `0x07` | 7 | `GRASS_07` | yes | Grass floor. Mix it with the other grass cells. |
| `0x08` | 8 | `GRASS_08` | yes | Sparse grass floor with three tufts. |
| `0x09` | 9 | `GRASS_09` | yes | Sparse grass floor with two tufts. |
| `0x0A` | 10 | `GRASS_0A` | yes | Sparse grass floor with one tuft. |
| `0x05` | 5 | `RUNNER_LEVER` | no | Reset lever for the bridge yard. Shown by `bridge_work`. |
| `0x0B` | 11 | `HOLE_LADDER` | yes | Hole in the ground with the top of a ladder. See [Entrances](#entrances). |
| `0x0C` | 12 | `ROCK_FLAT` | partly | Low flat rock. Solid on the bottom half. See [Rocks](#rocks). |
| `0x0D` | 13 | `BOULDER_TALL` | no | Tall pointed boulder. |
| `0x0E` | 14 | `ROCK_PILE` | no | Pile of rocks. |
| `0x10` | 16 | `TREE_PLUS_WEST` | partly | Left arm of the round-tree plus. Solid on the right half. |
| `0x11` | 17 | `TREE_PLUS_CENTER` | no | Center of the round-tree plus. |
| `0x12` | 18 | `TREE_PLUS_EAST` | partly | Right arm of the round-tree plus. Solid on the left half. |
| `0x13` | 19 | `TREE_CLUMP_BOTTOM_LEFT` | partly | Clump piece. The tree continues right and up. The bottom-left quadrant is open. |
| `0x14` | 20 | `TREE_CLUMP_BOTTOM_RIGHT` | partly | Clump piece. The tree continues left and up. The bottom-right quadrant is open. |
| `0x16` | 22 | `GRASS_16` | yes | Grass floor. Mix it with the other grass cells. |
| `0x17` | 23 | `GRASS_17` | yes | Grass floor. Mix it with the other grass cells. |
| `0x20` | 32 | `TREE` | partly | Pine tree obstacle. Solid except for a house-shaped roof at the top. |
| `0x21` | 33 | `TREE_PLUS_SOUTH` | partly | Bottom arm of the round-tree plus. Solid on the top half. |
| `0x23` | 35 | `TREE_SPLIT_HORIZONTAL` | no | Two half trees in one tile: the right half of a tree on the left side, and the left half of a tree on the right side. |
| `0x24` | 36 | `TREE_SPLIT_VERTICAL` | no | Two half trees in one tile: the bottom half of a tree on the top side, and the top half of a tree on the bottom side. |
| `0x26` | 38 | `FLOWERS_26` | yes | Flowers on grass. Use sparingly among the grass. |
| `0x27` | 39 | `FLOWERS_27` | yes | Flowers on grass. Use sparingly among the grass. |
| `0x31` | 49 | `THREAD` | yes | A length of red thread on the grass, with a loose end. The game lays it for §2.30 of the game logic. Paint the open ground beneath. |
| `0x32` | 50 | `POT` | partly | Unbroken pot. Collectible. Blocks its cell without the top corners. |
| `0x33` | 51 | `POT_BROKEN` | partly | Broken pot. The collected state of `POT`. Solid on the bottom half. |
| `0x34` | 52 | `ROCK_SMALL` | partly | Small rock. Solid on the bottom half. |
| `0x35` | 53 | `ROCKS` | no | Two rocks. |
| `0x36` | 54 | `BOULDER` | no | Round boulder. |
| `0x37` | 55 | `BOULDER_CRACKED` | no | Split boulder. |
| `0x41` | 65 | `SIGN` | no | Signpost. An optional message handler goes on its cell. |
| `0x42` | 66 | `CHEST_CLOSED` | partly | Closed chest with a lit lid and a lock. Collectible. Blocks its cell without the top corners. |
| `0x43` | 67 | `CHEST_OPEN` | partly | Opened chest with its lid raised. The collected state of `CHEST_CLOSED`. |
| `0x59` | 89 | `GRASS_59` | yes | Sparse grass floor with two tufts. It sits in the center of the cliff block. |
| `0x82–0x83`, `0x95–0x96` | | `ROOF_SLOPE_FILL_*`, `ROOF_RAKE_*` | no | Interior shingles and diagonal gable edges for wider [slanted roofs](#slanted-roofs). |
| `0xAB–0xAD`, `0xBC`, `0xCC` | | `PARAPET_*`, `WALL_SLIT`, `DOOR_ARCHED` | no | Shared building pieces. See [Composing buildings](#composing-buildings). |
| `0xD7–0xDA` | 215–218 | `RUIN_PILLAR`, `RUIN_PILLAR_BROKEN`, `RUIN_WALL`, `RUIN_BLOCK` | partly | Weathered ruins. `RUIN_WALL` is solid. |
| `0xDD`, `0xDE`, `0xCE` | 221, 222, 206 | `STONE_FLOOR_A`, `STONE_FLOOR_B`, `PATH_BROKEN` | yes | Quarry floor and overgrown paving. See [The quarry](#the-quarry). |
| `0xDB`, `0xDC` | 219, 220 | `RAIL_HORIZONTAL`, `RAIL_VERTICAL` | yes | Mine track. Its ends and turn lie on the overlay. See [The quarry](#the-quarry). |
| `0xBF`, `0xAE`, `0xAF`, `0xCB` | 191, 174, 175, 203 | `MINECART`, `MINECART_LOADED`, `MINECART_TIPPED`, `MINECART_CROOKED` | partly | Abandoned carts. |
| `0xBA`, `0xCA` | 186, 202 | `HOIST_TOP`, `HOIST_BASE` | partly | A hoist, two cells tall. |
| `0x9D–0x9F` | 157–159 | `CUT_BLOCK`, `CUT_BLOCKS`, `QUARRY_TOOLS` | partly | Dressed stone and abandoned tools. |
| `0x6C`, `0x6D`, `0x7C`, `0x7D` | | `TREE_OAK_*` | partly | A great oak, 2x2. See [Landmarks](#landmarks). |
| `0x5E` | 94 | `STUMP_HORSE` | partly | A carved horse on a stump. The bottom half blocks. |
| `0x63`, `0x73`, `0x5D` | 99, 115, 93 | `LOG_LEFT`, `LOG_RIGHT`, `STUMP` | partly | A fallen trunk, two cells across, and a stump. |
| `0x15`, `0x22` | 21, 34 | `HAT_POST_A`, `HAT_POST_B` | no | A practice hat on a post. See [The showman's pieces](#the-showmans-pieces). |
| `0x25`, `0x30` | 37, 48 | `TRADE_SCARECROW_A`, `TRADE_SCARECROW_B` | no | A scarecrow in the hat of the same letter. |
| `0x5B`, `0x5C` | 91, 92 | `CELLAR_HATCH`, `ROSE_DOOR` | no | A wooden hatch in the ground, and an arched door with a rose, both shut. |
| `0x5F` | 95 | `LOOM_STOOL` | partly | A weaver's stool. |
| `0x70`, `0x72` | 112, 114 | `SHOAL_WEST`, `SHOAL_EAST` | no | A shoal across a current. |
| `0xAA` | 170 | `SHOW_POSTER` | no | A faded show poster. |
| `0x93`, `0x97`, `0xA7` | 147, 151, 167 | `BELFRY`, `ROSE_WINDOW`, `ROOF_FINIAL` | no, no, partly | The church pieces. See [The abbey](#the-abbey). |
| `0xB8`, `0xB9`, `0xC8`, `0xC9` | 184, 185, 200, 201 | `FOUNTAIN_*` | partly | A fountain, 2x2. See [The abbey](#the-abbey). |
| `0xBB`, `0xBD`, `0xBE` | 187, 189, 190 | `BEEHIVE`, `VEGETABLE_BED`, `GRAVESTONE` | partly, no, partly | Garden and graveyard pieces. See [The abbey](#the-abbey). |

The road, bridge, large boulder, water, raised-area and fence cells are named too. Their
tables are in [Roads](#roads), [Bridges](#bridges), [Rocks](#rocks), [Water](#water),
[Raised areas](#raised-areas), [Entrances](#entrances) and [Fences](#fences).

Forty-four cells are fully walkable: `REEDS` (`0x8E`, see [Animation](#animation)), the two
`STONE_FLOOR_*` cells, `PATH_BROKEN`, the two `RAIL_*` cells, the eight grass cells (`GRASS_06`,
`GRASS_07`, `GRASS_16`, `GRASS_17`, `GRASS_08`, `GRASS_09`, `GRASS_0A` and `GRASS_59`),
`FLOWERS_26`, `FLOWERS_27`, the twenty road cells, the four bridge cells, `HOLE_LADDER` (`0x0B`),
`CLIFF_RAMP` (`0x78`), `CLIFF_CAVE` (`0x79`) and `CLIFF_MINE` (`0x7A`).
Shaped cells are partly walkable, and the shapes are listed in
[What solidity means](#what-solidity-means). Every other cell is solid by default,
including the unnamed cells listed below. Check the atlas cell before you
paint it.

The eight grass cells are interchangeable floor, and each one tiles cleanly against every
other. `GRASS_06`, `GRASS_07`, `GRASS_16` and `GRASS_17` are dense. `GRASS_08`, `GRASS_09`,
`GRASS_0A` and `GRASS_59` are sparse, with one to three tufts each. Use the two kinds to
vary how busy the ground looks:

- Open meadow, plateau floors and the ground beside water, cliffs and fences are mostly
  sparse, with a dense cell here and there.
- Dense cells gather in small drifts on the open ground. Raised barriers take sparse cells.
- Every area mixes several cells, because a run of one cell repeats visibly.

Choose among them when you paint, because the game does not randomize at runtime and the
exported map looks the same every time.

## Round trees

`TREE_ROUND` (`0x02`) is for isolated single trees. Every other round-tree piece is part
of a tree that crosses a tile edge, so it must join matching pieces across that edge.

Every piece is drawn from one tree: a crown with a lumpy rim, leaf marks inside it, a
second line inside the rim on the side away from the light, and a trunk with a root flare. A
piece holds the trees that cross its sides, each shifted by half a cell, and a tree further
south covers the one behind it. Draw a new piece the same way, from the same tree, so that
its halves meet the halves in the neighboring cells.

Each piece has a side for every edge a tree crosses. A side is empty, `H` (a horizontal
half tree that continues across a left or right edge), or `V` (a vertical half tree that
continues across a top or bottom edge). Two neighboring tiles join only when their facing
sides match: `H` against `H`, `V` against `V`, or empty against empty. A mismatch shows as
a broken half tree.

| Piece | Left | Right | Top | Bottom |
| --- | --- | --- | --- | --- |
| `0x02` `TREE_ROUND` | empty | empty | empty | empty |
| `0x23` `TREE_SPLIT_HORIZONTAL` | H | H | empty | empty |
| `0x24` `TREE_SPLIT_VERTICAL` | empty | empty | V | V |
| `0x03` `TREE_CLUMP_TOP_LEFT` | empty | H | empty | V |
| `0x04` `TREE_CLUMP_TOP_RIGHT` | H | empty | empty | V |
| `0x13` `TREE_CLUMP_BOTTOM_LEFT` | empty | H | V | empty |
| `0x14` `TREE_CLUMP_BOTTOM_RIGHT` | H | empty | V | empty |
| `0x01` `TREE_PLUS_NORTH` | empty | empty | empty | V |
| `0x10` `TREE_PLUS_WEST` | empty | H | empty | empty |
| `0x11` `TREE_PLUS_CENTER` | H | H | V | V |
| `0x12` `TREE_PLUS_EAST` | H | empty | empty | empty |
| `0x21` `TREE_PLUS_SOUTH` | empty | empty | V | empty |

Rules for tiled trees:

- A horizontal run starts with `0x10`, continues with `0x23`, and ends with `0x12`. A
  vertical run starts with `0x01`, continues with `0x24`, and ends with `0x21`. A 2x2
  clump is `0x03` and `0x04` over `0x13` and `0x14`.
- **The map edge matches any seam.** The forest continues beyond the map, so a piece on
  the edge may have a seam that faces outside. Half a tree at the edge is correct.
- Around a block of `0x11` cells, each cell beside one or two of them takes the piece whose
  seams face those cells: `0x21` below, `0x01` above, `0x12` to the right, `0x10` to the left,
  and the clump pieces at its corners. A cell beside three `0x11` cells has no piece.
- **Grow stands in natural shapes.** A stand is a large, irregular mass of crowns that join
  across cell edges, ragged and diagonal at its rim, with open grass around it and a few single
  trees stepping off it. Choose which sides of the cells carry a tree, never three sides of
  one cell, and give each cell the piece with those seams. Vary the outline of every stand.
- **Never repeat one clump.** The 2x2 clump of four trees, stamped again and again, reads as a
  pattern. The content test rejects two lone ones within six cells of each other.
- **Do not mix trees and rocks into a mass.** It reads as noise. The content test rejects any
  8x8 block of an outdoor map that holds more than forty tree and rock pieces.
- Never place `TREE_ROUND` next to a piece whose side facing it is a seam. Two
  `TREE_ROUND` tiles never touch orthogonally.

## Roads

Roads are paved with flagstones. They are fully walkable and one tile wide, and their
edges waver so they sit on grass without a hard line. A road cell takes its piece from the
sides on which the road continues. Bridge cells count as road.

The sixteen pieces fill the 4x4 block from `0x44` to `0x77`. A piece's ID is `0x44` plus
its side bits, where north is 1, east is 2, south is 4 and west is 8: the low two bits give
the column and the high two bits give the row.

| Hex | Symbol | Road continues | Use for |
| --- | --- | --- | --- |
| `0x44` | `ROAD_PATCH` | nowhere | One paved cell on its own |
| `0x45` | `ROAD_N` | north | Dead end, such as a door front |
| `0x46` | `ROAD_E` | east | Dead end |
| `0x47` | `ROAD_NE` | north, east | Corner |
| `0x54` | `ROAD_S` | south | Dead end |
| `0x55` | `ROAD_NS` | north, south | Straight road, north to south |
| `0x56` | `ROAD_ES` | east, south | Corner |
| `0x57` | `ROAD_NES` | north, east, south | T junction |
| `0x64` | `ROAD_W` | west | Dead end |
| `0x65` | `ROAD_NW` | north, west | Corner |
| `0x66` | `ROAD_EW` | east, west | Straight road, east to west |
| `0x67` | `ROAD_NEW` | north, east, west | T junction |
| `0x74` | `ROAD_SW` | south, west | Corner |
| `0x75` | `ROAD_NSW` | north, south, west | T junction |
| `0x76` | `ROAD_ESW` | east, south, west | T junction |
| `0x77` | `ROAD_NESW` | all four | Crossing, and the inside of a paved square |

Four more pieces are for paved areas two or more cells wide:

| Hex | Symbol | Use for |
| --- | --- | --- |
| `0x50` | `ROAD_INNER_NW` | Road on all four sides, grass at the top-left diagonal |
| `0x51` | `ROAD_INNER_NE` | Road on all four sides, grass at the top-right diagonal |
| `0x52` | `ROAD_INNER_SW` | Road on all four sides, grass at the bottom-left diagonal |
| `0x53` | `ROAD_INNER_SE` | Road on all four sides, grass at the bottom-right diagonal |

Rules for roads:

- **One piece per cell, from its four neighbors.** A wide road or a square needs no edge
  set: its outer cells are corners and T junctions, and its inner cells are `ROAD_NESW`.
- **Roads are one tile wide.** Use a paved square of 2x2 or 3x3 where streets meet.
- **Roads turn at right angles.** There are no diagonal pieces. Bend a road by stepping
  it sideways one cell every few cells.
- **A road may end.** A dead-end piece closes it with a rounded end. Use that at a door
  front and where a road leaves the settled area.
- **A road meets a bridge end on.** The road cell next to a bridge counts the bridge as
  road, so the paving runs up to the deck.

A street that ends at both sides, with a path up to a door and a 2x2 square, as runtime
IDs. `06` is any grass cell and `DD` is the door.

```text
06 DD 06 06 06 06
06 54 06 56 74 06
46 67 66 67 67 64
```

## Water

Water is solid. It uses the 24 cells `0x18` to `0x3F` in columns `8` to `F` of the atlas, and
the three pile cells under a bridge (see [Bridges](#bridges)).
The bank is drawn inside the water cell, one or two pixels in from each side that faces
land, so a water cell is mostly water. The land cells around water stay ordinary tiles, so
water tiles cleanly against every grass cell.

The water lies lower than the ground, and the view shows it:

- **The shoreline wanders.** The edge of the ground is a white line that steps in and out by
  a pixel. Every side uses the same profile, and it repeats every sixteen pixels, so shores
  join from cell to cell. Where two banks meet, the shore rounds the corner.
- **A north bank shows its face.** It faces the viewer, so two dark rows of earth show below
  the ground's edge, and a broken line below them is the water's edge.
- **A west or east bank shows a narrow face**: one dark column, then a broken waterline.
- **A south bank shows no face.** The viewer looks over it from behind, so its edge is the
  ground's edge alone.
- **The water laps against the shore, very quietly.** The waterline is a broken line of
  dashes. On each side of a cell, the two middle pixels of one dash stand one pixel further
  from the bank for one phase of the four, then return. The move is toward the shore and
  back, never along it. North banks, side banks and south banks each take a different phase,
  so the whole shore never moves at once. Against a south bank the line is short dashes of
  foam. Keep this far quieter than the ripples. Use the same idea for anything that stands
  in water: at the foot of a bridge pile the water steps a pixel out on one side, then on
  the other.
- Ripples are dashes on open water, never shorter than three pixels. Each has its own motion
  through the four phases: some drift east and back, some drift west and back, and some grow
  and shrink in place. Their rows are spread evenly over the cell, and two ripples run off
  one side of the cell and continue on the other, so a body of water shows no grid of cells.
  **Every water cell holds the same two crossing ripples, at the same place and with the
  same motion**, so the part that leaves one cell always meets the part that enters the
  next, in every phase. A ripple shows whole or not at all, so a shore leaves no stray
  pixels, and it shows only where it has room through its whole motion: a ripple that would
  reach the bank in any phase is left out of that cell in every phase, so none vanishes on
  its way to the shore. The ambient effects supply the glints.

Draw a new water cell from these rules, not by hand: every piece must share the profile and
the ripples of the others.

**Every water cell must be part of a 2x2 block of water cells.** Water is never one tile
wide. Every shape that follows this rule has a piece for each of its cells. Lakes can take
any outline, and a river can bend or step sideways one tile at a time.

Choose the piece for each water cell from its eight neighbors:

1. **Sides.** Note which of its four sides touch land. Land is any cell that is not water.
   The 2x2 rule leaves no side, one side, or two sides that meet at a corner.
2. **Inner corners.** Look at the four diagonal neighbors. A diagonal is an inner corner
   when it is land and both sides next to it are water.

| Sides facing land | Inner corners | Piece | Symbol |
| --- | --- | --- | --- |
| top, left | none | `0x18` | `WATER_TOP_LEFT` |
| top | none | `0x19` | `WATER_TOP` |
| top, right | none | `0x1A` | `WATER_TOP_RIGHT` |
| left | none | `0x28` | `WATER_LEFT` |
| none | none | `0x29` or `0x3F` | `WATER` or `WATER_CALM` |
| right | none | `0x2A` | `WATER_RIGHT` |
| bottom, left | none | `0x38` | `WATER_BOTTOM_LEFT` |
| bottom | none | `0x39` | `WATER_BOTTOM` |
| bottom, right | none | `0x3A` | `WATER_BOTTOM_RIGHT` |
| none | bottom-right | `0x1B` | `WATER_INNER_BOTTOM_RIGHT` |
| none | bottom-left | `0x1C` | `WATER_INNER_BOTTOM_LEFT` |
| none | top-right | `0x2B` | `WATER_INNER_TOP_RIGHT` |
| none | top-left | `0x2C` | `WATER_INNER_TOP_LEFT` |
| none | top-right and bottom-left | `0x1F` | `WATER_INNER_TOP_RIGHT_BOTTOM_LEFT` |
| none | top-left and bottom-right | `0x2F` | `WATER_INNER_TOP_LEFT_BOTTOM_RIGHT` |
| top | bottom-left | `0x1D` | `WATER_TOP_INNER_BOTTOM_LEFT` |
| top | bottom-right | `0x1E` | `WATER_TOP_INNER_BOTTOM_RIGHT` |
| bottom | top-left | `0x2D` | `WATER_BOTTOM_INNER_TOP_LEFT` |
| bottom | top-right | `0x2E` | `WATER_BOTTOM_INNER_TOP_RIGHT` |
| left | top-right | `0x3B` | `WATER_LEFT_INNER_TOP_RIGHT` |
| left | bottom-right | `0x3C` | `WATER_LEFT_INNER_BOTTOM_RIGHT` |
| right | top-left | `0x3D` | `WATER_RIGHT_INNER_TOP_LEFT` |
| right | bottom-left | `0x3E` | `WATER_RIGHT_INNER_BOTTOM_LEFT` |

A combination that is not in the table means a water cell near it breaks the 2x2 rule. Widen
the water there.

Three layouts, as runtime IDs. The first is a 4x3 lake. The second is a river two tiles wide
that comes from the west and turns south. The third is a river two tiles wide that runs east
and steps down one tile.

```text
18 19 19 1A      19 19 19 1A      19 19 1A
28 29 3F 2A      39 39 1C 2A      39 39 1F 19 19
38 39 39 3A            28 2A            38 39 39
                       28 2A
```

Rules for water:

- Interior cells take `WATER` or `WATER_CALM`. Paint about one interior cell in three as
  `WATER_CALM`, so wide water does not repeat.
- The edge of the map counts as water, so a river can run off the map without a bank.
- Rivers are two or three tiles wide. They wind as roads do.
- Water blocks the player and NPCs. Use a [bridge](#bridges) to reach an island or a far
  bank on a playable route. Small grassy islets in the northeastern sea can stand apart
  as scenery, like the one with a lone tree north of the fortress.

## Bridges

A bridge carries a road across water. Bridge cells are fully walkable, and each replaces a
water cell. The water cell that it replaces shows under and beside it, so the banks appear at
its two ends.

The two directions are drawn differently, because the view is from the front and above:

- **A bridge that runs east to west** shows its deck from above, with plank seams that run
  north to south. The deck lies in the lower part of its cell: the water behind it shows
  along the top, then the far rail, the planks, and the near rail along the bottom. Its piles
  stand in the row of cells below it, the three `WATER_PILES` cells: the deck's front edge
  runs along their top, and two short piles per cell stand in the water, each lit on its
  left. The piles are eight pixels apart, so they are evenly spaced along the whole bridge.
  The water laps against the foot of each pile.
- **A bridge that runs north to south** shows its deck as a column of planks with seams that
  run west to east. A rail runs down each side, the east one broken because it is in shade.
  At every post a pile descends into the water beside the deck.
- The deck is lit: it faces up, so it is white.

| Hex | Symbol | Place |
| --- | --- | --- |
| `0x60` | `BRIDGE_WEST` | West end of a bridge that runs east to west |
| `0x61` | `BRIDGE_HORIZONTAL` | Middle of a bridge that runs east to west |
| `0x62` | `BRIDGE_EAST` | East end of a bridge that runs east to west |
| `0x71` | `BRIDGE_VERTICAL` | Every cell of a bridge that runs north to south |
| `0x9A` | `WATER_PILES_WEST` | Water with the piles of a bridge. It goes directly below `BRIDGE_WEST` and replaces a `WATER_LEFT`. |
| `0x9B` | `WATER_PILES` | Water with the piles of a bridge. It goes directly below `BRIDGE_HORIZONTAL` and replaces a `WATER` or `WATER_CALM`. |
| `0x9C` | `WATER_PILES_EAST` | Water with the piles of a bridge. It goes directly below `BRIDGE_EAST` and replaces a `WATER_RIGHT`. |

The village shortcut is painted in its finished state. Keep `BridgeDeck` over the three
deck pieces and all three pile cells. The `bridge_deck` handler restores the river for
each section that has yet to be hauled out. See [A Shorter Road](../../docs/game_logic.md#215-quest_shorter_road--a-shorter-road).

Rules for bridges:

- **Bridges cross straight water only.** An east-to-west bridge crosses a river that runs
  north to south, and the river is straight for the bridge row and one row on each side.
  A north-to-south bridge crosses a river that runs east to west in the same way.
- **A bridge spans the whole river.** Replace every water cell in the row or column,
  bank to bank. An east-to-west bridge takes its two end pieces, with middle pieces between
  them on a river three or more cells wide; a river two cells wide takes the two end pieces
  alone. A north-to-south bridge is `BRIDGE_VERTICAL` throughout.
- **An east-to-west bridge takes a row of piles.** Directly below each of its deck cells goes
  the matching `WATER_PILES` cell. The pile cells are water: solid, and they count as water
  for the pieces around them. They exist for a west bank, open water and an east bank only,
  so the river must run straight for the row below the bridge, with no corner and no inner
  corner there. A pile cell appears nowhere else. A north-to-south bridge needs none: its
  piles are drawn beside its deck.
- **Bridges count as water for the water around them.** Choose the pieces of the
  neighboring water cells as if the bridge cells were water, so no bank is drawn against
  the deck.
- **Bridges count as road for the roads at their ends.** A road cell meets each end.
- Water blocks movement, so a bridge is the only way across. Every river that divides the
  walkable ground needs at least one.

A bridge over a river three cells wide, as runtime IDs, with the road on both sides:

```text
06 28 29 2A 06
66 60 61 62 66
06 9A 9B 9C 06
06 28 29 2A 06
```

## Rocks

Rocks and boulders stand on grass. Use them as scenery beside roads and water, as landmarks
on open ground, and to fill a short gap in a barrier, such as a rockfall in a pass.

A rock is drawn as a solid seen from above and in front: an outline, a ridge line between
its top and its front, and a second line inside the rim on its right and lower side, away
from the light. The outline is lumpy, never straight: it is the union of a few overlapping
rounded lumps. A few short strokes that run down to the left mark the front. The large
boulders reach the edges of their cells, so a few of them together read as one mass of rock.

| Hex | Symbol | Passable | Meaning |
| --- | --- | --- | --- |
| `0x34` | `ROCK_SMALL` | partly | Small rock. Solid on the bottom half. |
| `0x0C` | `ROCK_FLAT` | partly | Low flat rock. Solid on the bottom half. |
| `0x35` | `ROCKS` | no | Two rocks. |
| `0x36` | `BOULDER` | no | Round boulder. |
| `0x37` | `BOULDER_CRACKED` | no | Split boulder. |
| `0x0D` | `BOULDER_TALL` | no | Tall pointed boulder. |
| `0x0E` | `ROCK_PILE` | no | Pile of rocks. |
| `0x6E`, `0x6F`, `0x7E`, `0x7F` | `BOULDER_BIG_TOP_LEFT`, `BOULDER_BIG_TOP_RIGHT`, `BOULDER_BIG_BOTTOM_LEFT`, `BOULDER_BIG_BOTTOM_RIGHT` | no | A large boulder, 2x2 cells. |

- Rocks need no neighbors and may touch each other and anything else.
- The large boulder must be complete: all four of its cells.
- Mix several kinds. A field of one rock repeats visibly.
- `ROCK_SMALL` and `ROCK_FLAT` block only their bottom half, or less. Do not rely on them
  alone to close a gap. Every other rock blocks its whole cell.

## Raised areas

A raised area is a plateau seen from the front and slightly above. Its floor is ordinary
grass. Its outline is drawn on the outermost raised cells: a thin wavering rim along the
back and the sides, and a wall one tile tall along the front. Walls face south only. The
pieces are `0x48` to `0x4C`, `0x58`, `0x5A`, `0x68` to `0x6B` and `0x78` to `0x7A`. Outer
corners are rounded, and the ground outside each rim is drawn as bare grass. Put grass
cells next to the outline, on the lower ground and on the floor.

**Every raised cell must be part of a 2x2 block of raised cells.** Every shape that follows
this rule has a piece for each of its cells. The edge of the map counts as raised.

Decide which cells are raised. Then choose the piece for each raised cell:

1. **Walls.** A raised cell with lower ground directly below it is a wall. It takes
   `CLIFF_WALL` (`0x69`). It takes `CLIFF_WALL_LEFT` (`0x68`) when lower ground is also on
   its left, and `CLIFF_WALL_RIGHT` (`0x6A`) when lower ground is also on its right. In a
   run of walls, paint about one `CLIFF_WALL` in three as `CLIFF_WALL_ALT` (`0x6B`).
2. **Floor.** Every other raised cell is floor. Work out its rims:
   - Top rim: the cell above is lower ground.
   - Left rim: the cell on the left is lower ground or a wall.
   - Right rim: the cell on the right is lower ground or a wall.
   - Top-left notch: the cell has no top rim and no left rim, and the cell diagonally
     above it on the left is lower ground. The top-right notch mirrors it.

| Rims | Piece | Symbol | Walkable part |
| --- | --- | --- | --- |
| none | any grass cell | | all |
| top | `0x49` | `CLIFF_TOP` | bottom half |
| top, left | `0x48` | `CLIFF_TOP_LEFT` | bottom-right quadrant |
| top, right | `0x4A` | `CLIFF_TOP_RIGHT` | bottom-left quadrant |
| left | `0x58` | `CLIFF_LEFT` | right half |
| right | `0x5A` | `CLIFF_RIGHT` | left half |
| top-left notch | `0x4B` | `CLIFF_INNER_TOP_LEFT` | all but the top-left quadrant |
| top-right notch | `0x4C` | `CLIFF_INNER_TOP_RIGHT` | all but the top-right quadrant |

There are no pieces for a raised area that narrows to a diagonal neck, where a floor cell would
need rims on both sides, or a rim and the opposite notch. Widen the area there.

Two layouts, as runtime IDs. The first is a 5x4 area with a ramp. The second is an L-shaped
area, where `4C` is the top-right notch.

```text
48 49 49 49 4A      48 4A
58 59 08 0A 5A      58 4C 49 4A
58 09 59 08 5A      68 69 6B 6A
68 69 78 6B 6A
```

Rules for raised areas:

- **Walls are solid, and rims block their own half of the cell.** The player on the floor
  stops half a tile short of a rim. NPCs treat every wall and rim piece as solid.
- **A ramp gives access.** `CLIFF_RAMP` (`0x78`) is fully walkable. It replaces a
  `CLIFF_WALL` or `CLIFF_WALL_ALT`, never `CLIFF_WALL_LEFT` or `CLIFF_WALL_RIGHT`. The
  cells on both of its sides stay raised. The cell above it is fully walkable floor, and
  the cell below it is walkable lower ground. Ramps exist on the south side only.
- **An area with no ramp is scenery.** Use it to close ground off without a wall of
  trees. The content test accepts unreachable floor only behind an unbroken outline of
  cliff pieces and map edges. A tree, a building or any other tile in place of an outline
  piece breaks the seal, and the test fails.
- **Borders.** Because the map edge counts as raised, one line of pieces closes a map
  edge: `CLIFF_WALL` along the top row, `CLIFF_TOP` along the bottom row, `CLIFF_RIGHT`
  down the left column and `CLIFF_LEFT` down the right column.
- **Terraces.** A raised area can stand on the floor of another. Treat the inner area the
  same way, and keep at least one floor cell between the two outlines.
- Use sparse grass for most of the floor. `GRASS_59` sits in the center of the cliff block
  for this purpose, but any grass cell works.

## Ruins and marks

The ruins are broken carved stone: a fluted pillar, its stump, a stretch of broken wall and a
fallen block with a carving. Scatter them in a ragged ring or cluster, never in a straight row,
with grass between them.

The scorched mark is a miniature of the ritual circle burned into the ground, 2x2 cells with
embers that glint at a different point in each phase. It is a
[ground decoration](#ground-decorations): paint grass, and put a point on each of the four cells.
Use the handlers `decor_scorch_north_west`, `_north_east`, `_south_west` and `_south_east` for a
mark that is always there, as at the ruin, and `mine_mark_*` for one that the story makes appear.

## Ground decorations

A walkable decoration that appears in only a place or two takes no atlas cell. It is an overlay
frame (`overlay16.png`, [overlay art](#overlay-art)) laid over ordinary ground by a map point on
its cell, with a handler in `src/logic/ground_decor.h`. The frames are opaque and cover their
cells whole. A handler whose name starts with `decor_` lays its frame always, and the map previews
show it; its name after `decor_` is the frame's name. A decoration lies on open ground and plays as
that ground does, one to a cell. Cutscene scenes do not draw the overlay.

The old camp uses `decor_camp_footprints` and `decor_camp_bootprints` in order heading south
to `STUMP_HORSE`. Both marks can be examined with A from a neighboring cell. At the quarry,
`decor_wheel_rut` leads from the crooked cart toward the hoist.

Only walkable art goes here. Anything with collision stays a tile.

## The quarry

The abandoned quarry is built from ordinary terrain and a small set of props. Its faces, terraces
and recesses are the normal [raised areas](#raised-areas): there are no quarry cliff pieces, because
the atlas has little room left. Step the faces back into recesses, stand a terrace in front with
a `CLIFF_RAMP`, and leave heights without a ramp as scenery.

- **Floor.** Mix `STONE_FLOOR_A` and `STONE_FLOOR_B` with sparse grass, a little over half stone,
  so that weeds show through.
- **Overgrown paths** are `PATH_BROKEN`, one cell wide, with a grass or flower cell here and there
  and never two in a row. It needs no neighbor pieces and it is not a road: it takes no road
  piece beside it, and the road ends where the broken paving begins. The world map draws it as a
  dashed line.
- **Track** lies flat and is walkable. Each piece has arms, and every arm must meet an arm in the
  next cell, as fences do. The straight runs are tiles; the ends and the turn are
  [ground decorations](#ground-decorations) over quarry floor:

  | Piece | Arms |
  | --- | --- |
  | `RAIL_HORIZONTAL` | east, west |
  | `RAIL_VERTICAL` | north, south |
  | `decor_rail_east_north` | east, north |
  | `decor_rail_end_west`, `decor_rail_end_east` | east; west. The torn west and east ends of a line |
  | `decor_rail_end_north`, `decor_rail_end_south` | south; north. The torn north and south ends of a line |
  | `MINECART`, `MINECART_LOADED`, `MINECART_CROOKED` | east, west. A cart standing on the track |

  Only one corner exists. Draw another, from the same rails, when a map needs it.
- **Carts** block their cell without its top corners. `MINECART_TIPPED` lies off the track.
- **The store** by the working face is a small flat-roofed building of the
  [shared pieces](#composing-buildings). It is scenery and has no interior.
- **The hoist** is `HOIST_TOP` over `HOIST_BASE`. Its post stands on the left of its cells.
- **Room for a puzzle.** The `QuarryWorkYard` rectangle is one whole 8x4 chunk of walkable floor,
  with a line of track running into it. Keep it free of solid tiles.

## Landmarks

- **The great oak** is `TREE_OAK_TOP_LEFT`, `TREE_OAK_TOP_RIGHT` over `TREE_OAK_BOTTOM_LEFT`,
  `TREE_OAK_BOTTOM_RIGHT`, in a clearing of its own. It takes no tree seams, and its masks are
  those of a tree clump.
- **A fallen trunk** is `LOG_LEFT` and `LOG_RIGHT` side by side. It, `STUMP`, and `STUMP_HORSE` block the bottom
  half of their cells.

## The showman's pieces

Drawn for The Vanishing Act (`docs/game_logic.md` §2.29 and §7.21).

- **A trade board** is a region with the handler `rose_board`, whose layout is in
  `src/logic/trade_board.cpp`. A test compares the two. Paint plain ground where a scarecrow starts:
  the game draws the scarecrows. A hat post and its scarecrow have the same letter.
- **The shoals** are the ends of the shallows that carry a scarecrow across a current. Both are
  solid, like the water around them.
- **The showman's dungeons** are entered by a hatch or a door, never by a cabinet, because inside them
  the traveler does not fit through one. Paint `CELLAR_HATCH` or `ROSE_DOOR`. The game shows
  `HOLE_LADDER` or `CLIFF_CAVE` in its place when the way is open.

## The burglar's pieces

Drawn for The Backward Burglar (`docs/game_logic.md` §2.31).

- **Doors with a wren.** Paint `WREN_DOOR` (`0x4D`) in a cliff or a bank, and `WREN_HATCH` (`0xC7`) on open
  ground. The game shows `WREN_DOOR_OPEN` (`0xB7`) or `WREN_HATCH_OPEN` (`0xCD`) once the lock behind it has
  been walked through.
- **The mill** is `MILLSTONE` (`0xCF`) and `MILL_WHEEL` (`0xD0`), beside the river.
- **In town**, `SHEAF_SACK` (`0xD2`) is Osbert's free grain, and `BARREL` (`0xD3`) hides the watch.
  `HANDCART` (`0xD1`) shows only while Bess's cart stands on the west road. Paint road there.

## The abbey

The abbey's pieces are drawn for the outdoor map, and the fountain, the beehive, the vegetable bed
and the gravestone suit any settlement.

- **The fountain** is `FOUNTAIN_TOP_LEFT` and `FOUNTAIN_TOP_RIGHT` over `FOUNTAIN_BOTTOM_LEFT` and
  `FOUNTAIN_BOTTOM_RIGHT`. Its jet rises and falls and the bowl ripples. The upper cells block
  their bottom halves, so the player can pass behind the jet. A ring of road around it makes a
  court.
- **`VEGETABLE_BED`** tiles side by side into a row of any length, with sparse grass between rows
  for the gardener. Its leaves sway.
- **`BEEHIVE`** is a straw hive with bees circling it. Stand a few apart among flowers.
- **`GRAVESTONE`** carries the abbey's ring. Scatter stones at uneven spacing, never in a row.
- **`BELFRY`** is a one-wide upper wall with a swinging bell. Stack a tower as `ROOF_FINIAL`,
  `0xA3`, `0xB3`, `BELFRY` and then `0xC3` down to the ground.
- **`ROSE_WINDOW`** is a round window with a turning glint, for the middle of a gable's face.
- **`ROOF_FINIAL`** replaces a `0x81` peak with the abbey's ring-cross, and has its collision.

## Entrances

Three cells mark a way in or down. All three are fully walkable.

| Piece | Symbol | Meaning |
| --- | --- | --- |
| `0x79` | `CLIFF_CAVE` | Cave mouth in a cliff wall. |
| `0x7A` | `CLIFF_MINE` | Timber-framed mine or dungeon doorway in a cliff wall, with rails. |
| `0x0B` | `HOLE_LADDER` | Hole in the ground with the top of a ladder. |

- `CLIFF_CAVE` and `CLIFF_MINE` follow the ramp's placement rule. Each replaces a
  `CLIFF_WALL` or `CLIFF_WALL_ALT`, with raised cells on both sides and walkable lower
  ground below. They exist on the south side only.
- `HOLE_LADDER` goes on open ground, with at least one walkable cell beside it.
- Entering is content code. Put a point with the handler `take_passage` on the cell and on
  the doorway inside, and add the pair to `AreaPassages` in the header of the environment that
  it leads into. The handler calls
  `player_is_walking_onto<POS>()` and then `teleport_player<TARGET>()`. No tile sets `portal`.
  A marker that is missing from the tables fails to compile.
- [AUTHORING_CAVE.md](AUTHORING_CAVE.md#exits) describes both ends of a passage.
- **A hidden entrance** takes a handler of its own that takes the passage once a world flag is
  set, as `lights_out_cave_entrance` does. Hide the hole in either way: paint it under a static
  object, such as the lights-out cave's boulder, whose transparent corners let a little of the rim
  show as a clue, or paint the ground that covers it and let the handler's tile pass show
  `HOLE_LADDER` while the flag is set.
- **Give every entrance a handler that teleports.** The cells have no collision. A cave
  or mine with no handler acts as a ramp, and the player walks through it onto the floor
  above. A hole with no handler is walked over like grass. NPCs can also step onto an
  entrance, so keep routes and roaming areas away from them.
- A trip back out lands on a walkable cell next to the entrance, not on the entrance, so
  the handler does not fire again. For a cave or mine, that is the cell below it.

## Fences

Fences are drawn on grass in ten pieces. Posts are outlined and about half a tile tall,
with two posts per tile in each direction. A horizontal run stands on the bottom half of
its cell, and that half is solid. A vertical run stands on the left half of its cell, and
that half is solid. In a vertical run each post overlaps the post behind it.

| Piece | Symbol | Arms | Solid part |
| --- | --- | --- | --- |
| `0x88` | `FENCE_HORIZONTAL` | west, east | bottom half |
| `0x89` | `FENCE_VERTICAL` | north, south | left half |
| `0x8A` | `FENCE_END_WEST` | east | bottom half |
| `0x8B` | `FENCE_END_EAST` | west | bottom half |
| `0x8C` | `FENCE_END_NORTH` | south | bottom-left quadrant |
| `0x8D` | `FENCE_END_SOUTH` | north | left half |
| `0x98` | `FENCE_TOP_LEFT` | east, south | bottom half |
| `0x99` | `FENCE_TOP_RIGHT` | west, south | bottom-left quadrant |
| `0xA8` | `FENCE_BOTTOM_LEFT` | north, east | left half and bottom half |
| `0xA9` | `FENCE_BOTTOM_RIGHT` | north, west | left half |

Rules for fences:

- **Arms match.** An east arm needs a west arm in the cell to its east, and a south arm
  needs a north arm in the cell below. An arm that points at a cell with no matching arm
  shows as a cut rail or a cut post.
- **Runs end in an end piece.** A horizontal run goes `FENCE_END_WEST`, `FENCE_HORIZONTAL`
  cells, `FENCE_END_EAST`. A vertical run goes `FENCE_END_NORTH`, `FENCE_VERTICAL` cells,
  `FENCE_END_SOUTH`. The west end post starts two pixels from the left edge, aligned with
  the posts of a horizontal run. The bottom half is solid across the full tile width.
- **Corners turn a run.** The four corner pieces are named for their place in a
  rectangular pen. There are no pieces for three-way or four-way junctions.
- **Fences are half a cell deep.** The top half of a horizontal piece and the right half
  of a vertical piece are walkable grass. The right-hand column of a pen holds its fence on
  the left half, so the right half of those cells lies outside the pen. The player's head
  overlaps a horizontal fence from behind, as it should in this view.
- **A fence must close something that nothing else closes.** Do not run one beside a cliff,
  water, forest, rocks or a wall. No fence runs more than two cells with a solid cell along one
  side. The exception is a vertical run west of a barrier: it stands on the left of its cells, so
  ground shows between them. The content test rejects the rest.
- **The north end starts half a tile down.** The top half of `FENCE_END_NORTH` is walkable.
  Where this end closes a path, check that the adjoining barrier covers the gap.
- **A locked area is listed.** Ground that a fence closes off until later takes a region for the
  area and one for the fence, so that the content test can check both the shut and the opened
  state.
- **Leave a gap.** A fence has no gate piece. End the run on both sides of the opening.
  A pen with fully walkable cells inside needs an opening, because the content test
  requires those cells to be reachable from the spawn, unless the pen is a listed locked area.

A 5x4 pen with an opening in its bottom side, as runtime IDs. `06` stands for any grass cell.

```text
98 88 88 88 99
89 06 06 06 89
89 06 06 06 89
A8 8B 06 8A A9
```

## Buildings

Every building, whether a house, the watchtower or the quarry's store, is composed from one set of
pieces: a base of walls, with roofs, upper walls or a parapet above it. Base wall sections can join
at the same or different y-levels, and one building can mix roof types.

### Composing buildings

| Part | Pieces | Use |
| --- | --- | --- |
| Base ends and middle | `0xc0`, `0xc1`, `0xc2` | The walls of every building, two or more wide. `0xc3` is one wide |
| Windows | `0x94`, `WALL_SLIT` (`0xbc`) | Window bays on either story |
| Doors | `0x84`, `0x85`, `DOOR_ARCHED` (`0xcc`) | An interior base wall with a door |
| Upper wall | `0xc0`, `0xc1`, `0xc2`, `WALL_SLIT` (`0xbc`) | Stacked on a base for a taller building; each row keeps its lit foot as a floor line |
| Crown | `PARAPET_LEFT`, `PARAPET`, `PARAPET_RIGHT` (`0xab` to `0xad`) | Battlements along the front of any flat deck two or more tiles wide |
| Roofs | slanted, flat and one-wide | Described below |

The watchtower uses the same slab deck and wall ends as the houses. Its dark roof surface
sits between a low rear rim and raised battlements along the front. The upper story has a
slit window, and the ground story has an arched door. The inn uses the same arched door
and battlement ends under its sloping roof wings.

Open [the building stamp palette](../tilesets/building_stamps.tmx) in Tiled and right-drag
over a roof, facade or whole building with the Stamp Brush. The upper row runs from a
one-wide wing to a six-wide flat-topped roof. The lower row includes the watchtower, a
flat-roofed house, a garrison hall and a keep with two towers.

The diagrams use hexadecimal runtime IDs, with the far side at the top. The five-wide
garrison adds a row of deck and uses ordinary house windows. For a longer curtain wall,
repeat the middle bay of each row. Place taller towers at its ends by stacking more wall
rows under their decks. A door uses the usual `enter_house` point and `HOUSE_LINKS` entry.

```text
Watchtower    Garrison
A4 A5 A6      A4 A5 A5 A5 A6     rear rim and roof surface
AB AC AD      B4 B5 B5 B5 B6     optional deck depth on the garrison
C0 BC C2      AB AC AC AC AD     garrison battlements
C0 CC C2      C0 94 CC 94 C2     garrison facade
```

To redraw the shared rear rim, battlements and interior slope pieces, run
`python tools/draw_building_tiles.py` in the RPG directory, then export as usual. The
script updates those atlas cells in place. Tiled stamps and maps reference the finished cells.

### Base walls

- A wall faces the viewer, so it is dark inside its outline, with a few bricks marked. It
  stands on a plinth whose top is a lit line. The west corner post is lit, and the east one
  is hollow, because it is in shade. Windows have a lit sill, and a door has a lit lintel and
  a lit step.
- Base walls are two or more wide: `0xc0` is the left end, `0xc1` is interior, and `0xc2` is
  the right end. Windows (`0x94`) and doors take interior places.
- A one-wide base wall is `0xc3`. Attach it to another building as a side extension, at
  the same or a different y-level from the wall it joins.
- A door wall needs a side piece at each end. Each building has exactly one door. The tile in
  front of the door is the only road tile that touches the base wall (see
  [Layout principles](#layout-principles)).

### Slanted roofs

A pitched roof shows its gable above the front wall.
A ridge runs from the back peak down to the gable's peak, with a slope on each side of it,
and the wall shows below the gable's two rakes.

A slanted roof is drawn as the trees and rocks are: dark inside white outlines, never filled
white. Both slopes carry shingles: short slanted strokes, single or in pairs, at irregular
places with a gap around each. A stroke leans the way its slope runs, so the west slope's
lean up to the right and the east slope's lean up to the left. The east slope is in shade:
a second line runs inside its east rim and its back edge.

- **A rake is two pixels thick, thickened toward the wall.** Its inner line ends on the
  corner pixel of the wall cell below it, `0xb1` or `0x80`, so the gable's front edge runs
  unbroken from cell to cell.
- **The east slope's second line is unbroken.** It runs two pixels inside the back edge,
  from `0x81` across the top-right corner of the cell below the peak (`0x91` or `0xa1`),
  through `0x92`, and down the inside of the east rim.
- **A chimney's foot follows the slope.** On the east slope its east side meets the tiles
  lower than its west side, on a line that runs parallel to the rake. On a flat roof its foot
  is level.

Build the back diagonal with `90` and `92`. Build the front diagonal (the rake)
with `95` and `96`, finishing the lower ends with `B0` and `B2`. Between the two
diagonals, `82` and `83` carry the shingles across each slope. Use `A0` and `A2`
at the outside edges. Fill the gable face below with `B1`, or `80` for a window.

```text
Narrow    Three wide    Five wide         Six wide with a flat top
81        -- 81 --      -- -- 81 -- --    90 A4 A5 A5 A6 92
A3        90 A1 92      -- 90 91 92 --    A0 B4 4E B5 B6 A2
B3        B0 B1 B2      90 82 A1 83 92    A0 AB C5 C5 AD A2
C3        C0 84 C2      A0 95 B1 96 A2    B0 B1 80 B1 B1 B2
                        B0 B1 80 B1 B2    C0 94 CC 94 94 C2
                        C0 94 85 94 C2
```

- **For a two-wide wing**, pair `90 92` at the back, `A0 A2` down the depth and `B0 B2`
  at the front. The pitches meet on a tile boundary. Wider even spans use the same join
  with `95 96` at the front peak and the eaves farther out.
- **Widen a peaked roof** by stepping both diagonals one more tile outward and down on
  each side. Fill the space between them with shingles. The peak `81` and the ridge-to-gable
  junction `A1` stay centered over the roof. The door can occupy any interior wall bay.
- **Deepen a roof** by moving the whole front gable toward the viewer. Repeat the exposed
  side edges, shingle fields and ridge (`91`) down the gap. On a one-wide wing, repeat `A3`.
- **Flatten the top** by placing a rectangular slab deck between the pitches. The upper tips
  of the rear diagonals meet its two back corners. The upper tips of the front rakes meet
  its two front corners one row down and one tile outward. Repeat center bays across the
  deck to widen it independently of the pitches. The inn combines a flat-deck chimney,
  plain coping and two battlement ends this way.

### Flat roofs

Flat roofs sit above base walls that are two or more tiles wide. They use the 3x3 convex
set from `0xa4` to `0xc6`:

- Corners: `0xa4` top-left, `0xa6` top-right, `0xc4` bottom-left, and `0xc6` bottom-right.
- Edges: `0xa5` top, `0xb4` left, `0xb6` right, and `0xc5` bottom.
- Center: `0xb5`, which has no outline.

For a fortified edge, use `AB`, `AC` or `AD` in place of `C4`, `C5` or `C6`, respectively.
Each raised block joins the plain cornice at the same height, so one roof can mix both.

The outline sits on the outside of the roof, so choose each tile by the sides that face
outside the roof, as for roads.

A flat roof is dark inside a white outline, and its covering is small slabs of several
sizes: squares, short bars and single pixels, set at irregular places with a gap around each.
Keep the placing natural. A perfect pattern reads as a grid, not as a roof, and a white fill
is too heavy. Its east edge and its front edge take a second line inside the rim, because
they face away from the light.

### One-wide roofs

A one-wide base wall, `0xc3`, takes `0xb3` directly above it, `0xa3` above `0xb3`, and
`0x81` above `0xa3` as the top and back edge.

### Solidity

Walls, doors and roofs are solid, except the shaped top-edge pieces `0x81`, `0x90` and
`0x92`. See [What solidity means](#what-solidity-means).

### Doors and interiors

The player enters a house by standing in front of its door, facing it, and pressing A. Village
houses share `village_interiors.tmx`. The barn and watchtower have their own maps.
Walking onto the room's exit returns
the player to the cell in front of the door. See
[AUTHORING_INTERIOR.md](AUTHORING_INTERIOR.md#the-house-map).

- Put a point named `<House>Door` on the door tile, with the handler `enter_house`.
- Put a point named `<House>Exit` on the room's exit cell in its map, with the
  handler `leave_house`.
- Add the door and exit to `HOUSE_LINKS` in `src/logic/area_village.h`. If the house shares an
  area, draw a rectangle named `<House>Rooms` over its floor and include `<House>RoomsRegion`
  in the link. If it has its own area, declare `handler_impl::AREA_EXIT<AREA>` with the inside exit.
  A door or exit missing from `HOUSE_LINKS` fails to compile.
- The cell below the door is where the player returns. Keep it fully walkable.

## Animation

The world moves in three ways. None of them keeps any state: each is computed from the game
tick and a world position, so the animation needs no RAM and is not saved.

### Animated tiles

Every tile can animate through a cycle of four phases, 160 ms each. Phase 0 is the atlas cell.
The other phases are drawn in **layer atlases** beside the atlas, so animation frames take no
atlas cells:

- `assets/images/tiles16_phase1.png`, `tiles16_phase2.png` and `tiles16_phase3.png` have the
  layout of `tiles16.png`. Draw the tile's art for that phase in the tile's own cell.
- A layer cell is fully transparent or fully opaque monochrome. A transparent cell repeats
  the atlas cell in that phase. A tile with two frames draws phases 2 and 3 only, so it shows
  each frame for 320 ms.
- The generator emits a whole sprite sheet per phase, and the game draws a phase by selecting
  its sheet. An animated tile therefore costs nothing per tile at run time, and any number of
  tiles can animate. A phase with no art at all shares an earlier sheet.
- An animated tile keeps one collision mask and one symbol. Animation never changes how a
  tile plays.

Animated tiles so far: all 24 water cells and the three pile cells (the ripples move and the
water laps at the shore and the piles), `FLOWERS_26` and
`FLOWERS_27` (the blossoms sway), the two chimneys (smoke), `TORCH_POST`, `CAMPFIRE`, `FLAG`,
`REEDS`, `SCARECROW`, and the abbey's `BELFRY`, `ROSE_WINDOW`, `FOUNTAIN_*`, `BEEHIVE` and
`VEGETABLE_BED`.

| Hex | Symbol | Passable | Meaning |
| --- | --- | --- | --- |
| `0x4E` | `ROOF_FLAT_CHIMNEY` | no | Flat roof center with a smoking chimney. It replaces a `0xb5`. |
| `0x4F` | `ROOF_SLOPE_CHIMNEY` | partly | Slanted roof top-right edge with a smoking chimney. It replaces a `0x92` and has its collision. |
| `0x7B` | `SCARECROW` | partly | Scarecrow with fluttering sleeves. For pens and fields. Blocks the diamond. |
| `0x86` | `TORCH_POST` | partly | Burning torch on a post. It stands on the left of its cell, and only the left half blocks. Put it on grass beside a road or a door path, never on the path. |
| `0x87` | `CAMPFIRE` | partly | Burning campfire. Blocks the diamond. |
| `0x8E` | `REEDS` | yes | Reeds on the bank, swaying. Put it on a land cell that touches water. |
| `0x8F` | `FLAG` | partly | Flag on a pole, waving. The pole stands on the left of its cell, and only the left half blocks. |

Give a house one chimney at most. `REEDS` is walkable but not grass, so no gust bends it and no
rabbit sits in it. The same is true of the quarry's floor, paving and track.

### Overlay art

The overlay is a transparent layer that content places over the terrain and under the actors, such
as the laser vault's beam and the crystal cave's shockwaves
([chunk world](../../docs/chunk_world.md#overlay)). Its frames are
16x16 plus-mask frames in `assets/images/overlay16.png`, in rows of eight, in the order that
`OVERLAY_FRAME` in `src/overlay.h` names them. `overlay16_phase1.png` to `_phase3.png` animate
them in the same four phases as tiles, 160 ms each.

- Pixels are opaque black, opaque white or fully transparent. Ring white strokes in black, so
  they read over any floor.
- A frame that joins its neighbors must meet their edges in every phase. The beam pieces keep
  their two-pixel core on the middle rows at the cell's edges and center, and let it jog one pixel
  between them.
- A frame that replaces a tile's look, such as a turned mirror, covers its whole cell opaquely.
  The vault's turned mirrors are the dungeon atlas cells themselves, and the content test checks
  that.
- The same stipple rule applies as to tiles.

### Wind

A gust is a diagonal line of bent grass that rolls across the map toward the south-east.
`assets/images/tiles16_wind.png` holds the bent frame of each grass and flowers cell, in the
atlas layout. Exactly the tiles of the ambient classes `grass` and `flowers` have a wind
frame; the generator rejects anything else.

### Ambient creatures and effects

Each 8x4 chunk picks one of its tiles every 2.56 seconds. The tile's **ambient class**, the
optional `ambient` string property in `world.tsx`, decides what may appear there:

| Class | Tiles | What appears |
| --- | --- | --- |
| `grass` | the eight grass cells | A butterfly, or a rabbit that sits up and looks around |
| `flowers` | `FLOWERS_26`, `FLOWERS_27` | A butterfly or a bee |
| `water` | all water cells | A jumping fish, a ripple ring or a glint |
| `tree` | the round-tree pieces, `TREE` and the great oak | A falling leaf, or a bird that leaves the crown and returns |
| `perch` | `SIGN`, the solid rocks and boulders | A bird that flies down, perches, pecks and leaves |
| `road` | the 21 road cells | A dry leaf skipping along on the wind |
| `steam` | the chimneys and `CAMPFIRE` | A puff of smoke rising |

Birds also cross the sky above any map whose tileset sets the tileset property `sky`.

The interior tilesets have classes of their own. `floor` is the house's. `cave`, `crypt`,
`drip`, `pool`, `crystal` and `ember` belong to caves and dungeons: bats, wisps, falling
drops, glints and sparks. [AUTHORING_CAVE.md](AUTHORING_CAVE.md#animation) and
[AUTHORING_DUNGEON.md](AUTHORING_DUNGEON.md#animation) list them.

- The sprites are the 16x16 frames of `assets/images/ambient16.png`, in rows of eight.
  `src/ambient.h` names the frames and holds every motion and chance.
- A new tile takes a class when one of these effects suits it. A `perch` tile is solid and
  has its top within three pixels of the top of its cell, because the bird stands there.
  `tree`, `perch` and `water` tiles are never walkable, so no actor stands under an effect
  that belongs on top of the tile.
- Keep maps varied. A screen of one tile class shows one kind of effect.

## Atlas layout

Descriptions of unnamed regions are approximate and come from visual inspection.
Check a cell before you rely on it. A cell with no entry here is solid by default.

- `0x01` to `0x04`, `0x10` to `0x14`, `0x21`, `0x23` and `0x24`: round trees and their
  pieces. Solid, except where a shape in [What solidity means](#what-solidity-means)
  opens part of the cell. The named cells are in the table. `0x15` and `0x22` are
  blank black cells, and solid.
- `0x08` to `0x0A`: sparse grass, walkable. `0x0B`: the hole with a ladder, walkable. See
  [Entrances](#entrances).
- `0x0C` to `0x0E`: rocks. See [Rocks](#rocks). `0x0F`: a blank black cell. Solid.
- `0x5D`, `0x5E`, `0x63`, `0x6C`, `0x6D`, `0x73`, `0x7C` and `0x7D`: the stump, the fallen trunk and the
  great oak. See [Landmarks](#landmarks).
- `0x9D` to `0x9F`, `0xAE`, `0xAF`, `0xBA`, `0xBF`, `0xCA`, `0xCB`, `0xCE`, `0xDB` to `0xDE`: the quarry.
  See [The quarry](#the-quarry).
- `0x93`, `0x97`, `0xA7`, `0xB8`, `0xB9`, `0xBB`, `0xBD`, `0xBE`, `0xC8` and `0xC9`: the abbey.
  See [The abbey](#the-abbey).
- `0x4D`, `0xB7`, `0xC7`, `0xCD`, `0xCF` and `0xD0` to `0xD3`: the burglar's pieces.
  See [The burglar's pieces](#the-burglars-pieces).
- **Free cells**, blank and solid: `0x00`, `0x0F`, `0x40`, `0xD4` to `0xD6` and `0xDF` to `0xFE`. Draw new art there, after checking that no
  existing terrain or [ground decoration](#ground-decorations) serves.
- `0x18` to `0x1F`, `0x28` to `0x2F` and `0x38` to `0x3F`: water. Solid. See [Water](#water).
- `0x15`, `0x22`, `0x25`, `0x30`, `0x5B`, `0x5C`, `0x5F`, `0x70`, `0x72` and `0xAA`: the showman's pieces.
  See [The showman's pieces](#the-showmans-pieces).
- `0x34` to `0x37`: rocks and boulders. See [Rocks](#rocks).
- `0x50` to `0x53`: the extra road pieces for paved squares. Walkable.
- `0x44` to `0x47`, `0x54` to `0x57`, `0x64` to `0x67` and `0x74` to `0x77`: the sixteen
  road pieces. Walkable. See [Roads](#roads).
- `0x60` to `0x62` and `0x71`: bridges. Walkable. See [Bridges](#bridges).
- `0x6E`, `0x6F`, `0x7E` and `0x7F`: the large boulder.
- `0x48` to `0x4C`, `0x58` to `0x5A`, `0x68` to `0x6B` and `0x78` to `0x7A`: raised areas
  and their entrances. `0x59` is sparse grass. See [Raised areas](#raised-areas).
- `0x4E`, `0x4F`, `0x7B`, `0x86`, `0x87`, `0x8E` and `0x8F`: the animated scenery tiles. See
  [Animation](#animation).
- `0x80` to `0x85`: building fronts, doors and windows. Solid, except `0x81`, which is a
  triangle. `0x80` is a decorative gable alternative. See the shapes list
  and [Buildings](#buildings).
- `0x88` to `0x8D`, `0x98`, `0x99`, `0xA8` and `0xA9`: fences. See [Fences](#fences).
- `0x9A` to `0x9C`: the piles under an east-to-west bridge. Solid. See [Bridges](#bridges).
- `0x90` to `0x92` and `0x94`: roof edges and the window wall. Solid, except the ramps `0x90`
  and `0x92`. See [Buildings](#buildings).
- `0xA0` to `0xA6`, `0xB0` to `0xB6` and `0xC0` to `0xC6`: roofs and base walls. Solid. Roofs and base walls: see [Buildings](#buildings).

## What solidity means

- **Every tile has a 16-bit collision mask**, set as the `collision` property in
  `world.tsx` (0 to 65535). `0` is passable. `65535` is fully solid. NPCs, navigation and
  cache checks treat any nonzero mask as entirely solid.
- **The player tests the mask pixel by pixel.** The foot box is the 8x8 area at pixel
  offset `(4, 8)` inside each 16x16 cell, so the bottom half of the cell decides most
  blocks. A foot pixel is blocked when its tile's mask marks that pixel solid.
- **The mask is sixteen triangles.** Split the tile into four 8x8 quadrants, in the order
  top-left, top-right, bottom-left and bottom-right. Each quadrant has four triangles that
  share its center and two adjacent corners. Each quadrant takes one nibble of the mask,
  and its bits run north, east, south, west:

  | Bits | Quadrant | Bits | Quadrant |
  | --- | --- | --- | --- |
  | 0 to 3 | top-left | 8 to 11 | bottom-left |
  | 4 to 7 | top-right | 12 to 15 | bottom-right |

  `0x00FF` is the top half. `0xF000` is the bottom-right quadrant. `0xF600` is a 45-degree
  corner solid below the diagonal that runs from the bottom-left to the top-right corner.
- **Shapes assigned so far.** Each mask is written in decimal in `world.tsx`, and the hex
  values here show the quadrant bits.
  - `0x01` and `0x0C`: solid on the bottom half (`0xFF00`).
  - `0x03`: top-left quadrant open (`0xFFF0`).
  - `0x04`: top-right quadrant open (`0xFF0F`).
  - `0x13`: bottom-left quadrant open (`0xF0FF`).
  - `0x14`: bottom-right quadrant open (`0x0FFF`).
  - `0x10`: solid on the right half (`0xF0F0`).
  - `0x12`: solid on the left half (`0x0F0F`).
  - `0x20`: solid except a house roof at the top, with 45-degree slopes from the peak at
    top center to both top corners (`0xFFC6`).
  - `0x21`: solid on the top half (`0x00FF`).
  - `0x81`: solid triangle with vertices at the two bottom corners and the center (`0xC600`).
  - `0x90`: ramp, solid below the diagonal from bottom-left to top-right (`0xF660`).
  - `0x92`: ramp, solid below the diagonal from top-left to bottom-right (`0xCF0C`).
  - `0x49`: solid on the top half (`0x00FF`).
  - `0x88`, `0x8A`, `0x8B` and `0x98`: solid on the bottom half (`0xFF00`).
  - `0x58`, `0x89`, `0x8D` and `0xA9`: solid on the left half (`0x0F0F`).
  - `0x8C` and `0x99`: solid on the bottom-left quadrant (`0x0F00`).
  - `0xA8`: top-right quadrant open (`0xFF0F`).
  - `0x5A`: solid on the right half (`0xF0F0`).
  - `0x48`: bottom-right quadrant open (`0x0FFF`).
  - `0x4A`: bottom-left quadrant open (`0xF0FF`).
  - `0x4B`: solid on the top-left quadrant (`0x000F`).
  - `0x4C`: solid on the top-right quadrant (`0x00F0`).
  - `0x63`, `0x73`, `0x5D` and `0x9F`: solid on the bottom half (`0xFF00`).
  - `0xBA`: solid on the left half (`0x0F0F`).
  - `0x6C`, `0x6D`, `0x7C` and `0x7D`: the masks of the tree clump pieces in the same places.
  - `0x9D`, `0x9E`, `0xAE`, `0xAF` and `0xBF`: the cell without its top corners (`0xFFC6`).
- **Objects take a simple convex shape.** A mask only needs to follow its art roughly. An
  object takes one of these shapes, the one that covers its art best:

  | Mask | Shape | For |
  | --- | --- | --- |
  | `0xFFFF` | the whole cell | A piece that fills its cell: a boulder, a table, a crate |
  | `0x93C6` | the diamond, with its points at the middle of each side | A small round piece: a campfire, a scarecrow |
  | `0xFFC6` | the cell without its top corners | A piece with a rounded or narrow top: a pot, a chest, a sack |
  | `0x93FF` | the cell without its bottom corners | A piece that narrows to a foot: a round tree, a chair |
  | `0xFF00`, `0x00FF`, `0x0F0F`, `0xF0F0` | a half | A low piece, or a post that stands on one side |
  | `0x0F00`, `0xF000`, `0x000F`, `0x00F0` | a quadrant | A piece in one corner |
  | `0xC600`, `0x0093`, `0x090C`, `0x3060` | half of the diamond, on the bottom, top, left or right edge | A small heap against one edge |
  | `0xF3F6`, `0x9FCF` | the cell without its left or right corners | A piece that narrows to one side |

  - **Avoid concave shapes.** Only terrain that crosses cell corners uses one: the three
    quadrants of a tree clump, a cliff corner or a fence corner. An object never does.
  - **States and pieces of one thing take the same mask.** A lever blocks the same way thrown
    or not, a chest shut or open, and every piece of a long table. A state changes the mask
    only when it changes what is physically there: a gate that opens, a pot that breaks.
  - **A tile is not fully solid only because it is an obstacle.** A piece that leaves much of
    its cell bare takes a smaller shape. Terrain that fills its cell stays fully solid: water,
    cliff walls, buildings and the large boulders.
  - **A post stands on one side of its cell.** `TORCH_POST` and `FLAG` stand on the left, and
    only the left half blocks.
  - The world's objects: `TREE_ROUND` (cell without its bottom corners), `POT` (cell without its top corners), `POT_BROKEN` (bottom half), `ROCK_SMALL` (bottom half), `ROCK_FLAT` (bottom half), `CHEST_CLOSED` (cell without its top corners), `CHEST_OPEN` (cell without its top corners), `SCARECROW` (diamond), `CAMPFIRE` (diamond), `TORCH_POST` (left half), `FLAG` (left half), `BEEHIVE` (cell without its top corners), `GRAVESTONE` (bottom half), `FOUNTAIN_TOP_*` (bottom half).
  - Check the red area in `tiles16_collision.png` against the art after you set a mask.
- **Pixel rule.** A pixel is solid when its center lies in a solid triangle. A center on a
  quadrant diagonal lies on the edge of two triangles, and it is solid when either one is.
- **Corners slide.** When terrain blocks the player's next pixel, the player can spend that
  frame's move on one sideways pixel toward a position that clears the step. The next frame
  tries forward again. The same rule lets the player follow the edge of a slope. Facing stays
  in the input direction. Deeper overlaps stay blocked, and NPCs never sidestep.
- **Unpainted cells are outside, not ground.** An empty CSV cell (GID `0`) becomes the
  sentinel, which is not walkable. Paint every cell that should be playable.
- **Interactive tiles block.** Pots, chests and levers take the shapes above, and
  `SIGN` blocks its whole cell. The player interacts by standing next to one and facing it,
  so its handler point goes on the tile itself, including for messages on `SIGN`. The cave and
  the dungeon use levers and chests: see their guides.
- **Each area has its own tileset.** Collision comes from the tileset of the active area,
  so the masks here apply on maps that use `world.tsx`.
- **Collectibles change state.** A collected `POT` becomes `POT_BROKEN`, and a collected
  `CHEST_CLOSED` becomes `CHEST_OPEN`. The map shows the initial state. Content code must
  record the collected state in a world flag, because the cache is rebuilt from the map
  when it reloads.
  For `open_chest`, add the chest's mechanism row and specialize `ChestReward<positions::Name>`
  in the area's logic header. The shared handler changes the flag and lid after the reward
  succeeds. `ContainerReward` validates and grants the combined gold, supplies and equipment reward.
- **Equipment finds need no flag.** A piece of equipment in a chest, locker, pot, log or rack is
  claimed by its own ownership bit. Use `equipment_flag(ITEM_X)` as the chest row's flag, or give
  the point `take_find` and specialize `FindReward<positions::Name>` (`src/logic/finds.h`) with the
  item, its two texts and, where the tile changes, `TAKEN`. Only a find with `TAKEN` has a
  tile-stage handler. Chests always do, so mind the [chunk limit](#performance) when placing one.
  Place finds where nothing else is in view, keep two of them out of one 8x4 view, and put the
  point on the tile that shows the find.
- **Portals.** No tile sets `portal=true` yet. The flag stops an NPC from spawning
  when its foot centre lies on that cell. Doorways are not driven by tile flags.
  Content code triggers them from a handler with `teleport_player<POS>()`, as the house
  doors do. See [Doors and interiors](#doors-and-interiors).

## Layout principles

These rules describe how roads, villages and trees should look. Follow them when you
author a map by hand.

- **Doors, not walls.** A road touches a building only at its door. The row below a base
  wall is grass, except for the door's front tile. A footpath runs from that tile to the
  road network, and its first tile runs straight south, because the tiles beside it touch
  the wall.
- **Organic villages.** Do not line houses up on one row. Put doors on different rows, with
  irregular gaps between the houses. Let each street step, and let each door's footpath have
  its own length and, where it helps, a bend.
- **Roads one tile wide.** Streets and footpaths are one tile wide. A paved square of 2x2
  or 3x3 marks the place where streets meet.
- **Winding, not straight.** Roads step sideways one cell every four to twelve cells.
  Avoid straight runs longer than about fourteen tiles, and zigzags with runs of one or
  two tiles.
- **Roads lead somewhere.** A road ends at a junction, a door, a bridge or the edge of the
  settled area. Not every house needs a road: leave some doors on open grass.
- **Rivers shape a village.** Run a river past or through a settlement, cross it with a
  bridge where a street meets it, and let it continue to the sea or the map edge.
- **Trees around roads.** Scatter single trees and small clumps near roads, two to four
  tiles away, thinning with distance. A single tree never touches another tree.
- **Nothing natural runs straight.** Step cliffs, river banks and lake shores up or down
  every few cells. A long straight edge reads as built.
- **Step cliffs as staircases.** Let several steps climb the same way before the edge turns
  back, with runs of two to eight cells. Single bumps that go out and back in turn read as
  crenellations.
- **No dead space.** Barriers are a few cells deep. Do not fill a region of the map with
  water and cliffs that nobody can enter; open it as ground to walk.
- **Mix the barriers.** Close the map border, and divide one area from another, with stretches
  of cliff, water and stands of trees, changing every ten or twenty cells. Cliffs carry most of
  it. See [Building a map](#building-a-map).
- **Quiet heights.** Raised ground is sparse grass with single trees well apart, a few stands
  and a rare large boulder. Leave the outline itself clear.
- **Calm and busy ground.** Open ground is mostly sparse grass. Use dense grass in small
  drifts, and keep it away from cliffs.
- **Water with room.** Lakes and rivers are at least two tiles wide everywhere. Rivers wind
  as roads do. Where a river divides the walkable ground, a bridge joins the two sides.
- **Cliffs close ground off.** A raised area with no ramp is a natural barrier. Use it in
  place of a wall of trees. Give an area a ramp only where the player should climb it.
- **Fences mark places.** Use fences for pens, gardens and yard edges near buildings, with
  an opening where the player should enter.
- **Rocks break up open ground.** Scatter rocks of several kinds near water, cliffs and
  roads, and a boulder or two in a meadow.

## Performance

A frame runs the handlers of every 8x4 chunk that the 11x7 terrain window touches. A chunk with
one row or column in the window runs all of its handlers, whether or not any of them is on screen,
and a wall one cell thick shows the room beyond it.

- **Stand complex mechanisms apart.** To improve performance when necessary, separate complex logic
  mechanisms from one another, so that several complex handlers do not execute at once. Between
  chambers, a passage of about five columns or three rows keeps the next one off screen. Where the
  chambers fall on the chunk grid decides whether its handlers still run, so measure. The sunken
  hall's chambers stand 4 to 8 cells apart.
- **Six chunks is the limit, and it is never raised.** No block of three by three chunks (24x12
  tiles) of any map may hold more than six chunks with handlers for one stage. A map that does
  fails to build, and the error names the area, stage, block, and count (`src/chunk_limit.h`).
  Author maps around the limit: move mechanisms apart, or shift them on the chunk grid.

## Building a map

- Use one Ground tile layer that covers the whole map. Layers overwrite each other
  wherever they are non-zero. Keep one layer unless you have a specific reason.
- Keep the logical size within 240x248. Design rooms in view-sized blocks. The view is
  8x4 tiles (128x64 pixels).
- Align room edges and handler regions to the 8x4 chunk grid. Each chunk dispatches
  its own handlers, and a handler point belongs to the chunk that contains it.
- Map properties: `area_id` must be unique, and the area IDs of all maps must run 1..N with no
  gaps, where N is `NUM_AREAS` in `area_ids.h`. `symbol` must be unique. `spawn`
  names a single named point in the same area. That tile must be passable and must not
  carry a handler.
- Floors use the eight grass cells in a mix of sparse and dense. Add flowers sparingly,
  about one floor cell in eight, and never fill a room with them.
- Lay roads with the road pieces in [Roads](#roads), not with grass cells.
- **The border keeps the player off the map edge.** Close every cell of the perimeter with
  one of these, and change between them along the edge:
  - Cliffs: a raised area that runs off the map, two or more cells deep. See
    [Raised areas](#raised-areas).
  - Water: a lake or a river bay that runs off the map.
  - Trees: a stand two or more cells deep that runs off the map. Close any cell that no crown
    reaches with a pine or a full rock, and check that no half-solid rim leaves a walkable
    sliver.
- **One barrier line is enough.** The same three divide one area from another. Where a cliff
  takes in an entrance, make sure no walk leads through the entrance onto heights that reach
  elsewhere; a boulder on the cell above the door closes it.
- **Tiling terrain continues beyond the map.** Forest, water and raised ground behave as
  if there were more of the same outside. The map edge counts as water for water pieces,
  as raised for cliff pieces, and as a matching seam for tree pieces. Place half a tree at
  the edge, run a river off it, and leave a plateau open toward it.
  The content test allows unreachable ground that touches both the map edge and a cliff
  piece with collision. Reachable ground must still stop short of the map edge.
- **Close gaps with full rocks.** Where a barrier breaks, as at a cave in a cleft or a
  rockfall across a road, put fully solid rocks in the gap, so no walkable sliver leads
  through. The content test floods from the spawn and fails if any edge cell can be reached.
- Outside the settled area the map may stay open grass. Mix sparse and dense grass in
  drifts so large meadows do not look uniform.

## Music zones

The music follows the player's surroundings, in zones of whole 8x4-tile chunks. An area takes its
zone from `area_zone` in `src/music_zones.h`. To give part of a map another zone, add
`../tilesets/music_zones.tsx` to the map (first GID 257), and paint the place on a tile layer named
`Music`, above the ground. Set the layer's opacity low enough to see the map through it.

| Tile | Zone | Color |
|---:|---|---|
| 0 | `WILDS` | Green |
| 1 | `VILLAGE` | Yellow |
| 2 | `CAVE` | Blue |
| 3 | `DREAD` | Purple |
| 4 | `ABBEY` | Red |
| 5 | `STONEHAVEN` | Orange |

- A zone may have any shape, and need not be in one piece. Painting any tile of a chunk gives the
  zone the whole chunk, so paint chunk by chunk to see what you get. Chunks begin at columns
  0, 8, 16, and so on, and rows 0, 4, 8, and so on.
- A chunk has one zone. The generator rejects two in one chunk.
- Unpainted chunks keep their area's zone. Outdoor places need paint; a whole interior map
  usually needs none.
- Houses that share a map are separate places. Paint a house that stands away from its area's
  zone, as the miners' dwelling and the hut are painted `WILDS` in `village_interiors.tmx`.
- For a new zone, give a spare tile of `music_zones.tsx` a `zone` property, add `ZONE_<name>` to
  `MUSIC_ZONE`, and name its songs in `ZONE_SONGS`.

## Objects

Place gameplay objects in Logic or Locations and patrol paths in Routes. Use the optional
`Companion Exclusions` object layer for unnamed, tile-aligned rectangles where companions
should wait outside.

Keep companions to the sides of puzzles the player needs to examine. Cover the board or the
full travel of moving pieces, and keep clues such as inscriptions, marked tiles, and beam paths
clear of companion sprites. Leave nearby approach tiles or a walkable perimeter where the party
can wait while Alden works the puzzle.

A companion cannot walk off an excluded tile on their own. Wherever a character can join the party,
keep the character's site, the way they walk, and the spot where they stop clear of every
exclusion.

Stack the Tiled layers in this order, from bottom to top. Omit optional layers the map does
not use.

| Layer | Editor color |
| --- | --- |
| Ground | Default |
| Companion Exclusions | Bright red (`#ff0000`) |
| Logic | Bright blue (`#0080ff`) |
| Routes | Bright pink (`#ff80ff`) |

- **Points sit on tile centers.** Use pixel coordinates `(16*tx + 8, 16*ty + 8)`.
- **Names are game contracts.** A named point becomes `positions::Name`. Game code
  must refer to positions through these constants and must not hardcode coordinates.
  See the rule in `AGENTS.md`.
- **Rectangles** cover every tile they overlap. A named rectangle generates
  `positions::NameRegion`. Use `tile_at(dx, dy)` on the region for a tile at a zero-based offset
  from its top-left corner.
- **Handler points** name a native handler in the `handler` property. The handler's
  tile should show what it does. A sign message belongs on a `SIGN` tile, and an
  interactive or collectible tile takes its handler the same way. A handler point must
  not share a cell with the spawn.
- **Routes** are polylines on the Routes layer, with `mode` set to `once`, `loop` or
  `reverse` (default `once`), and `pause` set from 0 to 255 (default 16). A route needs
  2 to 255 waypoints. Each waypoint must sit inside a tile, not on a tile edge or
  corner. Keep waypoints on passable tiles where an NPC can stand.
- **Static objects.** A movable object is an NPC with `NPC_BODY_STATIC`, placed by its
  policy at a point marker. The objects of a puzzle must share one 8x4 chunk, aligned to the
  grid, so that they unload together; keep the terrain around a sliding puzzle either whole or
  empty, so the objects move on a grid. The content test proves that the boulder gate cannot
  trap the player. See [static objects](../../docs/essential_npcs.md#static-objects).
- **Tests.** Engine tests run on the fixture maps in `tests/fixtures/`, not on the authored
  maps. Content checks of the authored maps live in `tests/test_content.py`.
- Do not use object types, classes or templates. The exporter rejects them.

## Artistic rules

- **Use 1-bit art.** Pixels are pure black or pure white. Use no grey and no
  anti-aliasing. Cells are opaque.
- **Keep the one view.** Everything is seen from the front and slightly above. An object
  shows its top as well as its front: a chest shows its lid, a pot shows its mouth, and a
  rock shows the ridge between its top and its front. Do not draw an object from the side
  only.
- **Shade the same way everywhere.** A small flat top that faces up, such as a chest's lid or
  a bridge's deck, is lit, so it is filled white. A large surface, such as a roof, stays dark
  inside its outline.
  A front is dark inside its outline. A round dark surface takes a second line inside its
  rim, or a few hatch strokes, on the side away from the light.
- **The light comes from the top left, for everything.** Trees and rocks are shaded on their
  right and lower side. A roof takes a second line inside its east rim and, on a slanted
  roof, inside the back edge of its east slope.
  Draw every new piece, buildings included, under the same light.
- **Never fill an area with a checkerboard stipple.** The view scrolls one pixel at a time,
  and a stipple inverts at every step, so it flickers. The content test rejects a 4x4 block
  of it in any tile or animation frame.
- **Black is the background.** A drawn tile overwrites what is beneath it. White
  carries the detail.
- **Make silhouettes read at 16 pixels.** Use bold shapes. Keep outlines one pixel wide
  and consistent across a set. Avoid speckles that vanish next to solid shapes.
- **Put the bases of solid objects at the bottom of the cell.** The feet stop at the
  bottom edge, so trunks, rocks and walls should meet the ground there.
- **Tile round trees.** Do not place large clumps of `TREE_ROUND` next to each other.
  Tile groups of trees with the plus, split and clump pieces instead. `TREE_ROUND` is
  for isolated single trees.
- **Vary the floor.** Mix the eight grass cells, sparse and dense, and add flowers only as
  occasional accents. Do not use a solid cell that looks like floor (`0x25`) as floor.
- **Show state on interactive tiles.** Levers point the way they act. Collectibles show
  their state clearly: whole or broken, closed or open.
- **Plan paths for bodies.** A single 16-pixel tile is wide enough for the player and
  an NPC foot box. Two bodies in a one-tile corridor must yield to each other, so use
  two tiles for paths that NPCs will share.
- **Keep sightlines open.** The camera shows 8x4 tiles. Put the important objects
  inside that view when the player arrives.
- **Avoid unreadable inversions.** Do not hide an exit or sign only in a black cell on
  a black background.

## Adding or changing a tile

1. Draw the cell in `assets/images/tiles16.png`, in an empty cell or in an existing
   cell you are replacing. Keep the cell index equal to the runtime ID.
2. In `world.tsx`, set `runtime_id` to the cell index and give the cell its symbol,
   `collision` mask and `portal` value. Symbols must be unique. Fit the mask to the art:
   see [What solidity means](#what-solidity-means).
3. Regenerate. Renaming a symbol changes its `TILE_<symbol>` constant, so update any
   code that refers to it.
4. Check every map that uses the cell. Changing `collision` changes how every map plays.

## Before committing a map

- Look at the whole preview against [Layout principles](#layout-principles), enlarged. The
  content test cannot judge straight edges, houses in a row or solid dead space.
- A new animated tile has its frames in the phase layer atlases, not in atlas cells, and
  every grass or flowers tile has a wind frame.
- Chimneys replace `0xb5` or `0x92` only, torches stand beside paths and not on them, and
  every `REEDS` cell touches water.

- The generator, `test_pipeline.py` and `test_content.py` all pass.
- Run `python tests/test_content.py` to check gable layouts and flat roof joins.
  Review the generated preview to check the finished roof silhouette.
- Roads touch a building only at its door front. Every road cell uses the piece that its
  four neighbors select in [Roads](#roads), and roads wind gently.
- Every east-to-west bridge has its row of `WATER_PILES` cells directly below it.
- Every bridge spans its river from bank to bank, over straight water, with a road at
  each end.
- No cell on the map edge can be reached from the spawn.
- No 8x8 block of an outdoor map holds more than forty tree and rock pieces, and no two lone
  four-tree clumps stand within six cells of each other.
- Every enterable house has a `<House>Door` point with `enter_house`, a matching `<House>Exit`
  in `village_interiors.tmx`, an entry in `HOUSE_LINKS`, and a walkable cell below it.
- Single trees never touch another tree, and loose trees sit near roads.
- Use unpainted cells for the unfinished outskirts. Mix sparse and dense grass on playable ground.
- The spawn is passable, and every named point and route is reachable from the spawn
  over passable tiles.
- Check that the player can reach open ground from the spawn once listed fences open.
  An enclosed clifftop, a small forest gap or a grassy offshore islet may be inaccessible.
- Every water cell is part of a 2x2 block of water and uses the piece that its sides and
  inner corners select in [Water](#water).
- Every raised cell is part of a 2x2 block of raised cells and uses the piece that
  [Raised areas](#raised-areas) selects. Ramps, caves and mines replace a `CLIFF_WALL`.
- Every fence arm meets a matching arm, every run ends in an end piece or a corner, and
  every pen has an opening.
- Every track arm meets a matching arm, and every hoist, oak and fallen trunk is whole.
- Every cave, mine and hole has a `take_passage` point on its cell and a row in `AreaPassages`.
- Every object's mask is one of the convex shapes, states of one thing share a mask, and a
  torch stands clear of the path.
- No tile holds a checkerboard stipple, and every piece is lit from the top left.
- No unpainted cell lies inside the playable area.
- Every handler point sits on the tile it describes, and it does not share a cell with
  the spawn.
- Route waypoints are on passable tiles and clear of edges and corners.
- No large clumps of `TREE_ROUND` sit next to each other. Groups use the tiling pieces.
- Each building has exactly one door, on an interior base wall tile (`0x84`, `0x85` or
  `DOOR_ARCHED`).
- Every base wall run starts and ends with a side piece (`0xc0` and `0xc2`), or is a single
  `0xc3`.
- Every tree seam matches its neighbor. Seams may face outside the map (see Round trees).
- Device QA passes when a change touches NPCs, collisions or sightlines.
