"""The itch.io cover image of this game: metadata/itch_cover.png, 630x500, the size
itch.io recommends (it wants 315x250 at least, the same 1.26:1 shape). itch.io shows
it wherever it links to the project from elsewhere on the site.

The same poster as the cart's box art (tools/make_boxart.py), laid out for the wider
picture: drawn at 126x100 in the game's own pixels and scaled up five times, so every
pixel stays sharp. The sky blue rays, the PUZTRIX title in the gold of the frame, and
under it a level in play, the board tilted right and a yellow gem sliding over to its
twin. No colour limit here: that is the CHGame menu's rule, not itch.io's.

    python tools/make_itch_cover.py            writes metadata/itch_cover.png

Needs Python 3 with Pillow, and the Impact font (Windows has it; elsewhere give it
with --font). Commit the PNG it writes: the release build does not run this."""
import argparse, math, os, sys
from PIL import Image, ImageDraw, ImageFilter, ImageFont

import make_boxart as art
from make_boxart import INK, RAY1, RAY2, GOLD, MORTAR, YELLOW, BLUE, PINK, WHITE, CELL, FLOOR

ROOT = art.ROOT
W, H = 126, 100             # the picture in the game's pixels
SCALE = 5                   # 630x500, itch.io's recommended size
MIN_SIZE = (315, 250)       # itch.io's smallest


def title(canvas, text, y, bottom, width, font):
    """the title, outlined and with a drop shadow as on the box art, centred, as big
    as fits in width and above bottom; returns the row under it"""
    size = 60
    while True:
        f = ImageFont.truetype(font, size)
        l, t, r, b = f.getbbox(text)
        if (r - l <= width and y + (b - t) + 8 <= bottom) or size <= 8:
            break
        size -= 1
    w, h = r - l, b - t
    m = Image.new("L", (w + 8, h + 8), 0)
    dm = ImageDraw.Draw(m)
    dm.fontmode = "1"
    dm.text((4 - l, 4 - t), text, font=f, fill=255)
    x0 = (W - m.width) // 2
    ring = m.filter(ImageFilter.MaxFilter(5))           # a 2-pixel outline
    canvas.paste(Image.new("RGBA", m.size, INK + (255,)), (x0 + 2, y + 2), ring)
    canvas.paste(Image.new("RGBA", m.size, INK + (255,)), (x0, y), ring)
    fill = Image.new("RGBA", m.size, YELLOW + (255,))
    ImageDraw.Draw(fill).rectangle((0, 4 + h * 55 // 100, m.width, m.height), fill=GOLD + (255,))
    canvas.paste(fill, (x0, y), m)
    return y + h + 8


def cover(font):
    gems = {
        "Y": art.faceted(art.tile(1), YELLOW),
        "B": art.faceted(art.tile(1), BLUE),
        "P": art.faceted(art.tile(1), PINK),
        "O": art.ball(),
        "W": art.wall(),
    }
    im = Image.new("RGBA", (W, H), RAY1 + (255,))
    d = ImageDraw.Draw(im)
    # the rays, bursting from the middle of the board
    cols, rows = 5, 3
    bx, by = (W - cols * CELL) // 2, H - rows * CELL - 6
    cx, cy = W // 2, by + rows * CELL // 2
    n = 20
    for i in range(0, n, 2):
        a0, a1 = 2 * math.pi * i / n, 2 * math.pi * (i + 1) / n
        d.polygon([(cx, cy), (cx + 300 * math.cos(a0), cy + 300 * math.sin(a0)),
                   (cx + 300 * math.cos(a1), cy + 300 * math.sin(a1))], fill=RAY2)

    # the frame and the floor, as on the box art
    x1, y1 = bx + cols * CELL - 1, by + rows * CELL - 1
    d.rectangle((bx - 4, by - 4, x1 + 4, y1 + 4), fill=INK)
    d.rectangle((bx - 3, by - 3, x1 + 3, y1 + 3), fill=YELLOW)
    d.rectangle((bx - 1, by - 1, x1 + 1, y1 + 1), fill=INK)
    for r in range(rows * CELL // FLOOR):
        for c in range(cols * CELL // FLOOR):
            x, y = bx + c * FLOOR, by + r * FLOOR
            d.rectangle((x, y, x + FLOOR - 1, y + FLOOR - 1), fill=GOLD if (r + c) % 2 else MORTAR)

    # no two gems of a kind touch, but for the two yellow ones about to
    level = [".Y.YW",
             "P..BW",
             "BOWPW"]
    moving = (0, 1, 6)          # row, column, pixels past that column
    for r, line in enumerate(level):
        for c, k in enumerate(line):
            if k == ".":
                continue
            x, y = bx + c * CELL, by + r * CELL
            if (r, c) == moving[:2]:
                x += moving[2]
            im.alpha_composite(gems[k], (x, y))
    # speed lines trailing back to where it came from
    r, c, dx = moving
    gx, gy = bx + c * CELL + dx, by + r * CELL
    for ly, x0 in ((5, bx + 6), (10, bx + 2), (15, bx + 9)):
        d.line((x0, gy + ly, gx - 3, gy + ly), fill=WHITE)

    title(im, "PUZTRIX", 2, by - 5, W - 8, font)
    return im.convert("RGB").resize((W * SCALE, H * SCALE), Image.NEAREST)


def main():
    ap = argparse.ArgumentParser(description="the itch.io cover image of this game")
    ap.add_argument("--font", default=art.IMPACT, help="Impact's TTF file (default %(default)s)")
    a = ap.parse_args()
    if not os.path.isfile(a.font):
        sys.exit("no font %s: give Impact's TTF file with --font" % a.font)
    im = cover(a.font)
    if im.width < MIN_SIZE[0] or im.height < MIN_SIZE[1]:
        sys.exit("cover is %dx%d, itch.io wants %dx%d at least" % (im.size + MIN_SIZE))
    out = os.path.join(ROOT, "metadata", "itch_cover.png")
    im.save(out, optimize=True)
    print("%s: %dx%d" % (os.path.relpath(out, ROOT), im.width, im.height))


if __name__ == "__main__":
    main()
