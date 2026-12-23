# Dungeon map and tile authoring guide

This guide tells agents how to build dungeons, crypts and halls with the dungeon tileset. A
dungeon uses the room model of [AUTHORING_INTERIOR.md](AUTHORING_INTERIOR.md): room cells, a
wall row, edge cells and void, with the shared edge pieces `0x01` to `0x0F`, the wall faces
`0x10` to `0x13` and the exits. Read that guide first, then [AUTHORING.md](AUTHORING.md) for
collision masks, objects and handlers. This guide covers what is particular to dungeons.

## Files

- `assets/tilesets/dungeon.tsx`: metadata for every atlas cell.
- `assets/images/tiles16_dungeon.png`: the 256x256 monochrome atlas.
- `assets/images/tiles16_dungeon_phase1.png` to `tiles16_dungeon_phase3.png`: the animation
  layers.
- `assets/images/tiles16_dungeon_collision.png`: the atlas with solid pixels tinted red. The
  generator writes it on every run.
- `assets/maps/laser_vault.tmx` and `inscription_shrine.tmx`: the village's two dungeons. Each
  dungeon is a map of its own, an area with its own header and sources under `src/logic/`
  (`area_laser_vault.h`, `area_inscription_shrine.h`), and a
  [debug start](../../docs/content_authoring.md#debug-starts). Its header declares
  `handler_impl::AREA_EXIT<AREA>` with the inside exit marker for quest guidance throughout
  the area.
- `assets/maps/barn_cellar.tmx` is the saw cellar beneath the village storehouse.
- `assets/maps/sunken_hall.tmx` is the ring of chambers under the fallen stones south of the river
  (`area_sunken_hall.h`).
- `assets/maps/venlor.tmx` contains the throne room, banquet hall, and cells of Venlor.
  The north stair leads to the original circle.
- `assets/maps/ritual.tmx`: the ritual chamber of the opening and finale. Dungeon battlefields use
  this tileset too.
- The generator emits `DUNGEON_TILE_<symbol>` constants.

## How a dungeon looks

A dungeon is seen from the front and slightly above, as every map is. Its walls are straight
white bands, and the north wall shows a face of stone blocks one tile tall. The floor is
flagstones, shown only by a small mark where three stones meet. Objects show their top as well
as their front: a top that faces up is lit white, and a front is dark inside its outline. A
column shows its capital and its plinth, a brazier shows the rim of its bowl, and a raised
block shows its whole top face. The light comes from the top left, so a rounded piece takes a
second line inside its rim, or a few hatch strokes, on its right and lower side. Draw new
pieces the same way. What stands in the way is mostly white, and what the player walks on is
mostly black: a raised pin or a block of stone shows a white top and front, and a plate, a
lowered pin, or a rune in the floor is a thin white line on black. No piece is filled with a checkerboard stipple, which flickers when the
view scrolls.

## Wall row pieces

Each replaces a `WALL` face. A decorated piece cannot stand next to a room cell.

| Hex | Symbol | Passable | Meaning |
| --- | --- | --- | --- |
| `0x23` | `WALL_ALT` | no | Stone wall with a chipped block. Mix it with `WALL`. |
| `0x40` | `WALL_MOSS` | no | Stone wall with moss under its top. Mix it in near water. |
| `0x14` | `WALL_CRACKED` | no | Stone wall with a deep crack. A weak wall that content code can open to `ARCHWAY`. |
| `0x15` | `TORCH` | no | Wall torch with a flame. |
| `0x16` | `GRATE_WINDOW` | no | Small barred window high in the wall. |
| `0x17` | `CHAINS` | no | Two hanging shackles that sway. |
| `0x18` | `BANNER` | no | Hanging banner that stirs. |
| `0x41` | `WALL_FACE` | no | Carved stone face. Its eyes close and open. |
| `0x42` | `WALL_FOUNTAIN` | no | Carved head that pours water into a basin. |
| `0x43` | `WALL_NICHE` | no | Niche with a skull. |
| `0x45` | `WALL_RUNES` | no | Two lines of carved runes that glint. |
| `0x7E` | `WALL_NOTE` | no | A paper pinned to the wall, with writing on it. Put a message handler on it. |
| `0x49` | `PLAQUE` | no | Inscribed tablet. `show_message` belongs on it. |
| `0x47` | `BOOKCASE` | no | Tall bookcase against the wall. |
| `0x48` | `WEAPON_RACK` | no | Shield over crossed swords. |
| `0x19` | `BARS` | no | Iron bars across the wall row. The front of a cell. |
| `0x1A` | `BARS_DOOR` | no | Closed cell door of iron bars. |
| `0x1B` | `BARS_DOOR_OPEN` | yes | Opened cell door. The set state of `BARS_DOOR`. A doorway. |
| `0x1D` | `DUNGEON_DOOR` | no | Closed heavy double door in an arch. |
| `0x1E` | `DUNGEON_DOOR_LOCKED` | no | Closed arched door with a lock plate. |
| `0x1F` | `DUNGEON_DOOR_OPEN` | yes | Open arch. The set state of both dungeon doors. A doorway. |
| `0x46` | `PORTCULLIS` | no | Arch closed by a portcullis. It opens to `ARCHWAY` or `DUNGEON_DOOR_OPEN`. |
| `0x20` | `ARCHWAY` | yes | Open passage through the north wall to the room directly above. It breaks the wall top band. |
| `0x21` | `STAIRS_UP` | yes | Stairs that climb into the north wall. A doorway. |
| `0x22` | `LADDER_UP` | yes | Ladder up through a hatch in the ceiling. A doorway. |
| `0x7B` | `WEB_ARCH` | no | `ARCHWAY` shut by a spiders' web. It opens to `ARCHWAY`. |

## Floor pieces

| Hex | Symbol | Passable | Meaning |
| --- | --- | --- | --- |
| `0x24` | `FLOOR_A` | yes | Flagstones. Mix the two floor cells. |
| `0x25` | `FLOOR_B` | yes | Flagstones with two specks. |
| `0x26` | `FLOOR_CRACKED` | yes | Flagstones with cracks. An accent: about one floor cell in sixteen. |
| `0x27` | `FLOOR_GRATE` | yes | Drain grate in the floor. Water drips onto it. |
| `0x2E` | `PUDDLE` | yes | Shallow puddle that shimmers. Water drips into it. |
| `0x2F` | `BONES` | yes | Skull and bone. Decoration. |
| `0x81`–`0xC5` | `RITUAL_R<row>C<col>` | yes | The ritual circle. See below. |
| `0x2B` | `STAIRS_DOWN` | yes | Stairwell down through the floor. A doorway. |
| `0x2C` | `TRAPDOOR` | yes | Trapdoor with a ring pull. A doorway. |
| `0x2D` | `PIT` | no | Deep pit. Solid, so nothing walks into it. |
| `0x56` | `CHANNEL_HORIZONTAL` | no | Stone channel of running water, west to east. |
| `0x57` | `CHANNEL_VERTICAL` | no | Stone channel of running water, north to south. |

- **The floor tiles in every direction.** The three flagstone cells share one grid of stones
  eight pixels square in a running bond, so any mix of them joins without a seam. Objects are
  opaque and hide the grid under them.
- **A channel runs straight from wall to wall.** There are no corner pieces. Channels are
  solid. Put a `WALL_FOUNTAIN` in the wall row at the head of a north-to-south channel.

A carpet of two or more cells in each direction uses its 3x3 block. Choose each cell by its
place in the carpet. Carpets are fully walkable.

| Hex | Symbol | Passable | Meaning |
| --- | --- | --- | --- |
| `0x50` | `CARPET_TOP_LEFT` | yes | Top-left corner. |
| `0x51` | `CARPET_TOP` | yes | Top edge. |
| `0x52` | `CARPET_TOP_RIGHT` | yes | Top-right corner. |
| `0x60` | `CARPET_LEFT` | yes | Left edge. |
| `0x61` | `CARPET_CENTER` | yes | Interior, with a diamond. |
| `0x62` | `CARPET_RIGHT` | yes | Right edge. |
| `0x70` | `CARPET_BOTTOM_LEFT` | yes | Bottom-left corner. |
| `0x71` | `CARPET_BOTTOM` | yes | Bottom edge. |
| `0x72` | `CARPET_BOTTOM_RIGHT` | yes | Bottom-right corner. |

- **The ritual circle is one block.** Its pieces lie in the atlas as they lie on the map, seven
  cells wide and five tall from `0x80`: `RITUAL_R<row>C<col>` is atlas cell
  `0x80 + 16 * row + col`. The four corner cells of the block hold no ring and have no piece, so
  paint floor there. The circle spans 108x62 pixels around the middle of its center cell, so one
  view shows all of it. Its ring of dashes creeps and its runes flare.

## Saw rails

These fully walkable dungeon tiles mark the routes of moving saw NPCs. A straight rail uses
`SAW_RAIL_WEST`, `SAW_RAIL_HORIZONTAL` and `SAW_RAIL_EAST` (`0x73`–`0x75`), or
`SAW_RAIL_NORTH`, `SAW_RAIL_VERTICAL` and `SAW_RAIL_SOUTH` (`0x76`–`0x78`).
Give each rail named endpoints and put its saw handler in a central chunk that stays in the
cache while the rail is on screen. Leave places to wait clear of the blade's entire travel.

## Mechanisms

These pieces come in pairs: the state that the map paints, and the state that content code
swaps in.

| Hex | Symbol | Passable | Meaning |
| --- | --- | --- | --- |
| `0x35` | `SWITCH_LEFT` | partly | Lever, not thrown. Interactive. |
| `0x36` | `SWITCH_RIGHT` | partly | Lever, thrown. The set state of `SWITCH_LEFT`. |
| `0x28` | `PRESSURE_PLATE` | yes | Pressure plate, up. It goes down under the player. |
| `0x4A` | `PRESSURE_PLATE_DOWN` | yes | Pressure plate, down. The set state of `PRESSURE_PLATE`. |
| `0x4B` | `GATE_FRONT` | no | Bars across a passage that runs north to south. Seen from the front. |
| `0x4C` | `GATE_FRONT_OPEN` | yes | The bars drawn down into the floor. The set state of `GATE_FRONT`. |
| `0x4D` | `GATE_SIDE` | partly | Bars across a passage that runs west to east. Seen end on, on the left of its cell. |
| `0x4E` | `GATE_SIDE_OPEN` | yes | The bars drawn down into the floor. The set state of `GATE_SIDE`. |
| `0x29` | `SPIKES` | no | Raised spikes. Solid. |
| `0x2A` | `SPIKES_DOWN` | yes | Spikes drawn down into the floor. The set state of `SPIKES`. |
| `0x4F` | `BLOCK_RAISED` | no | Stone block that stands in the way. Its top face is lit. |
| `0x53` | `BLOCK_LOWERED` | yes | The block sunk level with the floor. The set state of `BLOCK_RAISED`. |
| `0x54` | `RUNE` | yes | Rune circle, dormant. |
| `0x55` | `RUNE_LIT` | yes | Rune circle, lit and turning. The set state of `RUNE`. |
| `0x5A` | `ORB_DARK` | partly | Orb on a pedestal, dark. Interactive. |
| `0x5B` | `ORB_LIT` | partly | The orb lit, with rays. The set state of `ORB_DARK`. |

For timed traps, paint `TIMED_SPIKES_DOWN` (0x87) and place the `undercroft_spikes` handler
on the tile. The handler shows `TIMED_SPIKES_WARNING` (0x88) and `TIMED_SPIKES_UP` (0x89).
All three use the crystal cave's animation and allow movement. Only raised tips are lethal.
Leave safe ground on both sides.

- **A barrier fills a passage.** `GATE_FRONT`, `SPIKES` and `BLOCK_RAISED` stand in a passage
  that runs north to south, across its whole width. `GATE_SIDE` stands in a passage one cell
  wide that runs west to east, with a wall face above it and an edge cell below it. It blocks
  the left half of its cell, which closes the whole passage.
- **A wall one cell thick takes a barrier in its wall row.** Two rooms, one above the other,
  share a row of wall faces. Paint `BLOCK_RAISED` or `GATE_FRONT` in that row as room cells, and
  the faces beside them become `WALL_END_LEFT` and `WALL_END_RIGHT`. A `PORTCULLIS` or a
  `BARS_DOOR` is a wall row piece itself, and it opens to `ARCHWAY` or `BARS_DOOR_OPEN`.
- **Paint the clear state.** The map shows every mechanism as it is before the player touches
  it: levers as `SWITCH_LEFT`, plates up, barriers closed, runes and orbs dark. The handler
  shows the other state while the mechanism's world flag is set.
- **Handlers.** Each mechanism cell takes a handler point, and each is listed with its flag and
  its set tile in the area's `AreaMechanisms` table, in the area's header under `src/logic/`. A cell that is
  missing from the table fails to compile.

  | Handler | On | What it does |
  | --- | --- | --- |
  | `use_lever` | `SWITCH_LEFT` | Facing it and pressing A toggles the flag. |
  | `press_plate` | `PRESSURE_PLATE` | Standing on it sets the flag for good. |
  | `open_door` | `BARS_DOOR` | Facing it and pressing A sets the flag for good. |
  | `light_orb` | `ORB_DARK` | Pressing A sets the flag for good and says what happened. |
  | `show_state` | a gate, spikes, blocks, a rune, a portcullis | Shows the set tile while the flag is set. |
  | `open_chest` | `CHEST_CLOSED` | Pressing A claims the chest's `ChestReward` once, if it fits. |
  | `show_message` | `PLAQUE` | Pressing A shows the plaque's words, listed in the area's `AreaMessages` table. |
  | `take_passage` | an exit or a doorway | Walking onto it leaves the dungeon. See [Exits](#exits). |

- **One flag can drive several cells.** The orb, both runes and the vault's portcullis share
  one flag, and each has its own row in the table. A rectangle covers a barrier of several
  cells with one object.
- **Every row has a kind.** The kind is the first field of a row in the table, and it says what
  the cell is: `MECHANISM_LEVER`, `MECHANISM_PLATE`, `MECHANISM_DOOR`, `MECHANISM_ORB` or
  `MECHANISM_CHEST` for a cell that the player works, and `MECHANISM_GATE`, `MECHANISM_BLOCKS`,
  `MECHANISM_SPIKES`, `MECHANISM_BRIDGE` or `MECHANISM_RUNE` for a cell that only follows its
  flag. `mechanism_traits` in `src/logic/mechanisms.h` gives each kind its input (face and press
  A, stand on it, or none), whether a second operation undoes the first, and its sounds. A
  handler that does not suit its row's kind fails to compile, so `use_lever` on a `MECHANISM_PLATE`
  row is an error. Every flag needs a row that the player works.
- **Sounds.** The player's operation is heard: the worked cell makes its own sound, and then the
  first cell of the same flag that moves and makes a noise is heard after it. A lever that opens
  a gate clicks and then the gate grinds. A rune only lights, so it has no sound, and the
  cell that moves next to it is what is heard. A kind that never switches back has no sound for
  switching back. A flag that a load sets changes the cells silently.

- **A board of toggling plates** shows an unlit plate as `PRESSURE_PLATE` and a lit one as
  `PRESSURE_PLATE_DOWN`. Put the plates in the
  [`Companion Exclusions` layer](AUTHORING.md#objects), and keep every character who may join
  there clear of them: a companion who starts on excluded floor cannot follow.
- **A lever toggles. A plate, a door and an orb latch.** Use a lever where the player may need
  to close the way again, and the others where a step should stay solved.

## Light puzzles

Pieces of a beam of light that mirrors turn. The beam itself is drawn on the
[overlay](AUTHORING.md#overlay-art).

| Hex | Symbol | Passable | Meaning |
| --- | --- | --- | --- |
| `0x65` | `MIRROR_SLASH` | partly | Turning mirror on a pivot, "/". |
| `0x66` | `MIRROR_BACKSLASH` | partly | Turning mirror on a pivot, "\". The other state of `MIRROR_SLASH`. |
| `0x67` | `MIRROR_FIXED` | no | "/" mirror set fast in a stone frame. |
| `0x68` | `LASER_SOURCE` | partly | Lens that casts a beam east. |
| `0x69` | `RECEPTOR` | partly | Crystal that the beam is led into, dark. |
| `0x7C` | `SPLITTER` | no | Pane of smoked glass that passes the beam on and also turns it. |
| `0x7D` | `SLIDING_MIRROR` | no | "/" mirror on a sled, which content code places along a rail. |

### The showman's pieces

For the boards of the old fold and the Hall of Cabinets (`docs/game_logic.md` §7.21). A board is a
region with the handler `rose_board`, whose layout is in `src/logic/trade_board.cpp`, and a test
compares the two. All of them are solid.

| Hex | Symbol | Passable | Meaning |
| --- | --- | --- | --- |
| `0x0E`, `0x0F`, `0x1C` | `HAT_POST_A` to `HAT_POST_C` | no | A practice hat on a post. |
| `0x5D`, `0x5F`, `0x7F` | `TRADE_SCARECROW_A` to `TRADE_SCARECROW_C` | no | A scarecrow in the hat of the same letter. The game draws them, so paint floor where one starts. |
| `0x8A`, `0x8B` | `CABINET_ROSE`, `CABINET_STAR` | no | A painted cabinet, with a rose or a star. Neither is a way through. |
| `0x8C` | `CABINET_HOLLOW` | no | A cabinet with no back. A pushed scarecrow goes through it, and the traveler does not. |

### The walk-in locks

For the four stores of The Backward Burglar (`docs/game_logic.md` §7.23). A lock is a region with the
handler `lock_board`, whose layout is in `src/logic/lock_board.cpp`, and a test compares the two. The four
marks are a circle, a square, a triangle, and a diamond, in that order within each run of cells.

| Hex | Symbol | Passable | Meaning |
| --- | --- | --- | --- |
| `0x97` to `0x9A` | `PIN_UP_CIRCLE` to `PIN_UP_DIAMOND` | no | A raised pin with its mark. The game draws every pin, so paint a pin as the lock sets it out. |
| `0x9B` to `0x9E` | `PIN_DOWN_CIRCLE` to `PIN_DOWN_DIAMOND` | yes | The same pin lowered, flush with the floor. |
| `0x9F` | `PIN_HALF` | no | Any pin on its way up or down. The game shows it. |
| `0xAB` to `0xAE` | `PIN_SUNK_CIRCLE` to `PIN_SUNK_DIAMOND` | no | A pin lowered into the moat. The raft passes over it. |
| `0xA7` to `0xAA` | `LOCK_PLATE_CIRCLE` to `LOCK_PLATE_DIAMOND` | yes | A plate that flips the pins with its mark: a thin rim on black, because he walks on it. |
| `0xAF` | `LOCK_WALL` | no | A wall inside a lock: a block of stone with a white top. |
| `0xB7` | `RAFT` | yes | The raft at rest. The game draws it, so paint the current where it starts. |
| `0xC7` to `0xCE` | `CURRENT_EAST` to `CURRENT_NORTH_EAST` | no | The moat, with the way that it runs. The last four are its corners. The chevrons are 8 pixels apart and move 2 pixels a phase, so that the fourth phase leads into the first. |
| `0xCF` | `ORE_CART` | no | The ore cart at rest. The game draws it, so paint the rail. |
| `0xB8` | `BELL_CORD` | no | The cord that rings for Bess. Put it where the pins of her plates are in view. |

`SHEAF_SACK` (`0xB9`), `SHEAF_SACK_TORN` (`0xBA`), `SHELF_BOOT` (`0xBB`), `SHELF_HOOKS` (`0xBC`), `LEDGER`
(`0xBD`), and `TEACUP` (`0xBE`) are what Osbert and Bess left behind. All are solid.

Give a lock a `Companion Exclusions` rectangle, so that the party waits outside it.

The laser vault is built from these. Its rules and compile-time geometry are in
`src/logic/laser_vault.h`: the source casts east, and the beam of every mirror arrangement is
worked out from the markers, which the build rejects if a beam leaves its region, meets a mirror
twice or runs along itself.

- **Paint every mirror at rest**, and list each turning mirror with its rest facing in
  `LASER_VAULT_TURNING`, each fixed mirror in `LASER_VAULT_FIXED`, and every other solid object on
  the floor, such as a brazier, in `LASER_VAULT_BLOCKERS`. Nothing else solid may stand on the
  floor rectangle (`<Name>Floor`).
- **The beam region** (`<Name>Beam`) is the floor with the walls around it, and the whole of it
  takes the beam's tile handler. It may span several chunks.
- **Exactly one arrangement** lights the receptor, and a beam that misses ends on something solid,
  never an open doorway or the gate. From rest, each turn that follows the light should lead it
  further.
- Turning mirrors take `laser_vault_mirror`. The mirrors' collision never changes, so no
  arrangement can shut the player out; keep every mirror reachable.

The sunken hall adds a splitter, a sliding mirror and shutter stones (`src/logic/sunken_hall.h`).
A tee is drawn where the beam splits. Its source casts east too, and the build rejects an
arrangement whose beam leaves its region, overlaps itself or has too many branches, and a map
without exactly one arrangement that lights both crystals.

## Pushed pieces

Pieces that content code moves a tile at a time. The map paints floor or rail under each one, and
names where it starts with a marker.

| Hex | Symbol | Passable | Meaning |
| --- | --- | --- | --- |
| `0x79` | `STONE_BLOCK` | no | Stone block at rest. A shutter stone in a light puzzle. |
| `0x7A` | `STONE_BLOCK_SET` | no | The block at rest on its seal, a `RUNE`. |

- **A piece at rest is a tile**, set by a tile handler. While it slides it is a manual static NPC
  (`npc_static.png`, `STONE_BLOCK` or `SLIDING_MIRROR`), and no tile.
- **A drain grate takes no block**, so a `FLOOR_GRATE` keeps a doorway clear.
- **A solved board's pieces are mechanism cells** (`MECHANISM_BLOCKS`) where that is cheaper than
  drawing them as pieces.
- No arrangement may shut the player in. Prove it by searching every arrangement in the content or
  native test.

## Hidden markings

Pieces for puzzles that read what ordinary light hides, as in the inscription shrine.

| Hex | Symbol | Passable | Meaning |
| --- | --- | --- | --- |
| `0x6A` | `SEAL_DIAMOND` | partly | Pedestal that bears a diamond. Interactive. |
| `0x6B` | `SEAL_CIRCLE` | partly | Pedestal that bears a circle. |
| `0x6C` | `SEAL_TRIANGLE` | partly | Pedestal that bears a triangle. |
| `0x6D` | `SEAL_SQUARE` | partly | Pedestal that bears a square. |
| `0x6E` | `LANTERN_PEDESTAL` | partly | Pedestal with a glinting lantern. `PEDESTAL` is its empty state. |
| `0x6F` | `BRAZIER_COLD` | partly | Brazier with no fire. |

The markings themselves are [overlay frames](AUTHORING.md#overlay-art): a path rune, a hidden
wall's mark, the four symbols, the numbers one to four, and the glow over a lit seal. They pulse
with the overlay's phases. A tile handler draws a marking only while it shows, so the map paints
plain floor or wall under it.

- Paint plain floor under every marking, so that nothing gives it away.
- Place each marking as a map marker, and derive what it shows from the markers at compile time,
  as `area_inscription_shrine.h` does.
- Reach every place a marking is read from without crossing the hazard it describes.

## Objects

Objects stand on room cells. Each takes the simple convex collision shape that roughly covers
its art: the whole cell, the diamond, or the cell without two of its corners. States and pieces
of one thing take the same shape. See [AUTHORING.md](AUTHORING.md#what-solidity-means).

| Hex | Symbol | Passable | Meaning |
| --- | --- | --- | --- |
| `0x30` | `COLUMN` | no | Stone column. |
| `0x31` | `STATUE` | partly | Statue on a pedestal. |
| `0x5E` | `STATUE_BROKEN` | partly | Pedestal with the stump of a statue. |
| `0x32` | `BRAZIER` | partly | Burning brazier. |
| `0x33` | `ALTAR` | no | Stone altar with a cross and a candle. |
| `0x34` | `TOMB_HEAD` | no | Head of a stone tomb. `TOMB_FOOT` goes directly below it. |
| `0x44` | `TOMB_FOOT` | no | Foot of a stone tomb. |
| `0x58` | `THRONE` | no | Stone throne. |
| `0x59` | `PEDESTAL` | partly | Empty pedestal. |
| `0x5C` | `CAGE` | partly | Iron cage. |
| `0x3F` | `URN` | partly | Urn with a lid. |
| `0x3E` | `CANDELABRA` | partly | Standing candelabra. |
| `0x37` | `RUBBLE` | partly | Pile of small rocks. |
| `0x38` | `POT` | partly | Unbroken pot. Collectible. |
| `0x39` | `POT_BROKEN` | partly | Broken pot. The collected state of `POT`. |
| `0x3A` | `CHEST_CLOSED` | partly | Closed chest. Collectible. |
| `0x3B` | `CHEST_OPEN` | partly | Opened chest. The collected state of `CHEST_CLOSED`. |
| `0x3C` | `BARREL` | no | Barrel. |
| `0x3D` | `CRATE` | no | Crate. |
| `0x63` | `CANDLES` | partly | Three candles in pools of wax, burning. |
| `0x64` | `SKULL_PILE` | partly | Heap of skulls. |

## Animation

Something moves on every screen of a dungeon. Animated tiles cost nothing per tile, and the
ambient effects keep no state. [AUTHORING.md](AUTHORING.md#animation) explains both.

- **Animated tiles.** `TORCH`, `BRAZIER`, `CANDELABRA`, `CANDLES` and the candle on `ALTAR` flicker.
  The ritual circle turns.
  `CHAINS` and `BANNER` sway. `WALL_FACE` blinks, `WALL_FOUNTAIN` pours and `WALL_RUNES` glint.
  `PUDDLE` shimmers, and the two channels flow. `RUNE_LIT` turns, `ORB_LIT` shines and the
  lantern on `LANTERN_PEDESTAL` glints.
- **Ambient classes.** The `ambient` property of a tile decides what may appear on it.

  | Class | Tiles | What appears |
  | --- | --- | --- |
  | `crypt` | the three flagstone cells | A pale wisp that drifts in slow loops, or grit that sifts down from the vault |
  | `drip` | `PUDDLE`, `FLOOR_GRATE` | A drop of water that falls and rings |
  | `pool` | the two channels | A ripple ring or a glint |
  | `crystal` | `WALL_RUNES`, `RUNE_LIT`, `ORB_LIT`, `LANTERN_PEDESTAL`, the ritual circle | A glint |
  | `ember` | `TORCH`, `BRAZIER`, `CANDELABRA`, `CANDLES` | A spark that rises from the flame |

- **Keep an animated tile in sight.** From every flagstone cell, an animated tile lies within
  five columns and three rows. The content test checks this, and it checks that every 8x4 chunk
  with floor in it holds a tile with an ambient class. Carpets have no class, so leave
  flagstones around them.

## Exits

The edge exits and the doorways follow [AUTHORING_INTERIOR.md](AUTHORING_INTERIOR.md#exits).
A dungeon joins the outdoor map through passages.

- **A passage is a pair of markers**: an entrance outdoors and a doorway in the dungeon. Put a
  point with the handler `take_passage` on each, and add the pair to
  the area's `AreaPassages` table, in the area's header under `src/logic/`. A marker that is missing from the tables
  fails to compile.
- **A mine door pairs with an `EDGE_TOP_EXIT`.** The player walks north into `CLIFF_MINE`
  outdoors and arrives on the floor cell above the exit, facing north. Walking south onto the
  exit returns the player to the cell below the door. The table entry's `inside_step` is `-1`.
- **A hole pairs with a `LADDER_UP`**, with an `inside_step` of `1`, as in a cave.
- Keep the arrival cells fully walkable and clear of handlers.

## Rules for dungeons

- **Rooms and corridors.** Dungeon rooms are rectangles joined by corridors one or two cells
  wide. `ARCHWAY` joins a room to the one above it, and floor under a wall face joins two rooms
  side by side through a wall one cell thick.
- **Mix the plain faces.** Paint about one `WALL` in four as `WALL_ALT` or `WALL_MOSS`.
- **Light the rooms.** Put a `TORCH` every three to five cells of wall, or a `BRAZIER` on the
  floor.
- **Columns in pairs.** Place `COLUMN` cells in a regular pattern, and leave two walkable cells
  between columns.
- **Cells.** A cell is a small room whose wall row holds `BARS` on both sides of a `BARS_DOOR`.
  The cell lies above the corridor. A cell whose door has no handler is scenery.
- **A tomb is two cells tall.** `TOMB_HEAD` goes above `TOMB_FOOT`.
- **Leave a way through.** An object blocks most of its cell. Do not close a corridor or box in
  a floor cell with objects. The content test fails when a walkable cell cannot be reached.

## Before committing a dungeon map

- The map uses `dungeon.tsx`. The void is unpainted (`0xFF`), and every other cell is painted.
- A new dungeon has its own map, area header and sources, and its debug start.
- Every non-room cell above a room cell is a wall row piece, and every edge cell uses the piece
  that its bands and dots select.
- No decorated wall row piece, `WALL_ALT` or `WALL_MOSS` stands next to a room cell.
- Carpets are at least 2x2, tombs are complete, and channels run straight from wall to wall.
- Every barrier fills its passage, and `GATE_SIDE` is used only across a passage one cell wide
  that runs west to east.
- Mechanisms are painted in their clear state. Each has a handler point on its tile and a row,
  with its kind, in the area's `AreaMechanisms` table, and each exit has a row in
  its `AreaPassages` table.
- Every walkable cell can be reached once the mechanisms are open, except inside a cell whose
  door has no handler.
- An animated tile is in sight of every flagstone cell, and every room has a light.
- The spawn is on a walkable cell with no handler.
- The generator, `test_pipeline.py` and `test_content.py` all pass.
