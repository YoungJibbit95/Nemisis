"""Build a local, labeled PNG contact sheet from review captures.

Adapted for Nemisis from phytrisha/blender-unity-game-studio tools/sheet.py.
See the source audit and the accompanying MIT license.
"""

import argparse
from pathlib import Path

from PIL import Image, ImageDraw


def positive(value):
    number = int(value)
    if number < 1:
        raise argparse.ArgumentTypeError("expected a positive integer")
    return number


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path, help="New PNG path")
    parser.add_argument("images", type=Path, nargs="+")
    parser.add_argument("--cols", type=positive, default=4)
    parser.add_argument("--width", type=positive, default=480)
    args = parser.parse_args()
    if args.output.exists():
        parser.error(f"output already exists: {args.output}")
    if args.output.suffix.lower() != ".png":
        parser.error("output must end in .png")

    tiles = []
    for path in args.images:
        with Image.open(path) as original:
            height = max(1, round(original.height * args.width / original.width))
            tiles.append(original.convert("RGB").resize((args.width, height), Image.Resampling.LANCZOS))

    columns = min(args.cols, len(tiles))
    rows = (len(tiles) + columns - 1) // columns
    row_height = max(tile.height for tile in tiles) + 18
    sheet = Image.new("RGB", (columns * args.width, rows * row_height), (24, 24, 24))
    for index, (path, tile) in enumerate(zip(args.images, tiles)):
        x = (index % columns) * args.width
        y = (index // columns) * row_height
        label = Image.new("RGB", (args.width, 18), (24, 24, 24))
        ImageDraw.Draw(label).text((4, 2), path.name, fill=(220, 220, 220))
        sheet.paste(label, (x, y))
        sheet.paste(tile, (x, y + 18))
    with args.output.open("xb") as output:
        sheet.save(output, format="PNG")
    print(args.output)


if __name__ == "__main__":
    main()

