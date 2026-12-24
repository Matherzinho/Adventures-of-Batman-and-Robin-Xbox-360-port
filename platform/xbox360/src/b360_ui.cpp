/* b360_ui: lote de quadrados texturizados (atlas A8 com fonte e formas) desenhados pelo Xenos com mistura alfa. */
#include <stdio.h>
#include <string.h>

#include "batman360_shaders.h"
#include "xsdk/gpu.h"
#include "xsdk/kernel.h"
#include "xsdk/shader.h"
#include "xsdk/texture.h"
#include "b360.h"
#include "b360_ui.h"

enum {
    MAX_QUADS = 6144,
    VERT_WORDS = 8,                    /* x y r g b a u v */
    VERT_BYTES = VERT_WORDS * 4,
    SLOT_BYTES = MAX_QUADS * 6 * VERT_BYTES,
    SLOTS = 2,
};

enum { IMG_W = 512, IMG_H = 256 };     /* 4 x 2 miniaturas de 128x72, com folga */
static XsdkShader s_vs, s_ps, s_ps_img;
static XsdkTexture s_tex, s_img, s_art, s_bg[BG_COUNT];
static XsdkSamplerState s_samp;
static volatile uint32_t *s_vmem;
static XsdkVertexElement s_layout[3];
static float s_buf[MAX_QUADS * 6 * VERT_WORDS];
static int s_nverts, s_flushed;        /* do lote; vertices ja emitidos neste quadro */
static uint32_t s_w = 1280, s_h = 720;
static uint32_t s_slot;
static int s_ready, s_art_ok;
static int16_t s_glyph_index[UI_FONT_COUNT][0x2100];

int ui_init(void)
{
    memset(s_glyph_index, 0xFF, sizeof s_glyph_index);   /* -1 */
    for (int i = 0; i < UI_GLYPH_COUNT; i++) {
        const UiGlyph &g = ui_glyphs[i];
        if (g.cp < 0x2100 && g.size < UI_FONT_COUNT) s_glyph_index[g.size][g.cp] = (int16_t)i;
    }
    NTSTATUS st = xsdk_shader_load(&s_vs, ui_vert.container, ui_vert.container_bytes);
    if (NT_SUCCESS(st)) st = xsdk_shader_load(&s_ps, ui_frag.container, ui_frag.container_bytes);
    memset(s_layout, 0, sizeof s_layout);
    s_layout[0].usage = XSDK_USAGE_POSITION; s_layout[0].format = XSDK_VERTEX_FLOAT2; s_layout[0].offset_bytes = 0;
    s_layout[1].usage = XSDK_USAGE_COLOR;    s_layout[1].format = XSDK_VERTEX_FLOAT4; s_layout[1].offset_bytes = 8;
    s_layout[2].usage = XSDK_USAGE_TEXCOORD; s_layout[2].format = XSDK_VERTEX_FLOAT2; s_layout[2].offset_bytes = 24;
    if (NT_SUCCESS(st)) {
        static const uint32_t strides[1] = { VERT_BYTES };
        st = xsdk_shader_set_vertex_layout(&s_vs, s_layout, 3, strides);
    }
    if (NT_SUCCESS(st)) st = xsdk_shader_load(&s_ps_img, uiimg_frag.container, uiimg_frag.container_bytes);
    if (NT_SUCCESS(st)) st = xsdk_texture_create(&s_img, XSDK_FORMAT_A8R8G8B8, IMG_W, IMG_H, 1, true);
    if (NT_SUCCESS(st)) st = xsdk_texture_create(&s_tex, XSDK_FORMAT_A8R8G8B8, UI_ATLAS_W, UI_ATLAS_H, 1, true);
    if (!NT_SUCCESS(st)) {
        xlog("ui: shaders/textura falharam: 0x%08X", (unsigned)st);
        return -1;
    }
    st = xsdk_texture_create(&s_art, XSDK_FORMAT_A8R8G8B8, ART_W, ART_H, 1, true);
    if (NT_SUCCESS(st)) {
        xsdk_texture_upload(&s_art, 0, art_ui_px, ART_W * 4);
        xsdk_gpu_invalidate(s_art.address, s_art.size_bytes);
    }
    for (int i = 0; i < BG_COUNT && NT_SUCCESS(st); i++) {
        st = xsdk_texture_create(&s_bg[i], XSDK_FORMAT_DXT1, BG_W, BG_H, 1, true);
        if (!NT_SUCCESS(st)) break;
        xsdk_texture_upload(&s_bg[i], 0, art_bg_px[i], BG_W / 4 * 8);
        xsdk_gpu_invalidate(s_bg[i].address, s_bg[i].size_bytes);
    }
    if (!NT_SUCCESS(st)) xlog("ui: sem as artes do menu: 0x%08X", (unsigned)st);
    s_art_ok = NT_SUCCESS(st);
    static uint32_t row[UI_ATLAS_W];
    for (int y = 0; y < UI_ATLAS_H; y++) {
        for (int x = 0; x < UI_ATLAS_W; x++) row[x] = 0x00FFFFFFu | ((uint32_t)ui_atlas_px[y * UI_ATLAS_W + x] << 24);
        xsdk_texture_upload_rows(&s_tex, 0, (uint32_t)y, 1, row, UI_ATLAS_W * 4);
    }
    xsdk_gpu_invalidate(s_tex.address, s_tex.size_bytes);
    XsdkSampler s;
    memset(&s, 0, sizeof s);
    s.mag_filter = XSDK_FILTER_LINEAR; s.min_filter = XSDK_FILTER_LINEAR; s.mip_filter = XSDK_FILTER_POINT;
    s.address_u = XSDK_ADDRESS_CLAMP; s.address_v = XSDK_ADDRESS_CLAMP;
    xsdk_texture_sampler_state(&s_samp, &s);
    s_vmem = (volatile uint32_t *)xsdk_gpu_alloc(SLOTS * SLOT_BYTES);
    if (!s_vmem) {
        xlog("ui: sem memoria de GPU para os vertices");
        return -2;
    }
    s_ready = 1;
    return 0;
}

