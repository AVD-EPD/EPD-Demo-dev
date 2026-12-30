#!/usr/bin/env python3
"""Native 240x360 demo frames. Layout follows the 2.13 cards, drawn at 4x then boxed down."""
from __future__ import print_function

import math
import os

from PIL import Image, ImageDraw, ImageFont

W, H = 240, 360
SS = 4
SW, SH = W * SS, H * SS
ROW = W // 8
FRAME = ROW * H

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
PIC_C = os.path.join(ROOT, "BSP", "Picture", "pic.c")
ASSETS = os.path.join(ROOT, "assets")
WS_ROOT = os.path.normpath(os.path.join(ROOT, "..", "..", ".."))

BLACK, WHITE = 0, 255
SIDE = 40 * SS
GAP = 10 * SS


def font(path, size, index=0):
    return ImageFont.truetype(path, size, index=index)


F_IMPACT = r"C:\Windows\Fonts\impact.ttf"
F_ARIALB = r"C:\Windows\Fonts\arialbd.ttf"
F_ARIALI = r"C:\Windows\Fonts\ariali.ttf"
F_SEGOE = r"C:\Windows\Fonts\segoeui.ttf"
F_MSYH = r"C:\Windows\Fonts\msyh.ttc"
F_MSYHB = r"C:\Windows\Fonts\msyhbd.ttc"
if not os.path.isfile(F_ARIALI):
    F_ARIALI = F_SEGOE


def text_size(fnt, text):
    b = fnt.getbbox(text)
    return b[2] - b[0], b[3] - b[1]


def blit_text(img, xy, text, fnt, fill, anchor="lt"):
    d = ImageDraw.Draw(img)
    d.text(xy, text, font=fnt, fill=fill, anchor=anchor)


def render_text(text, fnt, fill, bg):
    dummy = Image.new("L", (8, 8), bg)
    d = ImageDraw.Draw(dummy)
    x0, y0, x1, y1 = d.textbbox((0, 0), text, font=fnt)
    pad = SS
    im = Image.new("L", (x1 - x0 + pad * 2, y1 - y0 + pad * 2), bg)
    ImageDraw.Draw(im).text((pad - x0, pad - y0), text, font=fnt, fill=fill)
    return im


def paste(dst, src, xy, bg=WHITE):
    x, y = int(xy[0]), int(xy[1])
    if bg == WHITE:
        mask = src.point(lambda p: 255 - p)
    else:
        mask = src.point(lambda p: p)
    dst.paste(src, (x, y), mask)


def rotate_text(text, fnt, fill, bg, angle):
    im = render_text(text, fnt, fill, bg)
    return im.rotate(angle, expand=True, resample=Image.Resampling.BICUBIC, fillcolor=bg)


def card_base():
    img = Image.new("L", (SW, SH), WHITE)
    d = ImageDraw.Draw(img)
    d.rectangle((SW - SIDE, 0, SW - 1, SH - 1), fill=BLACK)
    return img, d


def finish(img):
    small = img.resize((W, H), Image.Resampling.BOX)
    return small.point(lambda p: 255 if p >= 150 else 0).convert("1")


