"""16x16 atlas/mask packing and finite Tiled authoring contracts."""

import functools
import io
import json
import re
import shutil
import sys
import tempfile
import unittest
import xml.etree.ElementTree as ET
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
# The largest logical map the exporter accepts.
MAX_WIDTH, MAX_HEIGHT = 240, 248
sys.path.insert(0, str(ROOT / "tools"))
from generate_assets import (
    ACTOR_COLUMNS,
    COLLISION_OVERLAY,
    map_preview_path,
    DECOR_HANDLER,
    OUTSIDE_PREVIEW_GRAY,
    collision_overlay,
    collision_pixel_solid,
    draw_world_map_buildings,
    export_world,
    face_sprite_lines,
    generate,
    load_tilesets,
    load_world,
    map_previews,
    music_zone_names,
    overlay_frame_names,
    paint_chunks,
    read_battle_arrow_frames,
    read_battle_damage_frames,
    read_battle_target_frames,
    read_face_frames,
    read_overlay_frames,
    read_prompt_frames,
    read_sprite_sheet,
    runtime_records,
    tile_export_counts,
    tile_wind_ids,
    tileset_overlays,
    TILE_PHASES,
    WORLD_MAP_TILE_SIZE,
    world_map_fog,
    world_map_image,
    world_map_sprite,
)


@functools.cache
def shipped():
    """The outputs for the checked-in art, generated once. Tests that edit assets generate from
    their own copy; those that expect one sheet to be rejected call that sheet's reader, because
    the whole export takes far longer."""
    return generate(ROOT)


