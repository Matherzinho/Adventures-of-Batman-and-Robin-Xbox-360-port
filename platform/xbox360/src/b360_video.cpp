/* Apresentacao do quadro do Mega Drive em 720p pelo Xenos (xsdk): um retangulo texturizado com o shader scr.frag
 * (filtros, CRT, cor) e o menu por cima. Sem display (Xenia): modo offscreen grava capturas em PPM. */
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "batman360_shaders.h"
#include "xsdk/gpu.h"
#include "xsdk/kernel.h"
#include "xsdk/present.h"
#include "xsdk/shader.h"
#include "xsdk/text.h"
#include "xsdk/texture.h"
#include "b360.h"
#include "b360_ui.h"

enum {
    TEX_W = 512,
    TEX_H = 256,
    VERTEX_BYTES = 16,
    QUAD_BYTES = 6 * VERTEX_BYTES,
    VERTEX_SLOTS = 4,
    BEGIN_TIMEOUT_MS = 5000,
    FENCE_TIMEOUT_MS = 1000,
    OFF_W = 1280,
    OFF_H = 720,
};

typedef struct {
    uint32_t pixels[TEX_W * TEX_H];
    int width, height;
    float gain;          /* reduzir claroes: quanto da luz deste quadro passa */
} FrameSlot;

static FrameSlot slots[3];   /* (gain 0 = preto ate o primeiro quadro) */
static volatile int mid_slot = 1;       /* bit 2: tem quadro novo; bits 0-1: indice */
static int write_slot = 0;
static int read_slot = 2;
static volatile uint32_t submitted;

static int is_open;
static int offscreen;
static uint32_t display_w, display_h;
static XsdkShader vs, ps;
static XsdkTexture texture;
static XsdkSamplerState sampler_linear, sampler_point;
static volatile uint32_t *vertex_block;
static volatile uint32_t *offscreen_mem;
static XsdkTexture offscreen_tex;
static char capture_path[96];
static volatile int capture_pending;
static uint32_t last_fence;
static uint32_t present_count;
static int shown_w = 320, shown_h = 224;
static int upload_needed = 1;

void menu_draw(uint32_t w, uint32_t h);   /* b360_menu.cpp */

static XsdkVertexElement layout[2];

uint32_t video_frames_presented(void) { return present_count; }

int video_open(void)
{
    NTSTATUS status = xsdk_gpu_open();
    if (!NT_SUCCESS(status)) {
        xlog("video: xsdk_gpu_open falhou: 0x%08X", (unsigned)status);
        return -1;
    }
    status = xsdk_present_open(XSDK_DISPLAY_720P, 2, 1, &display_w, &display_h);
    if (!NT_SUCCESS(status)) {
        xlog("video: xsdk_present_open falhou: 0x%08X (modo offscreen)", (unsigned)status);
        offscreen = 1;
        display_w = OFF_W;
        display_h = OFF_H;
    } else {
        xlog("video: display %ux%u", (unsigned)display_w, (unsigned)display_h);
    }
    status = xsdk_text_open();
    if (!NT_SUCCESS(status))
        xlog("video: xsdk_text_open falhou: 0x%08X (sem texto)", (unsigned)status);

    memset(layout, 0, sizeof layout);
    layout[0].usage = XSDK_USAGE_POSITION; layout[0].format = XSDK_VERTEX_FLOAT2; layout[0].offset_bytes = 0;
    layout[1].usage = XSDK_USAGE_TEXCOORD; layout[1].format = XSDK_VERTEX_FLOAT2; layout[1].offset_bytes = 8;
    if (ui_init() != 0) xlog("video: interface sem fonte (menu indisponivel)");
    status = xsdk_shader_load(&vs, scr_vert.container, scr_vert.container_bytes);
    if (NT_SUCCESS(status))
        status = xsdk_shader_load(&ps, scr_frag.container, scr_frag.container_bytes);
    if (NT_SUCCESS(status)) {
        static const uint32_t strides[1] = { VERTEX_BYTES };
        status = xsdk_shader_set_vertex_layout(&vs, layout, 2, strides);
    }
    if (NT_SUCCESS(status))
        status = xsdk_texture_create(&texture, XSDK_FORMAT_A8R8G8B8, TEX_W, TEX_H, 1, true);
    if (!NT_SUCCESS(status)) {
        xlog("video: shaders/textura falharam: 0x%08X", (unsigned)status);
        return -3;
    }
    XsdkSampler s;
    memset(&s, 0, sizeof s);
    s.mag_filter = XSDK_FILTER_LINEAR; s.min_filter = XSDK_FILTER_LINEAR; s.mip_filter = XSDK_FILTER_POINT;
    s.address_u = XSDK_ADDRESS_CLAMP; s.address_v = XSDK_ADDRESS_CLAMP;
    xsdk_texture_sampler_state(&sampler_linear, &s);
    s.mag_filter = XSDK_FILTER_POINT; s.min_filter = XSDK_FILTER_POINT;
    xsdk_texture_sampler_state(&sampler_point, &s);
    vertex_block = (volatile uint32_t *)xsdk_gpu_alloc(VERTEX_SLOTS * 256);
    if (!vertex_block) {
        xlog("video: sem memoria de GPU para os vertices");
        return -4;
    }
    if (offscreen) {
        status = xsdk_texture_init(&offscreen_tex, XSDK_FORMAT_A8R8G8B8, OFF_W, OFF_H, 1, true);
        if (NT_SUCCESS(status))
            offscreen_mem = (volatile uint32_t *)xsdk_gpu_alloc(offscreen_tex.size_bytes);
        if (!offscreen_mem) {
            xlog("video: sem memoria para o quadro offscreen");
            return -5;
        }
        xsdk_texture_attach(&offscreen_tex, offscreen_mem);
    }
    is_open = 1;
    return offscreen ? 1 : 0;
}

