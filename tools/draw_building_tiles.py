"""Redraw the modular roof pieces in the world atlas before the usual Tiled export."""
from pathlib import Path

from PIL import Image, ImageDraw

ATLAS = Path(__file__).resolve().parents[1] / "assets/images/tiles16.png"
BLACK = (0, 0, 0, 255)
WHITE = (255, 255, 255, 255)
SIZE = 16
LAST = SIZE - 1


def origin(index):
    return (index % 16 * SIZE, index // 16 * SIZE)


def read_tile(atlas, index):
    x, y = origin(index)
    return atlas.crop((x, y, x + SIZE, y + SIZE))


def slope(atlas, source, east, rake):
    """Carry the existing shingles through an interior cell by lifting the outer verge."""
    tile = read_tile(atlas, source)
    draw = ImageDraw.Draw(tile)
    for x in ((13, 15) if east else (0,)):
        draw.line((x, 0, x, LAST), fill=BLACK)
    if rake:
        # The gable fascia continues diagonally and is two pixels thick on the wall side.
        for offset in (0, 1):
            if east:
                draw.line((-offset, 0, LAST - offset, LAST), fill=WHITE)
            else:
                draw.line((LAST + offset, 0, offset, LAST), fill=WHITE)
    if east:
        # The second line of a shaded back edge crosses the northeast corner
        # of the tile below it. Deeper in the roof this reads as a shingle.
        draw.line((14, 0, 15, 1), fill=WHITE)
    return tile


def rear_coping(col):
    """Draw the six-pixel rear rim over the atlas's original slab surface."""
    tile = Image.new("RGBA", (SIZE, 6), BLACK)
    draw = ImageDraw.Draw(tile)
    # The low rail runs between raised cornerstones. Leave a dark joint under its cap.
    draw.line((0, 2, LAST, 2), fill=WHITE)
    draw.line((0, 5, LAST, 5), fill=WHITE)
    joint_x = (11, 4, 3)[col]
    draw.point((joint_x, 4), fill=WHITE)
    if col != 1:
        west = col == 0
        first, last = (0, 5) if west else (10, LAST)
        draw.rectangle((first, 0, last, 5), fill=BLACK, outline=WHITE)
        draw.line((first, 2, last, 2), fill=WHITE)
    return tile


def parapet(atlas, col):
    """Fit a capped merlon to the front edge of an ordinary flat roof."""
    tile = read_tile(atlas, 0xC4 + col)
    draw = ImageDraw.Draw(tile)
    # Preserve the outer verges and the front cornice at rows 13 and 15.
    draw.rectangle((1 if col == 0 else 0, 0, 12 if col == 2 else LAST, 12), fill=BLACK)
    x, y = ((9, 2), (5, 1), (3, 2))[col]
    draw.line((x, y, x + 2, y), fill=WHITE)
    left = (0, 4, 8)[col]
    right = left + 7
    draw.rectangle((left, 5, right, 13), fill=BLACK)
    draw.rectangle((left, 5, right, 7), outline=WHITE)
    draw.line((left, 7, left, 13), fill=WHITE)
    draw.line((right, 7, right, 13), fill=WHITE)
    draw.line((right - 2, 11, right - 1, 11), fill=WHITE)
    return tile


def draw_building_tiles(atlas):
    for index, source, east, rake in (
        (0x82, 0xA0, False, False), (0x83, 0xA2, True, False),
        (0x95, 0xB0, False, True), (0x96, 0xB2, True, True),
    ):
        atlas.paste(slope(atlas, source, east, rake), origin(index))
    for col in range(3):
        atlas.paste(rear_coping(col), origin(0xA4 + col))
        atlas.paste(parapet(atlas, col), origin(0xAB + col))
    # A one-wide wing shares the x=8 ridge of the back peak and gable junction.
    for index, length in ((0xA3, 16), (0xB3, 8)):
        x, y = origin(index)
        draw = ImageDraw.Draw(atlas)
        draw.line((x + 7, y, x + 7, y + length - 1), fill=BLACK)
        draw.line((x + 8, y, x + 8, y + length - 1), fill=WHITE)


if __name__ == "__main__":
    with Image.open(ATLAS) as original:
        atlas = original.convert("RGBA")
    draw_building_tiles(atlas)
    atlas.save(ATLAS)