void ui_begin(uint32_t w, uint32_t h)
{
    s_w = w;
    s_h = h;
    s_nverts = s_flushed = 0;
}

static void flush(const XsdkTexture *image)   /* NULL = letras e formas */
{
    if (!s_ready || s_nverts == 0) return;
    if (s_flushed + s_nverts > MAX_QUADS * 6) { s_nverts = 0; return; }
    volatile uint32_t *mem = s_vmem + (size_t)(s_slot % SLOTS) * (SLOT_BYTES / 4) + (size_t)s_flushed * VERT_WORDS;
    s_flushed += s_nverts;
    const uint32_t words = (uint32_t)s_nverts * VERT_WORDS;
    for (uint32_t i = 0; i < words; i++) {
        uint32_t v;
        memcpy(&v, &s_buf[i], 4);
        mem[i] = v;
    }
    xsdk_gpu_invalidate(xsdk_gpu_address(mem), words * 4);

    XsdkBlend b;
    memset(&b, 0, sizeof b);
    b.color_source = XSDK_BLEND_SRC_ALPHA; b.color_dest = XSDK_BLEND_ONE_MINUS_SRC_ALPHA; b.color_op = XSDK_BLEND_OP_ADD;
    b.alpha_source = XSDK_BLEND_ONE; b.alpha_dest = XSDK_BLEND_ONE_MINUS_SRC_ALPHA; b.alpha_op = XSDK_BLEND_OP_ADD;
    b.write_mask = XSDK_WRITE_ALL;
    XsdkBlendState bs;
    xsdk_gpu_blend_state(&bs, &b);
    xsdk_gpu_set_blend(&bs);

    xsdk_gpu_set_shaders(&s_vs, image ? &s_ps_img : &s_ps);
    xsdk_built_shader_set_literals(&ui_vert);
    if (image) xsdk_built_shader_set_literals(&uiimg_frag);
    else xsdk_built_shader_set_literals(&ui_frag);
    const float push[4] = { 2.0f / (float)s_w, 2.0f / (float)s_h, 0.0f, 0.0f };
    xsdk_gpu_set_vertex_constants(UI_VERT_PUSH, push, UI_VERT_PUSH_REGISTERS);
    if (image) xsdk_gpu_set_texture(UIIMG_FRAG_SAMPLER_0_0, image, &s_samp);
    else xsdk_gpu_set_texture(UI_FRAG_SAMPLER_0_0, &s_tex, &s_samp);
    xsdk_gpu_set_vertices(0, xsdk_gpu_address(mem), (uint32_t)s_nverts * VERT_BYTES);
    xsdk_gpu_draw(XSDK_PRIMITIVE_TRIANGLE_LIST, (uint32_t)s_nverts);
    s_nverts = 0;
}