void video_close(void)
{
    if (!is_open) return;
    is_open = 0;
    xsdk_text_close();
    if (!offscreen) xsdk_present_close();
    xsdk_gpu_close();
}

/* Reduzir claroes: a luz media de cada quadro so pode passar um pouco da que a tela vinha mostrando; o que passa disso
 * escurece por igual. A referencia sobe devagar (uma cena clara chega ao normal em 2 a 4 s) e um pisca-pisca nunca a
 * leva junto, porque os quadros escuros a puxam de volta. */
static float flash_gain(const FrameSlot *s)
{
    static float env = 0.3f;
    static int was;
    const int mode = g_cfg.flashes;
    if (!mode) { was = 0; return 1.0f; }
    uint32_t sum = 0, n = 0;
    for (int y = 2; y < s->height; y += 4) {
        const uint32_t *p = &s->pixels[y * TEX_W];
        for (int x = (y >> 2) & 3; x < s->width; x += 4, n++) sum += 2 * (p[x] >> 16 & 255) + 4 * (p[x] >> 8 & 255) + (p[x] & 255);
    }
    const float cur = n ? (float)sum / (1785.0f * (float)n) : 0.0f;
    if (!was) { was = 1; env = cur; }
    /* numeros medidos com a luz gravada das fases: 7 claroes brancos num segundo caem para 1 nos dois modos */
    const float lim = mode == 2 ? env * 1.04f + 0.02f : env * 1.06f + 0.04f;
    const float gain = cur > lim ? lim / cur : 1.0f;
    const float out = cur * gain;
    env += (out - env) * (mode == 2 ? (out > env ? 0.12f : 0.30f) : 0.08f);
    return gain;
}

/* entrega de quadros: triplo buffer sem trava */
void video_submit(const uint32_t *argb, int stride, int width, int height)
{
    FrameSlot *s = &slots[write_slot];
    if (width > TEX_W) width = TEX_W;
    if (height > TEX_H) height = TEX_H;
    for (int y = 0; y < height; y++)
        memcpy(&s->pixels[y * TEX_W], &argb[y * stride], (size_t)width * 4);
    s->width = width;
    s->height = height;
    s->gain = flash_gain(s);
    int old = __atomic_exchange_n(&mid_slot, write_slot | 4, __ATOMIC_ACQ_REL);
    write_slot = old & 3;
    __atomic_add_fetch(&submitted, 1, __ATOMIC_RELAXED);
}

static int take_new_frame(void)
{
    int mid = __atomic_load_n(&mid_slot, __ATOMIC_ACQUIRE);
    if (!(mid & 4)) return 0;
    int old = __atomic_exchange_n(&mid_slot, read_slot, __ATOMIC_ACQ_REL);
    read_slot = old & 3;
    upload_needed = 1;
    return 1;
}