def draw_sidebar(img, header, footer):
    hf = font(F_ARIALB, 11 * SS)
    ff = font(F_ARIALB, 10 * SS)
    head = rotate_text(header, hf, WHITE, BLACK, 90)
    foot = rotate_text(footer, ff, WHITE, BLACK, 90)
    sx = SW - SIDE
    paste(img, head, (sx + (SIDE - head.size[0]) // 2, 18 * SS), bg=BLACK)
    paste(img, foot, (sx + (SIDE - foot.size[0]) // 2, SH - foot.size[1] - 16 * SS), bg=BLACK)


def draw_rule(d, y):
    d.line((GAP, y, SW - SIDE - GAP, y), fill=BLACK, width=max(2, SS // 2))


def draw_leaf(img, cx, cy, w, h, angle):
    leaf = Image.new("L", (w + 2, h + 2), WHITE)
    ld = ImageDraw.Draw(leaf)
    ld.ellipse((1, 1, w, h), fill=BLACK)
    ld.line((int(w * 0.18), h // 2, w - 2, h // 2), fill=WHITE, width=max(2, SS // 2))
    leaf = leaf.rotate(angle, expand=True, resample=Image.Resampling.BICUBIC, fillcolor=WHITE)
    paste(img, leaf, (cx - leaf.size[0] // 2, cy - leaf.size[1] // 2))


def draw_apple_shape(img, d, cx, cy, r):
    d.ellipse((cx - r, cy - int(r * 0.90), cx + r, cy + int(r * 1.05)), fill=BLACK)
    d.ellipse((cx - int(r * 0.78), cy - int(r * 1.02), cx + int(r * 0.78), cy + int(r * 0.55)), fill=BLACK)
    stem_w = max(3, int(r * 0.07))
    d.polygon(
        [
            (cx - stem_w, cy - int(r * 0.85)),
            (cx - stem_w // 2, cy - int(r * 1.42)),
            (cx + stem_w * 2, cy - int(r * 1.48)),
            (cx + stem_w, cy - int(r * 0.85)),
        ],
        fill=BLACK,
    )
    draw_leaf(img, cx + int(r * 0.55), cy - int(r * 1.18), int(r * 0.85), int(r * 0.38), -28)
    d.ellipse((cx - int(r * 0.52), cy - int(r * 0.22), cx - int(r * 0.12), cy + int(r * 0.22)), fill=WHITE)


def draw_whale_shape(d, cx, cy, s):
    d.ellipse((cx - int(s * 1.35), cy - int(s * 0.58), cx + int(s * 0.70), cy + int(s * 0.58)), fill=BLACK)
    d.polygon(
        [
            (cx + int(s * 0.35), cy),
            (cx + int(s * 1.15), cy - int(s * 0.78)),
            (cx + int(s * 0.72), cy - int(s * 0.08)),
            (cx + int(s * 1.22), cy + int(s * 0.72)),
            (cx + int(s * 0.32), cy + int(s * 0.12)),
        ],
        fill=BLACK,
    )
    d.polygon(
        [
            (cx - int(s * 0.05), cy + int(s * 0.08)),
            (cx + int(s * 0.22), cy + int(s * 0.55)),
            (cx - int(s * 0.28), cy + int(s * 0.42)),
        ],
        fill=BLACK,
    )
    d.ellipse((cx - int(s * 0.78), cy - int(s * 0.22), cx - int(s * 0.48), cy + int(s * 0.08)), fill=WHITE)
    pr = max(2, int(s * 0.08))
    d.ellipse((cx - int(s * 0.68) - pr, cy - int(s * 0.10) - pr, cx - int(s * 0.68) + pr, cy - int(s * 0.10) + pr), fill=BLACK)
    d.arc((cx - int(s * 1.05), cy - int(s * 0.05), cx - int(s * 0.55), cy + int(s * 0.35)), 20, 160, fill=WHITE, width=max(2, SS))
    bx, by = cx - int(s * 0.18), cy - int(s * 0.58)
    d.line((bx, by, bx, by - int(s * 0.22)), fill=BLACK, width=max(2, SS))
    for dx, dy, rw, rh in (
        (-int(s * 0.28), -int(s * 0.42), int(s * 0.16), int(s * 0.10)),
        (0, -int(s * 0.52), int(s * 0.18), int(s * 0.11)),
        (int(s * 0.26), -int(s * 0.40), int(s * 0.16), int(s * 0.10)),
    ):
        d.ellipse((bx + dx - rw, by + dy - rh, bx + dx + rw, by + dy + rh), fill=BLACK)


def draw_scene_shape(d, x0, y0, x1, y1):
    d.rectangle((x0, y0, x1, y1), outline=BLACK, width=2 * SS)
    inner = (x0 + 4 * SS, y0 + 4 * SS, x1 - 4 * SS, y1 - 4 * SS)
    d.rectangle(inner, fill=WHITE)
    ix0, iy0, ix1, iy1 = inner
    scx, scy = ix1 - 22 * SS, iy0 + 22 * SS
    for ang in range(-40, 95, 12):
        rad = math.radians(ang)
        d.line(
            (scx, scy, scx + int(math.cos(rad) * 20 * SS), scy + int(math.sin(rad) * 20 * SS)),
            fill=BLACK,
            width=max(2, SS),
        )
    d.ellipse((scx - 9 * SS, scy - 9 * SS, scx + 9 * SS, scy + 9 * SS), fill=WHITE)
    d.ellipse((scx - 8 * SS, scy - 8 * SS, scx + 8 * SS, scy + 8 * SS), outline=BLACK, width=SS)
    d.polygon(
        [
            (ix0, iy1),
            (ix0 + 18 * SS, iy0 + 58 * SS),
            (ix0 + 40 * SS, iy0 + 78 * SS),
            (ix0 + 78 * SS, iy0 + 18 * SS),
            (ix0 + 108 * SS, iy0 + 70 * SS),
            (ix1, iy1),
        ],
        fill=BLACK,
    )
    d.polygon(
        [
            (ix0 + 78 * SS, iy0 + 18 * SS),
            (ix0 + 96 * SS, iy0 + 52 * SS),
            (ix0 + 118 * SS, iy0 + 36 * SS),
            (ix1 - 8 * SS, iy1),
            (ix0 + 108 * SS, iy0 + 70 * SS),
        ],
        fill=WHITE,
    )
    d.polygon(
        [
            (ix0 + 78 * SS, iy0 + 18 * SS),
            (ix0 + 96 * SS, iy0 + 52 * SS),
            (ix0 + 118 * SS, iy0 + 36 * SS),
            (ix1 - 8 * SS, iy1),
            (ix0 + 108 * SS, iy0 + 70 * SS),
        ],
        outline=BLACK,
    )

    def tree(tx, ty, ts):
        d.polygon([(tx, ty - ts), (tx - ts // 2, ty - ts // 6), (tx + ts // 2, ty - ts // 6)], fill=WHITE)
        d.polygon([(tx, ty - int(ts * 0.62)), (tx - int(ts * 0.42), ty + ts // 10), (tx + int(ts * 0.42), ty + ts // 10)], fill=WHITE)
        d.polygon([(tx, ty - int(ts * 0.22)), (tx - int(ts * 0.50), ty + int(ts * 0.48)), (tx + int(ts * 0.50), ty + int(ts * 0.48))], fill=WHITE)
        d.rectangle((tx - ts // 12, ty + int(ts * 0.42), tx + ts // 12, ty + int(ts * 0.70)), fill=WHITE)

    tree(ix0 + 22 * SS, iy1 - 14 * SS, 16 * SS)
    tree(ix0 + 42 * SS, iy1 - 12 * SS, 12 * SS)


def draw_word_block(img, word, ipa, zh):
    big = font(F_IMPACT, 52 * SS)
    ipaf = font(F_SEGOE, 13 * SS)
    zhf = font(F_MSYHB, 22 * SS)
    word_im = rotate_text(word, big, BLACK, WHITE, 90)
    ipa_im = rotate_text(ipa, ipaf, BLACK, WHITE, 90)
    zh_im = rotate_text(zh, zhf, BLACK, WHITE, 90)
    content_r = SW - SIDE
    x_word = content_r - word_im.size[0] - 8 * SS
    y_word = SH - word_im.size[1] - 14 * SS
    paste(img, word_im, (x_word, y_word))
    paste(img, ipa_im, (8 * SS + zh_im.size[0] + 6 * SS, SH - ipa_im.size[1] - 20 * SS))
    paste(img, zh_im, (8 * SS, SH - zh_im.size[1] - 18 * SS))


def make_apple():
    img, d = card_base()
    draw_sidebar(img, "AVD WORDS", "01 / FRUIT")
    draw_apple_shape(img, d, 96 * SS, 82 * SS, 52 * SS)
    draw_rule(d, 168 * SS)
    draw_word_block(img, "apple", "/æpəl/", "苹果")
    return finish(img)


def make_whale():
    img, d = card_base()
    draw_sidebar(img, "AVD WORDS", "02 / OCEAN")
    draw_whale_shape(d, 100 * SS, 86 * SS, 46 * SS)
    draw_rule(d, 168 * SS)
    draw_word_block(img, "whale", "/weɪl/", "鲸鱼")
    return finish(img)


def make_avd():
    img = Image.new("L", (SW, SH), WHITE)
    d = ImageDraw.Draw(img)
    draw_scene_shape(d, 8 * SS, 8 * SS, SW - 8 * SS, 158 * SS)
    draw_rule(d, 172 * SS)
    big = font(F_IMPACT, 58 * SS)
    sub = font(F_ARIALB, 16 * SS)
    dim = font(F_ARIALB, 14 * SS)
    avd = rotate_text("AVD", big, BLACK, WHITE, 90)
    paper = rotate_text("E-PAPER", sub, BLACK, WHITE, 90)
    size = rotate_text("360 \u00d7 240", dim, WHITE, BLACK, 90)
    badge_w, badge_h = size.size[0] + 10 * SS, size.size[1] + 12 * SS
    badge = Image.new("L", (badge_w, badge_h), BLACK)
    paste(badge, size, ((badge_w - size.size[0]) // 2, (badge_h - size.size[1]) // 2), bg=BLACK)
    paste(img, avd, (SW - avd.size[0] - 10 * SS, SH - avd.size[1] - 12 * SS))
    paste(img, paper, (SW - avd.size[0] - paper.size[0] - 18 * SS, SH - paper.size[1] - 28 * SS))
    paste(img, badge, (12 * SS, SH - badge.size[1] - 16 * SS), bg=WHITE)
    return finish(img)


def make_all_w():
    return Image.new("1", (W, H), 1)


def pack(im):
    im = im.convert("1")
    out = bytearray(FRAME)
    for y in range(H):
        for bx in range(ROW):
            b = 0
            for bit in range(8):
                if im.getpixel((bx * 8 + bit, y)):
                    b |= 0x80 >> bit
            out[y * ROW + bx] = b
    return out


def dump_c(name, data, comment):
    lines = ["const uint8_t %s[] = {" % name]
    for i in range(0, len(data), 16):
        chunk = ", ".join("0x%02X" % b for b in data[i : i + 16])
        lines.append("    %s," % chunk)
    lines.append("};")
    lines.append("")
    return "/* %s */\n" % comment + "\n".join(lines) + "\n"


def main():
    os.makedirs(ASSETS, exist_ok=True)
    frames = [
        ("ALL_W", make_all_w(), "240 x 360, MSB first, white = 1. Full white frame."),
        ("APPLE", make_apple(), "240 x 360 apple card, drawn at native resolution."),
        ("WHALE", make_whale(), "240 x 360 whale card, drawn at native resolution."),
        ("AVD", make_avd(), "240 x 360 AVD card, resolution marked 360 x 240."),
    ]
    packed = []
    parts = ['#include "pic.h"', '#include "E0352A01.h"', ""]
    for name, img, comment in frames:
        data = pack(img)
        if len(data) != FRAME:
            raise SystemExit("bad frame length for %s" % name)
        packed.append((name, data))
        parts.append(dump_c(name, data, comment))
        if name != "ALL_W":
            img.save(os.path.join(ASSETS, name + ".png"))
            img.save(os.path.join(WS_ROOT, name + ".bmp"), "BMP")

    parts.append("/* ARMCC 5: a negative array size reports an invalid frame at build time. */")
    parts.append(
        "#define CHECK_FRAME(name) typedef char name##_size_check[(sizeof(name) == EPD_FRAME_BYTES) ? 1 : -1]"
    )
    parts.append("")
    for name, _ in packed:
        parts.append("CHECK_FRAME(%s);" % name)
    parts.append("")
    with open(PIC_C, "w") as f:
        f.write("\n".join(parts))
    print("wrote", PIC_C)


if __name__ == "__main__":
    main()