class Pipeline(unittest.TestCase):
    def test_sliding_stones_keep_the_same_art_when_instantiated(self):
        cave = load_tilesets(ROOT)["cave"]
        ids = {tile["symbol"]: index for index, tile in cave.items()}
        atlas = Image.open(ROOT / "assets/images/tiles16_cave.png").convert("RGB")
        sprites = Image.open(ROOT / "assets/images/npc_static.png").convert("RGBA")
        static_tiles = ET.parse(ROOT / "assets/tilesets/npc_static.tsx").findall("tile")
        frames = {t.find("./properties/property[@name='symbol']").get("value"): int(t.get("id"))
                  for t in static_tiles}

        def tile(name):
            index = ids[name]
            x, y = index % 16 * 16, index // 16 * 16
            return atlas.crop((x, y, x + 16, y + 16))

        groups = (
            ("SARCOPHAGUS_WEST", "SARCOPHAGUS_HORIZONTAL", "SARCOPHAGUS_EAST"),
            ("SARCOPHAGUS_NORTH", "SARCOPHAGUS_VERTICAL", "SARCOPHAGUS_SOUTH"),
            ("ROYAL_SARCOPHAGUS_WEST", "ROYAL_SARCOPHAGUS_MIDDLE", "ROYAL_SARCOPHAGUS_EAST"),
        )
        floors = [tile(name) for name in ("BURIAL_FLOOR", "BURIAL_RUNE_WEST", "BURIAL_RUNE_EAST")]
        for group in groups:
            pieces = []
            for name in group:
                source = frames[name] * 16
                piece = sprites.crop((source, 0, source + 16, 16))
                alpha = piece.getchannel("A")
                self.assertEqual(set(alpha.getdata()), {0, 255}, name)
                self.assertEqual(cave[ids[name]]["collision"], 0xffff, name)
                for floor in floors:
                    composed = floor.copy()
                    composed.paste(piece.convert("RGB"), mask=alpha)
                    self.assertEqual(composed.tobytes(), tile(name).tobytes(), name)
                pieces.append(piece)
            for a, b in ((0, 1), (0, 2), (1, 1), (1, 2)):
                if group[0] == "SARCOPHAGUS_NORTH":
                    end, start = (0, 15, 16, 16), (0, 0, 16, 1)
                else:
                    end, start = (15, 0, 16, 16), (0, 0, 1, 16)
                self.assertEqual(pieces[a].crop(end).tobytes(), pieces[b].crop(start).tobytes())

    def test_world_map_size_and_binary_pixels(self):
        maps, _, _ = load_world(ROOT)
        outdoor = next(m for m in maps if m.symbol == "OUTDOOR")
        width, height = outdoor.width * 2, outdoor.height * 2
        image = world_map_image(ROOT)
        self.assertEqual(image.size, (width, height))
        self.assertEqual(image.mode, "1")
        packed = world_map_sprite(image)
        size = WORLD_MAP_TILE_SIZE
        columns, rows = width // size, height // size
        frame_size = size * (size // 8)
        self.assertEqual(packed[:2], [size, size])
        # The map's tiles in row-major order, then the fog tiles.
        self.assertEqual(len(packed), 2 + (columns * rows + len(world_map_fog()[0])) * frame_size)
        for y in range(height):
            row, py = divmod(y, size)
            for x in range(width):
                column, px = divmod(x, size)
                frame = row * columns + column
                byte = packed[2 + frame * frame_size + (py // 8) * size + px]
                self.assertEqual(bool(byte & (1 << (py % 8))), bool(image.getpixel((x, y))))

        tree_y, tree_x = divmod(outdoor.data.index(0x02), outdoor.width)
        tree = image.crop((tree_x * 2, tree_y * 2, tree_x * 2 + 2, tree_y * 2 + 2))
        self.assertEqual(sum(bool(pixel) for pixel in tree.getdata()), 2)
        crown_y, crown_x = divmod(outdoor.data.index(0x01), outdoor.width)
        crown = image.crop((crown_x * 2, crown_y * 2, crown_x * 2 + 2, crown_y * 2 + 2))
        self.assertIsNone(crown.crop((0, 0, 2, 1)).getbbox())
        self.assertEqual(sum(bool(pixel) for pixel in crown.getdata()), 1)

        # Open water has one lit pixel in four. A bridge does not add a bank to
        # the water beneath its middle. At a dry shore the line is one row wide.
        for tile in (0x29, 0x9B):
            y, x = divmod(outdoor.data.index(tile), outdoor.width)
            water = image.crop((x * 2, y * 2, x * 2 + 2, y * 2 + 2))
            self.assertEqual(sum(bool(pixel) for pixel in water.getdata()), 1)
        shore_y, shore_x = next(
            divmod(i, outdoor.width) for i, tile in enumerate(outdoor.data)
            if tile == 0x19 and i >= outdoor.width
            and outdoor.tiles[outdoor.data[i - outdoor.width]]["symbol"].startswith("GRASS")
        )
        shore = image.crop((shore_x * 2, shore_y * 2, shore_x * 2 + 2, shore_y * 2 + 2))
        self.assertEqual(tuple(shore.getdata()), (255, 255, 0, 0))

        # Placing one dot at the same rail junction in every fence piece keeps
        # the spacing regular through straight runs and corners.
        fences = {tile for tile, info in outdoor.tiles.items() if info["symbol"].startswith("FENCE_")}
        for i, tile in enumerate(outdoor.data):
            if tile in fences:
                y, x = divmod(i, outdoor.width)
                stamp = image.crop((x * 2, y * 2, x * 2 + 2, y * 2 + 2))
                self.assertEqual(tuple(stamp.getdata()), (0, 0, 255, 0))

        # Adjacent wall variants are one continuous pixel row.
        wall_y, wall_x = next(
            divmod(i, outdoor.width) for i, tile in enumerate(outdoor.data)
            if tile == 0x69 and i % outdoor.width < outdoor.width - 1
            and outdoor.data[i + 1] == 0x6B
        )
        wall = image.crop((wall_x * 2, wall_y * 2, wall_x * 2 + 4, wall_y * 2 + 2))
        self.assertIsNone(wall.crop((0, 0, 4, 1)).getbbox())
        self.assertEqual(tuple(wall.crop((0, 1, 4, 2)).getdata()), (255,) * 4)

        ramp_y, ramp_x = divmod(outdoor.data.index(0x78), outdoor.width)
        ramp = image.crop((ramp_x * 2, ramp_y * 2, ramp_x * 2 + 2, ramp_y * 2 + 2))
        self.assertIsNone(ramp.getbbox())

    def test_world_map_building_profiles(self):
        house = {
            (x, y): 0x81
            for y, width in enumerate((1, 3, 5, 5, 5))
            for x in range((5 - width) // 2, (5 + width) // 2)
        }
        house[2, 4] = 0x84
        outline = Image.new("1", (10, 10))
        draw_world_map_buildings(outline, house)
        self.assertEqual(outline.crop((0, 0, 10, 1)).getbbox(), (4, 0, 6, 1))
        self.assertTrue(all(outline.crop((0, 4, 10, 5)).getdata()))
        self.assertIsNone(outline.crop((4, 7, 6, 10)).getbbox())
        retiled = Image.new("1", outline.size)
        draw_world_map_buildings(
            retiled, {cell: 0x91 if tile == 0x81 else tile for cell, tile in house.items()}
        )
        self.assertEqual(retiled.tobytes(), outline.tobytes())

        keep = {(x, y): 0xC1 for y in range(5) for x in range(7)
                if y < 2 or x in (0, 1, 5, 6)}
        outline = Image.new("1", (14, 10))
        draw_world_map_buildings(outline, keep)
        self.assertIsNone(outline.crop((5, 5, 9, 10)).getbbox())
        self.assertTrue(outline.getpixel((0, 6)))
        self.assertTrue(outline.getpixel((13, 6)))

    def test_world_map_fog_tiles(self):
        tiles, variants = world_map_fog()
        size = WORLD_MAP_TILE_SIZE
        # One bit for each neighbor, in the order that the Map screen composes them.
        nw, n, ne, sw, s, se, w, e = (1 << bit for bit in range(8))
        self.assertEqual(len(variants), 256)
        self.assertEqual(sorted(set(variants)), list(range(len(tiles))))
        self.assertEqual(variants[0], 0)
        stipple = ["".join("#" if (x % 4, y % 4) in {(0, 0), (2, 0), (2, 2)} else "."
                           for x in range(size)) for y in range(size)]
        self.assertEqual(tiles[0], stipple)
        # A corner changes nothing beside a charted side of the same tile.
        self.assertEqual(variants[n | nw | ne], variants[n])
        self.assertNotEqual(variants[n | sw], variants[n])
        for mask in range(256):
            rows = tiles[variants[mask]]
            columns = ["".join(column) for column in zip(*rows)]
            # Black ground parts the cloud from every charted side.
            for side, edge in ((n, rows[0]), (s, rows[-1]), (w, columns[0]), (e, columns[-1])):
                if mask & side:
                    self.assertNotIn("#", edge, mask)
        # A straight edge repeats every eight pixels, so that neighbors continue each other.
        for row in tiles[variants[n]]:
            self.assertEqual(row[:8], row[8:])

    def setUp(self):
        self.layers = {}
        self.temp = tempfile.TemporaryDirectory(
            prefix="rpg16-test-", dir=ROOT / "build"
        )
        self.root = Path(self.temp.name)
        shutil.copytree(ROOT / "assets", self.root / "assets")
        self.path = self.root / "assets/maps/outdoor.tmx"
        self.tree = ET.parse(self.path)
        # Tests that reshape the map use their own routes and exclusions.
        for name in ("Routes", "Companion Exclusions"):
            group = self.tree.find(f"objectgroup[@name='{name}']")
            if group is not None:
                self.tree.getroot().remove(group)
        self.sign().find("properties/property[@name='handler']").set("value", "fixture_sign")
        # Tests that reshape the map do without its music.
        root = self.tree.getroot()
        root.remove(root.find("layer[@name='Music']"))
        root.remove(root.find("tileset[@source='../tilesets/music_zones.tsx']"))
        self.write()

    def tearDown(self):
        self.temp.cleanup()

    def write(self):
        self.tree.write(self.path, encoding="utf-8", xml_declaration=True)

    def sign(self):
        return self.object("AldenSign")

    def object(self, name):
        return self.tree.find(f".//object[@name='{name}']")

    def tile_of(self, name):
        obj = self.object(name)
        return int(float(obj.get("x"))) // 16, int(float(obj.get("y"))) // 16

    def move_to(self, obj, tx, ty):
        obj.set("x", str(16 * tx + 8))
        obj.set("y", str(16 * ty + 8))

    def fit_objects(self, width, height):
        """Move every named marker into a small map as a point: the spawn in the middle, the
        rest on distinct tiles, so that the map is still a valid authoring input. Unnamed
        handler points are dropped."""
        spawn = (width // 2, height // 2)
        free = [(x, y) for y in range(height) for x in range(width) if (x, y) != spawn]
        for group in self.tree.getroot().findall("objectgroup"):
            for obj in group.findall("object"):
                if not obj.get("name"):
                    group.remove(obj)
        for obj in self.tree.getroot().iter("object"):
            # A region would not fit; its marker becomes a point.
            obj.attrib.pop("width", None)
            obj.attrib.pop("height", None)
            if obj.find("point") is None:
                ET.SubElement(obj, "point")
            if obj.get("name") == "PlayerStart":
                self.move_to(obj, *spawn)
            else:
                self.move_to(obj, *free.pop(0))
        return spawn

    def fails(self, message):
        self.write()
        with self.assertRaisesRegex(ValueError, message):
            export_world(self.root)

    def dimensions(self, width, height):
        self.tree.getroot().set("width", str(width))
        self.tree.getroot().set("height", str(height))
        layer = self.tree.find("layer")
        layer.set("width", str(width))
        layer.set("height", str(height))
        # gid 7 is GRASS_06, the passable floor. gid 1 is the blank cell 0x00, which is solid.
        layer.find("data").text = ",".join(["7"] * (width * height))

    def test_determinism_and_stable_atlas_indices(self):
        first = shipped()
        # Compare against the independent export in the repository.
        for name, contents in first.items():
            self.assertEqual(contents, (ROOT / "generated" / name).read_text(encoding="utf-8"), name)
        _, tiles, _ = load_world(ROOT)
        self.assertEqual(list(tiles), list(range(255)))
        self.assertEqual(tiles[0x0F]["frame"], 15)
        self.assertEqual(tiles[0x10]["frame"], 16)
        self.assertEqual(tiles[0x41]["symbol"], "SIGN")
        self.assertIn("TILE_COUNT = 255", first["tile_ids.h"])
        self.assertNotIn("TILE_ATLAS_FF", first["tile_ids.h"])

    def test_all_bitmap_and_alpha_mask_pixels(self):
        source = shipped()["sprites.cpp"]
        maps, _, _ = load_world(self.root)
        counts = tile_export_counts(maps, load_tilesets(self.root))
        for name, file, frames, masked in [
            ("TILE_SPRITES", "tiles16.png", counts["world"], False),
            ("HOUSE_TILE_SPRITES", "tiles16_house.png", counts["house"], False),
            ("CAVE_TILE_SPRITES", "tiles16_cave.png", counts["cave"], False),
            ("DUNGEON_TILE_SPRITES", "tiles16_dungeon.png", counts["dungeon"], False),
            ("ACTOR_SPRITES", "actors16.png", 552, True),
            ("BOSS_SPRITES", "bosses32.png", 6, True),
            ("BREATH_SPRITES", "breath16.png", 2, True),
            ("BATTLE_TARGET_SPRITES", "battle_targets16.png", 8, True),
            ("BATTLE_ARROW_SPRITES", "battle_arrows16.png", 4, True),
            ("QUEST_ARROW_SPRITES", "quest_arrows9.png", 8, True),
            ("BATTLE_FX", "battle_effects8.png", 15, True),
            ("BATTLE_DAMAGE_SPRITES", "battle_damage16.png", 99, True),
            ("AMBIENT_SPRITES", "ambient16.png", 43, True),
            ("TITLE_SPRITES", "title16.png", 33, True),
        ]:
            body = source.split(" " + name + "[] = {", 1)[1].split("};", 1)[0]
            body = re.sub(r"//[^\n]*", "", body)
            data = [int(v, 0) for v in re.findall(r"0x[0-9a-f]+|\b\d+\b", body)]
            size = {"BATTLE_FX": 8, "QUEST_ARROW_SPRITES": 9, "BOSS_SPRITES": 32}.get(name, 16)
            self.assertEqual(data[:2], [size, size])
            stride = size * ((size + 7) // 8) * (2 if masked else 1)
            # A tile sheet may continue with wind frames, which test_phase_sheets_and_wind_frames
            # checks.
            if masked:
                self.assertEqual(len(data), 2 + frames * stride)
            else:
                self.assertGreaterEqual(len(data), 2 + frames * stride)
            image = Image.open(self.root / "assets" / "images" / file).convert("RGBA")
            pixels = image.load()
            columns = image.width // size
            opaque_black, transparent = False, False
            for frame in range(frames):
                cell = frame + (name == "BATTLE_DAMAGE_SPRITES")  # Skip the authored 0 burst.
                for y in range(size):
                    for x in range(size):
                        r, _, _, a = pixels[cell % columns * size + x, cell // columns * size + y]
                        if name == "BOSS_SPRITES" and frame in (0, 1, 4, 5) and r and a:
                            # Each white dragon pixel has opaque neighbors, even at
                            # the wing tips. Transparent holes reveal the ritual lines.
                            self.assertTrue(0 < x < size - 1 and 0 < y < size - 1)
                            for dx in (-1, 0, 1):
                                for dy in (-1, 0, 1):
                                    self.assertEqual(pixels[cell * size + x + dx, y + dy][3], 255)
                        offset = (y // 8 * size + x) * (2 if masked else 1)
                        byte = data[2 + frame * stride + offset]
                        if ((byte >> (y % 8)) & 1) != bool(r and a):
                            self.fail(f"{name} frame {frame} pixel mismatch at {(x, y)}")
                        if masked:
                            mask = data[2 + frame * stride + offset + 1]
                            if ((mask >> (y % 8)) & 1) != bool(a):
                                self.fail(f"{name} frame {frame} mask mismatch at {(x, y)}")
                            opaque_black |= a == 255 and r == 0
                            transparent |= a == 0
            if masked:
                self.assertTrue(opaque_black and transparent)
            elif name == "TILE_SPRITES":
                # Cell 0x0F of the world atlas is blank.
                self.assertEqual(data[2 + 0x0F * 32 : 2 + 0x10 * 32], [0] * 32)

    def sheet(self, source, name):
        body = source.split(" " + name + "[] = {", 1)[1].split("};", 1)[0]
        body = re.sub(r"//[^\n]*", "", body)
        data = [int(v, 0) for v in re.findall(r"0x[0-9a-f]+|\b\d+\b", body)]
        self.assertEqual(data[:2], [16, 16])
        self.assertEqual((len(data) - 2) % 32, 0)
        return [data[2 + i : 2 + i + 32] for i in range(0, len(data) - 2, 32)]

    def layer_cell(self, file, index):
        """Sheet bytes of one cell of a layer atlas, or None when the cell is transparent."""
        path = self.root / "assets" / "images" / file
        if not path.exists():
            return None
        if path not in self.layers:
            self.layers[path] = Image.open(path).convert("RGBA")
        image = self.layers[path]
        left, top = index % 16 * 16, index // 16 * 16
        if image.getpixel((left, top))[3] == 0:
            return None
        return [
            sum(
                1 << bit
                for bit in range(8)
                if image.getpixel((left + x, top + page + bit))[0]
            )
            for page in (0, 8)
            for x in range(16)
        ]

    def test_phase_sheets_and_wind_frames(self):
        out = shipped()
        maps, _, _ = load_world(self.root)
        by_name = load_tilesets(self.root)
        counts = tile_export_counts(maps, by_name)
        # Tilesets take their runtime index by name, after the world's.
        for index, (name, sprites, atlas) in enumerate([
            ("world", "TILE_SPRITES", "tiles16"),
            ("cave", "CAVE_TILE_SPRITES", "tiles16_cave"),
            ("dungeon", "DUNGEON_TILE_SPRITES", "tiles16_dungeon"),
            ("house", "HOUSE_TILE_SPRITES", "tiles16_house"),
        ]):
            frames = self.sheet(out["sprites.cpp"], sprites)
            count = counts[name]
            prefix = sprites[: -len("TILE_SPRITES")]
            wind_ids = tile_wind_ids(by_name[name])
            self.assertEqual(len(frames), count + len(wind_ids))
            # Each later phase has a whole sheet of the exported atlas frames, so a phase is
            # drawn by selecting its sheet. A transparent layer cell repeats the atlas frame.
            animated = set()
            for phase in range(1, TILE_PHASES):
                phase_frames = self.sheet(out["sprites.cpp"], f"{sprites}_PHASE{phase}")
                self.assertEqual(len(phase_frames), len(frames))
                for tile in range(count):
                    cell = self.layer_cell(f"{atlas}_phase{phase}.png", tile)
                    self.assertEqual(phase_frames[tile], cell or frames[tile])
                    if cell:
                        animated.add(tile)
                self.assertIn(
                    f"case {index * TILE_PHASES + phase}: return {sprites}_PHASE{phase};",
                    out["sprites.cpp"],
                )
                self.assertEqual(phase_frames[count:], frames[count:])
            self.assertTrue(animated)
            for frame, tile in enumerate(wind_ids, count):
                cell = self.layer_cell(f"{atlas}_wind.png", tile)
                self.assertIsNotNone(cell)
                self.assertEqual(frames[frame], cell)
            if wind_ids:
                self.assertIn(
                    f"case TILESET_{name.upper()}: return {prefix}TILE_SPRITE_COUNT;",
                    out["area_ids.h"],
                )
                self.assertIn(
                    f"inline constexpr uint16_t {prefix}TILE_SPRITE_COUNT = {count};",
                    out["tile_ids.h"],
                )
        # Water, the flowers and the village scenery animate outdoors, and the lights indoors.
        world, house = by_name["world"], by_name["house"]
        symbols = lambda tiles: {
            t["symbol"] for t in tiles.values() if any(rows is not None for rows in t["phases"])
        }
        self.assertLessEqual(
            {"WATER", "WATER_CALM", "WATER_TOP", "FLOWERS_26", "ROOF_FLAT_CHIMNEY",
             "ROOF_SLOPE_CHIMNEY", "TORCH_POST", "CAMPFIRE", "REEDS", "FLAG", "SCARECROW"},
            symbols(world),
        )
        self.assertLessEqual(
            {"SCONCE", "FIREPLACE_LIT", "CANDELABRA", "CLOCK", "STOVE", "WINDOW_CURTAINS"},
            symbols(house),
        )
        # Flames, water and crystals animate underground.
        self.assertLessEqual(
            {"WALL_TORCH", "CAMPFIRE", "LANTERN", "POOL_CENTER", "PUDDLE", "WALL_WATERFALL",
             "CRYSTALS", "VENT_ACTIVE", "MUSHROOMS"},
            symbols(by_name["cave"]),
        )
        self.assertLessEqual(
            {"TORCH", "BRAZIER", "CANDELABRA", "ALTAR", "CHAINS", "BANNER", "PUDDLE", "WALL_FOUNTAIN",
             "WALL_FACE", "WALL_RUNES", "RUNE_LIT", "ORB_LIT", "CHANNEL_HORIZONTAL", "CHANNEL_VERTICAL"},
            symbols(by_name["dungeon"]),
        )
        # No interior tileset has wind frames or a sky.
        for name in ("cave", "dungeon", "house"):
            self.assertFalse(tile_wind_ids(by_name[name]))
        self.assertIn("constexpr bool tileset_has_sky(uint8_t tileset) {\n    return tileset == TILESET_WORLD;", out["area_ids.h"])

    def test_a_phase_without_art_shares_an_earlier_sheet(self):
        # With no phase 3 layer, phase 3 of the house tileset draws the atlas frames again.
        (self.root / "assets/images/tiles16_house_phase3.png").unlink()
        sprites = generate(self.root)["sprites.cpp"]
        self.assertNotIn("HOUSE_TILE_SPRITES_PHASE3", sprites)
        house = 3  # world, cave, dungeon, house
        self.assertNotIn(f"case {house * TILE_PHASES + 3}:", sprites)
        self.assertIn(f"case {house * TILE_PHASES + 2}: return HOUSE_TILE_SPRITES_PHASE2;", sprites)

    def test_layer_atlas_validation(self):
        world = self.root / "assets/tilesets/world.tsx"
        path = self.root / "assets/images/tiles16_phase1.png"
        original = Image.open(path).convert("RGBA")
        # A layer cell is all or nothing: one transparent pixel in an opaque cell is rejected.
        image = original.copy()
        left, top = 0x29 % 16 * 16, 0x29 // 16 * 16
        self.assertEqual(image.getpixel((left, top))[3], 255)
        image.putpixel((left, top), (0, 0, 0, 0))
        image.save(path)
        with self.assertRaisesRegex(ValueError, "fully transparent or opaque monochrome"):
            runtime_records(world)
        image = original.copy()
        image.putpixel((left, top), (128, 128, 128, 255))
        image.save(path)
        with self.assertRaisesRegex(ValueError, "fully transparent or opaque monochrome"):
            runtime_records(world)
        original.save(path)
        # Only grass and flowers tiles take a wind frame, and each of them needs one.
        path = self.root / "assets/images/tiles16_wind.png"
        original = Image.open(path).convert("RGBA")
        image = original.copy()
        image.paste((0, 0, 0, 255), (0x41 % 16 * 16, 0x41 // 16 * 16, 0x41 % 16 * 16 + 16, 0x41 // 16 * 16 + 16))
        image.save(path)
        with self.assertRaisesRegex(ValueError, "exactly the grass and flowers tiles have a wind frame"):
            runtime_records(world)
        image = original.copy()
        image.paste((0, 0, 0, 0), (0x06 * 16, 0, 0x06 * 16 + 16, 16))
        image.save(path)
        with self.assertRaisesRegex(ValueError, "exactly the grass and flowers tiles have a wind frame"):
            runtime_records(world)
        original.save(path)
        # The ambient class is one of the known names, and sky is the only tileset property.
        text = world.read_text(encoding="utf-8")
        world.write_text(text.replace('name="ambient" type="string" value="water"', 'name="ambient" type="string" value="lava"', 1), encoding="utf-8")
        with self.assertRaisesRegex(ValueError, "ambient must be one of"):
            runtime_records(world)
        world.write_text(text.replace('<property name="sky" type="bool" value="true" />', '<property name="sky" type="string" value="yes" />'), encoding="utf-8")
        with self.assertRaisesRegex(ValueError, "only tileset property is the bool sky"):
            runtime_records(world)
        world.write_text(text, encoding="utf-8")
        runtime_records(world)

    def test_each_area_selects_its_tileset(self):
        maps, world, _ = load_world(self.root)
        by_symbol = {m.symbol: m for m in maps}
        self.assertEqual(by_symbol["OUTDOOR"].tileset, "world")
        self.assertEqual(by_symbol["VILLAGE_INTERIORS"].tileset, "house")
        self.assertIs(by_symbol["OUTDOOR"].tiles, world)
        # Tile IDs are per tileset: the same ID names different tiles.
        self.assertEqual(world[0x41]["symbol"], "SIGN")
        self.assertNotEqual(by_symbol["VILLAGE_INTERIORS"].tiles[0x41]["symbol"], "SIGN")
        out = shipped()
        areas, ids = out["area_ids.h"], out["tile_ids.h"]
        self.assertIn("TILESET_WORLD = 0;", areas)
        self.assertIn(f"inline constexpr uint8_t NUM_AREAS = {len(maps)};", areas)
        self.assertEqual(sorted(m.area for m in maps), list(range(1, len(maps) + 1)))
        # Every terrain tileset is exported, whether or not a map draws with it: battlefields
        # use them too.
        for index, name in enumerate(("WORLD", "CAVE", "DUNGEON", "HOUSE")):
            self.assertIn(f"TILESET_{name} = {index};", areas)
        self.assertIn("TILESET_COUNT = 4;", areas)
        interiors = by_symbol["VILLAGE_INTERIORS"].area
        self.assertIn(f"case {interiors}: return TILESET_HOUSE;", areas)
        self.assertIn("default: return TILESET_WORLD;", areas)
        self.assertIn("inline constexpr uint8_t TILE_SIGN = 65;", ids)
        self.assertIn("inline constexpr uint8_t HOUSE_TILE_FLOOR_WOOD_A = 64;", ids)
        self.assertIn("HOUSE_TILE_COUNT = 255", ids)
        # One 256-entry collision block per tileset, each ending in the solid sentinel.
        body = out["map_assets.cpp"].split("TILE_COLLISION[] = {", 1)[1].split("};", 1)[0]
        masks = [int(v) for v in re.findall(r"\d+", body)]
        self.assertEqual(len(masks), 4 * 256)
        self.assertEqual([masks[block * 256 + 255] for block in range(4)], [0xFFFF] * 4)
        self.assertEqual(masks[0x41], 0xFFFF)  # the world's sign is solid
        self.assertEqual(masks[3 * 256 + 0x40], 0)  # the house's wood floor is not
        self.assertEqual(masks[1 * 256 + 0x20], 0)  # nor the cave's floor
        self.assertEqual(masks[2 * 256 + 0x4D], 0x0F0F)  # a dungeon side gate blocks its left half
        sprites = out["sprites.cpp"]
        self.assertIn("HOUSE_TILE_SPRITES[] = {", sprites)
        self.assertIn("case TILESET_HOUSE: return HOUSE_TILE_SPRITES;", sprites)
        self.assertIn("default: return TILE_SPRITES;", sprites)

    def test_area_ids_have_no_gaps(self):
        self.tree.find("properties/property[@name='area_id']").set("value", "200")
        self.fails("area_id values must run 1..N with no gaps")

    def test_a_map_uses_exactly_one_tileset(self):
        root = self.tree.getroot()
        extra = ET.Element("tileset", firstgid="257", source="../tilesets/house.tsx")
        root.insert(list(root).index(root.find("tileset")) + 1, extra)
        self.fails("exactly one tileset")

    def test_reserved_gid_is_not_a_tile(self):
        payload = self.tree.find("layer/data")
        payload.text = "256" + payload.text[payload.text.index(",") :]
        self.fails("unsupported tile reference")

    def test_reserved_cell_metadata(self):
        path = self.root / "assets/tilesets/world.tsx"
        tree = ET.parse(path)
        tree.find("tile[@id='255']/properties/property").set("value", "false")
        tree.write(path)
        with self.assertRaisesRegex(ValueError, "reserved"):
            runtime_records(path)

    def test_nonbinary_alpha_and_opaque_tiles_validation(self):
        path = self.root / "assets/images/actors16.png"
        image = Image.open(path).convert("RGBA")
        image.putpixel((0, 0), (0, 0, 0, 127))
        image.save(path)
        with self.assertRaisesRegex(ValueError, "binary monochrome and alpha"):
            read_sprite_sheet("actors16.png", ACTOR_COLUMNS, self.root)
        path = self.root / "assets/images/tiles16.png"
        image = Image.open(path).convert("RGBA")
        image.putpixel((0, 0), (0, 0, 0, 0))
        image.save(path)
        with self.assertRaisesRegex(ValueError, "opaque monochrome"):
            runtime_records(self.root / "assets/tilesets/world.tsx")

    def test_actor_rows_follow_sheet_height(self):
        path = self.root / "assets/images/actors16.png"
        image = Image.open(path).convert("RGBA")
        rows = image.height // 16
        self.assertGreater(rows, 16)
        self.assertIn(f"static_assert(ACTOR_ROW_COUNT == {rows},", shipped()["sprites.cpp"])
        image.crop((0, 0, image.width, image.height - 8)).save(path)
        with self.assertRaisesRegex(ValueError, "rows of 16"):
            read_sprite_sheet(path.name, ACTOR_COLUMNS, self.root)

    def test_face_sprites_match_the_sheet(self):
        source = shipped()["sprites.cpp"]
        body = source.split(" FACE_SPRITES[] = {", 1)[1].split("};", 1)[0]
        body = re.sub(r"//[^\n]*", "", body)
        data = [int(v, 0) for v in re.findall(r"0x[0-9a-f]+|\b\d+\b", body)]
        self.assertEqual(data[:2], [32, 32])
        path = self.root / "assets" / "images" / "faces32.png"
        image = Image.open(path).convert("L")
        assignments = json.loads(path.with_suffix(".json").read_text(encoding="utf-8"))
        frames = 2 * len(assignments)
        self.assertEqual(len(data), 2 + frames * 128)
        for frame in range(frames):
            slot = assignments[frame // 2]
            expected = Image.new("L", (32, 32))
            if slot is not None:
                row, pair = slot
                left, top = pair * 64 + frame % 2 * 32, row * 32
                expected = image.crop((left, top, left + 32, top + 32))
            for y in range(32):
                for x in range(32):
                    byte = data[2 + frame * 128 + y // 8 * 32 + x]
                    self.assertEqual((byte >> (y % 8)) & 1, bool(expected.getpixel((x, y))))

    def test_face_rows_are_independent_of_npc_ids(self):
        path = self.root / "assets/images/faces32.png"
        path.with_suffix(".json").unlink()
        # A legacy two-column sheet can have rows beyond the current identity range.
        rows = 16
        image = Image.new("RGBA", (64, rows * 32), (0, 0, 0, 255))
        image.putpixel((0, 32), (255, 255, 255, 255))
        image.save(path)
        source = "\n".join(face_sprite_lines(self.root))
        self.assertIn(f"FACE_ROW_COUNT = {rows};", source)
        self.assertNotIn("static_assert(NPC_ID_LIMIT", source)
        present = re.search(r"FACE_PRESENT\[\] = \{([^}]*)\}", source).group(1).split(", ")
        self.assertEqual(len(present), rows)
        self.assertEqual(present[0], "0")  # NPC_NONE has no portrait
        self.assertEqual(present[1], "1")
        # A portrait that is all black counts as absent.
        image.paste(Image.new("RGBA", (64, 32), (0, 0, 0, 255)), (0, 32))
        image.save(path)
        edited = re.search(r"FACE_PRESENT\[\] = \{([^}]*)\}", "\n".join(face_sprite_lines(self.root)))
        self.assertEqual(edited.group(1).split(", ")[1], "0")

    def test_face_catalog_does_not_supply_dialog_portraits(self):
        path = self.root / "assets/images/faces32.png"
        path.with_suffix(".json").unlink()
        image = Image.new("RGBA", (128, 128), (0, 0, 0, 255))
        for pixel in ((64, 0), (127, 127)):
            image.putpixel(pixel, (255, 255, 255, 255))
        image.save(path)
        self.assertEqual(read_face_frames(self.root), [["." * 32] * 32] * 2)
        image.putpixel((0, 64), (255, 255, 255, 255))
        image.save(path)
        frames = read_face_frames(self.root)
        self.assertEqual(len(frames), 6)
        self.assertEqual(frames[4][0], "#" + "." * 31)
        self.assertTrue(all("#" not in "".join(frame) for frame in frames[:4] + frames[5:]))

    def test_face_assignments_select_rows_and_pairs_in_npc_id_order(self):
        path = self.root / "assets/images/faces32.png"
        image = Image.new("RGBA", (128, 128), (0, 0, 0, 255))
        for pixel in ((64, 0), (127, 127), (0, 32)):
            image.putpixel(pixel, (255, 255, 255, 255))
        image.save(path)
        assignments = path.with_suffix(".json")
        assignments.write_text("[null, [3, 1], null, [0, 1]]", encoding="utf-8")
        frames = read_face_frames(self.root)
        self.assertEqual(len(frames), 8)
        self.assertEqual(frames[3][31], "." * 31 + "#")
        self.assertEqual(frames[6][0], "#" + "." * 31)
        self.assertEqual(sum(row.count("#") for frame in frames for row in frame), 2)
        for invalid in ("[null, [4, 1]]", "[null, [3, 2]]"):
            assignments.write_text(invalid, encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "NPC ID 1 must select an in-bounds"):
                read_face_frames(self.root)

    def test_face_sheet_is_validated(self):
        path = self.root / "assets/images/faces32.png"
        original = Image.open(path).convert("RGBA")
        for image in [
            original.crop((0, 0, 48, original.height)),
            original.crop((0, 0, original.width, original.height - 8)),
        ]:
            image.save(path)
            with self.assertRaisesRegex(ValueError, "expected a PNG in 64-pixel column pairs"):
                read_face_frames(self.root)
        for pixel, color in [((0, 0), (0, 0, 0, 0)), ((1, 1), (128, 128, 128, 255))]:
            edited = original.copy()
            edited.putpixel(pixel, color)
            edited.save(path)
            with self.assertRaisesRegex(ValueError, "opaque black and white"):
                read_face_frames(self.root)

    def test_prompt_sprites_match_the_sheet(self):
        source = shipped()["sprites.cpp"]
        self.assertIn("static_assert(PROMPT_FRAME_COUNT == 4,", source)
        body = source.split(" PROMPT_SPRITES[] = {", 1)[1].split("};", 1)[0]
        body = re.sub(r"//[^\n]*", "", body)
        data = [int(v, 0) for v in re.findall(r"0x[0-9a-f]+|\b\d+\b", body)]
        self.assertEqual(data[:2], [7, 7])
        # One page of seven columns per frame.
        self.assertEqual(len(data), 2 + 4 * 7)
        image = Image.open(self.root / "assets" / "images" / "dialog_prompts7.png").convert("RGBA")
        for frame in range(4):
            for x in range(7):
                byte = data[2 + frame * 7 + x]
                self.assertEqual(byte >> 7, 0)  # the bit below the last row is padding
                for y in range(7):
                    r = image.getpixel((frame * 7 + x, y))[0]
                    self.assertEqual((byte >> y) & 1, bool(r))

    def test_prompt_sheet_is_validated(self):
        path = self.root / "assets/images/dialog_prompts7.png"
        original = Image.open(path).convert("RGBA")
        self.assertEqual(original.size, (28, 7))
        for image in [original.crop((0, 0, 21, 7)), original.crop((0, 0, 28, 6))]:
            image.save(path)
            with self.assertRaisesRegex(ValueError, "expected a PNG 28 pixels wide"):
                read_prompt_frames(self.root)
        for pixel, color in [((0, 0), (0, 0, 0, 0)), ((1, 1), (128, 128, 128, 255))]:
            edited = original.copy()
            edited.putpixel(pixel, color)
            edited.save(path)
            with self.assertRaisesRegex(ValueError, "opaque black and white"):
                read_prompt_frames(self.root)

    def test_overlay_phase_sheets(self):
        source = shipped()["sprites.cpp"]
        frames = len(read_overlay_frames(ROOT)[0][0])
        self.assertIn(f"static_assert(OVERLAY_FRAME_COUNT == {frames},", source)
        sheets = ["OVERLAY_SPRITES"] + [f"OVERLAY_SPRITES_PHASE{p}" for p in range(1, TILE_PHASES)]
        for phase, name in enumerate(sheets):
            if phase:
                self.assertIn(f"case {phase}: return {name};", source)
            body = source.split(" " + name + "[] = {", 1)[1].split("};", 1)[0]
            body = re.sub(r"//[^\n]*", "", body)
            data = [int(v, 0) for v in re.findall(r"0x[0-9a-f]+|\b\d+\b", body)]
            self.assertEqual(data[:2], [16, 16])
            # Interleaved image and mask bytes, as plus-mask sprites are.
            self.assertEqual(len(data), 2 + frames * 64)
            file = "overlay16.png" if not phase else f"overlay16_phase{phase}.png"
            image = Image.open(ROOT / "assets/images" / file).convert("RGBA")
            if not phase:
                base = image
            for frame in range(frames):
                # A fully transparent phase cell inherits the whole base frame.
                left, top = frame % 8 * 16, frame // 8 * 16
                box = (left, top, left + 16, top + 16)
                sheet = image if image.crop(box).getchannel("A").getbbox() else base
                for y in range(16):
                    for x in range(16):
                        r, _, _, a = sheet.getpixel((left + x, top + y))
                        offset = 2 + frame * 64 + (y // 8 * 16 + x) * 2
                        self.assertEqual((data[offset] >> (y % 8)) & 1, bool(r and a))
                        self.assertEqual((data[offset + 1] >> (y % 8)) & 1, bool(a))

    def test_overlay_layers_repeat_and_are_validated(self):
        images = self.root / "assets/images"
        base = Image.open(images / "overlay16.png").convert("RGBA")
        phases = read_overlay_frames(self.root)
        count = len(phases[0][0])
        # A transparent cell in a layer repeats the base frame, and so does a missing layer.
        layer = Image.open(images / "overlay16_phase1.png").convert("RGBA")
        layer.paste((0, 0, 0, 0), (0, 0, 16, 16))
        layer.save(images / "overlay16_phase1.png")
        (images / "overlay16_phase3.png").unlink()
        edited = read_overlay_frames(self.root)
        self.assertEqual(edited[1][0][0], phases[0][0][0])
        self.assertEqual(edited[1][0][1], phases[1][0][1])
        self.assertEqual(edited[3], phases[0])
        # A layer has the base sheet's size and draws only its frames; the base leaves no gap.
        layer.crop((0, 0, layer.width, 16)).save(images / "overlay16_phase1.png")
        with self.assertRaisesRegex(ValueError, "size of overlay16.png"):
            read_overlay_frames(self.root)
        extra = Image.open(images / "overlay16_phase2.png").convert("RGBA")
        # Remove the last base frame to test an extra phase cell even on a full sheet.
        left, top = (count - 1) % 8 * 16, (count - 1) // 8 * 16
        box = (left, top, left + 16, top + 16)
        base.paste((0, 0, 0, 0), box)
        base.save(images / "overlay16.png")
        layer.paste((0, 0, 0, 0), box)
        extra.putpixel((left, top), (255, 255, 255, 255))
        layer.save(images / "overlay16_phase1.png")
        extra.save(images / "overlay16_phase2.png")
        with self.assertRaisesRegex(ValueError, "only the frames of overlay16.png"):
            read_overlay_frames(self.root)
        gap = base.copy()
        gap.paste((0, 0, 0, 0), (16, 0, 32, 16))
        gap.save(images / "overlay16.png")
        with self.assertRaisesRegex(ValueError, "no blank frame"):
            read_overlay_frames(self.root)

    def test_battle_target_sheet_is_validated(self):
        path = self.root / "assets/images/battle_targets16.png"
        original = Image.open(path).convert("RGBA")
        self.assertEqual(original.size, (64, 32))
        self.assertIn(
            "static_assert(BATTLE_TARGET_ATTACK + BATTLE_TARGET_FRAMES == 8,",
            shipped()["sprites.cpp"],
        )
        for image in [original.crop((0, 0, 48, 32)), original.crop((0, 0, 64, 16))]:
            image.save(path)
            with self.assertRaisesRegex(ValueError, "expected a PNG 64 pixels wide"):
                read_battle_target_frames(self.root)
        for pixel, color in [((0, 0), (0, 0, 0, 127)), ((1, 1), (128, 128, 128, 255))]:
            edited = original.copy()
            edited.putpixel(pixel, color)
            edited.save(path)
            with self.assertRaisesRegex(ValueError, "binary monochrome and alpha"):
                read_battle_target_frames(self.root)

    def test_battle_arrow_sheet_is_validated(self):
        path = self.root / "assets/images/battle_arrows16.png"
        original = Image.open(path).convert("RGBA")
        self.assertEqual(original.size, (64, 16))
        self.assertIn(
            "static_assert(BATTLE_ARROW_FRAMES == 4,", shipped()["sprites.cpp"]
        )
        original.crop((0, 0, 48, 16)).save(path)
        with self.assertRaisesRegex(ValueError, "expected a PNG 64 pixels wide"):
            read_battle_arrow_frames(self.root)

    def test_battle_damage_sheet_is_validated(self):
        path = self.root / "assets/images/battle_damage16.png"
        original = Image.open(path).convert("RGBA")
        self.assertEqual(original.size, (160, 160))
        self.assertIn(
            "static_assert(BATTLE_DAMAGE_FRAMES == 99,", shipped()["sprites.cpp"]
        )

        def cell_pixel(damage, x, y):
            return damage % 10 * 16 + x, damage // 10 * 16 + y

        # Each burst is a black outline around a white outline around the black middle.
        # Row 4 is the border above the digit, so it crosses every layer and no digit pixel.
        for damage in range(100):
            runs = []
            for x in range(16):
                layer = original.getpixel(cell_pixel(damage, x, 4))[::3]
                if not runs or runs[-1] != layer:
                    runs.append(layer)
            transparent, black, white = (0, 0), (0, 255), (255, 255)
            self.assertEqual(runs, [transparent, black, white, black, white, black, transparent])

        def glyph(damage, left):
            return [
                "".join(
                    "#" if original.getpixel(cell_pixel(damage, left + x, y))[0] else "."
                    for x in range(3)
                )
                for y in range(5, 10)
            ]

        digits = [glyph(d, 6) for d in range(10)]
        self.assertEqual(digits[0], ["###", "#.#", "#.#", "#.#", "###"])
        self.assertEqual(digits[1], [".#.", "##.", ".#.", ".#.", "###"])
        for damage in range(10, 100):
            self.assertEqual(glyph(damage, 4), digits[damage // 10])
            self.assertEqual(glyph(damage, 8), digits[damage % 10])
        # The one-pixel border and the space between two digits must stay black.
        for damage, x, y in [(1, 5, 4), (2, 9, 10), (9, 5, 7), (99, 7, 7)]:
            edited = original.copy()
            edited.putpixel(cell_pixel(damage, x, y), (255, 255, 255, 255))
            edited.save(path)
            with self.assertRaisesRegex(ValueError, "one-pixel black border"):
                read_battle_damage_frames(self.root)
        # Only the number may differ within a burst size, and every label is unique.
        edited = original.copy()
        edited.putpixel(cell_pixel(4, 7, 1), (0, 0, 0, 255))
        edited.save(path)
        with self.assertRaisesRegex(ValueError, "same burst in every frame"):
            read_battle_damage_frames(self.root)
        edited = original.copy()
        edited.paste(original.crop((16, 0, 32, 16)), cell_pixel(2, 0, 0))
        edited.save(path)
        with self.assertRaisesRegex(ValueError, "its own digit"):
            read_battle_damage_frames(self.root)
        original.crop((0, 0, 144, 160)).save(path)
        with self.assertRaisesRegex(ValueError, "expected a PNG 160 pixels wide"):
            read_battle_damage_frames(self.root)

    def test_battle_arrows_point_in_direction_order(self):
        image = Image.open(self.root / "assets/images/battle_arrows16.png").convert("RGBA")

        def white(index):
            return {
                (x, y)
                for y in range(16)
                for x in range(16)
                if image.getpixel((index * 16 + x, y)) == (255, 255, 255, 255)
            }

        east = white(1)
        # West mirrors east; north and south are east turned a quarter each way.
        self.assertEqual(white(3), {(15 - x, y) for x, y in east})
        self.assertEqual(white(0), {(y, 15 - x) for x, y in east})
        self.assertEqual(white(2), {(15 - y, x) for x, y in east})
        # The head (the white pixel farthest along the flight) is at the far end of each frame.
        self.assertEqual(max(x for x, _ in east), 14)
        self.assertEqual(min(y for _, y in white(0)), 1)

    def test_battle_target_frames_pulse_and_bracket(self):
        image = Image.open(self.root / "assets/images/battle_targets16.png").convert("RGBA")

        def frame(index):
            return [
                [image.getpixel(((index % 4) * 16 + x, (index // 4) * 16 + y)) for x in range(16)]
                for y in range(16)
            ]

        def opaque(pixels):
            return sum(1 for row in pixels for _, _, _, a in row if a)

        for index in range(8):
            pixels = frame(index)
            # Each frame is mirror-symmetric, so the pulse grows and shrinks evenly.
            for y in range(16):
                for x in range(16):
                    self.assertEqual(pixels[y][x], pixels[y][15 - x], index)
                    self.assertEqual(pixels[y][x], pixels[15 - y][x], index)
            colors = {(r, a) for row in pixels for r, _, _, a in row}
            self.assertIn((255, 255), colors, index)  # Opaque white.
            self.assertIn((0, 255), colors, index)  # Opaque black outline.
        # Movement diamonds grow from small to large and back, inside a three-pixel transparent margin.
        self.assertEqual([opaque(frame(i)) for i in range(4)], [24, 40, 60, 40])
        self.assertEqual(frame(1), frame(3))
        for index in range(4):
            pixels = frame(index)
            margin = [
                pixels[y][x][3] for y in range(16) for x in range(16) if min(x, y, 15 - x, 15 - y) < 3
            ]
            self.assertTrue(all(a == 0 for a in margin), index)
        # Attack brackets move in one pixel per step, and the centre of the tile stays transparent.
        for index in range(4, 8):
            pixels = frame(index)
            centre = [pixels[y][x][3] for y in range(6, 10) for x in range(6, 10)]
            self.assertTrue(all(a == 0 for a in centre), index)
        self.assertEqual(frame(5), frame(7))
        expanded, neutral, contracted = frame(4), frame(5), frame(6)
        self.assertEqual(expanded[1][1], (255, 255, 255, 255))
        self.assertEqual(expanded[0][0], (0, 0, 0, 255))
        self.assertEqual(neutral[2][2], (255, 255, 255, 255))
        self.assertEqual(neutral[1][1], (0, 0, 0, 255))
        self.assertEqual(contracted[3][3], (255, 255, 255, 255))
        self.assertEqual(contracted[2][2], (0, 0, 0, 255))

    def test_cursor_plus_masks_match_cursor22(self):
        source = shipped()["sprites.cpp"]
        body = source.split(" CURSOR_SPRITES[] = {", 1)[1].split("};", 1)[0]
        body = re.sub(r"//[^\n]*", "", body)
        data = [int(v, 0) for v in re.findall(r"0x[0-9a-f]+|\b\d+\b", body)]
        self.assertEqual(data[:2], [22, 22])
        # Three pages of 22 columns per frame, each byte paired with its mask.
        stride = 3 * 22 * 2
        self.assertEqual(len(data), 2 + 4 * stride)
        image = Image.open(self.root / "assets" / "images" / "cursor22.png").convert("RGBA")
        for frame in range(4):
            for page in range(3):
                for x in range(22):
                    offset = 2 + frame * stride + (page * 22 + x) * 2
                    for bit in range(8):
                        y = page * 8 + bit
                        bits = ((data[offset] >> bit) & 1, (data[offset + 1] >> bit) & 1)
                        if y >= 22:
                            self.assertEqual(bits, (0, 0))
                            continue
                        r, _, _, a = image.getpixel((frame * 22 + x, y))
                        self.assertEqual(bits, (int(bool(r and a)), int(bool(a))))

    def test_sign_relocation_crosses_chunk(self):
        tx, ty = self.tile_of("AldenSign")
        before = export_world(self.root)
        nx = (tx // 8 + 1) * 8  # The first tile of the next chunk column.
        self.move_to(self.sign(), nx, ty)
        self.write()
        after = export_world(self.root)
        self.assertIn(f"AldenSign{{1, {tx}, {ty}}}", before["map_positions.h"])
        self.assertIn(f"AldenSign{{1, {nx}, {ty}}}", after["map_positions.h"])
        self.assertIn("MapSite<positions::AldenSign, MapOperation_fixture_sign>",
                      after["map_handler_catalog.h"])

    def test_maximum_map_and_high_chunk_index(self):
        width, height = MAX_WIDTH, MAX_HEIGHT
        self.dimensions(width, height)
        self.move_to(self.sign(), width - 1, height - 1)
        self.write()
        result = export_world(self.root)
        columns, rows = -(-width // 8), -(-height // 4)
        self.assertIn(f"AldenSign{{1, {width - 1}, {height - 1}}}", result["map_positions.h"])
        self.assertIn(f"OUTDOOR_CHUNK_COLUMNS = {columns}", result["world_assets.h"])
        self.assertIn(f"OUTDOOR_CHUNK_ROWS = {rows}", result["world_assets.h"])
        last = (rows - 1) * columns + columns - 1
        self.assertEqual(last, 1859)
        self.assertIn(f"{{1, {width}, {height}, {columns}, {rows}}}", result["world_assets.h"])
        data = (
            result["map_assets.cpp"]
            .split("OUTDOOR_TILES[] = {", 1)[1]
            .split("};", 1)[0]
        )
        self.assertEqual(len(re.findall(r"\d+", data)), width * height)

    def test_row_major_map_without_chunk_padding(self):
        # Leave space for the named outdoor markers, with a partial chunk on each axis.
        width, height = 23, 15
        self.dimensions(width, height)
        spawn = self.fit_objects(width, height)
        gids = [1 + i % 255 for i in range(width * height)]
        # Use a passable spawn and a continuous pattern across handler chunks.
        gids[spawn[1] * width + spawn[0]] = 7
        self.tree.find("layer/data").text = ",".join(map(str, gids))
        self.write()
        result = export_world(self.root)
        body = (
            result["map_assets.cpp"]
            .split("OUTDOOR_TILES[] = {", 1)[1]
            .split("};", 1)[0]
        )
        data = list(map(int, re.findall(r"\d+", body)))
        self.assertEqual(len(data), width * height)
        self.assertEqual(data, [gid - 1 for gid in gids])

    def test_rectangle_expansion_at_four_chunks(self):
        # A two-by-two rectangle whose top-left tile sits just before a chunk corner.
        tx, ty = self.tile_of("AldenSign")
        bx, by = (tx // 8 + 1) * 8, (ty // 4 + 1) * 4
        rx, ry = bx - 1, by - 1
        sign = self.sign()
        sign.set("x", str(16 * rx))
        sign.set("y", str(16 * ry))
        sign.set("width", "32")
        sign.set("height", "32")
        group = self.tree.find("objectgroup[@name='Logic']")
        unnamed = ET.SubElement(group, "object", x="16", y="16", width="16", height="32")
        ET.SubElement(ET.SubElement(unnamed, "properties"), "property",
                      name="handler", value="fixture_sign")
        private = f"GENERATED_REGION_1_{len(group.findall('object')) - 1}"
        self.write()
        result = export_world(self.root)
        self.assertIn(f"AldenSignRegion{{{{1, {rx}, {ry}}}, 2, 2}}", result["map_positions.h"])
        self.assertNotIn("TilePos AldenSign_", result["map_positions.h"])
        self.assertNotIn("TilePos RunicCaveRooms_", result["map_positions.h"])
        self.assertIn("TileRegion CrystalCaveRockCRegion", result["map_positions.h"])
        self.assertNotIn("TilePos CrystalCaveRockC{", result["map_positions.h"])
        catalog = result["map_handler_catalog.h"]
        offsets = [
            catalog.index(
                f"MapSite<positions::AldenSignRegion.tile_at({dx}, {dy}), MapOperation_fixture_sign>"
            )
            for dx, dy in ((0, 0), (1, 0), (0, 1), (1, 1))
        ]
        self.assertEqual(offsets, sorted(offsets))
        self.assertIn(f"TileRegion {private}{{{{1, 1, 1}}, 1, 2}}", result["handler_defaults.h"])
        self.assertNotIn(private, result["map_positions.h"])
        for dy in (0, 1):
            self.assertIn(f"MapSite<{private}.tile_at(0, {dy}), MapOperation_fixture_sign>", catalog)

    def test_fractional_rectangle_edges(self):
        tx, ty = self.tile_of("AldenSign")
        bx, by = (tx // 8 + 1) * 8, (ty // 4 + 1) * 4
        rx, ry = bx - 1, by - 1
        self.sign().set("x", str(16 * rx + 15.9))
        self.sign().set("y", str(16 * ry + 15.9))
        self.sign().set("width", "0.2")
        self.sign().set("height", "0.2")
        self.write()
        self.assertIn(
            f"AldenSignRegion{{{{1, {rx}, {ry}}}, 2, 2}}",
            export_world(self.root)["map_positions.h"],
        )

    def test_companion_exclusion_rectangles(self):
        layer = ET.SubElement(self.tree.getroot(), "objectgroup", name="Companion Exclusions")
        first = ET.SubElement(layer, "object", x="16", y="32", width="32", height="16")
        ET.SubElement(layer, "object", x="32", y="32", width="16", height="32")
        self.write()
        maps, _, _ = load_world(self.root)
        outdoor = next(m for m in maps if m.symbol == "OUTDOOR")
        self.assertEqual(outdoor.companion_exclusions, [(1, 2, 2, 1), (2, 2, 1, 2)])
        logic = self.tree.find("objectgroup[@name='Logic']")
        self.assertEqual(len(outdoor.objects), len(logic.findall("object")))
        output = export_world(self.root)["map_assets.cpp"]
        self.assertIn("{1, 2, 2, 2, OUTDOOR_COMPANION_EXCLUSION_CELLS}", output)
        self.assertIn("OUTDOOR_COMPANION_EXCLUSION_CELLS[] = {\n    1, 1, 0, 1,", output)
        first.set("x", "17")
        self.fails("companion exclusions must be unnamed tile-aligned rectangles")

    def test_safe_spawn_and_duplicate_names(self):
        self.tree.find("properties/property[@name='spawn']").set("value", "AldenSign")
        self.fails("tiles without collision")
        self.tree.find("properties/property[@name='spawn']").set("value", "PlayerStart")
        self.sign().set("name", "PlayerStart")
        self.fails("duplicate world location")

    def test_reject_map_dimensions_and_8_pixel_maps(self):
        for width, height in ((0, 12), (241, 12), (18, 249), (256, 256)):
            self.dimensions(width, height)
            self.fails("240x248")
        self.dimensions(18, 12)
        self.tree.getroot().set("tilewidth", "8")
        self.fails("16x16")

    def test_flips_compression_and_object_contract(self):
        payload = self.tree.find("layer/data")
        original = payload.text
        payload.text = str(0x80000001) + original[original.index(",") :]
        self.fails("flipped/rotated")
        payload.text = original
        payload.set("compression", "zlib")
        self.fails("uncompressed finite CSV")
        del payload.attrib["compression"]
        self.sign().set("type", "Sign")
        self.fails("object types")

    def test_default_handlers_and_private_points(self):
        group = self.tree.find("objectgroup[@name='Logic']")
        for name in ("Pending", None):
            attributes = dict(x="216", y="152")
            if name:
                attributes["name"] = name
            obj = ET.SubElement(group, "object", **attributes)
            ET.SubElement(
                ET.SubElement(obj, "properties"),
                "property",
                name="handler",
                value="pending_action",
            )
        self.write()
        result = export_world(self.root)
        self.assertEqual(
            result["handler_defaults.h"].count(
                "EmptyHandler pending_action(Tag<POS, STAGE>) { return {}; }"
            ),
            1,
        )
        self.assertIn(
            "MapSite<positions::Pending, MapOperation_pending_action>", result["map_handler_catalog.h"]
        )
        self.assertIn("GENERATED_TILE_1_", result["handler_defaults.h"])
        self.assertNotIn("GENERATED_TILE", result["map_positions.h"])
        for name in ("Handler", "POS", "STAGE", "Tag", "Dialog"):
            self.sign().find("properties/property").set("value", name)
            self.fails("conflicts with the generated Handler")

    def test_route_markers_and_ids(self):
        # The authored routes are content. Without them the test numbers its own.
        for path in (self.root / "assets/maps").glob("*.tmx"):
            tree = ET.parse(path)
            for group in tree.getroot().findall("objectgroup"):
                if group.get("name") == "Routes":
                    tree.getroot().remove(group)
                    tree.write(path, encoding="utf-8", xml_declaration=True)
        sx, sy = self.tile_of("PlayerStart")
        group = ET.SubElement(self.tree.getroot(), "objectgroup", name="Routes")
        route = ET.SubElement(group, "object", name="TestRoute", x=str(16 * sx + 8), y=str(16 * sy + 8))
        line = ET.SubElement(route, "polyline", points="0,0 0,16")
        self.write()
        result = export_world(self.root)
        self.assertIn("TestRoute = 1", result["npc_routes.h"])
        self.assertIn(f"{{{sx}, {sy}}}", result["npc_routes.cpp"])
        self.assertIn(f"{{{sx}, {sy + 1}}}", result["npc_routes.cpp"])
        route.set("x", str(16 * sx + 8.5))
        self.write()
        self.assertEqual(result, export_world(self.root))
        route.set("x", str(16 * sx))
        self.fails("inside tile boundaries")
        route.set("x", str(16 * sx + 8))
        line.set("points", "0,0")
        self.fails("2..255")

def write_handler_fixture(output):
    output.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(
        prefix="handler-fixture-", dir=output.parent
    ) as temp:
        root = Path(temp)
        shutil.copytree(ROOT / "assets", root / "assets")
        path = root / "assets/maps/outdoor.tmx"
        tree = ET.parse(path)
        group = tree.find("objectgroup[@name='Logic']")
        field = tree.find(".//object[@name='ElizaGarden']")
        fx, fy = int(float(field.get("x"))) // 16, int(float(field.get("y"))) // 16
        for name in ("Pending0", "Pending1", None):
            obj = ET.SubElement(
                group,
                "object",
                x=str(16 * fx + 8),
                y=str(16 * fy + 8),
                **({"name": name} if name else {}),
            )
            ET.SubElement(
                ET.SubElement(obj, "properties"),
                "property",
                name="handler",
                value="pending_action",
            )
        tree.write(path, encoding="utf-8", xml_declaration=True)
        for name, content in export_world(root).items():
            (output / name).write_text(content, encoding="utf-8", newline="\n")


class CollisionOverlay(unittest.TestCase):
    def test_pixel_rule_counts_and_quadrants(self):
        # The top half covers 128 pixels. Each quadrant nibble covers 64 pixels with
        # diagonal centers shared by two triangles, so a single full quadrant is 64.
        self.assertEqual(sum(collision_pixel_solid(0x00FF, x, y) for x in range(16) for y in range(16)), 128)
        self.assertEqual(sum(collision_pixel_solid(0xF000, x, y) for x in range(16) for y in range(16)), 64)
        self.assertEqual(sum(collision_pixel_solid(0xFFFF, x, y) for x in range(16) for y in range(16)), 256)
        self.assertTrue(collision_pixel_solid(0x0001, 4, 0) and not collision_pixel_solid(0x0001, 0, 4))

    def test_ramps_are_clean_diagonals(self):
        # 0xF660 is solid where x + y >= 15, and 0xCF0C is solid where y >= x.
        for y in range(16):
            for x in range(16):
                self.assertEqual(collision_pixel_solid(0xF660, x, y), x + y >= 15, (x, y))
                self.assertEqual(collision_pixel_solid(0xCF0C, x, y), y >= x, (x, y))
                # 0xC600 is the triangle below the center and the two bottom corners.
                self.assertEqual(collision_pixel_solid(0xC600, x, y), 2 * y - 15 >= abs(2 * x - 15), (x, y))

    def test_overlay_is_current_png(self):
        image_path = ROOT / COLLISION_OVERLAY
        self.assertTrue(image_path.exists())
        with image_path.open("rb") as handle:
            self.assertEqual(handle.read(8), b"\x89PNG\r\n\x1a\n")
        self.assertEqual(image_path.read_bytes(), collision_overlay(ROOT))

    def test_overlays_of_other_tilesets_are_current(self):
        overlays = tileset_overlays(ROOT)
        self.assertIn("assets/images/tiles16_house_collision.png", overlays)
        for name, data in overlays.items():
            self.assertEqual((ROOT / name).read_bytes(), data, name)


class MapPreviews(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.previews = map_previews(ROOT)

    def test_previews_are_current_pngs(self):
        for name, data in self.previews.items():
            self.assertEqual(data[:8], b"\x89PNG\r\n\x1a\n", name)
            self.assertEqual((ROOT / name).read_bytes(), data, name)

    def test_each_tile_is_its_atlas_cell_at_native_size(self):
        maps, _, _ = load_world(ROOT)
        previews = self.previews
        frames = overlay_frame_names(ROOT)
        overlay = Image.open(ROOT / "assets/images/overlay16.png").convert("RGBA")
        for m in maps:
            # Each map is drawn from the atlas of its own tileset.
            atlas = Image.open(next(iter(m.tiles.values()))["image"]).convert("L")
            name = map_preview_path(m.symbol)
            image = Image.open(io.BytesIO(previews[name])).convert("L")
            self.assertEqual(image.size, (m.width * 16, m.height * 16), name)
            # The ground decorations that the overlay always lays on the map.
            decor = {(p["tx"], p["ty"]): frames.index(o["handler"][len(DECOR_HANDLER):].upper())
                     for o in m.objects if (o["handler"] or "").startswith(DECOR_HANDLER)
                     for p in o["points"]}
            outside = OUTSIDE_PREVIEW_GRAY if m.tileset == "world" else 0
            for index, runtime in enumerate(m.data):
                x, y = index % m.width * 16, index // m.width * 16
                cell = image.crop((x, y, x + 16, y + 16)).tobytes()
                if runtime == 255:
                    self.assertEqual(set(cell), {outside}, (name, x, y))
                    continue
                left, top = runtime % 16 * 16, runtime // 16 * 16
                expected = atlas.crop((left, top, left + 16, top + 16))
                frame = decor.get((x // 16, y // 16))
                if frame is not None:
                    left, top = frame % 8 * 16, frame // 8 * 16
                    art = overlay.crop((left, top, left + 16, top + 16))
                    expected.paste(art.convert("L"), (0, 0), art)
                self.assertEqual(cell, expected.tobytes(), (name, x, y, runtime))


class MusicLayer(unittest.TestCase):
    """The rules of the painted music zones. The shipped maps cover the loader's part."""

    # The tiles of the music tileset, as a map that holds it at GID 257 numbers them.
    ZONES = {
        257 + tile: zone
        for tile, zone in music_zone_names(ROOT / "assets/tilesets/music_zones.tsx").items()
    }

    def paint(self, tiles):
        """The chunks of a 32x8 layer with the given {(x, y): gid} painted."""
        chunks = {}
        gids = [tiles.get((x, y), 0) for y in range(8) for x in range(32)]
        paint_chunks(chunks, gids, 32, self.ZONES, "map")
        return chunks

    def test_paints_whole_chunks_in_any_shape(self):
        # One tile claims its whole 8x4 chunk, and the chunks need not form a rectangle.
        self.assertEqual(
            self.paint({(0, 0): 258, (7, 3): 258, (8, 0): 258, (15, 7): 258, (31, 7): 260}),
            {(0, 0): "VILLAGE", (1, 0): "VILLAGE", (1, 1): "VILLAGE", (3, 1): "DREAD"},
        )

    def test_chunk_has_one_zone(self):
        with self.assertRaisesRegex(ValueError, "painted with both VILLAGE and CAVE"):
            self.paint({(0, 0): 258, (7, 3): 259})

    def test_tile_needs_a_zone(self):
        with self.assertRaisesRegex(ValueError, "paints no music zone"):
            self.paint({(0, 0): 263})


if __name__ == "__main__":
    if len(sys.argv) == 3 and sys.argv[1] == "--write-handler-fixture":
        write_handler_fixture(Path(sys.argv[2]))
    else:
        unittest.main()