int video_dump_ppm(const char *path)
{
    if (offscreen && is_open) {
        snprintf(capture_path, sizeof capture_path, "%s", path);
        capture_pending = 1;
        return 0;
    }
    const FrameSlot *s = &slots[read_slot];
    if (!s->width || !s->height) return -1;
    FILE *f = fopen(path, "wb");
    if (!f) return -1;
    fprintf(f, "P6\n%d %d\n255\n", s->width, s->height);
    for (int y = 0; y < s->height; y++) {
        uint8_t row[TEX_W * 3];
        for (int x = 0; x < s->width; x++) {
            uint32_t p = s->pixels[y * TEX_W + x];
            row[x * 3 + 0] = (uint8_t)(p >> 16);
            row[x * 3 + 1] = (uint8_t)(p >> 8);
            row[x * 3 + 2] = (uint8_t)p;
        }
        fwrite(row, 3, (size_t)s->width, f);
    }
    fclose(f);
    return 0;
}

static void write_gpu(volatile uint32_t *memory, const float *data, uint32_t words)
{
    for (uint32_t i = 0; i < words; i++) {
        uint32_t w;
        memcpy(&w, &data[i], 4);
        memory[i] = w;
    }
    xsdk_gpu_invalidate(xsdk_gpu_address(memory), words * 4);
}

static void save_capture(void)
{
    FILE *f = fopen(capture_path, "wb");
    if (!f) {
        xlog("video: nao consegui gravar %s", capture_path);
        return;
    }
    fprintf(f, "P6\n%d %d\n255\n", OFF_W, OFF_H);
    static uint32_t row[OFF_W];
    static uint8_t rgb[OFF_W * 3];
    for (uint32_t y = 0; y < OFF_H; y++) {
        xsdk_texture_download_rows(&offscreen_tex, 0, y, 1, row, sizeof row);
        for (uint32_t x = 0; x < OFF_W; x++) {
            const uint32_t p = __builtin_bswap32(row[x]);
            rgb[x * 3 + 0] = (uint8_t)(p >> 16);
            rgb[x * 3 + 1] = (uint8_t)(p >> 8);
            rgb[x * 3 + 2] = (uint8_t)p;
        }
        fwrite(rgb, 3, OFF_W, f);
    }
    fclose(f);
}

uint32_t g_same_frame;   /* apresentacoes sem quadro novo do jogo */
uint32_t video_missed(void)   /* vblanks em que a imagem de antes ficou mais um */
{
    if (!is_open || offscreen) return 0;
    XsdkPresentStats st;
    xsdk_present_stats(&st);
    return st.missed;
}
float g_rect_w = 1280, g_rect_h = 720;

/* O quadro que passou um pouco do vblank ainda cabe neste: o desenho leva poucos ms, entao espera-se por ele em vez de
   repetir a imagem (e jogar fora uma das duas seguintes). */
enum { LATE_US = 6000 };
static uint32_t s_address;
static int s_drawing;
uint32_t g_late_max_us;

static uint64_t clock_us(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000u + (uint64_t)ts.tv_nsec / 1000u;
}

void video_begin(void)
{
    s_drawing = 0;
    if (!is_open || (offscreen && !capture_pending)) {
        struct timespec ts = { 0, 16666667 };
        nanosleep(&ts, NULL);
        take_new_frame();
        return;
    }
    if (offscreen) {
        s_address = xsdk_gpu_address(offscreen_mem);
    } else {
        NTSTATUS status = xsdk_present_begin(&s_address, BEGIN_TIMEOUT_MS);
        if (!NT_SUCCESS(status)) {
            xlog("video: xsdk_present_begin falhou: 0x%08X", (unsigned)status);
            return;
        }
    }
    s_drawing = 1;
    if (last_fence) xsdk_gpu_wait(last_fence, FENCE_TIMEOUT_MS);
    if (take_new_frame()) return;
    const uint64_t t0 = clock_us();
    uint32_t us = 0;
    while (core_working() && us < LATE_US) {
        struct timespec ts = { 0, 200000 };
        nanosleep(&ts, NULL);
        us = (uint32_t)(clock_us() - t0);
        if (us > g_late_max_us) g_late_max_us = us;
        if (take_new_frame()) return;
    }
    if (!take_new_frame()) g_same_frame++;
}