void ui_end(void)
{
    flush(nullptr);
    s_slot++;
}

/* um quadrado com cores nos 4 cantos (a=tl, b=tr, c=bl, d=br) e UV em pixels do atlas */
static void quad(float x, float y, float w, float h, float u0, float v0, float u1, float v1,
                 uint32_t ctl, uint32_t ctr, uint32_t cbl, uint32_t cbr)
{
    if (s_nverts + 6 > MAX_QUADS * 6 || w <= 0.0f || h <= 0.0f) return;
    const float iu = 1.0f / (float)UI_ATLAS_W, iv = 1.0f / (float)UI_ATLAS_H;
    u0 *= iu; u1 *= iu; v0 *= iv; v1 *= iv;
    struct V { float x, y; uint32_t c; float u, v; };
    const V p[6] = {
        { x, y, ctl, u0, v0 }, { x + w, y, ctr, u1, v0 }, { x, y + h, cbl, u0, v1 },
        { x + w, y, ctr, u1, v0 }, { x + w, y + h, cbr, u1, v1 }, { x, y + h, cbl, u0, v1 },
    };
    float *o = &s_buf[(size_t)s_nverts * VERT_WORDS];
    for (int i = 0; i < 6; i++) {
        const uint32_t c = p[i].c;
        o[0] = p[i].x; o[1] = p[i].y;
        o[2] = (float)((c >> 16) & 255) * (1.0f / 255.0f);
        o[3] = (float)((c >> 8) & 255) * (1.0f / 255.0f);
        o[4] = (float)(c & 255) * (1.0f / 255.0f);
        o[5] = (float)(c >> 24) * (1.0f / 255.0f);
        o[6] = p[i].u; o[7] = p[i].v;
        o += VERT_WORDS;
    }
    s_nverts += 6;
}

void ui_image_set(int idx, const uint16_t *px)
{
    if (!s_ready) return;
    /* a textura vai em linhas inteiras: guarda a folha e manda as linhas da miniatura, com a borda repetida */
    static uint32_t sheet[IMG_W * IMG_H];
    const int X = (idx & 3) * 128, Y = (idx >> 2) * 80;
    for (int y = 0; y < 80; y++)
        for (int x = 0; x < 128; x++) {
            const uint32_t p = px[(y < 72 ? y : 71) * 128 + x];
            sheet[(Y + y) * IMG_W + X + x] = 0xFF000000u | (p >> 11 & 31) * 255 / 31 << 16 | (p >> 5 & 63) * 255 / 63 << 8 | (p & 31) * 255 / 31;
        }
    xsdk_texture_upload_rows(&s_img, 0, (uint32_t)Y, 80, &sheet[Y * IMG_W], IMG_W * 4);
    xsdk_gpu_invalidate(s_img.address, s_img.size_bytes);
}

void ui_image(int idx, float x, float y, float w, float h, uint32_t argb)
{
    flush(nullptr);
    const float X = (float)((idx & 3) * 128), Y = (float)((idx >> 2) * 80);
    /* quad() divide pelo tamanho do atlas de letras: passa as coordenadas ja na escala dele */
    const float ku = (float)UI_ATLAS_W / IMG_W, kv = (float)UI_ATLAS_H / IMG_H;
    quad(x, y, w, h, (X + 0.5f) * ku, (Y + 0.5f) * kv, (X + 127.5f) * ku, (Y + 71.5f) * kv, argb, argb, argb, argb);
    flush(&s_img);
}

void ui_art(int idx, float x, float y, uint32_t argb)
{
    if (!s_art_ok) return;
    flush(nullptr);
    const float ku = (float)UI_ATLAS_W / ART_W, kv = (float)UI_ATLAS_H / ART_H;
    const auto &a = k_art[idx];
    /* pixel certo na tela: sem borrar */
    quad((float)(int)(x + 0.5f), (float)(int)(y + 0.5f), a.w, a.h, a.x * ku, a.y * kv, (a.x + a.w) * ku, (a.y + a.h) * kv, argb, argb, argb, argb);
    flush(&s_art);
}

