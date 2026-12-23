"""Deterministic finite TMX/TSX -> native C++20/AVM program assets."""

import argparse
import io
import json
import math
import re
import xml.etree.ElementTree as ET
from dataclasses import dataclass
from decimal import ROUND_CEILING, Decimal, InvalidOperation
from pathlib import Path

from PIL import Image, ImageChops, ImageDraw, ImageFilter

ROOT = Path(__file__).resolve().parents[1]
TILE_SIZE = 16
ACTOR_COLUMNS = 12  # Three north, east, south and west frames per character row.
CHUNK_WIDTH, CHUNK_HEIGHT = 8, 4


def require(ok, where, message):
    if not ok:
        raise ValueError(f"{where}: {message}")


def identifier(value, where):
    keywords = set(
        "alignas alignof and and_eq asm auto bitand bitor bool break case catch char char16_t char32_t class compl const constexpr const_cast continue decltype default delete do double dynamic_cast else enum explicit export extern false float for friend goto if inline int long mutable namespace new noexcept not not_eq nullptr operator or or_eq private protected public register reinterpret_cast return short signed sizeof static static_assert static_cast struct switch template this thread_local throw true try typedef typeid typename union unsigned using virtual void volatile wchar_t while xor xor_eq".split()
    )
    require(
        isinstance(value, str)
        and bool(re.fullmatch(r"[A-Za-z][A-Za-z0-9_]*", value))
        and value not in keywords,
        where,
        f"invalid C++ identifier {value!r}",
    )
    return value


def properties(node, where):
    result = {}
    for prop in node.findall("properties/property"):
        name, value = prop.get("name"), prop.get("value", prop.text or "")
        require(name not in result, where, f"duplicate property {name}")
        kind = prop.get("type", "string")
        if kind in ("int", "object"):
            value = int(value)
        elif kind == "bool":
            require(value in ("true", "false"), where, f"invalid boolean {name}")
            value = value == "true"
        else:
            require(kind == "string", where, f"unsupported property type {kind}")
        result[name] = value
    return result


def integer(node, key, where, default=None):
    text = node.get(key, default)
    try:
        value = float(text)
        require(value.is_integer(), where, f"{key} must be integral")
        return int(value)
    except (TypeError, ValueError):
        raise ValueError(f"{where}: {key} must be an integer, got {text!r}") from None


# One byte per pixel to the text of a bitmap row: '.' where it is zero, '#' elsewhere.
INK = bytes.maketrans(bytes(range(256)), b"." + b"#" * 255)
BINARY_COLORS = {(r, r, r, a) for r in (0, 255) for a in (0, 255)}


def only_colors(image, allowed):
    """Whether every pixel of an RGBA image is one of the `allowed` values."""
    colors = image.getcolors(len(allowed))
    return colors is not None and all(color in allowed for _, color in colors)


def ink_rows(band, left=0, top=0, width=None, height=None):
    """A rectangle of a one-byte-per-pixel image as rows of '#' (nonzero) and '.'. Read whole
    rectangles with it: reading pixel by pixel dominates the export time."""
    width = band.width if width is None else width
    height = band.height if height is None else height
    text = band.crop((left, top, left + width, top + height)).tobytes().translate(INK).decode()
    return [text[y * width : (y + 1) * width] for y in range(height)]


def white_opaque(image):
    """The band of an RGBA image of binary pixels that is nonzero where white is drawn."""
    return ImageChops.darker(image.getchannel("R"), image.getchannel("A"))


# A tileset's animation frames live in optional layer atlases beside its atlas, so they take
# no atlas cells. Each layer has the atlas layout. A cell is either fully transparent, which
# leaves the tile unchanged in that layer, or fully opaque monochrome.
#   <atlas>_phase1.png to _phase3.png: the tile's art in phases 1 to 3 of the four-phase
#       cycle that every animated tile follows. Phase 0 is the atlas cell itself.
#   <atlas>_wind.png: the tile's art while a gust of wind passes over it.
TILE_PHASES = 4
# What the ambient effects may do on a tile, from the optional `ambient` property.
AMBIENT_CLASSES = (
    "none", "grass", "flowers", "water", "tree", "floor", "perch", "road", "steam",
    "cave", "crypt", "drip", "pool", "crystal", "ember",
)
WIND_CLASSES = ("grass", "flowers")


def tile_layer(path, where):
    """Cells of one layer atlas, by cell index, as rows of '#' and '.'. None for no file."""
    if not path.exists():
        return None
    with Image.open(path) as image:
        require(
            image.size == (16 * TILE_SIZE, 16 * TILE_SIZE),
            path,
            "a layer atlas has the 256x256 layout of its tileset atlas",
        )
        pixels = image.convert("RGBA")
    cells = {}
    alpha, red = pixels.getchannel("A"), pixels.getchannel("R")
    for index in range(256):
        left, top = index % 16 * TILE_SIZE, index // 16 * TILE_SIZE
        box = (left, top, left + TILE_SIZE, top + TILE_SIZE)
        if alpha.crop(box).getextrema()[1] == 0:
            continue
        require(
            index != 255
            and only_colors(pixels.crop(box), {(0, 0, 0, 255), (255, 255, 255, 255)}),
            path,
            f"layer cell 0x{index:02X} must be fully transparent or opaque monochrome, "
            "and cell 255 is reserved",
        )
        cells[index] = ink_rows(red, left, top, TILE_SIZE, TILE_SIZE)
    require(bool(cells), path, f"{where}: a layer atlas with no opaque cell must be removed")
    return cells


