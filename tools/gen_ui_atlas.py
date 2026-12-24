#!/usr/bin/env python3
"""Gera src/ui_atlas.h: atlas A8 1024x512 com a fonte Roboto Medium (4 tamanhos) e formas (retangulo arredondado,
circulo, triangulos, sombra). Uso: python3 gen_ui_atlas.py <Roboto-Medium.ttf> <saida ui_atlas.h>"""
import sys
from PIL import Image, ImageDraw, ImageFont, ImageFilter

W, HMAX = 1024, 1024
H = HMAX
font_path, out_path = sys.argv[1], sys.argv[2]

atlas = Image.new("L", (W, H), 0)
d = ImageDraw.Draw(atlas)

SS = 4  # supersampling das formas
def shape(w, h, fn):
    im = Image.new("L", (w * SS, h * SS), 0)
    fn(ImageDraw.Draw(im), w * SS, h * SS)
    return im.resize((w, h), Image.LANCZOS)

shapes = {}
def put(name, im, x, y):
    atlas.paste(im, (x, y))
    shapes[name] = (x, y, im.size[0], im.size[1])

# branco solido
put("white", Image.new("L", (8, 8), 255), 0, 0)
# retangulo arredondado 48x48, raio 20 (9-slice com canto 20)
put("rrect", shape(48, 48, lambda g, w, h: g.rounded_rectangle([0, 0, w - 1, h - 1], radius=20 * SS, fill=255)), 16, 0)
# circulo 64x64
put("circle", shape(64, 64, lambda g, w, h: g.ellipse([0, 0, w - 1, h - 1], fill=255)), 72, 0)
# triangulos 32x32
put("tri_l", shape(32, 32, lambda g, w, h: g.polygon([(w - 1, 0), (w - 1, h - 1), (0, h // 2)], fill=255)), 144, 0)
put("tri_r", shape(32, 32, lambda g, w, h: g.polygon([(0, 0), (0, h - 1), (w - 1, h // 2)], fill=255)), 184, 0)
put("tri_u", shape(32, 32, lambda g, w, h: g.polygon([(0, h - 1), (w - 1, h - 1), (w // 2, 0)], fill=255)), 224, 0)
put("tri_d", shape(32, 32, lambda g, w, h: g.polygon([(0, 0), (w - 1, 0), (w // 2, h - 1)], fill=255)), 264, 0)
# sombra suave 96x96 (retangulo arredondado borrado; 9-slice com canto 40)
sh = Image.new("L", (96, 96), 0)
ImageDraw.Draw(sh).rounded_rectangle([24, 24, 71, 71], radius=14, fill=255)
sh = sh.filter(ImageFilter.GaussianBlur(11))
put("shadow", sh, 312, 0)
# marca de selecao (check) 40x40
def check(g, w, h):
    g.line([(w * 0.12, h * 0.55), (w * 0.40, h * 0.82), (w * 0.88, h * 0.2)], fill=255, width=int(w * 0.16), joint="curve")
put("check", shape(40, 40, check), 416, 0)

# fonte
sizes = [20, 26, 34, 56]
extra = "ÁÀÂÃÄÇÉÈÊËÍÎÏÑÓÔÕÖÚÛÜáàâãäçéèêëíîïñóôõöúûüßªº¿¡«»•…·°×–—’“”"
cps_full = list(range(32, 127)) + [ord(c) for c in extra]
cps_xl = list(range(32, 127))
glyphs = []  # (size_idx, cp, x, y, w, h, xoff, yoff, adv)
x, y, rowh = 0, 100, 0   # abaixo da sombra (96 de altura)
metrics = []
for si, px in enumerate(sizes):
    f = ImageFont.truetype(font_path, px)
    asc, desc = f.getmetrics()
    metrics.append((asc, desc, asc + desc + max(2, px // 8)))
    for cp in (cps_xl if si == 3 else cps_full):
        ch = chr(cp)
        adv = f.getlength(ch)
        bb = f.getbbox(ch, anchor="ls")
        gw, gh = bb[2] - bb[0], bb[3] - bb[1]
        if gw <= 0 or gh <= 0:
            glyphs.append((si, cp, 0, 0, 0, 0, 0, 0, int(round(adv))))
            continue
        gw += 2; gh += 2
        if x + gw + 1 > W:
            x = 0; y += rowh + 1; rowh = 0
        if y + gh > H:
            sys.exit("atlas cheio: aumente H")
        im = Image.new("L", (gw, gh), 0)
        ImageDraw.Draw(im).text((1 - bb[0], 1 - bb[1]), ch, font=f, fill=255, anchor="ls")
        # anchor 'ls': origem na linha de base; o bbox esta relativo a ela
        atlas.paste(im, (x, y))
        glyphs.append((si, cp, x, y, gw, gh, bb[0] - 1, bb[1] - 1, int(round(adv))))
        x += gw + 1
        rowh = max(rowh, gh)
used_h = y + rowh
print("atlas usado ate y=%d de %d, %d glifos" % (used_h, H, len(glyphs)), file=sys.stderr)

H = (used_h + 8 + 7) // 8 * 8
atlas = atlas.crop((0, 0, W, H))
px = atlas.tobytes()
with open(out_path, "w", encoding="utf-8", newline="\n") as o:
    o.write("/* GERADO por tools/gen_ui_atlas.py (Roboto Medium, Apache-2.0). Nao edite. */\n#pragma once\n#include <stdint.h>\n")
    o.write("#define UI_ATLAS_W %d\n#define UI_ATLAS_H %d\n" % (W, H))
    o.write("typedef struct { uint16_t cp; uint8_t size; uint16_t x, y; uint8_t w, h; int8_t xoff, yoff; uint8_t adv; } UiGlyph;\n")
    o.write("typedef struct { uint8_t ascent, descent, line; } UiFontMetrics;\n")
    o.write("typedef struct { uint16_t x, y, w, h; } UiShape;\n")
    o.write("enum { UI_FONT_S, UI_FONT_M, UI_FONT_L, UI_FONT_XL, UI_FONT_COUNT };\n")
    o.write("static const UiFontMetrics ui_font_metrics[UI_FONT_COUNT] = {%s};\n" % ",".join("{%d,%d,%d}" % m for m in metrics))
    names = ["white", "rrect", "circle", "tri_l", "tri_r", "tri_u", "tri_d", "shadow", "check"]
    o.write("enum { %s, UI_SHAPE_COUNT };\n" % ", ".join("UI_SH_" + n.upper() for n in names))
    o.write("static const UiShape ui_shapes[UI_SHAPE_COUNT] = {%s};\n" % ",".join("{%d,%d,%d,%d}" % shapes[n] for n in names))
    o.write("#define UI_GLYPH_COUNT %d\n" % len(glyphs))
    o.write("static const UiGlyph ui_glyphs[UI_GLYPH_COUNT] = {\n")
    for g in glyphs:
        o.write("{%d,%d,%d,%d,%d,%d,%d,%d,%d},\n" % (g[1], g[0], g[2], g[3], g[4], g[5], g[6], g[7], g[8]))
    o.write("};\n")
    o.write("static const uint8_t ui_atlas_px[UI_ATLAS_W * UI_ATLAS_H] = {\n")
    for i in range(0, len(px), 48):
        o.write(",".join(str(b) for b in px[i:i + 48]) + ",\n")
    o.write("};\n")
atlas.save(out_path.replace(".h", "_preview.png"))