void ui_bg(int idx, float sw, float sh, float x, float y, float w, float h, uint32_t top, uint32_t bottom)
{
    if (!s_art_ok) return;
    flush(nullptr);
    const float ku = (float)UI_ATLAS_W / sw, kv = (float)UI_ATLAS_H / sh;
    quad(x, y, w, h, x * ku, y * kv, (x + w) * ku, (y + h) * kv, top, top, bottom, bottom);
    flush(&s_bg[idx]);
}

static void white_uv(float *u, float *v)
{
    *u = (float)ui_shapes[UI_SH_WHITE].x + 4.0f;
    *v = (float)ui_shapes[UI_SH_WHITE].y + 4.0f;
}

void ui_rect_v(float x, float y, float w, float h, uint32_t top, uint32_t bottom)
{
    float u, v; white_uv(&u, &v);
    quad(x, y, w, h, u, v, u, v, top, top, bottom, bottom);
}
void ui_rect_h(float x, float y, float w, float h, uint32_t left, uint32_t right)
{
    float u, v; white_uv(&u, &v);
    quad(x, y, w, h, u, v, u, v, left, right, left, right);
}
void ui_rect(float x, float y, float w, float h, uint32_t argb) { ui_rect_v(x, y, w, h, argb, argb); }

/* 9 fatias: canto de `src_c` pixels no atlas, `dc` no destino */
static void nine(const UiShape &s, float src_c, float x, float y, float w, float h, float dc, uint32_t c)
{
    if (dc * 2 > w) dc = w * 0.5f;
    if (dc * 2 > h) dc = h * 0.5f;
    const float sx = (float)s.x, sy = (float)s.y, sw = (float)s.w, sh = (float)s.h;
    const float xs[4] = { x, x + dc, x + w - dc, x + w };
    const float ys[4] = { y, y + dc, y + h - dc, y + h };
    const float us[4] = { sx, sx + src_c, sx + sw - src_c, sx + sw };
    const float vs[4] = { sy, sy + src_c, sy + sh - src_c, sy + sh };
    for (int j = 0; j < 3; j++)
        for (int i = 0; i < 3; i++)
            quad(xs[i], ys[j], xs[i + 1] - xs[i], ys[j + 1] - ys[j], us[i], vs[j], us[i + 1], vs[j + 1], c, c, c, c);
}

void ui_round(float x, float y, float w, float h, float radius, uint32_t argb)
{
    nine(ui_shapes[UI_SH_RRECT], 20.0f, x, y, w, h, radius, argb);
}

void ui_shadow(float x, float y, float w, float h, float spread, uint32_t argb)
{
    /* fonte 96x96: o retangulo cheio ocupa 24..71; a margem de 24 px vira `spread` */
    const UiShape &s = ui_shapes[UI_SH_SHADOW];
    const float k = spread / 24.0f;
    const float tw = w + 2 * spread, th = h + 2 * spread;
    const float c = 40.0f * k;
    const float sx = (float)s.x, sy = (float)s.y;
    const float xs[4] = { x - spread, x - spread + c, x + w + spread - c, x + w + spread };
    const float ys[4] = { y - spread, y - spread + c, y + h + spread - c, y + h + spread };
    (void)tw; (void)th;
    const float us[4] = { sx, sx + 40, sx + 56, sx + 96 };
    const float vs[4] = { sy, sy + 40, sy + 56, sy + 96 };
    for (int j = 0; j < 3; j++)
        for (int i = 0; i < 3; i++)
            quad(xs[i], ys[j], xs[i + 1] - xs[i], ys[j + 1] - ys[j], us[i], vs[j], us[i + 1], vs[j + 1], argb, argb, argb, argb);
}

void ui_shape(int shape, float x, float y, float w, float h, uint32_t argb)
{
    const UiShape &s = ui_shapes[shape];
    quad(x, y, w, h, (float)s.x, (float)s.y, (float)(s.x + s.w), (float)(s.y + s.h), argb, argb, argb, argb);
}

/* ---- texto ---- */
static uint32_t next_cp(const char **p)
{
    const unsigned char *s = (const unsigned char *)*p;
    uint32_t c = s[0];
    if (c < 0x80) { (*p)++; return c; }
    if ((c & 0xE0) == 0xC0 && (s[1] & 0xC0) == 0x80) { *p += 2; return ((c & 0x1F) << 6) | (s[1] & 0x3F); }
    if ((c & 0xF0) == 0xE0 && (s[1] & 0xC0) == 0x80 && (s[2] & 0xC0) == 0x80) {
        *p += 3;
        return ((c & 0x0F) << 12) | ((uint32_t)(s[1] & 0x3F) << 6) | (s[2] & 0x3F);
    }
    (*p)++;
    return '?';
}