def tileset(path):
    node = ET.parse(path).getroot()
    require(
        node.tag == "tileset"
        and node.get("tilewidth") == node.get("tileheight") == "16",
        path,
        "expected an external 16x16 tileset",
    )
    require(
        not any(
            node.find(tag) is not None
            for tag in ("tileoffset", "transformations", "wangsets")
        ),
        path,
        "tile offsets, transformations and wangsets are unsupported",
    )
    name = node.get("name") or ""
    require(
        bool(re.fullmatch(r"[a-z][a-z0-9_]*", name)),
        path,
        f"tileset name {name!r} must be a lower-case identifier",
    )
    # The one tileset property: `sky` marks an outdoor tileset, where birds fly overhead.
    options = properties(node, path)
    require(
        set(options) <= {"sky"} and type(options.get("sky", False)) is bool,
        path,
        "the only tileset property is the bool sky",
    )
    count, columns = integer(node, "tilecount", path), integer(node, "columns", path)
    require(
        0 < count <= 256 and columns > 0,
        path,
        "tileset must have 1..256 cells; cell 255 is reserved",
    )
    image = node.find("image")
    require(image is not None, path, "atlas image required")
    image_path = (path.parent / image.get("source")).resolve()
    with Image.open(image_path) as pixels:
        require(
            pixels.size
            == (columns * TILE_SIZE, ((count + columns - 1) // columns) * TILE_SIZE),
            path,
            "image dimensions do not match the 16x16 atlas",
        )
        require(
            only_colors(pixels.convert("RGBA"), {(0, 0, 0, 255), (255, 255, 255, 255)}),
            path,
            "use opaque monochrome pixels",
        )
    records, local_ids = {}, set()
    for tile in node.findall("tile"):
        local = integer(tile, "id", path)
        require(
            0 <= local < count and local not in local_ids,
            path,
            "invalid/duplicate tile id",
        )
        local_ids.add(local)
        require(
            len(tile) == 1 and tile[0].tag == "properties",
            path,
            "Tiled tile animation and per-tile images are unsupported; draw animation "
            "frames in the phase atlases",
        )
        p = properties(tile, path)
        if local == 255:
            require(
                count == 256 and p == {"reserved": True},
                path,
                "cell 255 must be reserved",
            )
            continue
        runtime = p.get("runtime_id")
        require(
            type(runtime) is int and 0 <= runtime < 255,
            path,
            "explicit runtime_id 0..254 required",
        )
        require(
            type(p.get("collision")) is int and 0 <= p["collision"] <= 0xFFFF,
            path,
            "each tile needs an int collision property 0..65535",
        )
        require(
            type(p.get("portal")) is bool,
            path,
            "each tile needs a bool portal property",
        )
        ambient = p.get("ambient", "none")
        require(
            ambient in AMBIENT_CLASSES,
            path,
            f"ambient must be one of {', '.join(AMBIENT_CLASSES)}",
        )
        records[local] = dict(
            ambient=ambient,
            sky=options.get("sky", False),
            runtime=runtime,
            symbol=identifier(p.get("symbol"), path),
            collision=p["collision"],
            portal=int(p["portal"]),
            image=image_path,
            frame=local,
            columns=columns,
            tileset=name,
        )
    require(
        len(local_ids) == count and len(records) == min(count, 255),
        path,
        "declare metadata for every usable atlas tile and the reserved cell",
    )
    stem = image_path.with_suffix("")
    phases = [
        tile_layer(stem.with_name(f"{stem.name}_phase{phase}.png"), path)
        for phase in range(1, TILE_PHASES)
    ]
    wind = tile_layer(stem.with_name(f"{stem.name}_wind.png"), path)
    for local, record in records.items():
        # One entry per phase after the first: the cell's rows, or None to repeat the atlas.
        record["phases"] = [layer.get(local) if layer else None for layer in phases]
        record["wind"] = wind.get(local) if wind else None
        require(
            (record["wind"] is not None) == (record["ambient"] in WIND_CLASSES),
            path,
            f"tile 0x{local:02X}: exactly the grass and flowers tiles have a wind frame",
        )
    return records


@dataclass
class Map:
    area: int
    symbol: str
    width: int
    height: int
    columns: int
    rows: int
    data: list
    objects: list
    spawn: str
    routes: list
    companion_exclusions: list
    tileset: str = "world"
    tiles: dict = None
    # The chunks that the Music layer paints, as (column, row, zone).
    music: list = None


def tileset_prefix(name):
    """C++ prefix of a tileset's tile constants and tables. The world tileset has none."""
    return "" if name == "world" else name.upper() + "_"


# The tileset of static NPC images. It is not a terrain tileset: static_npc_frames reads it.
STATIC_NPC_TILESET = "npc_static.tsx"


# A map's optional tile layer of this name paints its music zones, with the zone tiles of this
# tileset. It is not terrain.
MUSIC_LAYER = "Music"
MUSIC_TILESET = "music_zones.tsx"


def music_zone_names(path):
    """The zone that each tile of the music tileset paints, keyed by the tile's local ID."""
    zones = {}
    for tile in ET.parse(path).getroot().findall("tile"):
        where = f"{path}: tile {tile.get('id')}"
        props = properties(tile, where)
        require(set(props) == {"zone"}, where, "a music tile has only the zone property")
        zone = identifier(props["zone"], where)
        require(zone.isupper(), where, "a zone is named in capitals")
        zones[integer(tile, "id", where)] = zone
    return zones


def paint_chunks(chunks, gids, width, zones, where):
    """Add to chunks, keyed by (column, row), the zones that a Music layer paints. A chunk takes
    the zone painted on any of its tiles, and has only one."""
    for index, gid in enumerate(gids):
        if not gid:
            continue
        require(gid in zones, where, f"GID {gid} paints no music zone")
        chunk = (index % width // CHUNK_WIDTH, index // width // CHUNK_HEIGHT)
        zone = chunks.setdefault(chunk, zones[gid])
        require(
            zone == zones[gid], where, f"chunk {chunk} is painted with both {zone} and {zones[gid]}"
        )


def terrain_tileset_paths(root):
    return [
        path
        for path in sorted((root / "assets/tilesets").glob("*.tsx"))
        if path.name not in (STATIC_NPC_TILESET, MUSIC_TILESET)
    ]


def tileset_order(names):
    """Tilesets in runtime index order: world first, then by name."""
    return sorted(set(names), key=lambda name: (name != "world", name))


def runtime_records(path):
    """A tileset's tile records keyed by runtime ID."""
    records = tileset(path)
    metadata = {tile["runtime"]: tile for tile in records.values()}
    require(len(metadata) == len(records), path, "duplicate runtime tile IDs")
    require(
        set(metadata) == set(range(len(metadata)))
        and len({t["symbol"] for t in metadata.values()}) == len(metadata),
        path,
        "runtime tile IDs must be dense from zero; tile symbols must be unique",
    )
    return metadata


def load_tilesets(root):
    """Every terrain tileset in assets/tilesets, by name, as records keyed by runtime ID. Maps
    and battlefields draw from them, so all of them are exported."""
    result = {}
    for path in terrain_tileset_paths(root):
        metadata = runtime_records(path)
        name = metadata[0]["tileset"]
        require(name not in result, path, f"two tilesets are named {name!r}")
        result[name] = metadata
    require(bool(result), root, "no tilesets in assets/tilesets")
    return result


def static_npc_frames(root=ROOT):
    """The static NPC images of npc_static.tsx as (symbols, frames, alpha masks). Frame i is
    tile i of the tileset, whose image is a sheet of 16x16 plus-mask cells."""
    path = root / "assets/tilesets" / STATIC_NPC_TILESET
    node = ET.parse(path).getroot()
    require(
        node.tag == "tileset"
        and node.get("name") == "npc_static"
        and node.get("tilewidth") == node.get("tileheight") == "16",
        path,
        "expected the 16x16 npc_static tileset",
    )
    count, columns = integer(node, "tilecount", path), integer(node, "columns", path)
    require(0 < count <= 255 and columns > 0, path, "1..255 static images")
    image = node.find("image")
    require(
        image is not None and Path(image.get("source")).name == "npc_static.png",
        path,
        "the static NPC images live in npc_static.png",
    )
    frames, masks = read_sprite_sheet("npc_static.png", columns, root)
    require(count <= len(frames), path, "the sheet holds fewer images than the tileset declares")
    records = {}
    for tile in node.findall("tile"):
        local = integer(tile, "id", path)
        require(0 <= local < count and local not in records, path, "invalid/duplicate tile id")
        p = properties(tile, path)
        require(set(p) == {"symbol"}, path, "a static image declares exactly the symbol property")
        records[local] = identifier(p["symbol"], path)
    require(
        set(records) == set(range(count)) and len(set(records.values())) == count,
        path,
        "declare every static image once with a unique symbol",
    )
    for index in range(count):
        require(any("#" in row for row in masks[index]), path, f"static image {index} is blank")
    return [records[index] for index in range(count)], frames[:count], masks[:count]


def load_world(root):
    """Maps, the world tileset's tile records, and the named locations. Each map uses one
    tileset and carries that tileset's records as its `tiles`. When no map uses the world
    tileset, the first tileset in use stands in for it."""
    maps, tilesets, names, route_names = [], {}, {}, set()
    loaded = {}  # Most maps share a tileset, and reading one is slow.
    for path in sorted((root / "assets/maps").glob("*.tmx")):
        node = ET.parse(path).getroot()
        require(
            node.tag == "map"
            and node.get("orientation") == "orthogonal"
            and node.get("infinite", "0") == "0"
            and node.get("renderorder", "right-down") == "right-down",
            path,
            "only finite orthogonal right-down maps are supported",
        )
        require(
            node.get("tilewidth") == node.get("tileheight") == "16",
            path,
            "tiles must be 16x16 pixels",
        )
        w, h = integer(node, "width", path), integer(node, "height", path)
        require(
            1 <= w <= 240 and 1 <= h <= 248,
            path,
            f"logical size {w}x{h} exceeds the 240x248 contract (width 248/256 is invalid)",
        )
        p = properties(node, path)
        area, symbol = p.get("area_id"), identifier(p.get("symbol"), path)
        require(
            type(area) is int
            and 1 <= area <= 255
            and all(m.area != area and m.symbol != symbol for m in maps),
            path,
            "unique explicit area_id 1..255 and symbol required",
        )
        gids = {}
        references = node.findall("tileset")
        music_references = [
            r for r in references if Path(r.get("source", "")).name == MUSIC_TILESET
        ]
        references = [r for r in references if r not in music_references]
        require(len(music_references) <= 1, path, "reference the music tileset once")
        music_gids, music = {}, {}
        for reference in music_references:
            first = integer(reference, "firstgid", path)
            names_by_tile = music_zone_names((path.parent / reference.get("source")).resolve())
            music_gids = {first + local: zone for local, zone in names_by_tile.items()}
        require(
            len(references) == 1,
            path,
            "a map uses exactly one tileset; the game selects one tileset per area",
        )
        reference = references[0]
        require(reference.get("source") is not None, path, "use external TSX tilesets")
        first = integer(reference, "firstgid", path)
        require(first > 0, path, "firstgid must be positive")
        source = (path.parent / reference.get("source")).resolve()
        if source not in loaded:
            loaded[source] = tileset(source)
        records = loaded[source]
        metadata = {tile["runtime"]: tile for tile in records.values()}
        require(len(metadata) == len(records), path, "duplicate runtime tile IDs")
        tileset_name = next(iter(records.values()))["tileset"]
        known = tilesets.setdefault(tileset_name, (source, metadata))
        require(
            known[0] == source,
            path,
            f"two tilesets are named {tileset_name!r}",
        )
        metadata = known[1]
        for local, tile in records.items():
            gids[first + local] = tile["runtime"]
        data, objects, routes, layers = [255] * (w * h), [], [], 0
        companion_exclusions = []
        for child in node:
            require(
                child.tag in ("properties", "tileset", "layer", "objectgroup"),
                path,
                f"unsupported map element {child.tag}",
            )
            if child.tag not in ("layer", "objectgroup"):
                continue
            music_layer = child.tag == "layer" and child.get("name") == MUSIC_LAYER
            require(
                all(
                    float(child.get(k, "0")) == 0
                    for k in ("offsetx", "offsety", "x", "y")
                )
                and (music_layer or child.get("visible", "1") == "1")
                and (music_layer or child.get("opacity", "1") == "1")
                and all(
                    float(child.get(k, "1")) == 1 for k in ("parallaxx", "parallaxy")
                ),
                path,
                "layer offsets, parallax, hidden/transparent layers are unsupported",
            )
            if child.tag == "layer":
                require(
                    integer(child, "width", path) == w
                    and integer(child, "height", path) == h,
                    path,
                    "tile layer dimensions must match the map",
                )
                payload = child.find("data")
                require(
                    payload is not None
                    and payload.get("encoding") == "csv"
                    and payload.get("compression") is None
                    and len(payload) == 0,
                    path,
                    "use uncompressed finite CSV tile layers",
                )
                try:
                    values = [
                        int(s.strip())
                        for s in (payload.text or "").strip().strip(",").split(",")
                    ]
                except ValueError:
                    raise ValueError(
                        f"{path}: {child.get('name')}: invalid integer in CSV tiles"
                    ) from None
                require(
                    len(values) == w * h,
                    path,
                    "CSV tile count does not match dimensions",
                )
                if music_layer:
                    paint_chunks(music, values, w, music_gids, path)
                    continue
                for index, gid in enumerate(values):
                    require(
                        0 <= gid < 0x10000000,
                        path,
                        "flipped/rotated tile references are unsupported",
                    )
                    require(
                        gid == 0 or gid in gids,
                        path,
                        f"unsupported tile reference GID {gid}",
                    )
                    if gid:
                        data[index] = gids[gid]
                layers += 1
                continue
            require(
                child.get("name") in ("Logic", "Locations", "Routes", "Companion Exclusions"),
                path,
                "name object layers Logic, Locations, Routes or Companion Exclusions",
            )
            exclusion_layer = child.get("name") == "Companion Exclusions"
            for obj in child.findall("object"):
                if child.get("name") == "Routes":
                    where = f"{path}:{obj.get('name')}"
                    name = identifier(obj.get("name"), where)
                    props = properties(obj, where)
                    require(
                        set(props) <= {"mode", "pause"},
                        where,
                        "route properties: mode, pause; route_id is exporter-assigned",
                    )
                    mode, pause = props.get("mode", "once"), props.get("pause", 16)
                    require(name not in route_names, where, "duplicate route name")
                    require(
                        mode in ("once", "loop", "reverse")
                        and type(pause) is int
                        and 0 <= pause <= 255,
                        where,
                        "invalid route mode or pause",
                    )
                    line = obj.find("polyline")
                    require(
                        line is not None
                        and not obj.get("type")
                        and not obj.get("class")
                        and not obj.get("gid")
                        and not obj.get("template")
                        and float(obj.get("rotation", "0")) == 0
                        and all(c.tag in ("properties", "polyline") for c in obj),
                        where,
                        "routes must be unrotated polylines",
                    )
                    try:
                        ox, oy = Decimal(obj.get("x", "0")), Decimal(obj.get("y", "0"))
                    except InvalidOperation:
                        raise ValueError(f"{where}: invalid route origin") from None
                    require(
                        ox.is_finite() and oy.is_finite(),
                        where,
                        "route origin must be finite",
                    )
                    points = []
                    for pair in line.get("points", "").split():
                        try:
                            dx, dy = map(Decimal, pair.split(","))
                        except (ValueError, InvalidOperation):
                            raise ValueError(f"{where}: invalid route point") from None
                        require(
                            dx.is_finite() and dy.is_finite(),
                            where,
                            "route points must be finite",
                        )
                        x, y = ox + dx, oy + dy
                        require(
                            0 <= x < w * TILE_SIZE and 0 <= y < h * TILE_SIZE,
                            where,
                            "route point out of map bounds",
                        )
                        require(
                            x % TILE_SIZE != 0 and y % TILE_SIZE != 0,
                            where,
                            "route markers must be inside tile boundaries, not on corners/edges",
                        )
                        # Like location objects, each marker selects its containing tile.
                        points.append((int(x // TILE_SIZE), int(y // TILE_SIZE)))
                    require(
                        2 <= len(points) <= 255, where, "routes need 2..255 waypoints"
                    )
                    routes.append(
                        dict(name=name, mode=mode, pause=pause, points=points)
                    )
                    route_names.add(name)
                    continue
                name = obj.get("name") or None
                if name is not None:
                    identifier(name, path)
                where = f"{path}:{name or '<unnamed ' + str(len(objects)) + '>'}"
                require(
                    name is None or name not in names,
                    where,
                    "duplicate world location name",
                )
                require(
                    not any(
                        obj.find(t) is not None
                        for t in ("polygon", "polyline", "ellipse", "text", "template")
                    )
                    and obj.get("gid") is None
                    and obj.get("template") is None
                    and float(obj.get("rotation", "0")) == 0,
                    where,
                    "only axis-aligned rectangles/points are supported",
                )
                require(
                    not obj.get("type") and not obj.get("class"),
                    where,
                    "object types are unsupported; use named tile positions",
                )
                try:
                    x, y, ow, oh = (
                        Decimal(obj.get(k, "0")) for k in ("x", "y", "width", "height")
                    )
                    require(
                        all(v.is_finite() for v in (x, y, ow, oh)),
                        where,
                        "coordinates must be finite",
                    )
                except InvalidOperation:
                    raise ValueError(f"{where}: invalid object coordinates") from None
                require(
                    0 <= x < w * TILE_SIZE and 0 <= y < h * TILE_SIZE,
                    where,
                    "object anchor is out of bounds",
                )
                require(
                    ow >= 0 and oh >= 0 and ((ow == oh == 0) or (ow > 0 and oh > 0)),
                    where,
                    "footprint must have two positive dimensions or be a point",
                )
                require(
                    x + ow <= w * TILE_SIZE and y + oh <= h * TILE_SIZE,
                    where,
                    "feature footprint extends outside the logical map",
                )
                props = properties(obj, where)
                if exclusion_layer:
                    require(
                        name is None
                        and not props
                        and len(obj) == 0
                        and ow > 0
                        and all(v % TILE_SIZE == 0 for v in (x, y, ow, oh)),
                        where,
                        "companion exclusions must be unnamed tile-aligned rectangles without properties",
                    )
                    companion_exclusions.append(tuple(int(v // TILE_SIZE) for v in (x, y, ow, oh)))
                    continue
                require(
                    set(props) <= {"handler"},
                    where,
                    "only the handler property is supported on map objects",
                )
                handler = props.get("handler")
                if handler is not None:
                    identifier(handler, where)
                    require(
                        handler
                        not in {
                            "Handler",
                            "POS",
                            "STAGE",
                            "Tag",
                            "Gameplay",
                            "Tiles",
                            "Dialog",
                        },
                        where,
                        f"handler name {handler!r} conflicts with the generated Handler declaration",
                    )
                tx, ty = int(x // TILE_SIZE), int(y // TILE_SIZE)
                # Half-open rectangles include every tile with a positive-area intersection.
                # Points select their containing tile, independent of alignment.
                right = (
                    int(
                        ((Decimal(x) + ow) / TILE_SIZE).to_integral_value(
                            rounding=ROUND_CEILING
                        )
                    )
                    if ow
                    else tx + 1
                )
                bottom = (
                    int(
                        ((Decimal(y) + oh) / TILE_SIZE).to_integral_value(
                            rounding=ROUND_CEILING
                        )
                    )
                    if oh
                    else ty + 1
                )
                rw, rh = right - tx, bottom - ty
                if name:
                    location_symbol = name + "Region" if ow else name
                elif ow:
                    location_symbol = f"GENERATED_REGION_{area}_{len(objects)}"
                else:
                    location_symbol = f"GENERATED_TILE_{area}_{len(objects)}_0"
                points = [
                    dict(tx=cx, ty=cy) for cy in range(ty, bottom) for cx in range(tx, right)
                ]
                record = dict(
                    name=name,
                    symbol=location_symbol,
                    index=len(objects),
                    tx=tx,
                    ty=ty,
                    rw=rw,
                    rh=rh,
                    rectangle=ow > 0,
                    points=points,
                    area=area,
                    handler=handler,
                    where=where,
                )
                if name is not None:
                    names[name] = record
                objects.append(record)
        require(layers > 0, path, "at least one tile layer required")
        maps.append(
            Map(
                area,
                symbol,
                w,
                h,
                (w + CHUNK_WIDTH - 1) // CHUNK_WIDTH,
                (h + CHUNK_HEIGHT - 1) // CHUNK_HEIGHT,
                data,
                sorted(
                    objects,
                    key=lambda o: (o["name"] is None, o["name"] or "", o["index"]),
                ),
                p.get("spawn"),
                sorted(routes, key=lambda r: r["name"]),
                companion_exclusions,
                tileset_name,
                metadata,
                sorted(
                    ((column, row, zone) for (column, row), zone in music.items()),
                    key=lambda chunk: (chunk[1], chunk[0]),
                ),
            )
        )
    require(maps, root, "no maps found in assets/maps")
    all_routes = sorted(
        (route for m in maps for route in m.routes), key=lambda route: route["name"]
    )
    require(len(all_routes) <= 255, root, "at most 255 routes are supported")
    for route_id, route in enumerate(all_routes, 1):
        route["id"] = route_id
    for tileset_name, (source, metadata) in tilesets.items():
        require(
            set(metadata) == set(range(len(metadata)))
            and len({t["symbol"] for t in metadata.values()}) == len(metadata),
            source,
            "runtime tile IDs must be dense from zero; tile symbols must be unique",
        )
    symbols = set()
    for o in names.values():
        symbol = o["symbol"]
        require(
            symbol not in symbols,
            o["where"],
            f"duplicate generated identifier {symbol}",
        )
        symbols.add(symbol)
    for m in maps:
        tile_owners = {}
        for o in m.objects:
            if not o["handler"]:
                continue
            for point in o["points"]:
                cell = point["tx"], point["ty"]
                tile_owners[cell] = o["name"] or f"unnamed {o['index']}"
        spawn = names.get(m.spawn)
        require(
            spawn is not None and spawn["area"] == m.area and len(spawn["points"]) == 1,
            m.symbol,
            "spawn property must reference a single named tile in this area",
        )
        cell = spawn["tx"], spawn["ty"]
        tile = m.data[cell[1] * m.width + cell[0]]
        require(
            tile in m.tiles and m.tiles[tile]["collision"] == 0,
            m.symbol,
            "spawn must be on tiles without collision",
        )
        require(
            cell not in tile_owners,
            m.symbol,
            "safe spawn must not overlap a native handler",
        )
    maps.sort(key=lambda m: m.area)
    require(
        [m.area for m in maps] == list(range(1, len(maps) + 1)),
        "world",
        "area_id values must run 1..N with no gaps",
    )
    return maps, tilesets[tileset_order(tilesets)[0]][1], names


COLLISION_OVERLAY = "assets/images/tiles16_collision.png"


def collision_pixel_solid(mask, x, y):
    # Mirrors collision_pixel_solid in src/world.cpp: closed triangles, quadrant bits
    # ordered top-left, top-right, bottom-left, bottom-right with north, east, south, west.
    quadrant = ((y >> 3) << 1) | (x >> 3)
    u, v = 2 * (x & 7) - 7, 2 * (y & 7) - 7
    across = (mask >> (quadrant * 4 + (1 if u > 0 else 3))) & 1
    along = (mask >> (quadrant * 4 + (2 if v > 0 else 0))) & 1
    if abs(u) > abs(v):
        return bool(across)
    if abs(v) > abs(u):
        return bool(along)
    return bool(across or along)


def collision_overlay(root=ROOT, scale=3):
    """PNG of the atlas with solid collision pixels tinted red, for inspection."""
    records = tileset(root / "assets/tilesets/world.tsx")
    return overlay_png(root / "assets/images/tiles16.png", {t["frame"]: t for t in records.values()}, scale)


def tileset_overlays(root=ROOT):
    """Collision overlay PNG for each tileset other than the world's, keyed by its path.

    The exporter reads tile art and collision from the tilesets that maps reference.
    Parsing every tileset here keeps the unused ones valid until maps use them.
    """
    overlays = {}
    for path in terrain_tileset_paths(root):
        records = tileset(path)
        image = next(iter(records.values()))["image"]
        name = f"assets/images/{image.stem}_collision.png"
        if name != COLLISION_OVERLAY:
            overlays[name] = overlay_png(image, {t["frame"]: t for t in records.values()})
    return overlays


def overlay_png(atlas_path, metadata, scale=3):
    atlas = Image.open(atlas_path).convert("RGB")
    margin, cell = 14, 16 * scale + 1
    image = Image.new("RGB", (margin + 16 * cell, margin + 16 * cell), (40, 40, 40))
    draw = ImageDraw.Draw(image)
    for index in range(256):
        row, column = divmod(index, 16)
        ox, oy = margin + column * cell, margin + row * cell
        # The reserved cell has no metadata and is treated as solid.
        mask = metadata[index]["collision"] if index in metadata else 0xFFFF
        for y in range(16):
            for x in range(16):
                on = atlas.getpixel((column * 16 + x, row * 16 + y))[0] > 127
                solid = mask == 0xFFFF or (mask != 0 and collision_pixel_solid(mask, x, y))
                if solid:
                    color = (255, 60, 60) if on else (120, 0, 0)
                else:
                    color = (255, 255, 255) if on else (0, 0, 0)
                left, top = ox + x * scale, oy + y * scale
                draw.rectangle([left, top, left + scale - 1, top + scale - 1], fill=color)
    for i in range(16):
        draw.text((margin + i * cell + 3, 2), f"{i:X}", fill=(255, 255, 0))
        draw.text((2, margin + i * cell + 3), f"{i:X}", fill=(255, 255, 0))
    buffer = io.BytesIO()
    image.save(buffer, format="PNG")
    return buffer.getvalue()


MAP_PREVIEW_DIR = "assets/images"
WORLD_MAP_SCALE = 2
# The Map screen draws one tile for each explored chunk of 8x8 map tiles.
WORLD_MAP_TILE_SIZE = 16
OUTSIDE_PREVIEW_GRAY = 128


def map_preview_path(symbol):
    return f"{MAP_PREVIEW_DIR}/preview_{symbol.lower()}.png"


def world_map_footprint(rows, width, height):
    """Outline an irregular building and keep its wings and open courtyards."""
    scale = WORLD_MAP_SCALE
    mask = Image.new("L", (width + 2, height + 2))
    draw = ImageDraw.Draw(mask)
    for y, row in enumerate(rows):
        for x in row:
            draw.rectangle(
                (x * scale + 1, y * scale + 1, (x + 1) * scale, (y + 1) * scale),
                fill=255,
            )
    # Round the step corners before outlining the whole shape.
    mask = mask.filter(ImageFilter.MedianFilter(3)).convert("1")
    footprint = mask.crop((1, 1, width + 1, height + 1))
    inside = footprint
    for x, y in ((0, 1), (2, 1), (1, 0), (1, 2)):
        inside = ImageChops.logical_and(inside, mask.crop((x, y, x + width, y + height)))
    return ImageChops.logical_xor(footprint, inside)


def draw_world_map_wing_eaves(draw, rows, tiles, left, top, columns):
    # Trace long roof-to-wall joins across complex buildings. Short fragments
    # add noise at this scale, and open courtyards never join a span.
    walls = {0x84, 0x85, 0x94, 0xBC, 0xCC, *range(0xC0, 0xC4)}
    scale = WORLD_MAP_SCALE
    for y, row in enumerate(rows[1:], 1):
        start = 0
        for x in range(columns + 1):
            if x in row and x in rows[y - 1]:
                facade = tiles[left + x, top + y] in walls
                roof = tiles[left + x, top + y - 1] not in walls
                if facade and roof:
                    continue
            if x - start >= 3:
                py = y * scale - 1
                draw.line((start * scale, py, x * scale - 1, py), fill=255)
            start = x + 1


def draw_world_map_building(image, building, tiles):
    scale = WORLD_MAP_SCALE
    left, top = min(x for x, _ in building), min(y for _, y in building)
    columns = max(x for x, _ in building) - left + 1
    rows = [set() for _ in range(max(y for _, y in building) - top + 1)]
    for x, y in building:
        rows[y - top].add(x - left)
    width, height = columns * scale, len(rows) * scale
    right, bottom = width - 1, height - 1
    outline = Image.new("1", (width, height))
    draw = ImageDraw.Draw(outline)

    widths = [len(row) for row in rows]
    eaves = None
    if len(building) == columns * len(rows):
        battlements = any(tiles[cell] in (0xAB, 0xAC, 0xAD) for cell in building)
        if width >= 6 and height >= 4 and battlements:
            # A stepped cap represents the whole battlement.
            draw.polygon(
                ((0, bottom), (0, 0), (1, 0), (1, 1), (right - 1, 1), (right - 1, 0),
                 (right, 0), (right, bottom)),
                outline=255,
            )
        elif width >= 4 and height >= 4:
            draw.polygon(
                ((0, 1), (1, 0), (right - 1, 0), (right, 1), (right, bottom), (0, bottom)),
                outline=255,
            )
        else:
            draw.rectangle((0, 0, right, bottom), outline=255)
        eaves = max(2, bottom // 2)
    elif widths[-1] == columns and widths == sorted(widths) and all(
        min(row) + max(row) == columns - 1 and max(row) - min(row) + 1 == len(row)
        for row in rows
    ):
        # Symmetric rows that widen toward the walls form one gable.
        eaves = widths.index(columns) * scale
        peak = right // 2
        draw.polygon(
            ((0, eaves), (peak, 0), (peak + 1, 0), (right, eaves), (right, bottom), (0, bottom)),
            outline=255,
        )
    else:
        outline = world_map_footprint(rows, width, height)
        draw = ImageDraw.Draw(outline)
        draw_world_map_wing_eaves(draw, rows, tiles, left, top, columns)

    if eaves is not None and width >= 6 and bottom - eaves >= 3:
        draw.line((1, eaves, right - 1, eaves), fill=255)

    for x, y in building:
        if tiles[x, y] in (0x84, 0x85, 0xCC):
            px, py = (x - left) * scale, (y - top + 1) * scale - 1
            draw.line((px, py, px + scale - 1, py), fill=0)
    image.paste(255, (left * scale, top * scale), outline)


def draw_world_map_buildings(image, tiles):
    """Group connected building pieces and draw each building as one shape."""
    remaining = set(tiles)
    while remaining:
        building = [remaining.pop()]
        for x, y in building:
            for neighbor in ((x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1)):
                if neighbor in remaining:
                    remaining.remove(neighbor)
                    building.append(neighbor)
        draw_world_map_building(image, building, tiles)


def world_map_cliff(name):
    """Trace the rim or foot of a cliff with a single connected stroke."""
    lines = {
        "CLIFF_TOP_LEFT": (0b11, 0b01),
        "CLIFF_TOP": (0b11, 0),
        "CLIFF_TOP_RIGHT": (0b11, 0b10),
        "CLIFF_INNER_TOP_LEFT": (0b01, 0),
        "CLIFF_INNER_TOP_RIGHT": (0b10, 0),
        "CLIFF_LEFT": (0b01, 0b01),
        "CLIFF_RIGHT": (0b10, 0b10),
        "CLIFF_WALL_LEFT": (0b01, 0b11),
        "CLIFF_WALL": (0, 0b11),
        "CLIFF_WALL_RIGHT": (0b10, 0b11),
        "CLIFF_WALL_ALT": (0, 0b11),
        "CLIFF_RAMP": (0, 0),
        "CLIFF_CAVE": (0b11, 0),
        "CLIFF_MINE": (0b11, 0),
    }
    return lines.get(name, (0b11, 0))


def world_map_image(root=ROOT):
    """Cartographic overview of the outdoor map at two pixels per tile."""
    maps, _, _ = load_world(root)
    outdoor = next(m for m in maps if m.symbol == "OUTDOOR")
    image = Image.new("1", (outdoor.width * WORLD_MAP_SCALE, outdoor.height * WORLD_MAP_SCALE))
    pixels = image.load()
    building_tiles = {
        78, 79, *range(128, 134), *range(144, 152),
        *range(160, 168), *range(176, 184), *range(192, 200),
    }
    water_tiles = {
        tile for tile, metadata in outdoor.tiles.items()
        if metadata["symbol"].startswith("WATER") or metadata["symbol"] == "REEDS"
    }
    wet_tiles = water_tiles | {
        tile for tile, metadata in outdoor.tiles.items() if metadata["symbol"].startswith("BRIDGE")
    }

    def shore_at(x, y):
        # Bridge decks interrupt the water's fill, not its shoreline. Water may
        # also run off the map, which does not have a bank.
        return (0 <= x < outdoor.width and 0 <= y < outdoor.height
                and outdoor.data[y * outdoor.width + x] not in wet_tiles)

    buildings = {}
    for index, tile in enumerate(outdoor.data):
        if tile == 255:
            continue
        x, y = index % outdoor.width, index // outdoor.width
        metadata = outdoor.tiles[tile]
        name = metadata["symbol"]
        px, py = x * WORLD_MAP_SCALE, y * WORLD_MAP_SCALE
        if tile in building_tiles or name.startswith(("PARAPET", "WALL_SLIT", "DOOR_ARCHED")):
            buildings[x, y] = tile
            continue
        elif name.startswith("TREE"):
            # One map pixel per tile quadrant. The checkerboard lights the
            # northwest and southeast quadrants wherever the tree occupies them.
            top = 0b01 if metadata["collision"] & 0x000F else 0
            bottom = 0b10 if metadata["collision"] & 0xF000 else 0
        elif tile in water_tiles:
            sides = int(shore_at(x - 1, y)) | (int(shore_at(x + 1, y)) << 1)
            top = 0b11 if shore_at(x, y - 1) else sides | 0b01
            bottom = 0b11 if shore_at(x, y + 1) else sides
        elif name.startswith(("ROAD", "BRIDGE")):
            top, bottom = 0b11, 0b11
        elif name.startswith("FENCE_"):
            # Horizontal rails occupy the lower half and vertical rails the
            # left half. One dot at their shared corner carries the line around bends.
            top, bottom = 0, 0b01
        elif name.startswith("PATH_"):
            top, bottom = (0b11, 0) if (x + y) % 2 == 0 else (0, 0)
        elif name.startswith("CLIFF"):
            top, bottom = world_map_cliff(name)
        elif name.startswith(("ROCK", "BOULDER")):
            top, bottom = (0, 0b01) if (x + y) % 2 == 0 else (0, 0b10)
        else:
            continue
        pixels[px, py] = 255 if top & 1 else 0
        pixels[px + 1, py] = 255 if top & 2 else 0
        pixels[px, py + 1] = 255 if bottom & 1 else 0
        pixels[px + 1, py + 1] = 255 if bottom & 2 else 0
    draw_world_map_buildings(image, buildings)
    return image


# The charted neighbors of a fog tile, one bit each, in the order that render.cpp composes them.
FOG_NW, FOG_N, FOG_NE, FOG_SW, FOG_S, FOG_SE, FOG_W, FOG_E = (1 << bit for bit in range(8))
FOG_STIPPLE = {(0, 0), (2, 0), (2, 2)}  # in each 4x4 pixels of uncharted ground
FOG_PUFF = 3.6  # the radius of the cloud's round puffs, one in each 8x8 quarter of a tile
FOG_BODY = 4  # the cloud is unbroken from this far inside uncharted ground
FOG_MARGIN = 1.5  # the black ground between the cloud and a charted tile
FOG_BEND = 8  # the radius that rounds the cloud where it turns around two charted sides


def world_map_fog_mask(mask):
    """The neighbors that change a fog tile: a corner counts only when neither side beside it does."""
    for corner, sides in ((FOG_NW, FOG_N | FOG_W), (FOG_NE, FOG_N | FOG_E),
                          (FOG_SW, FOG_S | FOG_W), (FOG_SE, FOG_S | FOG_E)):
        if mask & sides:
            mask &= ~corner
    return mask


def world_map_fog_distance(mask, x, y):
    """How far a point of a fog tile lies from the charted neighbors in `mask`."""
    size, bend = WORLD_MAP_TILE_SIZE, FOG_BEND
    left, right, up, down = x, size - x, y, size - y
    distances = [size]
    distances += [distance for side, distance in
                  ((FOG_N, up), (FOG_S, down), (FOG_W, left), (FOG_E, right)) if mask & side]
    for corner, sides, dx, dy in ((FOG_NW, FOG_N | FOG_W, left, up),
                                  (FOG_NE, FOG_N | FOG_E, right, up),
                                  (FOG_SW, FOG_S | FOG_W, left, down),
                                  (FOG_SE, FOG_S | FOG_E, right, down)):
        if mask & corner:
            distances.append(math.hypot(dx, dy))
        if mask & sides == sides and dx < bend and dy < bend:
            distances.append(bend - math.hypot(bend - dx, bend - dy))
    return min(distances)


def world_map_fog_tile(mask):
    """The rows of the fog tile that faces the charted neighbors in `mask`. Uncharted ground is a
    cloud of sparse stipple with a puffed, outlined edge. It lies wholly inside the fog tile, so
    that the charted tiles stay whole."""

    def cloud(x, y):
        distance = world_map_fog_distance(mask, x + 0.5, y + 0.5)
        if distance < FOG_MARGIN:
            return False
        if distance >= FOG_BODY:
            return True
        center_x, center_y = x // 8 * 8 + 4, y // 8 * 8 + 4
        return (math.hypot(x + 0.5 - center_x, y + 0.5 - center_y) <= FOG_PUFF
                and world_map_fog_distance(mask, center_x, center_y) >= FOG_PUFF)

    def lit(x, y):
        if not cloud(x, y):
            return False
        if not all(cloud(x + dx, y + dy) for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1))):
            return True  # the outline
        ring = ((2, 0), (-2, 0), (0, 2), (0, -2), (1, 1), (-1, -1), (1, -1), (-1, 1))
        if not all(cloud(x + dx, y + dy) for dx, dy in ring):
            return False  # black within the outline
        return (x % 4, y % 4) in FOG_STIPPLE

    size = WORLD_MAP_TILE_SIZE
    return ["".join("#" if lit(x, y) else "." for x in range(size)) for y in range(size)]


def world_map_fog():
    """The distinct fog tiles, plain fog first, and the tile of each neighbor mask."""
    masks = sorted({world_map_fog_mask(mask) for mask in range(256)})
    variants = [masks.index(world_map_fog_mask(mask)) for mask in range(256)]
    return [world_map_fog_tile(mask) for mask in masks], variants


def world_map_sprite(image):
    """Pack the overview as 16x16 tiles in row-major order, then the fog tiles, one AVM sprite
    frame each. A charted chunk's frame is its index in the explored grid."""
    size = WORLD_MAP_TILE_SIZE
    assert image.width % size == 0 and image.height % size == 0
    band = image.convert("L")
    packed = [size, size]
    for y in range(0, band.height, size):
        for x in range(0, band.width, size):
            packed.extend(frame_bytes(ink_rows(band, x, y, size, size), size))
    for tile in world_map_fog()[0]:
        packed.extend(frame_bytes(tile, size))
    return packed


# A map point whose handler starts with this lays the overlay frame named by the rest of it,
# always, so the previews show it (logic/ground_decor.h).
DECOR_HANDLER = "decor_"


def overlay_frame_names(root=ROOT):
    """The frames of overlay16.png as src/overlay.h names them, in sheet order."""
    source = (root / "src/overlay.h").read_text()
    body = re.search(r"enum OVERLAY_FRAME : uint8_t \{(.*?)\};", source, re.DOTALL).group(1)
    return re.findall(r"OVERLAY_(\w+)", body)


def map_previews(root=ROOT):
    """1x PNG per map, keyed by its generated path: every tile is its atlas cell at
    native 16x16 pixels, with the ground decorations that the overlay always lays on it.
    Unpainted outside cells (runtime ID 255) are flat gray on an outdoor map, so that they
    stand out from the black atlas cells, and black in an interior, as the game draws them."""
    maps, _, _ = load_world(root)
    atlases, previews = {}, {}
    for m in maps:
        image_path = next(iter(m.tiles.values()))["image"]
        if image_path not in atlases:
            atlases[image_path] = (Image.open(image_path).convert("L"), {})
        atlas, cells = atlases[image_path]
        outside = OUTSIDE_PREVIEW_GRAY if m.tileset == "world" else 0
        image = Image.new("L", (m.width * TILE_SIZE, m.height * TILE_SIZE), outside)
        for index, runtime in enumerate(m.data):
            if runtime == 255:
                continue
            if runtime not in cells:
                left = runtime % 16 * TILE_SIZE
                top = runtime // 16 * TILE_SIZE
                cells[runtime] = atlas.crop((left, top, left + TILE_SIZE, top + TILE_SIZE))
            x, y = index % m.width, index // m.width
            image.paste(cells[runtime], (x * TILE_SIZE, y * TILE_SIZE))
        decor = [o for o in m.objects if (o["handler"] or "").startswith(DECOR_HANDLER)]
        if decor:
            frames = overlay_frame_names(root)
            sheet = Image.open(root / "assets/images/overlay16.png").convert("RGBA")
        for o in decor:
            frame = frames.index(o["handler"][len(DECOR_HANDLER):].upper())
            left, top = frame % OVERLAY_COLUMNS * TILE_SIZE, frame // OVERLAY_COLUMNS * TILE_SIZE
            art = sheet.crop((left, top, left + TILE_SIZE, top + TILE_SIZE))
            for point in o["points"]:
                image.paste(art.convert("L"), (point["tx"] * TILE_SIZE, point["ty"] * TILE_SIZE), art)
        buffer = io.BytesIO()
        image.save(buffer, format="PNG")
        previews[map_preview_path(m.symbol)] = buffer.getvalue()
    return previews


def tile_export_counts(maps, tilesets):
    """How many tiles of each tileset the sprite sheets hold, keyed by name. A sheet stops after
    the highest tile that has art in any layer or that a map paints, because the renderer only
    draws tiles of that span and the cells above it are blank."""
    counts = {}
    for name in tileset_order(tilesets):
        metadata = tilesets[name]
        top = max(
            [i for i, frame in enumerate(tile_frames(metadata)) if any("#" in row for row in frame)]
            + [i for i, t in metadata.items() if t["wind"] is not None or any(t["phases"])]
            + [tile for m in maps if m.tileset == name for tile in m.data if tile != 255]
        )
        counts[name] = top + 1
    return counts


def read_tileset_frames(root):
    """Sprite frames of each tileset, keyed by name: the exported atlas frames in runtime index
    order, then the compact wind variants."""
    maps, _, _ = load_world(root)
    tilesets = load_tilesets(root)
    counts = tile_export_counts(maps, tilesets)
    return {name: tile_sheet(tilesets[name], counts[name]) for name in tileset_order(tilesets)}


def read_tileset_phase_frames(root):
    """The sprite frames of each tileset for phases 1 to TILE_PHASES - 1, keyed by name: one
    list of exported frames per phase."""
    maps, _, _ = load_world(root)
    tilesets = load_tilesets(root)
    counts = tile_export_counts(maps, tilesets)
    return {
        name: tile_phase_sheets(tilesets[name], counts[name])
        for name in tileset_order(tilesets)
    }


def tile_frames(metadata, count=None):
    frames, atlases = [], {}
    for _, t in sorted(metadata.items())[:count]:
        if t["image"] not in atlases:
            with Image.open(t["image"]) as im:
                atlases[t["image"]] = im.convert("RGB").getchannel("R")
        x, y = (
            t["frame"] % t["columns"] * TILE_SIZE,
            t["frame"] // t["columns"] * TILE_SIZE,
        )
        frames.append(ink_rows(atlases[t["image"]], x, y, TILE_SIZE, TILE_SIZE))
    return frames


def tile_wind_ids(metadata):
    """Tiles with wind frames, in the order appended to every phase's atlas."""
    return sorted(i for i, tile in metadata.items() if tile["wind"] is not None)


def tile_sheet(metadata, exported=None):
    return tile_frames(metadata, exported) + [metadata[i]["wind"] for i in tile_wind_ids(metadata)]


def tile_phase_sheets(metadata, exported=None):
    """A whole sheet per phase after the first, so drawing a phase costs nothing per tile:
    the renderer selects the phase's sheet and draws every tile by its ID. A tile with no
    art in a phase repeats its atlas frame."""
    base = tile_frames(metadata, exported)
    wind = [metadata[i]["wind"] for i in tile_wind_ids(metadata)]
    return [
        [
            t["phases"][phase] or base[index]
            for index, (_, t) in enumerate(sorted(metadata.items())[:exported])
        ] + wind
        for phase in range(TILE_PHASES - 1)
    ]


def location_definition(obj):
    origin = f"{{{obj['area']}, {obj['tx']}, {obj['ty']}}}"
    if obj["rectangle"]:
        return (
            f"inline constexpr TileRegion {obj['symbol']}"
            f"{{{origin}, {obj['rw']}, {obj['rh']}}};"
        )
    return f"inline constexpr TilePos {obj['symbol']}{origin};"


def handler_position(obj, point):
    symbol = obj["symbol"]
    if obj["name"]:
        symbol = f"positions::{symbol}"
    if obj["rectangle"]:
        return f"{symbol}.tile_at({point['tx'] - obj['tx']}, {point['ty'] - obj['ty']})"
    return symbol


def export_world(root=ROOT):
    maps, metadata, names = load_world(root)
    prologue = "/* Generated from TMX/TSX; do not edit. */\n"
    by_name = load_tilesets(root)
    order = tileset_order(by_name)
    static_symbols, _, _ = static_npc_frames(root)
    areas = [prologue, "#pragma once", "#include <stdint.h>", '#include "tile_ids.h"']
    areas += [f"inline constexpr uint8_t AREA_{m.symbol} = {m.area};" for m in maps]
    areas += [
        "// Area IDs run from 1 to NUM_AREAS, with no gaps.",
        f"inline constexpr uint8_t NUM_AREAS = {len(maps)};",
    ]
    areas += [
        f"inline constexpr uint8_t TILESET_{name.upper()} = {index};"
        for index, name in enumerate(order)
    ]
    areas += [
        f"inline constexpr uint8_t TILESET_COUNT = {len(order)};",
        "// Each area draws and collides with one tileset. Tile IDs are per tileset.",
        "constexpr uint8_t area_tileset(uint8_t area) {",
    ]
    other = [m for m in maps if m.tileset != order[0]]
    if other:
        areas.append("    switch(area) {")
        areas += [
            f"        case {m.area}: return TILESET_{m.tileset.upper()};" for m in other
        ]
        areas += [
            f"        default: return TILESET_{order[0].upper()};",
            "    }",
            "}",
        ]
    else:
        areas += ["    (void)area;", f"    return TILESET_{order[0].upper()};", "}"]
    counts = tile_export_counts(maps, by_name)
    wind_tiles = {name: tile_wind_ids(by_name[name]) for name in order}
    areas += [
        "// Every animated tile cycles through this many phases. Phase 0 is its atlas cell, and",
        "// tileset_phase_sprites() returns a whole sprite sheet for each phase.",
        f"inline constexpr uint8_t TILE_PHASES = {TILE_PHASES};",
        "// Wind variants follow the atlas in every phase. Zero means no variants.",
        "constexpr uint16_t tile_wind_base(uint8_t tileset) {",
    ]
    if any(wind_tiles.values()):
        areas.append("    switch(tileset) {")
        areas += [
            f"        case TILESET_{name.upper()}: return "
            f"{tileset_prefix(name)}TILE_SPRITE_COUNT;"
            for name in order if wind_tiles[name]
        ]
        areas += ["        default: return 0;", "    }", "}"]
    else:
        areas += ["    (void)tileset;", "    return 0;", "}"]
    areas += [
        "// What the ambient effects may do on a tile. Tiles of the first two classes have a",
        "// wind frame.",
        "enum AMBIENT_CLASS : uint8_t {",
    ]
    areas += [f"    AMBIENT_{name.upper()}," for name in AMBIENT_CLASSES]
    areas += ["};"]
    ambient_tilesets = [
        name
        for name in order
        if any(t["ambient"] != "none" for t in by_name[name].values())
    ]
    def tileset_predicate(function, comment, members):
        lines = [comment, f"constexpr bool {function}(uint8_t tileset) {{"]
        if members:
            lines.append(
                "    return "
                + " || ".join(f"tileset == TILESET_{name.upper()}" for name in members)
                + ";"
            )
        else:
            lines += ["    (void)tileset;", "    return false;"]
        return lines + ["}"]

    areas += tileset_predicate(
        "tileset_has_ambient",
        "// False for a tileset whose tiles all have the class AMBIENT_NONE.",
        ambient_tilesets,
    )
    areas += tileset_predicate(
        "tileset_has_outside",
        "// True for a tileset with a map that leaves cells unpainted, which show black.",
        [name for name in order if any(m.tileset == name and 255 in m.data for m in maps)],
    )
    areas += tileset_predicate(
        "tileset_has_sky",
        "// True for an outdoor tileset, where birds fly overhead.",
        [name for name in order if next(iter(by_name[name].values()))["sky"]],
    )
    positions = [
        prologue,
        "#pragma once",
        '#include "world_types.h"',
        "namespace positions {",
    ]
    positions.extend(location_definition(o) for _, o in sorted(names.items()))
    positions.append("}")
    route_header = [prologue, "#pragma once", '#include "npc.h"', "namespace routes {"]
    route_source = [prologue, '#include "npc_routes.h"']
    for m in maps:
        for route in m.routes:
            name = route["name"]
            route_header.append(f"inline constexpr uint8_t {name} = {route['id']};")
            route_source.append(
                f"static constexpr RoutePoint PROGMEM {name}_POINTS[] = {{"
            )
            route_source += [f"    {{{x}, {y}}}," for x, y in route["points"]]
            route_source += [
                "};",
                f"static constexpr NpcRoute PROGMEM {name}_ROUTE"
                + "{"
                + f"{name}_POINTS, {len(route['points'])}, ROUTE_{route['mode'].upper()}, {route['pause']}, {m.area}"
                + "};",
            ]
    route_header += ["constexpr uint8_t area_for(uint8_t id) {", "    switch(id) {"]
    for m in maps:
        route_header += [f"        case {r['id']}: return {m.area};" for r in m.routes]
    route_header += ["        default: return 0;", "    }", "}", "}"]
    route_source += ["NpcRoute const PROGMEM* npc_route(uint8_t id) {"]
    if any(m.routes for m in maps):
        route_source.append("    switch(id) {")
    for m in maps:
        route_source += [
            f"        case {r['id']}: return &{r['name']}_ROUTE;" for r in m.routes
        ]
    if any(m.routes for m in maps):
        route_source += ["        default: return nullptr;", "    }", "}"]
    else:
        route_source += ["    (void)id;", "    return nullptr;", "}"]
    ids = [prologue, "#pragma once", "#include <stdint.h>"]
    for name in order:
        prefix = tileset_prefix(name)
        ids += [
            f"inline constexpr uint8_t {prefix}TILE_{t['symbol']} = {i};"
            for i, t in sorted(by_name[name].items())
        ]
        ids.append(
            f"inline constexpr uint8_t {prefix}TILE_COUNT = {len(by_name[name])};"
        )
        ids += [
            "// The atlas frames in the tileset's sprite sheets. The sheets stop after the highest",
            "// tile that has art or is painted on a map, and a wind block follows them.",
            f"inline constexpr uint16_t {prefix}TILE_SPRITE_COUNT = {counts[name]};",
        ]
    header = [
        prologue,
        "#pragma once",
        '#include "rpg.h"',
        '#include "tile_ids.h"',
        "extern uint16_t const PROGMEM TILE_COLLISION[];",
        "extern uint8_t const PROGMEM TILE_PORTALS[];",
        "extern uint8_t const PROGMEM TILE_COMPANION_BLOCKED[];",
        "// One AMBIENT_CLASS per tile, in 256-entry blocks like TILE_COLLISION.",
        "extern uint8_t const PROGMEM TILE_AMBIENT[];",
        "// One-based offset into the wind variants, or zero for an ordinary tile.",
        "extern uint8_t const PROGMEM TILE_WIND_VARIANT[];",
    ]
    assets = [prologue, '#include "world_assets.h"', '#include "chunk.h"', '#include "companions.h"']
    for m in maps:
        prefix = m.symbol
        for field, value in (
            ("WIDTH", m.width),
            ("HEIGHT", m.height),
            ("CHUNK_COLUMNS", m.columns),
            ("CHUNK_ROWS", m.rows),
        ):
            destination = areas if prefix == "OUTDOOR" and field in ("WIDTH", "HEIGHT") else header
            destination.append(f"inline constexpr uint8_t {prefix}_{field} = {value};")
        header += [
            f"extern uint8_t const PROGMEM {prefix}_TILES[];",
            f"extern Area const PROGMEM {prefix}_AREA;",
        ]
        assets += array_lines(f"constexpr uint8_t PROGMEM {prefix}_TILES[]", m.data)
        spawn = names[m.spawn]
        assets.append(
            f"constexpr Area PROGMEM {prefix}_AREA"
            + "{"
            + f"{m.width}, {m.height}, {m.columns}, {m.rows}, {prefix}_TILES, "
            + "{"
            + f"{spawn['tx'] * TILE_SIZE}, {spawn['ty'] * TILE_SIZE}"
            + "}};"
        )
    # One 256-entry block per tileset, indexed by (tileset << 8) | tile. Entry 255 of each
    # block is the outside sentinel.
    collision, portals, ambient = [], [], []
    for name in order:
        tiles = sorted(by_name[name].items())
        require(len(tiles) == 255, root, f"tileset {name} must declare 255 usable tiles")
        collision += [t["collision"] for _, t in tiles] + [0xFFFF]
        portals += [t["portal"] for _, t in tiles] + [0]
        ambient += [AMBIENT_CLASSES.index(t["ambient"]) for _, t in tiles] + [0]
    # Compile-time mask for rules that treat any tile collision as a whole blocked cell.
    blocked = [
        sum(bool(mask) << bit for bit, mask in enumerate(collision[i : i + 8]))
        for i in range(0, len(collision), 8)
    ]
    ids += array_lines("inline constexpr uint8_t TILESET_BLOCKED[]", blocked)
    ids.append("// The images of npc_static.png, which static NPCs name as their sprite_row.")
    ids += [
        f"inline constexpr uint8_t NPC_STATIC_{symbol} = {index};"
        for index, symbol in enumerate(static_symbols)
    ]
    ids.append(f"inline constexpr uint8_t NPC_STATIC_COUNT = {len(static_symbols)};")
    assets += array_lines("constexpr uint16_t PROGMEM TILE_COLLISION[]", collision)
    assets += array_lines("constexpr uint8_t PROGMEM TILE_PORTALS[]", portals)
    assets += array_lines(
        "constexpr uint8_t PROGMEM TILE_COMPANION_BLOCKED[]",
        [int(bool(mask or portal)) for mask, portal in zip(collision, portals)],
    )
    assets += array_lines("constexpr uint8_t PROGMEM TILE_AMBIENT[]", ambient)
    wind_variants = []
    for name in order:
        variants = [0] * 256
        for variant, tile in enumerate(wind_tiles[name], 1):
            variants[tile] = variant
        wind_variants += variants
    assets += array_lines("constexpr uint8_t PROGMEM TILE_WIND_VARIANT[]", wind_variants)
    if not any(portals):
        assets += ["bool tile_portal(uint8_t tile) {", "    (void)tile;", "    return false;", "}"]
    else:
        assets += [
            "bool tile_portal(uint8_t tile) {",
            "    switch((uint16_t)((uint16_t)area_tileset(game.area) << 8 | tile)) {",
        ]
        assets += [
            f"        case {index}: return true;"
            for index, portal in enumerate(portals)
            if portal
        ]
        assets += ["        default: return false;", "    }", "}"]
    assets += [
        "#if !defined(RPG_AVM) || defined(RPG_FIXTURE_MAPS)",
        f"static Area const PROGMEM* area_overrides[{len(maps) + 1}];",
        "void world_area_override(uint8_t id, Area const PROGMEM* area) {",
        f"    if(id >= 1 && id <= {len(maps)})",
        "        area_overrides[id] = area;",
        "}",
        "#endif",
        "Area const PROGMEM* world_area(uint8_t id) {",
        "#if !defined(RPG_AVM) || defined(RPG_FIXTURE_MAPS)",
        f"    if(id >= 1 && id <= {len(maps)} && area_overrides[id])",
        "        return area_overrides[id];",
        "#endif",
        "    switch(id) {",
    ]
    assets += [f"        case {m.area}: return &{m.symbol}_AREA;" for m in maps]
    assets += ["        default: return nullptr;", "    }", "}"]
    # Flatten the union of each area's rectangles at export time. Trim each grid to the
    # marked ground so a small puzzle does not need storage for an entire outdoor map.
    exclusion_maps = ["{},"]
    for m in sorted(maps, key=lambda m: m.area):
        rectangles = m.companion_exclusions
        if not rectangles:
            exclusion_maps.append("{},")
            continue
        left = min(x for x, _, _, _ in rectangles)
        top = min(y for _, y, _, _ in rectangles)
        width = max(x + w for x, _, w, _ in rectangles) - left
        height = max(y + h for _, y, _, h in rectangles) - top
        cells = [0] * (width * height)
        for x, y, w, h in rectangles:
            for row in range(y - top, y - top + h):
                offset = row * width + x - left
                cells[offset : offset + w] = [1] * w
        symbol = f"{m.symbol}_COMPANION_EXCLUSION_CELLS"
        assets += array_lines(f"static constexpr uint8_t PROGMEM {symbol}[]", cells)
        exclusion_maps.append(f"{{{left}, {top}, {width}, {height}, {symbol}}},")
    assets += [
        "constexpr CompanionExclusionMap PROGMEM COMPANION_EXCLUSIONS[] = {",
        *(f"    {row}" for row in exclusion_maps),
        "};",
    ]

    def entries(m, cx, cy):
        return [
            (o, point)
            for o in m.objects
            if o["handler"]
            for point in o["points"]
            if point["tx"] // CHUNK_WIDTH == cx and point["ty"] // CHUNK_HEIGHT == cy
        ]

    defaults = [
        prologue,
        "#pragma once",
        '#include "chunk.h"',
        '#include "map_positions.h"',
    ]
    private_locations = [o for m in maps for o in m.objects if o["handler"] and not o["name"]]
    if private_locations:
        defaults.append("namespace {")
        defaults.extend(location_definition(o) for o in private_locations)
        defaults.append("}")
    handler_names = sorted(
        {o["handler"] for m in maps for o in m.objects if o["handler"]}
    )
    defaults += [
        "namespace handler_impl {",
        "struct EmptyHandler {};",
        "template <typename T> inline constexpr bool authored_handler = false;",
        "template <> inline constexpr bool authored_handler<void> = true;",
        "template <TilePos POS, HandlerStage STAGE> struct Tag {};",
    ]
    for name, stage in [
        ("Gameplay", "STAGE_GAMEPLAY"),
        ("Tiles", "STAGE_TILES"),
        ("Dialog", "STAGE_DIALOG"),
    ]:
        defaults += [f"template <TilePos POS> using {name} = Tag<POS, {stage}>;"]
    for name in handler_names:
        defaults += [
            "template <TilePos POS, HandlerStage STAGE>",
            f"EmptyHandler {name}(Tag<POS, STAGE>) {{ return {{}}; }}",
        ]
    for name in handler_names:
        defaults += [
            "template <TilePos POS, HandlerStage STAGE>",
            f"constexpr bool implemented_{name}() {{",
            f"    return authored_handler<decltype({name}(Tag<POS, STAGE>{{}}))>;",
            "}",
            "template <TilePos POS, HandlerStage STAGE>",
            f"void dispatch_{name}() {{",
            f"    {name}(Tag<POS, STAGE>{{}});",
            "}",
        ]
    defaults += ["}", "template <TilePos POS, HandlerStage STAGE>", "struct Handler {"]
    for name in handler_names:
        defaults += [
            f"    void {name}() {{",
            f"        handler_impl::dispatch_{name}<POS, STAGE>();",
            "    }",
        ]
    defaults.append("};")
    catalog = [prologue, '#pragma once', '#include "logic/handlers.h"',
               '#include "static_chunk_dispatch.h"']
    for name in handler_names:
        catalog += [f"struct MapOperation_{name} {{",
                    "    template <TilePos POS, HandlerStage STAGE> static constexpr bool implemented =",
                    f"        handler_impl::implemented_{name}<POS, STAGE>();",
                    "    template <TilePos POS, HandlerStage STAGE> static void run() {",
                    f"        Handler<POS, STAGE>{{}}.{name}();", "    }", "};"]
    # Each area's sites on their own: a chunk looks only through its area's, so compile time
    # grows with the areas rather than with the areas times the sites.
    for m in maps:
        sites = [
            f"    MapSite<{handler_position(o, point)}, MapOperation_{o['handler']}>"
            for o in m.objects
            if o["handler"]
            for point in o["points"]
        ]
        if sites:
            catalog += [f"template <> struct MapHandlers<{m.area}> {{",
                        "    using type = TypeList<", ",\n".join(sites), ">;", "};"]
    if any(m.symbol == "OUTDOOR" for m in maps):
        header += [
            f"inline constexpr uint8_t WORLD_MAP_SCALE = {WORLD_MAP_SCALE};",
            f"inline constexpr uint8_t WORLD_MAP_TILE_SIZE = {WORLD_MAP_TILE_SIZE};",
        ]
    header += ["struct StaticArea { uint8_t id, width, height, columns, rows; };",
               "inline constexpr StaticArea STATIC_AREAS[] = {"]
    header += [f"    {{{m.area}, {m.width}, {m.height}, {m.columns}, {m.rows}}}," for m in maps]
    header += ["};"]
    painted = [
        f"    {{AREA_{m.symbol}, {column}, {row}, ZONE_{zone}}},"
        for m in maps
        for column, row, zone in m.music
    ]
    music = [
        prologue,
        "#pragma once",
        "// The chunks painted on the maps' Music layers. src/music_zones.h includes this after it",
        "// has declared MUSIC_ZONE.",
        "struct PaintedChunk {",
        "    uint8_t area, column, row;",
        "    MUSIC_ZONE zone;",
        "};",
        "inline constexpr PaintedChunk PAINTED_CHUNKS[] = {",
        # An array needs an entry, and area 0 is none.
        *(painted or ["    {0, 0, 0, ZONE_NONE},"]),
        "};",
    ]
    return {
        name: "\n".join(lines) + "\n"
        for name, lines in [
            ("area_ids.h", areas),
            ("map_positions.h", positions),
            ("tile_ids.h", ids),
            ("world_assets.h", header),
            ("music_paint.h", music),
            ("handler_defaults.h", defaults),
            ("map_assets.cpp", assets),
            ("map_handler_catalog.h", catalog),
            ("npc_routes.h", route_header),
            ("npc_routes.cpp", route_source),
        ]
    }


def read_sprite_sheet(name, columns, root=ROOT, size=TILE_SIZE):
    """Read a sheet of whole rows; its height selects the row count (1..256)."""
    path = root / "assets" / "images" / name
    with Image.open(path) as image:
        rows = image.height // size
        require(
            image.format == "PNG"
            and image.size == (columns * size, rows * size)
            and 1 <= rows <= 256,
            path,
            f"expected a PNG {columns * size} pixels wide holding 1..256 rows of {size}",
        )
        pixels = image.convert("RGBA")
        require(
            only_colors(pixels, BINARY_COLORS),
            path,
            "use binary monochrome and alpha pixels",
        )
    colors, opacity = white_opaque(pixels), pixels.getchannel("A")
    frames, masks = [], []
    for frame_y in range(rows):
        for frame_x in range(columns):
            frames.append(ink_rows(colors, frame_x * size, frame_y * size, size, size))
            masks.append(ink_rows(opacity, frame_x * size, frame_y * size, size, size))
    return frames, masks


# The dialog prompt indicators, dialog_prompts7.png: opaque black and white 7x7 frames side by side.
# Frames 0 and 1 are the A button filled and outlined, which blink at the last page of a dialog,
# and frames 2 and 3 are a down arrow in two positions, which bobs at a page that is followed by more.
PROMPT_SIZE = 7
PROMPT_FRAMES = 4


def read_prompt_frames(root=ROOT):
    path = root / "assets" / "images" / "dialog_prompts7.png"
    with Image.open(path) as image:
        require(
            image.format == "PNG" and image.size == (PROMPT_FRAMES * PROMPT_SIZE, PROMPT_SIZE),
            path,
            f"expected a PNG {PROMPT_FRAMES * PROMPT_SIZE} pixels wide holding "
            f"{PROMPT_FRAMES} frames of {PROMPT_SIZE}",
        )
        pixels = image.convert("RGBA")
        require(
            only_colors(pixels, {(0, 0, 0, 255), (255, 255, 255, 255)}),
            path,
            "use opaque black and white pixels",
        )
    red = pixels.getchannel("R")
    return [
        ink_rows(red, frame * PROMPT_SIZE, 0, PROMPT_SIZE, PROMPT_SIZE)
        for frame in range(PROMPT_FRAMES)
    ]


# faces32.json selects a closed/open pair of faces32.png for each NPC ID.
FACE_SIZE = 32
FACE_COLUMNS = 2
FACE_PAIR_WIDTH = FACE_COLUMNS * FACE_SIZE


def read_face_assignments(path, rows, pairs):
    try:
        assignments = json.loads(path.read_text(encoding="utf-8"))
    except json.JSONDecodeError as error:
        raise ValueError(f"{path}: {error}") from error
    require(
        isinstance(assignments, list) and 1 <= len(assignments) <= 256 and assignments[0] is None,
        path,
        "expected 1..256 NPC portrait assignments with null for NPC_NONE",
    )
    for npc_id, slot in enumerate(assignments):
        require(
            slot is None
            or (
                isinstance(slot, list)
                and len(slot) == 2
                and type(slot[0]) is int
                and type(slot[1]) is int
                and 0 <= slot[0] < rows
                and 0 <= slot[1] < pairs
            ),
            path,
            f"NPC ID {npc_id} must select an in-bounds [row, pair] or null",
        )
    return assignments


def read_face_frames(root=ROOT):
    """Pack the selected dialog frames in NPC ID order."""
    path = root / "assets" / "images" / "faces32.png"
    with Image.open(path) as image:
        rows = image.height // FACE_SIZE
        require(
            image.format == "PNG"
            and image.width >= FACE_PAIR_WIDTH
            and image.width % FACE_PAIR_WIDTH == 0
            and image.height == rows * FACE_SIZE
            and 1 <= rows <= 256,
            path,
            f"expected a PNG in {FACE_PAIR_WIDTH}-pixel column pairs holding 1..256 rows of {FACE_SIZE}",
        )
        pixels = image.convert("RGBA")
        require(
            only_colors(pixels, {(0, 0, 0, 255), (255, 255, 255, 255)}),
            path,
            "use opaque black and white pixels",
        )
    assignments_path = path.with_suffix(".json")
    if assignments_path.exists():
        assignments = read_face_assignments(assignments_path, rows, pixels.width // FACE_PAIR_WIDTH)
    else:
        # Older sheets store the dialog frames in NPC ID order in the first pair.
        if pixels.width > FACE_PAIR_WIDTH:
            dialog = pixels.crop((0, 0, FACE_PAIR_WIDTH, pixels.height))
            bounds = dialog.getchannel("R").getbbox()
            rows = (bounds[3] + FACE_SIZE - 1) // FACE_SIZE if bounds else 1
        assignments = [(row, 0) for row in range(rows)]
    red = pixels.getchannel("R")
    frames = []
    for slot in assignments:
        if slot is None:
            frames.extend([["." * FACE_SIZE] * FACE_SIZE for _ in range(FACE_COLUMNS)])
            continue
        frame_y, pair = slot
        for frame_x in range(pair * FACE_COLUMNS, (pair + 1) * FACE_COLUMNS):
            frames.append(
                ink_rows(red, frame_x * FACE_SIZE, frame_y * FACE_SIZE, FACE_SIZE, FACE_SIZE)
            )
    return frames


CURSOR_SIZE = 22
CURSOR_FRAMES = 4  # One frame per dash phase, side by side in cursor22.png.


def read_cursor_frames(root=ROOT):
    """Read the battle cursor's plus-mask frames, one 22x22 frame per dash phase."""
    path = root / "assets" / "images" / "cursor22.png"
    with Image.open(path) as image:
        require(
            image.format == "PNG"
            and image.size == (CURSOR_FRAMES * CURSOR_SIZE, CURSOR_SIZE),
            path,
            f"expected a PNG {CURSOR_FRAMES * CURSOR_SIZE} pixels wide holding "
            f"{CURSOR_FRAMES} frames of {CURSOR_SIZE}",
        )
        pixels = image.convert("RGBA")
        require(
            only_colors(pixels, BINARY_COLORS),
            path,
            "use binary monochrome and alpha pixels",
        )
    colors, opacity = white_opaque(pixels), pixels.getchannel("A")
    boxes = [
        (frame * CURSOR_SIZE, 0, CURSOR_SIZE, CURSOR_SIZE) for frame in range(CURSOR_FRAMES)
    ]
    return [ink_rows(colors, *box) for box in boxes], [ink_rows(opacity, *box) for box in boxes]


# The battle destination markers: four pulse frames for a movement diamond, then four bracket frames
# for an attack, in two rows of four 16x16 frames. Each frame is plus-mask data, as the actors are.
TARGET_FRAMES = 4  # Frames per marker, one for each cursor phase.
TARGET_COUNT = 2 * TARGET_FRAMES
TARGET_WIDTH, TARGET_HEIGHT = 4 * TILE_SIZE, 2 * TILE_SIZE


def read_battle_target_frames(root=ROOT):
    """Read the destination markers: eight 16x16 plus-mask frames, movement first, then attack."""
    path = root / "assets" / "images" / "battle_targets16.png"
    with Image.open(path) as image:
        require(
            image.format == "PNG" and image.size == (TARGET_WIDTH, TARGET_HEIGHT),
            path,
            f"expected a PNG {TARGET_WIDTH} pixels wide and {TARGET_HEIGHT} pixels high holding "
            f"{TARGET_COUNT} frames of {TILE_SIZE}: movement, then attack",
        )
    frames, masks = read_sprite_sheet("battle_targets16.png", TARGET_WIDTH // TILE_SIZE, root)
    require(len(frames) == TARGET_COUNT, path, f"expected {TARGET_COUNT} frames")
    return frames, masks


# The archer's arrow in flight: one 16x16 plus-mask frame per direction, in DIRECTION order (north,
# east, south, west), side by side.
ARROW_FRAMES = 4


def read_battle_arrow_frames(root=ROOT):
    """Read the arrow frames: four 16x16 plus-mask frames, north, east, south, then west."""
    path = root / "assets" / "images" / "battle_arrows16.png"
    with Image.open(path) as image:
        require(
            image.format == "PNG" and image.size == (ARROW_FRAMES * TILE_SIZE, TILE_SIZE),
            path,
            f"expected a PNG {ARROW_FRAMES * TILE_SIZE} pixels wide and {TILE_SIZE} pixels high "
            f"holding {ARROW_FRAMES} frames: north, east, south, west",
        )
    frames, masks = read_sprite_sheet("battle_arrows16.png", ARROW_FRAMES, root)
    return frames, masks


# The exploration HUD shows one 9x9 plus-mask frame per compass bearing.
QUEST_ARROW_SIZE = 9
QUEST_ARROW_FRAMES = 8


# The row is the tens digit and the column is the ones digit. Only cells 1 through 99 are exported.
# Two digits share a wider black center in the same 16x16 frame, with one pixel between the glyphs.
DAMAGE_GRID_SIZE = 10
DAMAGE_FRAMES = DAMAGE_GRID_SIZE ** 2 - 1
DAMAGE_DIGIT_TOP = 5
DAMAGE_DIGIT_WIDTH, DAMAGE_DIGIT_HEIGHT = 3, 5


def read_battle_damage_frames(root=ROOT):
    """Read a 10x10 grid of 16x16 plus-mask frames in ascending order of damage."""
    path = root / "assets" / "images" / "battle_damage16.png"
    size = DAMAGE_GRID_SIZE * TILE_SIZE
    with Image.open(path) as image:
        require(
            image.format == "PNG" and image.size == (size, size),
            path,
            f"expected a PNG {size} pixels wide and {size} pixels high "
            f"holding cells 0 to {DAMAGE_FRAMES}",
        )
    frames, masks = read_sprite_sheet(path.name, DAMAGE_GRID_SIZE, root)
    rows = range(DAMAGE_DIGIT_TOP, DAMAGE_DIGIT_TOP + DAMAGE_DIGIT_HEIGHT)
    labels = []
    for damage, (frame, mask) in enumerate(zip(frames, masks)):
        count = len(str(damage))
        width = count * DAMAGE_DIGIT_WIDTH + count - 1
        left = (TILE_SIZE - width) // 2
        right = left + width
        glyph_columns = {
            x for x in range(left, right) if (x - left) % (DAMAGE_DIGIT_WIDTH + 1) < DAMAGE_DIGIT_WIDTH
        }
        require(
            all(
                mask[y][x] == "#" and (frame[y][x] == "." or (x in glyph_columns and y in rows))
                for y in range(rows.start - 1, rows.stop + 1)
                for x in range(left - 1, right + 1)
            ),
            path,
            "keep the digits opaque with a one-pixel black border and separator",
        )
        first = 0 if count == 1 else 10
        require(
            all(
                (frame[y][x], mask[y][x]) == (frames[first][y][x], masks[first][y][x])
                for y in range(TILE_SIZE)
                for x in range(TILE_SIZE)
                if not (x in glyph_columns and y in rows)
            ),
            path,
            "draw the same burst in every frame of a given number width",
        )
        labels.append(tuple(frame[y][left:right] for y in rows))
    require(
        len(set(labels)) == len(frames) and all("#" in "".join(label) for label in labels),
        path,
        "give every frame its own digits",
    )
    return frames[1:], masks[1:]


# The ambient creatures and effects, ambient16.png: 16x16 plus-mask frames in rows of eight.
# The frames are numbered row by row, and the blank cells after the last one are dropped.
AMBIENT_COLUMNS = 8


def read_ambient_frames(root=ROOT):
    """Read the ambient frames, without the blank cells that end the sheet."""
    frames, masks = read_sprite_sheet("ambient16.png", AMBIENT_COLUMNS, root)
    count = len(frames)
    while count and all("#" not in row for row in masks[count - 1]):
        count -= 1
    path = root / "assets" / "images" / "ambient16.png"
    require(count > 0, path, "the ambient sheet holds no frame")
    require(
        all(any("#" in row for row in mask) for mask in masks[:count]),
        path,
        "leave no blank frame between ambient frames",
    )
    return frames[:count], masks[:count]


# The cutscene magic effects, each sheet one row of plus-mask frames that cutscene_stage.h names:
# the bursts, smoke and lightning of magic16.png, and the 8x8 sparkles and motes of magic8.png,
# which a scene draws by the dozen.
MAGIC_COLUMNS = 11
SPARK_COLUMNS = 7
SPARK_SIZE = 8


# The overlay, overlay16.png and its phase layers: 16x16 plus-mask frames in rows of eight that
# overlay.h names. A layer holds the frames of one later phase of the tile cycle in the base
# sheet's layout. A cell that a layer leaves fully transparent repeats the base frame in that
# phase, and a missing layer repeats every frame.
OVERLAY_COLUMNS = 8


def read_overlay_frames(root=ROOT):
    """The (frames, masks) of each phase, without the blank cells that end the base sheet."""

    def blank(mask):
        return all("#" not in row for row in mask)

    frames, masks = read_sprite_sheet("overlay16.png", OVERLAY_COLUMNS, root)
    count = len(frames)
    while count and blank(masks[count - 1]):
        count -= 1
    path = root / "assets" / "images" / "overlay16.png"
    # Frame 255 is the entry that shows nothing.
    require(0 < count <= 255, path, "the overlay sheet holds 1..255 frames")
    require(
        not any(blank(mask) for mask in masks[:count]),
        path,
        "leave no blank frame between overlay frames",
    )
    phases = [(frames[:count], masks[:count])]
    for phase in range(1, TILE_PHASES):
        name = f"overlay16_phase{phase}.png"
        path = root / "assets" / "images" / name
        if not path.exists():
            phases.append(phases[0])
            continue
        layer, layer_masks = read_sprite_sheet(name, OVERLAY_COLUMNS, root)
        require(
            len(layer) == len(frames),
            path,
            "a phase layer has the size of overlay16.png",
        )
        require(
            all(blank(mask) for mask in layer_masks[count:]),
            path,
            "a phase layer draws only the frames of overlay16.png",
        )
        chosen = [
            (frames[index], masks[index]) if blank(layer_masks[index])
            else (layer[index], layer_masks[index])
            for index in range(count)
        ]
        phases.append(([frame for frame, _ in chosen], [mask for _, mask in chosen]))
    return phases


def frame_bytes(rows, size=TILE_SIZE, width=None):
    # Page-major bytes. Bits below the frame's last row are padding and stay zero.
    return [
        sum(1 << bit for bit in range(8) if page + bit < size and rows[page + bit][x] == "#")
        for page in range(0, size, 8)
        for x in range(size if width is None else width)
    ]


def array_lines(declaration, values, row_width=16):
    lines = [f"{declaration} = {{"]
    for start in range(0, len(values), row_width):
        lines.append(
            "    " + ", ".join(map(str, values[start : start + row_width])) + ","
        )
    lines.append("};")
    return lines


def sprite_lines(name, frames, masks=None, size=TILE_SIZE):
    lines = [f"constexpr uint8_t PROGMEM {name}[] = {{", f"    {size}, {size}, // width, height"]
    for frame_index, rows in enumerate(frames):
        assert len(rows) == size and all(len(row) == size for row in rows)
        pixels = frame_bytes(rows, size)
        if masks is not None:
            pixels = [
                byte
                for pair in zip(pixels, frame_bytes(masks[frame_index], size))
                for byte in pair
            ]
        lines.extend(["", f"    // Frame {frame_index}"])
        for start in range(0, len(pixels), 16):
            lines.append(
                "    "
                + ", ".join(f"0x{byte:02x}" for byte in pixels[start : start + 16])
                + ","
            )
    lines.append("};")
    return lines


# The title screen: title_scene.png is the whole 128x64 background picture, title_logo.png the
# game's name with its outline as alpha, and title16.png the 16x16 plus-mask frames that title.h
# names. The foreground stands in front of the background as plus-mask layers of their own, so
# creatures can pass behind them: one picture per pine, cut into bands of eight rows that sway
# apart, and the rock.
TITLE_SCENE_SIZE = (128, 64)
TITLE_COLUMNS = 8
TITLE_BAND_ROWS = 8
TITLE_PINES = ("small", "left", "right")


def read_picture(name, root=ROOT, size=None, masked=False):
    """Read one picture of any size as rows of '#' and '.', and its opacity the same way."""
    path = root / "assets" / "images" / name
    with Image.open(path) as image:
        require(
            image.format == "PNG" and (size is None or image.size == size),
            path,
            f"expected a PNG of {size[0]}x{size[1]} pixels" if size else "expected a PNG",
        )
        require(
            image.width <= 255 and image.height <= 255, path, "a sprite is at most 255 pixels"
        )
        pixels = image.convert("RGBA")
        require(
            only_colors(pixels, BINARY_COLORS),
            path,
            "use binary monochrome and alpha pixels",
        )
        require(
            masked or pixels.getchannel("A").getextrema()[0] == 255,
            path,
            "the picture must be opaque",
        )
    return ink_rows(white_opaque(pixels)), ink_rows(pixels.getchannel("A"))


def picture_lines(name, bitmap, mask=None):
    width, height = len(bitmap[0]), len(bitmap)
    pixels = frame_bytes(bitmap, height, width)
    if mask is not None:
        pixels = [
            byte for pair in zip(pixels, frame_bytes(mask, height, width)) for byte in pair
        ]
    lines = [f"constexpr uint8_t PROGMEM {name}[] = {{", f"    {width}, {height}, // width, height"]
    for start in range(0, len(pixels), 16):
        lines.append("    " + ", ".join(f"0x{byte:02x}" for byte in pixels[start : start + 16]) + ",")
    lines.append("};")
    return lines


def band_lines(name, bitmap, mask):
    """A plus-mask sheet whose frames are the picture's bands of eight rows, top first."""
    width, height = len(bitmap[0]), len(bitmap)
    lines = [
        f"constexpr uint8_t PROGMEM {name}[] = {{",
        f"    {width}, {TITLE_BAND_ROWS}, // width, height",
    ]
    for top in range(0, height, TITLE_BAND_ROWS):
        rows = slice(top, top + TITLE_BAND_ROWS)
        pixels = [
            byte
            for pair in zip(
                frame_bytes(bitmap[rows], TITLE_BAND_ROWS, width),
                frame_bytes(mask[rows], TITLE_BAND_ROWS, width),
            )
            for byte in pair
        ]
        lines.extend(["", f"    // Band {top // TITLE_BAND_ROWS}"])
        for start in range(0, len(pixels), 16):
            lines.append(
                "    " + ", ".join(f"0x{byte:02x}" for byte in pixels[start : start + 16]) + ","
            )
    lines.append("};")
    return lines


def read_title_frames(root=ROOT):
    """Read the title frames, without the blank cells that end the sheet."""
    frames, masks = read_sprite_sheet("title16.png", TITLE_COLUMNS, root)
    count = len(frames)
    while count and all("#" not in row for row in masks[count - 1]):
        count -= 1
    path = root / "assets" / "images" / "title16.png"
    require(count > 0, path, "the title sheet holds no frame")
    require(
        all(any("#" in row for row in mask) for mask in masks[:count]),
        path,
        "leave no blank frame between title frames",
    )
    return frames[:count], masks[:count]


def read_title_pine(name, root=ROOT):
    """Read one pine layer; its height is a whole number of bands."""
    file = f"title_pine_{name}.png"
    bitmap, mask = read_picture(file, root, masked=True)
    require(
        len(bitmap) % TITLE_BAND_ROWS == 0 and len(bitmap) <= TITLE_SCENE_SIZE[1],
        root / "assets" / "images" / file,
        f"the height must be a multiple of {TITLE_BAND_ROWS} and at most {TITLE_SCENE_SIZE[1]}",
    )
    return bitmap, mask


def face_sprite_lines(root=ROOT):
    """Emit the dialog portraits and their presence table together."""
    face_frames = read_face_frames(root)
    face_rows = len(face_frames) // FACE_COLUMNS
    art = []
    art += sprite_lines("FACE_SPRITES", face_frames, None, FACE_SIZE)
    art.append("")
    present = [
        int(any("#" in row for frame in face_frames[r * FACE_COLUMNS:(r + 1) * FACE_COLUMNS] for row in frame))
        for r in range(face_rows)
    ]
    art.append(f"constexpr uint16_t PROGMEM FACE_ROW_COUNT = {face_rows};")
    art.append(f"constexpr uint8_t PROGMEM FACE_PRESENT[] = {{{', '.join(map(str, present))}}};")
    art.append("")
    return art


def generate(root=ROOT):
    world = export_world(root)
    sheets = read_tileset_frames(root)
    phase_sheets = read_tileset_phase_frames(root)
    actor_frames, actor_masks = read_sprite_sheet("actors16.png", ACTOR_COLUMNS, root)
    actor_rows = len(actor_frames) // ACTOR_COLUMNS
    boss_frames, boss_masks = read_sprite_sheet("bosses32.png", 6, root, size=32)
    require(
        len(boss_frames) == 6 and all(any("#" in row for row in frame) for frame in boss_frames),
        root / "assets" / "images" / "bosses32.png",
        "expected two dragon poses, two giant strides, and two folded wings",
    )
    breath_frames, breath_masks = read_sprite_sheet("breath16.png", 2, root)
    require(len(breath_frames) == 2, root / "assets/images/breath16.png", "expected two flame frames")
    _, static_frames, static_masks = static_npc_frames(root)
    prompt_frames = read_prompt_frames(root)
    cursor_frames, cursor_masks = read_cursor_frames(root)
    target_frames, target_masks = read_battle_target_frames(root)
    arrow_frames, arrow_masks = read_battle_arrow_frames(root)
    quest_arrow_frames, quest_arrow_masks = read_sprite_sheet(
        "quest_arrows9.png", QUEST_ARROW_FRAMES, root, size=QUEST_ARROW_SIZE
    )
    require(
        len(quest_arrow_frames) == QUEST_ARROW_FRAMES,
        root / "assets" / "images" / "quest_arrows9.png",
        "expected one row of eight arrows in NW, N, NE, W, E, SW, S, SE order",
    )
    fx_frames, fx_masks = read_sprite_sheet("battle_effects8.png", 15, root, size=8)
    damage_frames, damage_masks = read_battle_damage_frames(root)
    ambient_frames, ambient_masks = read_ambient_frames(root)
    overlay_phases = read_overlay_frames(root)
    magic_frames, magic_masks = read_sprite_sheet("magic16.png", MAGIC_COLUMNS, root)
    spark_frames, spark_masks = read_sprite_sheet("magic8.png", SPARK_COLUMNS, root, size=SPARK_SIZE)
    title_frames, title_masks = read_title_frames(root)
    title_scene, _ = read_picture("title_scene.png", root, TITLE_SCENE_SIZE)
    title_logo, title_logo_mask = read_picture("title_logo.png", root, masked=True)
    title_pines = {name: read_title_pine(name, root) for name in TITLE_PINES}
    title_rock, title_rock_mask = read_picture("title_rock.png", root, masked=True)
    art = [
        "/* Generated; 16x16 tiles with their phase and wind frames, alpha-derived actor, static NPC, ambient, overlay, cutscene magic, battle target, arrow, and damage plus masks, the 22x22 cursor plus masks, the 32x32 NPC faces, the 7x7 dialog prompt indicators, and the title screen's picture, logo, foreground layers and plus-mask frames. */",
        '#include "rpg.h"',
        '#include "ambient.h"',
        '#include "cutscene_stage.h"',
        '#include "overlay.h"',
        '#include "title.h"',
        "",
        "// clang-format off: preserve frame byte groups.",
    ]
    art += array_lines("constexpr uint8_t PROGMEM WORLD_MAP_SPRITE[]",
                       world_map_sprite(world_map_image(root)))
    art += array_lines("constexpr uint8_t PROGMEM WORLD_MAP_FOG_TILES[]", world_map_fog()[1])
    # A phase whose frames all match an earlier sheet of its tileset shares that sheet.
    phase_names = {}
    for name, frames in sheets.items():
        base_name = tileset_prefix(name) + "TILE_SPRITES"
        art += sprite_lines(base_name, frames)
        art.append("")
        emitted = [(frames, base_name)]
        for phase, phase_frames in enumerate(phase_sheets[name], 1):
            match = next((symbol for known, symbol in emitted if known == phase_frames), None)
            if match is None:
                match = f"{base_name}_PHASE{phase}"
                art += sprite_lines(match, phase_frames)
                art.append("")
                emitted.append((phase_frames, match))
            phase_names[name, phase] = match
    art += sprite_lines("ACTOR_SPRITES", actor_frames, actor_masks)
    art.append("")
    art += sprite_lines("BOSS_SPRITES", boss_frames, boss_masks, 32)
    art.append("")
    art += sprite_lines("BREATH_SPRITES", breath_frames, breath_masks)
    art.append("")
    art += sprite_lines("NPC_STATIC_SPRITES", static_frames, static_masks)
    art.append("")
    art += face_sprite_lines(root)
    art += sprite_lines("PROMPT_SPRITES", prompt_frames, None, PROMPT_SIZE)
    art.append("")
    art += sprite_lines("CURSOR_SPRITES", cursor_frames, cursor_masks, CURSOR_SIZE)
    art.append("")
    art += sprite_lines("BATTLE_TARGET_SPRITES", target_frames, target_masks)
    art.append("")
    art += sprite_lines("BATTLE_ARROW_SPRITES", arrow_frames, arrow_masks)
    art.append("")
    art += sprite_lines("QUEST_ARROW_SPRITES", quest_arrow_frames, quest_arrow_masks, QUEST_ARROW_SIZE)
    art.append("")
    art += sprite_lines("BATTLE_FX", fx_frames, fx_masks, 8)
    art.append("")
    art += sprite_lines("BATTLE_DAMAGE_SPRITES", damage_frames, damage_masks)
    art.append("")
    art += sprite_lines("AMBIENT_SPRITES", ambient_frames, ambient_masks)
    art.append("")
    # A phase whose frames all match an earlier sheet shares that sheet, as tile phases do.
    overlay_names = []
    for phase, (frames, masks) in enumerate(overlay_phases):
        earlier = next(
            (overlay_names[i] for i in range(phase) if overlay_phases[i] == (frames, masks)), None
        )
        overlay_names.append(
            earlier or ("OVERLAY_SPRITES" if not phase else f"OVERLAY_SPRITES_PHASE{phase}")
        )
        if not earlier:
            art += sprite_lines(overlay_names[phase], frames, masks)
            art.append("")
    art += sprite_lines("MAGIC_SPRITES", magic_frames, magic_masks)
    art.append("")
    art += sprite_lines("SPARK_SPRITES", spark_frames, spark_masks, SPARK_SIZE)
    art.append("")
    art += picture_lines("TITLE_SCENE", title_scene)
    art.append("")
    art += picture_lines("TITLE_LOGO", title_logo, title_logo_mask)
    art.append("")
    art += sprite_lines("TITLE_SPRITES", title_frames, title_masks)
    for name, (bitmap, mask) in title_pines.items():
        art.append("")
        art += band_lines(f"TITLE_PINE_{name.upper()}", bitmap, mask)
    art.append("")
    art += picture_lines("TITLE_ROCK", title_rock, title_rock_mask)
    art.append("// clang-format on")
    art += [
        "",
        f"static_assert(ACTOR_ROW_COUNT == {actor_rows}, "
        '"ACTOR_ROW_COUNT must match the rows in actors16.png");',
        f"static_assert(PROMPT_FRAME_COUNT == {PROMPT_FRAMES}, "
        '"PROMPT_FRAME_COUNT must match the frames in dialog_prompts7.png");',
        f"static_assert(CURSOR_FRAME_COUNT == {CURSOR_FRAMES}, "
        '"CURSOR_FRAME_COUNT must match the frames in cursor22.png");',
        f"static_assert(BATTLE_TARGET_FRAMES == {TARGET_FRAMES}, "
        '"BATTLE_TARGET_FRAMES must match the frames in each row of battle_targets16.png");',
        f"static_assert(BATTLE_TARGET_ATTACK + BATTLE_TARGET_FRAMES == {TARGET_COUNT}, "
        '"the destination markers must match the frames in battle_targets16.png");',
        f"static_assert(BATTLE_ARROW_FRAMES == {ARROW_FRAMES}, "
        '"BATTLE_ARROW_FRAMES must match the frames in battle_arrows16.png");',
        f"static_assert(QUEST_ARROW_SIZE == {QUEST_ARROW_SIZE} && QUEST_ARROW_FRAMES == {QUEST_ARROW_FRAMES}, "
        '"quest arrows must match the frame size and count in quest_arrows9.png");',
        f"static_assert(BATTLE_FX_FRAMES == {len(fx_frames)}, "
        '"BATTLE_FX_FRAMES must match the frames in battle_effects8.png");',
        f"static_assert(BATTLE_DAMAGE_FRAMES == {DAMAGE_FRAMES}, "
        '"BATTLE_DAMAGE_FRAMES must match the nonzero frames in battle_damage16.png");',
        f"static_assert(AMBIENT_FRAME_COUNT == {len(ambient_frames)}, "
        '"AMBIENT_FRAME_COUNT must match the frames in ambient16.png");',
        f"static_assert(OVERLAY_FRAME_COUNT == {len(overlay_phases[0][0])}, "
        '"OVERLAY_FRAME_COUNT must match the frames in overlay16.png");',
        f"static_assert(MAGIC_FRAME_COUNT == {len(magic_frames)}, "
        '"MAGIC_FRAME_COUNT must match the frames in magic16.png");',
        f"static_assert(SPARK_SIZE == {SPARK_SIZE} && SPARK_FRAME_COUNT == {len(spark_frames)}, "
        '"the sparks must match the frame size and count of magic8.png");',
        f"static_assert(TITLE_FRAME_COUNT == {len(title_frames)}, "
        '"TITLE_FRAME_COUNT must match the frames in title16.png");',
        f"static_assert(TITLE_LOGO_WIDTH == {len(title_logo[0])} && "
        f"TITLE_LOGO_HEIGHT == {len(title_logo)}, "
        '"the logo size must match title_logo.png");',
    ]
    for name, (bitmap, _) in title_pines.items():
        art += [
            f"static_assert(PINE_{name.upper()}.bands == {len(bitmap) // TITLE_BAND_ROWS}, "
            f'"PINE_{name.upper()}.bands must match the height of title_pine_{name}.png");',
        ]
    names = list(sheets)
    art += ["", "uint8_t const PROGMEM* tileset_sprites(uint8_t tileset) {"]
    if len(names) > 1:
        art.append("    switch(tileset) {")
        art += [
            f"        case TILESET_{name.upper()}: return {tileset_prefix(name)}TILE_SPRITES;"
            for name in names[1:]
        ]
        art += [f"        default: return {tileset_prefix(names[0])}TILE_SPRITES;", "    }", "}"]
    else:
        art += ["    (void)tileset;", f"    return {tileset_prefix(names[0])}TILE_SPRITES;", "}"]
    art += [
        "",
        "uint8_t const PROGMEM* tileset_phase_sprites(uint8_t tileset, uint8_t phase) {",
        "    switch((uint8_t)(tileset * TILE_PHASES + phase)) {",
    ]
    for index, name in enumerate(names):
        art += [
            f"        case {index * TILE_PHASES + phase}: return {phase_names[name, phase]};"
            for phase in range(1, TILE_PHASES)
            if phase_names[name, phase] != tileset_prefix(name) + "TILE_SPRITES"
        ]
    art += ["        default: return tileset_sprites(tileset);", "    }", "}"]
    art += [
        "",
        "uint8_t const PROGMEM* overlay_phase_sprites(uint8_t phase) {",
        "    switch(phase) {",
    ]
    art += [
        f"        case {phase}: return {overlay_names[phase]};"
        for phase in range(1, TILE_PHASES)
        if overlay_names[phase] != overlay_names[0]
    ]
    art += [f"        default: return {overlay_names[0]};", "    }", "}"]
    return {**world, "sprites.cpp": "\n".join(art) + "\n"}


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    target = ROOT / "generated"
    target.mkdir(exist_ok=True)
    try:
        outputs = generate()
    except (ValueError, OSError, ET.ParseError) as error:
        parser.error(str(error))
    for name, text in outputs.items():
        path = target / name
        if args.check:
            if not path.exists() or path.read_bytes() != text.encode("utf-8"):
                parser.error(f"{path} is stale; run python tools/generate_assets.py")
        else:
            if not path.exists() or path.read_bytes() != text.encode("utf-8"):
                path.write_text(text, encoding="utf-8", newline="\n")
    images = {ROOT / COLLISION_OVERLAY: collision_overlay(ROOT)}
    images.update({ROOT / name: data for name, data in tileset_overlays(ROOT).items()})
    images.update({ROOT / name: data for name, data in map_previews(ROOT).items()})
    overview = io.BytesIO()
    world_map_image(ROOT).save(overview, format="PNG")
    images[ROOT / "assets/images/OUTDOOR_world_map.png"] = overview.getvalue()
    for path, data in images.items():
        if args.check:
            if not path.exists() or path.read_bytes() != data:
                parser.error(f"{path} is stale; run python tools/generate_assets.py")
        elif not path.exists() or path.read_bytes() != data:
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(data)
    print(
        "Asset generation/check passed (named locations, map shapes, sprite layouts)."
    )


if __name__ == "__main__":
    main()