void video_present(void)
{
    if (!s_drawing) return;
    const uint32_t address = s_address;
    if (upload_needed) {
        upload_needed = 0;
        const FrameSlot *s = &slots[read_slot];
        shown_w = s->width ? s->width : 320;
        shown_h = s->height ? s->height : 224;
        xsdk_texture_upload_rows(&texture, 0, 0, (uint32_t)shown_h, s->pixels, TEX_W * 4);
        xsdk_gpu_invalidate(texture.address, texture.size_bytes);
    }

    /* geometria: altura util do jogo, proporcao e retangulo na tela */
    int crop = g_cfg.overscan;
    if (crop < 0) crop = 0;
    if (crop > 16) crop = 16;
    int eff_h = shown_h - 2 * crop;
    if (eff_h < 64) { crop = 0; eff_h = shown_h; }
    float ar;
    switch (g_cfg.aspect) {
    case ASPECT_43: ar = 4.0f / 3.0f; break;
    case ASPECT_169: ar = 16.0f / 9.0f; break;
    case ASPECT_SQUARE: ar = (float)shown_w / (float)eff_h; break;
    default: ar = shown_w > 320 ? 16.0f / 9.0f : 4.0f / 3.0f; break;
    }
    float rect_h = (float)display_h;
    if (g_cfg.int_scale) {
        int k = (int)display_h / eff_h;
        /* o pixel do jogo tem largura rect_w/shown_w: inteira tambem na horizontal */
        for (; k > 1 && (int)((float)(k * eff_h) * ar / (float)shown_w) * shown_w > (int)display_w; k--) {}
        if (k < 1) k = 1;
        rect_h = (float)(k * eff_h);
    }
    float rect_w = rect_h * ar;
    if (rect_w > (float)display_w) { rect_w = (float)display_w; rect_h = rect_w / ar; }
    g_rect_w = rect_w;
    g_rect_h = rect_h;
    const float nx = rect_w / (float)display_w;
    const float ny = rect_h / (float)display_h;

    const float verts[24] = {
        -nx,  ny, 0.0f, 0.0f,
         nx,  ny, 1.0f, 0.0f,
        -nx, -ny, 0.0f, 1.0f,
         nx,  ny, 1.0f, 0.0f,
         nx, -ny, 1.0f, 1.0f,
        -nx, -ny, 0.0f, 1.0f,
    };
    volatile uint32_t *slot = vertex_block + (present_count % VERTEX_SLOTS) * 64;
    write_gpu(slot, verts, 24);

    int fmode = 0;  /* 0 sharp, 1 bilinear, 2 nearest */
    if (g_cfg.filter == FILTER_BILINEAR) fmode = 1;
    else if (g_cfg.filter == FILTER_NEAREST) fmode = 2;
    const float push[16] = {
        (float)shown_w, (float)eff_h, (float)TEX_W, (float)TEX_H,
        rect_w, rect_h, (float)crop, (float)fmode,
        (float)g_cfg.crt, g_cfg.scan_strength / 100.0f, g_cfg.crt ? g_cfg.curvature / 100.0f : 0.0f, g_cfg.bloom / 100.0f,
        g_cfg.saturation / 100.0f, g_cfg.brightness / 100.0f * slots[read_slot].gain, g_cfg.contrast / 100.0f, 0.0f,
    };

    xsdk_gpu_set_target(display_w, display_h);
    xsdk_gpu_set_shaders(&vs, &ps);
    xsdk_built_shader_set_literals(&scr_vert);
    xsdk_built_shader_set_literals(&scr_frag);
    xsdk_gpu_set_pixel_constants(SCR_FRAG_PUSH, push, SCR_FRAG_PUSH_REGISTERS);
    xsdk_gpu_set_texture(SCR_FRAG_SAMPLER_0_0, &texture, fmode == 2 ? &sampler_point : &sampler_linear);
    xsdk_gpu_set_vertices(0, xsdk_gpu_address(slot), QUAD_BYTES);
    xsdk_gpu_draw(XSDK_PRIMITIVE_TRIANGLE_LIST, 6);

    menu_draw(display_w, display_h);

    xsdk_gpu_resolve(address, display_w, display_h, 0xFF000000);
    if (offscreen) {
        last_fence = xsdk_gpu_fence();
        xsdk_gpu_wait(last_fence, FENCE_TIMEOUT_MS);
        if (capture_pending) {
            save_capture();
            capture_pending = 0;
        }
    } else {
        xsdk_present_end();
        last_fence = xsdk_gpu_fence();
    }
    present_count++;
}