static const UiGlyph *glyph(int font, uint32_t cp)
{
    int idx = cp < 0x2100 ? s_glyph_index[font][cp] : -1;
    if (idx < 0) idx = s_glyph_index[font]['?'];
    return idx < 0 ? nullptr : &ui_glyphs[idx];
}

int ui_line_height(int font) { return ui_font_metrics[font].line; }

float ui_text_width(int font, const char *s)
{
    float w = 0;
    while (*s) {
        const UiGlyph *g = glyph(font, next_cp(&s));
        if (g) w += g->adv;
    }
    return w;
}

float ui_text(float x, float y, int font, uint32_t argb, const char *s)
{
    const float base = y + (float)ui_font_metrics[font].ascent;
    x = (float)(int)(x + 0.5f);
    const float by = (float)(int)(base + 0.5f);
    while (*s) {
        const UiGlyph *g = glyph(font, next_cp(&s));
        if (!g) continue;
        if (g->w)
            quad(x + g->xoff, by + g->yoff, g->w, g->h, g->x, g->y, g->x + g->w, g->y + g->h, argb, argb, argb, argb);
        x += g->adv;
    }
    return x;
}

float ui_text_center(float cx, float y, int font, uint32_t argb, const char *s)
{
    return ui_text(cx - ui_text_width(font, s) * 0.5f, y, font, argb, s);
}
float ui_text_right(float rx, float y, int font, uint32_t argb, const char *s)
{
    return ui_text(rx - ui_text_width(font, s), y, font, argb, s);
}

static float wrap_impl(float x, float y, float max_w, int font, uint32_t argb, const char *s, bool draw)
{
    char line[256];
    const float lh = (float)ui_line_height(font);
    float cy = y;
    while (*s) {
        /* monta uma linha palavra por palavra */
        int n = 0;
        float lw = 0;
        const char *p = s;
        const char *last_break = nullptr;
        int last_n = 0;
        while (*p && *p != '\n') {
            const char *q = p;
            const uint32_t cp = next_cp(&q);
            const UiGlyph *g = glyph(font, cp);
            const float aw = g ? g->adv : 0;
            if (lw + aw > max_w && last_break) { p = last_break; n = last_n; break; }
            const int len = (int)(q - p);
            if (n + len >= (int)sizeof line - 1) break;
            memcpy(line + n, p, (size_t)len);
            n += len;
            lw += aw;
            p = q;
            if (cp == ' ') { last_break = p; last_n = n; }
        }
        line[n] = 0;
        /* tira o espaco do fim */
        while (n > 0 && line[n - 1] == ' ') line[--n] = 0;
        if (draw) ui_text(x, cy, font, argb, line);
        cy += lh;
        s = p;
        while (*s == ' ') s++;
        if (*s == '\n') s++;
    }
    return cy - y;
}

float ui_text_wrap(float x, float y, float max_w, int font, uint32_t argb, const char *s)
{
    return wrap_impl(x, y, max_w, font, argb, s, true);
}
float ui_text_wrap_center(float cx, float y, float max_w, int font, uint32_t argb, const char *s)
{
    const float y0 = y;
    char line[256];
    while (*s) {
        /* a maior sequencia de palavras que cabe */
        size_t fit = 0;
        for (size_t i = 1; i < sizeof line; i++) {
            if (s[i - 1] == 0) break;
            if (s[i] != ' ' && s[i] != 0) continue;
            memcpy(line, s, i);
            line[i] = 0;
            if (fit && ui_text_width(font, line) > max_w) break;
            fit = i;
            if (s[i] == 0) break;
        }
        if (!fit) break;
        memcpy(line, s, fit);
        line[fit] = 0;
        ui_text_center(cx, y, font, argb, line);
        y += ui_line_height(font);
        s += fit;
        while (*s == ' ') s++;
    }
    return y - y0;
}
float ui_text_wrap_height(float max_w, int font, const char *s)
{
    return wrap_impl(0, 0, max_w, font, 0, s, false);
}
