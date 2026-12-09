#!/usr/bin/env python3
"""Convert assets/levels/levels.dat to the flash data header the game includes.

  assets/levels/levels.dat -> source/puztrix_embedded/levels.h

levels.dat holds the levels one after the other, every level is
  1 byte                   the number of moves for the level
  NrOfRows * NrOfCols bytes the block types, row by row (0 = empty)

The array is marked PLATFORM_PROGMEM and is read one byte at a time with
PLATFORM_READ_BYTE, so a level is never copied as a whole into memory.

Usage: python convert_levels.py [levels.dat] [levels.h]
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.join(HERE, "..")
DEFAULT_IN = os.path.join(ROOT, "assets", "levels", "levels.dat")
DEFAULT_OUT = os.path.join(ROOT, "source", "puztrix_embedded", "levels.h")

NR_OF_ROWS = 12
NR_OF_COLS = 10
LEVEL_SIZE = NR_OF_ROWS * NR_OF_COLS + 1


def convert(src, dst):
    with open(src, "rb") as f:
        data = f.read()
    if not data or len(data) % LEVEL_SIZE != 0:
        sys.exit("%s: size %d is not a multiple of the level size %d" % (src, len(data), LEVEL_SIZE))
    count = len(data) // LEVEL_SIZE

    lines = [
        "// Generated from: %s by tools/convert_levels.py, do not edit" % os.path.basename(src),
        "// %d levels of %d bytes: moves, then %dx%d block types row by row" % (count, LEVEL_SIZE, NR_OF_COLS, NR_OF_ROWS),
        "// Read with PLATFORM_READ_BYTE, see Platform.h",
        "",
        "#ifndef LEVELS_H",
        "#define LEVELS_H",
        "",
        "#define LEVELS_COUNT %d" % count,
        "#define LEVELS_LEVEL_SIZE %d" % LEVEL_SIZE,
        "",
        "const uint8_t levels_data[] PLATFORM_PROGMEM = {",
    ]
    for i in range(count):
        level = data[i * LEVEL_SIZE:(i + 1) * LEVEL_SIZE]
        lines.append("    // level %d" % (i + 1))
        lines.append("    %d," % level[0])
        for y in range(NR_OF_ROWS):
            row = level[1 + y * NR_OF_COLS:1 + (y + 1) * NR_OF_COLS]
            lines.append("    " + ", ".join(str(b) for b in row) + ",")
    lines += ["};", "", "#endif", ""]

    with open(dst, "w", newline="\n") as f:
        f.write("\n".join(lines))
    print("%s -> %s (%d levels)" % (src, dst, count))


if __name__ == "__main__":
    convert(sys.argv[1] if len(sys.argv) > 1 else DEFAULT_IN,
            sys.argv[2] if len(sys.argv) > 2 else DEFAULT_OUT)
