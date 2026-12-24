# uso: python3 gen_art.py <pasta com as artes> <pasta src>
# Artes do menu (feitas pelo Matherzin): 1.webp morcego, 2.webp logo em ingles, 7.webp portugues, 8.webp espanhol, 3-6.jpg fundos.
#   art_ui.bin  folha 1024x256 A8R8G8B8 (big-endian): logo grande, logo do cabecalho, morcego, morcego pequeno
#   art_bg.bin  4 fundos 1280x720 em DXT1, palavras de 16 bits big-endian
import sys
import numpy as np
from PIL import Image, ImageChops, ImageDraw, ImageFilter
src, out = sys.argv[1], sys.argv[2]

def outline(im, h, px, color):
    """reduz para a altura h com um contorno por fora (a silhueta preta some num fundo escuro)"""
    k = 4; H = (h - 2 * px - 2) * k; W = round(im.width * H / im.height); m = (px + 1) * k
    big = Image.new('RGBA', (W + 2 * m, H + 2 * m)); r = im.resize((W, H), Image.LANCZOS); big.paste(r, (m, m))
    a = big.getchannel('A'); d = a.filter(ImageFilter.MaxFilter(2 * px * k + 1)).filter(ImageFilter.GaussianBlur(k * 0.6))
    base = Image.new('RGBA', big.size, color + (0,)); base.putalpha(d)
    base.alpha_composite(big)
    return base.resize((round(base.width / k), h), Image.LANCZOS)

en = Image.open(src + '/2.webp').convert('RGBA'); box = en.getchannel('A').point(lambda v: 255 * (v > 8)).getbbox()
def logo(f):   # a silhueta e' a mesma nos tres: o recorte limpo do primeiro tira os pontos soltos dos outros e os alinha
    im = Image.open(src + '/' + f).convert('RGBA').resize(en.size, Image.LANCZOS)
    a = im.getchannel('A'); im = Image.alpha_composite(Image.new('RGBA', im.size, (0, 0, 0, 255)), im)
    print(f, 'silhueta diferente em %.2f%%' % (100 * np.mean(np.abs(np.asarray(a).astype(int) - np.asarray(en.getchannel('A'))) > 128)))
    im.putalpha(en.getchannel('A')); return im.crop(box)
logos = [logo(f) for f in ('7.webp', '2.webp', '8.webp')]   # na ordem de LANG_*
bat = Image.open(src + '/1.webp').convert('RGB'); k = Image.new('L', (bat.width * 2, bat.height * 2))
ImageDraw.Draw(k).ellipse((6, 6, k.width - 7, k.height - 7), fill=255); bat = bat.convert('RGBA'); bat.putalpha(k.resize(bat.size, Image.LANCZOS))
sheet = Image.new('RGBA', (1024, 256)); rects = []
def put(im, x, y): sheet.paste(im, (x, y)); rects.append((x, y, im.width, im.height))
for i, l in enumerate(logos): put(outline(l, 222, 2, (92, 104, 158)), 212 * i, 0)
for i, l in enumerate(logos): put(outline(l, 118, 1, (92, 104, 158)), 640 + 114 * i, 0)
put(bat.resize((160, 102), Image.LANCZOS), 640, 124)
put(bat.resize((50, 32), Image.LANCZOS), 808, 124)
for i, a in enumerate(rects):
    assert a[0] + a[2] <= 1024 and a[1] + a[3] <= 256
    for b in rects[:i]: assert a[0] >= b[0] + b[2] or b[0] >= a[0] + a[2] or a[1] >= b[1] + b[3] or b[1] >= a[1] + a[3], (a, b)
p = np.asarray(sheet).astype('uint32')
(p[..., 3] << 24 | p[..., 0] << 16 | p[..., 1] << 8 | p[..., 2]).astype('>u4').tofile(out + '/art_ui.bin')

