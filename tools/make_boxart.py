"""The box art of this game's .chgame cart: metadata/boxart.png, the 128x128
picture CHGame's SD menu shows for it (tools/build_releases.py puts it in the
cart). A poster made from the game's own art: a flat background, the hero
sprites big with a dark outline, a big outlined title, a palette picked by
hand. At most 11 colours: the menu's picture rule (CHGame's spec/card.md),
which also wants it opaque and exactly 128x128.

    python tools/make_boxart.py            writes metadata/boxart.png
    python tools/make_boxart.py --show 3   and metadata/boxart_x3.png to look at

Needs Python 3 with Pillow, and the Impact font (Windows has it; elsewhere
give it with --font). When a CHGame clone is found (--chgame, CHGAME_DIR or
c:/github/CHGame) its own picture check runs on the result too.

Everything in it is the game's own art (assets/skins/default): the gems, the
ball and the wall tile from blocks.png, sky blue rays behind it, and a board of the
game's orange floor checker in the two colours of background.png's brick wall.

Commit the PNG it writes: the release build does not run this."""
import argparse, math, os, random, sys
from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
IMPACT = "C:/Windows/Fonts/impact.ttf"


def keyed(path):
    """an image with the game's see-through colour, pure magenta, see-through"""
    im = Image.open(path).convert("RGBA")
    px = im.load()
    for y in range(im.height):
        for x in range(im.width):
            if px[x, y][:3] == (255, 0, 255):
                px[x, y] = (0, 0, 0, 0)
    return im


def skin(game, name):
    """one of the game's own images, from its default skin"""
    for d in ("default", "Default"):
        p = os.path.join(ROOT, "assets", "skins", d, name + ".png")
        if os.path.exists(p):
            return keyed(p)
    raise FileNotFoundError("assets/skins/default/" + name + ".png")


def frame(strip, i, w, h=None):
    h = h or w
    return strip.crop((0, i * h, w, i * h + h))


def outlined(sprite, col, scale):
    """a 1-pixel outline at the sprite's own pixel size, then scaled up"""
    a = sprite.split()[3].point(lambda v: 255 if v > 127 else 0)
    big = Image.new("RGBA", (sprite.width + 2, sprite.height + 2), (0, 0, 0, 0))
    ring = Image.new("L", big.size, 0)
    ring.paste(a, (1, 1))
    ring = ring.filter(ImageFilter.MaxFilter(3))
    big.paste(Image.new("RGBA", big.size, col + (255,)), (0, 0), ring)
    s = sprite.copy()
    s.putalpha(a)
    big.alpha_composite(s, (1, 1))
    return big.resize((big.width * scale, big.height * scale), Image.NEAREST)


class Poster:
    def __init__(self, fixed, share=(), method=Image.Quantize.MEDIANCUT):
        self.method = method
        self.fixed = [tuple(c) for c in fixed]          # the colours picked by hand
        self.share = [tuple(c) for c in share]          # of those, the ones sprites may take too
        self.bg = Image.new("RGB", (128, 128), self.fixed[0])
        self.d = ImageDraw.Draw(self.bg)
        self.sprites = Image.new("RGBA", (128, 128), (0, 0, 0, 0))
        self.d_sprites = ImageDraw.Draw(self.sprites)
        self.top = Image.new("RGBA", (128, 128), (0, 0, 0, 0))   # the title, over everything

    def rays(self, cx, cy, c1, c2, n=16):
        self.d.rectangle((0, 0, 127, 127), fill=c1)
        for i in range(0, n, 2):
            a0, a1 = 2 * math.pi * i / n, 2 * math.pi * (i + 1) / n
            self.d.polygon([(cx, cy), (cx + 300 * math.cos(a0), cy + 300 * math.sin(a0)),
                            (cx + 300 * math.cos(a1), cy + 300 * math.sin(a1))], fill=c2)

    def sprite(self, im, x, y, scale=1, outline=None):
        im = outlined(im, outline, scale) if outline else im.resize((im.width * scale, im.height * scale), Image.NEAREST)
        self.sprites.alpha_composite(im, (int(x), int(y)))

    def title(self, text, y, fill_top, fill_bottom, outline, shadow=None, width=120, max_size=40, x=None,
              bottom=None):
        """the title, as wide as width at most and, given bottom, ending above
        that row; returns the row below it, for what goes under it"""
        for c in (fill_top, fill_bottom, outline) + ((shadow,) if shadow else ()):
            if c not in self.fixed:
                self.fixed.append(c)
        size = max_size
        while True:
            f = ImageFont.truetype(IMPACT, size)
            l, t, r, b = f.getbbox(text)
            low = y + (b - t) + 6 + (2 if shadow else 0)
            if (r - l <= width and (bottom is None or low <= bottom)) or size <= 8:
                break
            size -= 1
        w, h = r - l, b - t
        m = Image.new("L", (w + 8, h + 8), 0)
        dm = ImageDraw.Draw(m)
        dm.fontmode = "1"
        dm.text((4 - l, 4 - t), text, font=f, fill=255)
        x0 = (128 - m.width) // 2 if x is None else x
        ring = m.filter(ImageFilter.MaxFilter(5))           # a 2-pixel outline
        if shadow:
            self.top.paste(Image.new("RGBA", m.size, shadow + (255,)), (x0 + 2, y + 2), ring)
        self.top.paste(Image.new("RGBA", m.size, outline + (255,)), (x0, y), ring)
        fill = Image.new("RGBA", m.size, fill_top + (255,))
        ImageDraw.Draw(fill).rectangle((0, 4 + h * 55 // 100, m.width, m.height), fill=fill_bottom + (255,))
        self.top.paste(fill, (x0, y), m)
        return y + h + 6 + (2 if shadow else 0)

    def render(self):
        """The background and title are drawn in the hand-picked colours. The
        sprites' own colours are cut by median cut to the slots those leave, and
        a sprite pixel takes only one of those (or a hand-picked colour it is
        exactly): mapped to the nearest of all, a hero's skin turned sky blue."""
        fixed = list(dict.fromkeys(self.fixed))
        spare = 11 - len(fixed)
        own = [p[:3] for p in self.sprites.get_flattened_data() if p[3] > 127 and p[:3] not in fixed]
        extra = []
        if own and spare > 0:
            strip = Image.new("RGB", (len(own), 1))
            strip.putdata(own)
            q = strip.quantize(colors=min(spare, len(set(own))), method=self.method,
                               dither=Image.Dither.NONE)
            pal = q.getpalette()[:3 * len(q.getcolors())]
            extra = [tuple(pal[i:i + 3]) for i in range(0, len(pal), 3)]
        near = lambda p, pal: min(pal, key=lambda c: sum((a - b) ** 2 for a, b in zip(p, c)))
        out = self.bg.copy()
        px, sp = out.load(), self.sprites.load()
        cache = {}
        for y in range(128):
            for x in range(128):
                s = sp[x, y]
                if s[3] > 127:
                    c = s[:3]
                    if c not in fixed:
                        if c not in cache:
                            cache[c] = near(c, (extra + self.share) or fixed)
                        c = cache[c]
                    px[x, y] = c
        res = out.convert("RGBA")
        res.alpha_composite(self.top)
        res = res.convert("RGB")
        # what is left off the palette (the title's own colours are in it)
        pal = fixed + extra
        bad = {c for _, c in res.getcolors(1 << 16) if c not in pal}
        if bad:
            px = res.load()
            for y in range(128):
                for x in range(128):
                    if px[x, y] in bad:
                        px[x, y] = near(px[x, y], pal)
        return res


# ---------------------------------------------------------------- the picture
# Every colour is picked by hand, eleven in all: the picture rule's limit
INK = (16, 16, 40)          # outlines, the title's ring and shadow
RAY1 = (72, 152, 216)      # the rays: a light sky blue the gold title and board stand out on
RAY2 = (40, 104, 176)      # and a deeper blue between them
GOLD = (232, 160, 16)       # the floor's checker, in the colours of background.png's brick wall
MORTAR = (150, 82, 8)       # and the wall tile's edges
STONE = (104, 52, 20)      # the wall tiles: a deep brown, of a kind with the gold floor
YELLOW = (248, 222, 40)     # the three gems, blocks.png's first three
BLUE = (48, 96, 232)
PINK = (230, 52, 150)
WHITE = (255, 255, 255)     # the speed lines and the ball's shine
GREY = (184, 184, 204)      # the ball, blocks.png's fourth, and the speed lines

CELL = 20                   # a 10x10 tile drawn twice its size
FLOOR = 4                   # a square of the floor's checker, five to a cell


def tile(i):
    """tile i of blocks.png: 0 yellow, 1 blue, 2 pink gem, 3 ball, 4 wall"""
    return frame(skin("puztrix", "blocks"), i, 10)


def wall():
    """The wall tile, the block that never moves: brickwork, as the game's own
    background is, and no outline. Four rows of 10x5 bricks a tile, every other
    row offset by half a brick; the mortar dark, each brick's top edge in the
    floor's brown to give it some light. A row is a quarter of the tile, so the
    walls stacked down the side carry on as one"""
    s = CELL
    bw, bh = 10, 5
    im = Image.new("RGBA", (s, s), STONE + (255,))
    d = ImageDraw.Draw(im)
    for row in range(s // bh):
        y = row * bh
        # the mortar under the row and the light along the top of its bricks.
        # Not under the last row: the tile would end on a dark line, and the
        # light top of the tile below already parts the rows where walls stack
        if y + bh < s:
            d.line((0, y + bh - 1, s - 1, y + bh - 1), fill=INK)
        d.line((0, y, s - 1, y), fill=MORTAR)
        for x in range(-(bw // 2) * (row % 2), s, bw):
            if x > 0:
                d.line((x, y, x, y + bh - (2 if y + bh < s else 1)), fill=INK)
    return im


def faceted(piece, fill):
    """A gem in its own colour, its shape and cut drawn in black: a black
    outline, a second pixel of it on the bottom and right for the shadow side,
    and a clean cut across its face - the girdle across its widest row, two
    lines up from it to the flat top and two down to the point - fitted to the
    gem's own outline from blocks.png. No other shade on it"""
    s = CELL
    big = piece.resize((s, s), Image.NEAREST)
    src = big.load()
    inside = lambda x, y: 0 <= x < s and 0 <= y < s and src[x, y][3] > 127
    rows = {y: [x for x in range(s) if inside(x, y)] for y in range(s)}
    rows = {y: (r[0], r[-1]) for y, r in rows.items() if r}
    top, bottom = min(rows), max(rows)
    # the girdle: the first of the widest rows, where the top meets the point
    widest = max(r[1] - r[0] for r in rows.values())
    g = min(y for y, r in rows.items() if r[1] - r[0] == widest) + 1
    gl, gr = rows[g]
    tl, tr = rows[top]
    cx = (rows[bottom][0] + rows[bottom][1]) // 2

    cut = Image.new("L", (s, s), 0)
    d = ImageDraw.Draw(cut)
    d.line((gl, g, gr, g), fill=255)
    d.line((tl + 3, top, gl + 4, g), fill=255)
    d.line((tr - 3, top, gr - 4, g), fill=255)
    d.line((gl + 4, g, cx, bottom), fill=255)
    d.line((gr - 4, g, cx, bottom), fill=255)
    lines = cut.load()

    out = Image.new("RGBA", (s, s), (0, 0, 0, 0))
    px = out.load()
    for y in range(s):
        for x in range(s):
            if not inside(x, y):
                continue
            edge = not (inside(x - 1, y) and inside(x, y - 1) and inside(x + 1, y) and inside(x, y + 1))
            shadow = not (inside(x + 2, y) and inside(x, y + 2))
            px[x, y] = (INK if (edge or shadow or lines[x, y]) else fill) + (255,)
    return out


def ball():
    """The ball, drawn as a circle the size of a cell rather than blocks.png's
    9 pixel one doubled, which came out lumpy. Outlined as the gems are, in
    black and a pixel heavier on the bottom and right, grey, with a white shine
    top left"""
    s = CELL
    mask = Image.new("L", (s, s), 0)
    ImageDraw.Draw(mask).ellipse((1, 1, s - 2, s - 2), fill=255)
    m = mask.load()
    inside = lambda x, y: 0 <= x < s and 0 <= y < s and m[x, y] > 127
    out = Image.new("RGBA", (s, s), (0, 0, 0, 0))
    px = out.load()
    for y in range(s):
        for x in range(s):
            if not inside(x, y):
                continue
            edge = not (inside(x - 1, y) and inside(x, y - 1) and inside(x + 1, y) and inside(x, y + 1))
            shadow = not (inside(x + 2, y) and inside(x, y + 2))
            px[x, y] = (INK if (edge or shadow) else GREY) + (255,)
    ImageDraw.Draw(out).ellipse((5, 5, 8, 8), fill=WHITE + (255,))
    return out


def puztrix():
    """The title over a burst of sky blue rays, and under it a level in play: the
    board tilted right, a yellow gem sliding over to its twin.
    What the game is about in one look: everything moves at once,
    and gems of a kind that touch are gone"""
    gems = {
        # the gems in their own colour, their shape and facets in black
        # one shape for all three: in blocks.png the yellow gem is a row shorter
        # than the others and drawn from its own it came out smaller
        "Y": faceted(tile(1), YELLOW),
        "B": faceted(tile(1), BLUE),
        "P": faceted(tile(1), PINK),
        "O": ball(),
        "W": wall(),
    }
    p = Poster([GOLD, MORTAR, INK, RAY1, RAY2, STONE, YELLOW, BLUE, PINK, WHITE, GREY],
               share=[GOLD, MORTAR, INK, RAY1, RAY2, STONE, YELLOW, BLUE, PINK, WHITE, GREY])
    # the board: five by four cells in a frame of wall tiles
    cols, rows = 5, 4
    bx, by = (128 - cols * CELL) // 2, 128 - rows * CELL - 7
    # sky blue rays bursting out from
    # the middle of the picture: sixteen, wide enough to still read as rays in
    # the strip of them the board leaves showing
    p.rays(64, 64, RAY1, RAY2, n=16)
    # the frame: the title's yellow, between thin dark lines that keep it crisp
    # against the rays outside and the gold floor inside
    x1, y1 = bx + cols * CELL - 1, by + rows * CELL - 1
    p.d.rectangle((bx - 4, by - 4, x1 + 4, y1 + 4), fill=INK)
    p.d.rectangle((bx - 3, by - 3, x1 + 3, y1 + 3), fill=YELLOW)
    p.d.rectangle((bx - 1, by - 1, x1 + 1, y1 + 1), fill=INK)
    # the floor: a fine checker of FLOOR pixel squares in the gold and brown of
    # the game's brick wall, like the game's own floor tile, not one square a gem
    for r in range(rows * CELL // FLOOR):
        for c in range(cols * CELL // FLOOR):
            x, y = bx + c * FLOOR, by + r * FLOOR
            p.d.rectangle((x, y, x + FLOOR - 1, y + FLOOR - 1), fill=GOLD if (r + c) % 2 else MORTAR)

    # No two gems of a kind touch, as in the game, where they would have gone
    # already, but for the two yellow ones about to
    level = ["W...W",
             ".Y.YW",
             "P..BW",
             "BOWPW"]
    # the yellow gem on its way to its twin: mid-slide, between the cells
    moving = (1, 1, 6)          # row, column, pixels past that column
    for r, line in enumerate(level):
        for c, k in enumerate(line):
            if k == ".":
                continue
            x, y = bx + c * CELL, by + r * CELL
            if (r, c) == moving[:2]:
                x += moving[2]
            p.sprite(gems[k], x, y, 1)
    # speed lines trailing back to where it came from
    r, c, dx = moving
    gx, gy = bx + c * CELL + dx, by + r * CELL
    for ly, x0 in ((5, bx + 6), (10, bx + 2), (15, bx + 9)):
        p.d_sprites.line((x0, gy + ly, gx - 3, gy + ly), fill=WHITE + (255,))

    # the title in the yellow and gold of the frame and the floor, with a black
    # drop shadow, and kept a few pixels clear of the playfield's frame
    p.title("PUZTRIX", 0, YELLOW, GOLD, INK, INK, width=122, max_size=40, bottom=by - 6)
    return p.render()


def main():
    global IMPACT
    ap = argparse.ArgumentParser(description="the box art of this game's .chgame cart")
    ap.add_argument("--font", default=IMPACT, help="Impact's TTF file (default %(default)s)")
    ap.add_argument("--chgame", default=os.environ.get("CHGAME_DIR", "c:/github/CHGame"),
                    help="a CHGame clone, for its own picture check (skipped without one)")
    ap.add_argument("--show", type=int, metavar="N", help="also write metadata/boxart_xN.png, N times bigger")
    a = ap.parse_args()
    if not os.path.isfile(a.font):
        sys.exit("no font %s: give Impact's TTF file with --font" % a.font)
    IMPACT = a.font
    im = puztrix()
    # the picture rule: CHGame's own check when there is a clone, else its gist
    problems = []
    if im.size != (128, 128):
        problems.append("not 128x128")
    if len(im.getcolors(1 << 16) or ()) > 11:
        problems.append("%d colours, 11 at most" % len(im.getcolors(1 << 16)))
    tools = os.path.join(a.chgame, "tools")
    if os.path.isfile(os.path.join(tools, "chcart", "model.py")):
        import io
        sys.path.insert(0, tools)
        from chcart.model import check_picture
        bio = io.BytesIO()
        im.save(bio, "PNG")
        problems += [i.message for i in check_picture(bio.getvalue(), "boxart")]
    if problems:
        sys.exit("box art breaks the picture rule: " + "; ".join(problems))
    out = os.path.join(ROOT, "metadata", "boxart.png")
    os.makedirs(os.path.dirname(out), exist_ok=True)
    im.save(out, optimize=True)
    print("%s: %d colours" % (os.path.relpath(out, ROOT), len(im.getcolors(1 << 16))))
    if a.show:
        big = os.path.join(ROOT, "metadata", "boxart_x%d.png" % a.show)
        im.resize((128 * a.show, 128 * a.show), Image.NEAREST).save(big)
        print(os.path.relpath(big, ROOT))


if __name__ == "__main__":
    main()