def dxt1(im):
    a = np.asarray(im.convert('RGB')).astype('float64'); h, w, _ = a.shape
    b = a.reshape(h // 4, 4, w // 4, 4, 3).transpose(0, 2, 1, 3, 4).reshape(-1, 16, 3)
    mean = b.mean(1, keepdims=True); d = b - mean
    _, v = np.linalg.eigh(np.einsum('nij,nik->njk', d, d)); ax = v[:, :, 2]
    t = np.einsum('nij,nj->ni', d, ax)
    e0 = mean[:, 0] + ax * t.max(1)[:, None]; e1 = mean[:, 0] + ax * t.min(1)[:, None]
    q = np.array([31, 63, 31.]); wt = np.array([1, 0, 2 / 3, 1 / 3]); best = None
    for _ in range(3):
        c0 = np.clip(np.rint(e0 / 255 * q), 0, q).astype(int); c1 = np.clip(np.rint(e1 / 255 * q), 0, q).astype(int)
        w0 = c0[:, 0] << 11 | c0[:, 1] << 5 | c0[:, 2]; w1 = c1[:, 0] << 11 | c1[:, 1] << 5 | c1[:, 2]
        s = w0 < w1; c0[s], c1[s] = c1[s].copy(), c0[s].copy(); w0, w1 = np.maximum(w0, w1), np.minimum(w0, w1)
        f0 = c0 / q * 255; f1 = c1 / q * 255
        pal = f0[:, None] * wt[None, :, None] + f1[:, None] * (1 - wt)[None, :, None]
        err = ((b[:, :, None] - pal[:, None]) ** 2).sum(3); ix = err.argmin(2); ix[w0 == w1] = 0
        er = np.take_along_axis(err, ix[..., None], 2).sum((1, 2))
        if best is None: best = [er, w0, w1, ix]
        else:
            g = er < best[0]
            for i, x in enumerate((er, w0, w1, ix)): best[i][g] = x[g]
        A = wt[ix]; B = 1 - A; aa = (A * A).sum(1); bb = (B * B).sum(1); ab = (A * B).sum(1); det = aa * bb - ab * ab
        ok = det > 1e-6; det = np.where(ok, det, 1)
        ra = np.einsum('ni,nij->nj', A, b); rb = np.einsum('ni,nij->nj', B, b)
        e0 = np.where(ok[:, None], (ra * bb[:, None] - rb * ab[:, None]) / det[:, None], f0)
        e1 = np.where(ok[:, None], (rb * aa[:, None] - ra * ab[:, None]) / det[:, None], f1)
    er, w0, w1, ix = best
    bits = (ix << (2 * np.arange(16))).sum(1)
    print('psnr %.1f' % (10 * np.log10(255 ** 2 / (er.sum() / b.size))))
    return np.stack([w0, w1, bits & 0xFFFF, bits >> 16], 1).astype('>u2').tobytes()

with open(out + '/art_bg.bin', 'wb') as f:
    for n in (6, 4, 3, 5):   # Gotham, parque do Coringa, viloes, Sr. Frio
        f.write(dxt1(Image.open('%s/%d.jpg' % (src, n)).convert('RGB').resize((1280, 720), Image.LANCZOS)))
with open(out + '/art.h', 'w', newline='\n') as f:
    f.write('/* GERADO por tools/gen_art.py. Nao edite. */\n#pragma once\n#include <stdint.h>\n'
            'enum { ART_LOGO, ART_LOGO_S = 3, ART_BAT = 6,   /* os logos: + LANG_* */ ART_BAT_S, ART_COUNT };\nenum { BG_GOTHAM, BG_PARQUE, BG_VILOES, BG_GELO, BG_COUNT };\n'
            'enum { ART_W = 1024, ART_H = 256, BG_W = 1280, BG_H = 720 };\n'
            'static const struct { short x, y, w, h; } k_art[ART_COUNT] = { %s };\n' % ', '.join('{ %d, %d, %d, %d }' % r for r in rects) +
            'extern "C" const uint32_t art_ui_px[ART_W * ART_H];\nextern "C" const uint8_t art_bg_px[BG_COUNT][BG_W * BG_H / 2];\n')
bg = Image.new('RGBA', (1024, 256), (23, 28, 51, 255)); bg.alpha_composite(sheet); bg.convert('RGB').save(src + '/folha.png')
print(rects)
