/* Nucleo do port: ROM, thread do jogo, audio, ritmo, pontes que o runner do PC (runner.cpp/host_sdl.cpp) tinha. */
#include <dirent.h>
#include <malloc.h>
#include <pthread.h>
#include <semaphore.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include <string>
#include <vector>

extern "C" {
#include "xsdk/kernel.h"
#include "xsdk/log.h"
#include "xsdk/thread.h"
}

extern "C" {
#include "audio.h"
#include "audio/mixer.h"
}
#include "b360.h"
#include "b360_ptbr.h"
#include "b360_save.h"
#include "native_machine.h"
#include "options.h"
#include "present.h"
#include "sound2.h"
#include "video/genesis_bus.h"
#include "genesis_clocks.h"

extern "C" void b360_audio_set_gain(float gain);
extern "C" void nm_state_init(void);
extern "C" uint8_t *nm_vram(void);
extern "C" uint32_t nm_render_thread(void *);
extern "C" uint32_t nm_margin_thread(void *);
extern "C" void nm_render_helper_init(void);
extern "C" uint64_t nm_render_wait_tb(void);
extern "C" int g_b360_serial;
static volatile int s_failed;

/* ---------------------------------------------------------------- log
 * Cada linha e' uma gravacao no HD, e quem a pede espera: com o save usando o disco, a tela perdia quadros. Com o jogo
 * andando as linhas vao para uma fila e outra thread grava. */
enum { LOG_N = 64, LOG_W = 768 };
static char s_lq[LOG_N][LOG_W];
static uint32_t s_lh, s_lt;                /* proxima a gravar, proxima livre */
static uint32_t s_lost;
static int s_log_async;
static pthread_mutex_t s_lm = PTHREAD_MUTEX_INITIALIZER;   /* a fila; quem grava solta antes de ir ao disco */
static void log_drain(void)                /* com s_lm */
{
    for (; s_lh != s_lt; s_lh++) xsdk_log_write("%s", s_lq[s_lh % LOG_N]);
}
static void log_put(const char *line)
{
    if (!__atomic_load_n(&s_log_async, __ATOMIC_ACQUIRE)) { xsdk_log_write("%s", line); return; }
    pthread_mutex_lock(&s_lm);
    if (s_lt - s_lh < LOG_N) { snprintf(s_lq[s_lt % LOG_N], LOG_W, "%s", line); s_lt++; }
    else s_lost++;
    pthread_mutex_unlock(&s_lm);
}
static uint32_t log_main(void *)
{
    static char one[LOG_W];
    for (;;) {
        pthread_mutex_lock(&s_lm);
        const bool any = s_lh != s_lt;
        if (any) { memcpy(one, s_lq[s_lh % LOG_N], LOG_W); s_lh++; }
        const uint32_t lost = s_lost;
        s_lost = 0;
        pthread_mutex_unlock(&s_lm);
        if (lost) xsdk_log_write("log: %u linhas a mais do que a fila guarda", (unsigned)lost);
        if (any) { xsdk_log_write("%s", one); continue; }
        struct timespec ts = { 0, 50000000 };
        nanosleep(&ts, NULL);
    }
    return 0;
}
static void log_async(void)
{
    HANDLE th;
    if (NT_SUCCESS(xsdk_thread_create_on(&th, 64u << 10, log_main, NULL, 3))) __atomic_store_n(&s_log_async, 1, __ATOMIC_RELEASE);
}
extern "C" void xlog(const char *fmt, ...)
{
    char line[768];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(line, sizeof line, fmt, ap);
    va_end(ap);
    log_put(line);
}
extern "C" void log_sync(void)   /* daqui em diante na hora, como no comeco: o programa vai parar */
{
    __atomic_store_n(&s_log_async, 0, __ATOMIC_RELEASE);
    pthread_mutex_lock(&s_lm);
    log_drain();
    pthread_mutex_unlock(&s_lm);
}

/* ---------------------------------------------------------------- o que o runner.cpp definia */
uint8_t g_rom[0x400000];

extern "C" void nm_game_start(void) {}
extern "C" void nm_on_sync(uint64_t, uint64_t) {}
extern "C" void nm_stuck(const char *why)
{
    log_sync();
    xlog("core: o jogo travou (%s); ultima funcao $%06X", why, (unsigned)nm_last_entry());
    s_failed = 2;   /* a tela diz o que fazer em vez de ficar parada */
    for (;;) {
        struct timespec ts = { 1, 0 };
        nanosleep(&ts, NULL);
    }
}

/* input_script.cpp nao entra: as consultas do enhance.cpp ficam sem roteiro */
extern "C" {
int ns_active(void) { return 0; }
uint16_t ns_vpad(uint32_t, int) { return 0; }
uint32_t ns_vpad_count(void) { return 0; }
uint16_t ns_peek(uint32_t, int) { return 0; }
uint32_t ns_peek_frames(void) { return 0; }
}

/* opcoes lidas pelo C do jogo (dk_opts.h) */
NativeOptions g_opt = { 0, 0, 0, 1, 1, 1, 0, 0, 0, 0, 0 };
extern "C" int opt_weapon_level(void) { return g_opt.weapon_level; }
extern "C" int opt_start_section(void) { return g_opt.start_section; }
extern "C" int opt_lives(void) { return g_opt.lives; }
extern "C" int opt_damage(void) { return g_cfg.damage; }
extern "C" int opt_credits(void) { return g_cfg.credits; }
extern "C" int opt_weapon_loss(void) { return g_opt.weapon_loss; }

/* ---------------------------------------------------------------- SHA-1 (confere a ROM) */
namespace {
struct Sha1 {
    uint32_t h[5] = { 0x67452301u, 0xEFCDAB89u, 0x98BADCFEu, 0x10325476u, 0xC3D2E1F0u };
    uint8_t buf[64];
    uint64_t len = 0;
    size_t fill = 0;
    static uint32_t rol(uint32_t x, int n) { return (x << n) | (x >> (32 - n)); }
    void block(const uint8_t *p)
    {
        uint32_t w[80];
        for (int i = 0; i < 16; i++) w[i] = (uint32_t)p[4 * i] << 24 | (uint32_t)p[4 * i + 1] << 16 | (uint32_t)p[4 * i + 2] << 8 | p[4 * i + 3];
        for (int i = 16; i < 80; i++) w[i] = rol(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
        uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4];
        for (int i = 0; i < 80; i++) {
            uint32_t f, k;
            if (i < 20) { f = (b & c) | (~b & d); k = 0x5A827999u; }
            else if (i < 40) { f = b ^ c ^ d; k = 0x6ED9EBA1u; }
            else if (i < 60) { f = (b & c) | (b & d) | (c & d); k = 0x8F1BBCDCu; }
            else { f = b ^ c ^ d; k = 0xCA62C1D6u; }
            uint32_t t = rol(a, 5) + f + e + k + w[i];
            e = d; d = c; c = rol(b, 30); b = a; a = t;
        }
        h[0] += a; h[1] += b; h[2] += c; h[3] += d; h[4] += e;
    }
    void update(const uint8_t *p, size_t n)
    {
        len += n;
        while (n) {
            size_t k = 64 - fill < n ? 64 - fill : n;
            memcpy(buf + fill, p, k);
            fill += k; p += k; n -= k;
            if (fill == 64) { block(buf); fill = 0; }
        }
    }
    void final(char out[41])
    {
        uint64_t bits = len * 8;
        uint8_t pad = 0x80;
        update(&pad, 1);
        pad = 0;
        while (fill != 56) update(&pad, 1);
        uint8_t l[8];
        for (int i = 0; i < 8; i++) l[i] = (uint8_t)(bits >> (56 - 8 * i));
        update(l, 8);
        for (int i = 0; i < 5; i++) snprintf(out + 8 * i, 9, "%08x", (unsigned)h[i]);
    }
};
}  // namespace

#define ROM_SHA1 "1da4b3fc92a6572e70d748ebad346aeb291f89f3"
#define ROM_SIZE 0x200000u

static char s_rom_path[260];
static char s_status[160] = "iniciando";

extern "C" uint32_t g_b360_ring[64];
extern "C" volatile uint32_t g_b360_ring_n;
extern "C" volatile uint32_t g_b360_where, g_b360_runs, g_b360_done;
extern "C" int b360_fiber_dump(char *buf, int n);
static volatile int s_stage;
const char *core_status(void)
{
    static char buf[260];
    int n = snprintf(buf, sizeof buf, "%s estagio=%d ultima=$%06X onde=%u runs=%u done=%u syncs=%u anel:", s_status, s_stage, (unsigned)nm_last_entry(), (unsigned)g_b360_where, (unsigned)g_b360_runs, (unsigned)g_b360_done, (unsigned)nm_sync_count());
    if (s_stage == 2) {
        uint32_t cnt = g_b360_ring_n;
        for (uint32_t i = 0; i < 12 && n < (int)sizeof buf - 9; i++)
            n += snprintf(buf + n, sizeof buf - n, " %06X", (unsigned)g_b360_ring[(cnt - 12 + i) & 63]);
    }
    return buf;
}
int core_ips_found(void)
{
    FILE *f = fopen("game:\\batman_es.ips", "rb");
    if (!f) return 0;
    fclose(f);
    return 1;
}
int core_failed(void) { return s_failed; }

static bool read_file(const char *path, std::vector<uint8_t> &out)
{
    FILE *f = fopen(path, "rb");
    if (!f) return false;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (n <= 0 || n > 8 * 1024 * 1024) { fclose(f); return false; }
    out.resize((size_t)n);
    size_t r = fread(out.data(), 1, (size_t)n, f);
    fclose(f);
    return r == (size_t)n;
}

/* .smd (cabecalho de 512 bytes, blocos de 16 KB intercalados par/impar) -> plano */
static void deinterleave_smd(std::vector<uint8_t> &d)
{
    std::vector<uint8_t> o;
    size_t blocks = (d.size() - 512) / 16384;
    o.resize(blocks * 16384);
    for (size_t b = 0; b < blocks; b++) {
        const uint8_t *s = d.data() + 512 + b * 16384;
        uint8_t *t = o.data() + b * 16384;
        for (size_t i = 0; i < 8192; i++) {
            t[2 * i + 1] = s[i];
            t[2 * i] = s[8192 + i];
        }
    }
    d.swap(o);
}

static void ips_apply(std::vector<uint8_t> &rom, const std::vector<uint8_t> &p)
{
    if (p.size() < 8 || memcmp(p.data(), "PATCH", 5)) return;
    size_t i = 5;
    while (i + 3 <= p.size()) {
        if (!memcmp(&p[i], "EOF", 3)) break;
        uint32_t off = (uint32_t)p[i] << 16 | (uint32_t)p[i + 1] << 8 | p[i + 2];
        i += 3;
        if (i + 2 > p.size()) break;
        uint32_t n = (uint32_t)p[i] << 8 | p[i + 1];
        i += 2;
        if (n == 0) {
            if (i + 3 > p.size()) break;
            uint32_t rl = (uint32_t)p[i] << 8 | p[i + 1];
            uint8_t v = p[i + 2];
            i += 3;
            if (off + rl > rom.size()) rom.resize(off + rl);
            memset(&rom[off], v, rl);
        } else {
            if (i + n > p.size()) break;
            if (off + n > rom.size()) rom.resize(off + n);
            memcpy(&rom[off], &p[i], n);
            i += n;
        }
    }
}

/* ---- o idioma do jogo: textos trocados na ROM em memoria, a qualquer hora entre dois quadros ---- */
#define FONT_TILES 0x58AA2u          /* 132 tiles da fonte dos textos */
#define FONT_MAP   0x586F2u          /* uma palavra por letra, a partir do espaco */
#define TEXT_FREE  0x200000u         /* depois do fim do cartucho */
static std::vector<uint8_t> s_rom_base;   /* a ROM como veio */
static int s_rom_lang = -1;
static volatile int s_req_lang = -1;
extern "C" int opt_text_pt(void) { return s_rom_lang == GLANG_PT; }

int core_rom_language(void) { return s_rom_lang < 0 ? 0 : s_rom_lang; }

/* os nomes de fase em portugues ficam sempre depois do cartucho, em qualquer idioma: um jogo salvo com um deles na
   tela continua valendo */
static void rom_ptbr(uint8_t *r, bool cards_only)
{
    if (!cards_only)
        for (const PtText &t : k_pt_text) {
            const size_t k = strlen(t.s);
            for (size_t i = 0; i < t.n; i++) r[t.at + i] = i < k ? (uint8_t)t.s[i] : ' ';
        }
    uint32_t at = TEXT_FREE;
    for (const PtCard &c : k_pt_card) {
        const uint32_t was = (uint32_t)r[c.ptr] << 24 | (uint32_t)r[c.ptr + 1] << 16 | (uint32_t)r[c.ptr + 2] << 8 | r[c.ptr + 3];
        if (was != c.was) continue;
        if (!cards_only) r[c.ptr] = (uint8_t)(at >> 24), r[c.ptr + 1] = (uint8_t)(at >> 16), r[c.ptr + 2] = (uint8_t)(at >> 8), r[c.ptr + 3] = (uint8_t)at;
        const size_t k = strlen(c.s);
        memcpy(r + at, c.s, k);
        r[at + k] = 0x0D;
        at += (uint32_t)(k + 2) & ~1u;
    }
    if (cards_only) return;
    /* as letras com acento, montadas da propria fonte, em tiles de letras que os textos novos nao usam */
    uint8_t art[sizeof k_pt_glyph / sizeof k_pt_glyph[0]][32];
    int n = 0;
    for (const PtGlyph &g : k_pt_glyph) {
        const uint32_t m = FONT_MAP + (uint32_t)(g.base - 32) * 2u, src = FONT_TILES + ((uint32_t)(r[m] << 8 | r[m + 1]) & 0x7FFu) * 32u;
        uint8_t *o = art[n++];
        for (int y = 0; y < 8; y++) {
            if (g.keep[y] < 8) memcpy(o + y * 4, r + src + g.keep[y] * 4u, 4);
            else memset(o + y * 4, 0, 4);
        }
        for (int k = 0; k < 2; k++) {
            if (g.y[k] > 7) continue;
            for (int x = 0; x < 8; x++) {
                if (g.mark[k][x] == '.') continue;
                uint8_t &b = o[g.y[k] * 4 + x / 2];
                const int v = g.mark[k][x] - '0';
                b = (uint8_t)((x & 1) ? (b & 0xF0) | v : (b & 0x0F) | v << 4);
            }
        }
    }
    n = 0;
    for (const PtGlyph &g : k_pt_glyph) {
        memcpy(r + FONT_TILES + g.tile * 32u, art[n++], 32);
        const uint32_t m = FONT_MAP + (uint32_t)(g.code - 32) * 2u;
        r[m] = 0; r[m + 1] = g.tile;
    }
}

static int rom_build(int lang, std::vector<uint8_t> &d)
{
    std::vector<uint8_t> p;
    d = s_rom_base;
    if (lang == GLANG_ES) {   /* IPS ao lado do .xex (um arquivo do usuario) */
        if (read_file("game:\\batman_es.ips", p)) ips_apply(d, p);
        else { xlog("rom: batman_es.ips nao encontrado; jogo no idioma original"); lang = GLANG_ORIG; }
    }
    d.resize(sizeof g_rom);
    rom_ptbr(d.data(), lang != GLANG_PT);
    return lang;
}

/* a fonte que ja esta na VRAM (menu, texto na tela) passa de um idioma para outro */
static void font_swap(const uint8_t *from, const uint8_t *to)
{
    const uint32_t base = nm_ram_read16(0xFFF3B2u) & 0x7FFu;
    for (uint32_t t = 0; t < 132 && base + t < 0x800; t++) {
        uint8_t *v = &nm_vram()[(base + t) * 32];
        const uint32_t a = FONT_TILES + t * 32;
        if (memcmp(from + a, to + a, 32) && !memcmp(v, from + a, 32)) memcpy(v, to + a, 32);
    }
}

/* O logo da tela de titulo no idioma do jogo: "the adventures of" vira "as aventuras de" ou "las aventuras de".
 * Todas as letras ja estao na frase original, entao a nova e' montada com as colunas dela (nada da ROM fica aqui) e
 * ocupa os mesmos 36 tiles. Confere os tiles antes: outra tela, ou outro logo, fica como esta. */
enum { TT_N = 36, TT_COL = 11, TT_ROW = 16, TT_W = 128, TT_H = 24, TT_BLANK = 0x4DD };
static uint8_t s_tt_orig[TT_N * 32], s_tt_now[TT_N * 32];
static uint16_t s_tt_map[3][16];
static uint8_t s_tt_made[GLANG_COUNT][TT_N * 32];   /* cada frase ja montada: um jogo salvo pode trazer a de outro idioma */
static uint8_t s_tt_has[GLANG_COUNT];
static int s_tt_lang = -1;

static int tt_tile(int i) { return i < 5 ? 0x516 + i : i < 21 ? 0x522 + i - 5 : 0x535 + i - 21; }

static uint8_t *tt_cell(int r, int c) { return &nm_vram()[0xE000 + (TT_ROW + r) * 0x80 + (TT_COL + c) * 2]; }

static void tt_put(const uint8_t *tiles, const uint16_t map[3][16])
{
    for (int i = 0; i < TT_N; i++) memcpy(&nm_vram()[tt_tile(i) * 32], tiles + i * 32, 32);
    for (int r = 0; r < 3; r++)
        for (int c = 0; c < 16; c++) { uint8_t *m = tt_cell(r, c); m[0] = (uint8_t)(map[r][c] >> 8); m[1] = (uint8_t)map[r][c]; }
    memcpy(s_tt_now, tiles, sizeof s_tt_now);
}

static void title_logo(int lang)
{
    const uint8_t *m0 = tt_cell(1, 0);
    if ((m0[0] << 8 | m0[1]) < 0x4DD || (m0[0] << 8 | m0[1]) > 0x543) return;
    uint8_t cur[TT_N * 32];
    for (int i = 0; i < TT_N; i++) memcpy(cur + i * 32, &nm_vram()[tt_tile(i) * 32], 32);
    if (s_tt_lang >= 0 && memcmp(cur, s_tt_now, sizeof cur))
        for (int g = 0; g < GLANG_COUNT; g++)
            if (s_tt_has[g] && !memcmp(cur, s_tt_made[g], sizeof cur)) { memcpy(s_tt_now, cur, sizeof cur); s_tt_lang = g; break; }
    if (s_tt_lang < 0 || memcmp(cur, s_tt_now, sizeof cur)) {
        uint32_t h = 0x811C9DC5u;
        for (uint8_t b : cur) h = (h ^ b) * 0x01000193u;
        if (h != 0x35A5A2B2u || (m0[0] << 8 | m0[1]) != 0x522) return;
        memcpy(s_tt_orig, cur, sizeof cur);
        memcpy(s_tt_now, cur, sizeof cur);
        for (int r = 0; r < 3; r++)
            for (int c = 0; c < 16; c++) { const uint8_t *m = tt_cell(r, c); s_tt_map[r][c] = (uint16_t)(m[0] << 8 | m[1]); }
        s_tt_lang = GLANG_ORIG;
    }
    if (lang == s_tt_lang) return;
    if (lang != GLANG_PT && lang != GLANG_ES) { tt_put(s_tt_orig, s_tt_map); s_tt_lang = lang; return; }
    static uint8_t from[TT_H][TT_W], to[TT_H][TT_W];
    memset(from, 7, sizeof from);   /* 7 = o preto da silhueta */
    memset(to, 7, sizeof to);
    for (int i = 0; i < 48; i++) {
        const int t = s_tt_map[i / 16][i % 16] & 0x7FF;
        for (int k = 0; k < TT_N; k++)
            if (tt_tile(k) == t)
                for (int p = 0; p < 64; p++) {
                    const uint8_t b = s_tt_orig[k * 32 + p / 2];
                    from[(i / 16) * 8 + p / 8][(i % 16) * 8 + p % 8] = (p & 1) ? b & 15 : b >> 4;
                }
    }
    /* {primeira coluna, largura, espaco depois} */
    static const uint8_t L[3] = { 49, 1, 2 }, A[3] = { 32, 8, 1 }, S[3] = { 105, 5, 5 }, VENTU[3] = { 51, 38, 2 },
                         R[3] = { 91, 4, 1 }, D[3] = { 41, 9, 1 }, E[3] = { 19, 8, 0 };
    static const uint8_t *const phrase[] = { L, A, S, A, VENTU, R, A, S, D, E };
    int x = lang == GLANG_ES ? 9 : 11;
    for (int g = lang == GLANG_ES ? 0 : 1; g < 10; g++) {
        const uint8_t *q = phrase[g];
        for (int c = 0; c < q[1]; c++)
            for (int y = 0; y < TT_H; y++)
                if (!(q == R && c == 3 && y != 10)) to[y][x + c] = from[y][q[0] + c];   /* o "e" encosta no "r" */
        x += q[1] + q[2];
    }
    static uint8_t tiles[TT_N * 32];
    uint16_t map[3][16];
    memset(tiles, 0x77, sizeof tiles);
    int used = 0;
    for (int i = 0; i < 48; i++) {
        uint8_t t[32], any = 0;
        for (int p = 0; p < 64; p += 2) {
            const uint8_t *v = &to[(i / 16) * 8 + p / 8][(i % 16) * 8 + p % 8];
            t[p / 2] = (uint8_t)(v[0] << 4 | v[1]);
            any |= t[p / 2] ^ 0x77;
        }
        map[i / 16][i % 16] = TT_BLANK;
        if (!any) continue;
        if (used == TT_N) return;
        memcpy(tiles + used * 32, t, 32);
        map[i / 16][i % 16] = (uint16_t)tt_tile(used++);
    }
    tt_put(tiles, map);
    memcpy(s_tt_made[lang], tiles, sizeof tiles);
    s_tt_has[lang] = 1;
    s_tt_lang = lang;
}

static void rom_language(int lang)
{
    if (lang == s_rom_lang || s_rom_base.empty()) return;
    std::vector<uint8_t> d;
    lang = rom_build(lang, d);
    if (lang == s_rom_lang) return;
    if (s_rom_lang >= 0) {
        font_swap(g_rom, d.data());
        rewind_clear();   /* os estados guardados tem a fonte antiga */
    }
    memcpy(g_rom, d.data(), sizeof g_rom);
    s_rom_lang = lang;
    xlog("rom: textos do jogo: %s", lang == GLANG_PT ? "portugues (Brasil)" : lang == GLANG_ES ? "espanhol (IPS)" : "originais");
}

static bool rom_try(const char *path)
{
    std::vector<uint8_t> d;
    if (!read_file(path, d)) return false;
    if (d.size() == ROM_SIZE + 512u) {
        if (d[8] == 0xAA && d[9] == 0xBB) deinterleave_smd(d);
        else d.erase(d.begin(), d.begin() + 512);
    }
    if (d.size() != ROM_SIZE) return false;
    Sha1 s;
    s.update(d.data(), d.size());
    char hex[41];
    s.final(hex);
    if (strcmp(hex, ROM_SHA1)) {
        xlog("rom: %s tem SHA-1 %s (nao e a versao USA esperada)", path, hex);
        return false;
    }
    s_rom_base.swap(d);
    rom_language(g_cfg.game_lang);
    snprintf(s_rom_path, sizeof s_rom_path, "%s", path);
    return true;
}

static bool rom_find(void)
{
    static const char *const dirs[] = { "game:\\", "game:\\rom\\", "game:\\roms\\" };
    for (const char *dir : dirs) {
        DIR *dp = opendir(dir);
        if (!dp) continue;
        std::vector<std::string> names;
        while (struct dirent *e = readdir(dp)) names.push_back(e->d_name);
        closedir(dp);
        for (const std::string &n : names) {
            size_t dot = n.rfind('.');
            if (dot == std::string::npos) continue;
            std::string ext = n.substr(dot);
            for (char &c : ext) c = (char)tolower((unsigned char)c);
            if (ext != ".md" && ext != ".bin" && ext != ".gen" && ext != ".smd") continue;
            std::string full = std::string(dir) + n;
            if (rom_try(full.c_str())) {
                xlog("rom: %s", full.c_str());
                return true;
            }
        }
    }
    return false;
}

/* ---------------------------------------------------------------- audio */
static int s_audio_ok;
static uint64_t s_rw_tb;   /* tempo gasto guardando estados (rebobinar) */

extern "C" volatile uint64_t g_b360_prof[24];
extern "C" volatile uint32_t g_b360_rmiss[3];
static inline uint64_t tbnow(void) { uint64_t t; __asm__ volatile("mftb %0" : "=r"(t)); return t; }
/* O som roda numa thread propria: o jogo entrega as escritas dos chips de cada quadro (troca de vetores) e a
   thread sintetiza (2 chips ymfm) e entrega ao DRC enquanto o quadro seguinte roda. A taxa interna e a do FM
   (53267 Hz): o PSG e mudo neste jogo, nao ha mistura a 223 kHz. */
enum { AJOBS = 4 };
static void *s_ajob[AJOBS];
static pthread_mutex_t s_am = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t s_ac = PTHREAD_COND_INITIALIZER;
static int s_ah, s_at, s_an, s_abusy, s_athread_ok;
static uint32_t s_aframe;

static void audio_barrier(void)
{
    if (!s_athread_ok) return;
    pthread_mutex_lock(&s_am);
    while (s_an || s_abusy) pthread_cond_wait(&s_ac, &s_am);
    pthread_mutex_unlock(&s_am);
}

static void host_audio(void)
{
    const uint64_t pt = tbnow();
    if (!s_athread_ok) {
        /* sem thread: sintetiza aqui */
        static int16_t fm[8192 * 2], psg[8192];
        void *j = s_ajob[0];
        snd_job_take(j);
        size_t n = snd_job_mix(j, fm, 8192);
        if (s_audio_ok && n) audio_flush(s_aframe++, 1, fm, n, psg, n);
    } else {
        pthread_mutex_lock(&s_am);
        while (s_an == AJOBS) pthread_cond_wait(&s_ac, &s_am);
        void *j = s_ajob[s_at];
        snd_job_take(j);
        s_at = (s_at + 1) % AJOBS;
        s_an++;
        pthread_cond_broadcast(&s_ac);
        pthread_mutex_unlock(&s_am);
    }
    g_b360_prof[4] += tbnow() - pt;
}

static uint32_t audio_main(void *)
{
    static int16_t fm[8192 * 2];
    static int16_t psg[8192];   /* PSG mudo: zeros */
    for (;;) {
        pthread_mutex_lock(&s_am);
        while (!s_an) pthread_cond_wait(&s_ac, &s_am);
        void *j = s_ajob[s_ah];
        s_abusy = 1;
        pthread_mutex_unlock(&s_am);
        const uint64_t q0 = tbnow();
        const size_t n = snd_job_mix(j, fm, 8192);
        const uint64_t q1 = tbnow();
        if (s_audio_ok && n) audio_flush(s_aframe++, 1, fm, n, psg, n);
        const uint64_t q2 = tbnow();
        g_b360_prof[11] += q1 - q0;
        g_b360_prof[10] += q2 - q1;
        pthread_mutex_lock(&s_am);
        s_ah = (s_ah + 1) % AJOBS;
        s_an--;
        s_abusy = 0;
        pthread_cond_broadcast(&s_ac);
        pthread_mutex_unlock(&s_am);
    }
    return 0;
}

static void audio_thread_start(void)
{
    for (int i = 0; i < AJOBS; i++) s_ajob[i] = snd_job_new();
    g_snd_barrier = audio_barrier;
    HANDLE th;
    NTSTATUS st = xsdk_thread_create_on(&th, 1u << 20, audio_main, NULL, 4);
    if (NT_SUCCESS(st)) s_athread_ok = 1;
    else xlog("core: thread de audio falhou: 0x%08X (sintetizando no jogo)", (unsigned)st);
}

/* ---------------------------------------------------------------- thread do jogo */
static sem_t s_tick;
static volatile int s_paused;
static int s_working;   /* um quadro do jogo comecou e ainda nao foi entregue */
int core_working(void) { return __atomic_load_n(&s_working, __ATOMIC_ACQUIRE); }
static volatile uint32_t s_frames;
static volatile float s_fps;
extern volatile uint16_t g_pad_live[2];   /* b360_input.cpp */

void core_set_paused(int p) { s_paused = p; }
uint32_t core_frames(void) { return s_frames; }
float core_fps(void) { return s_fps; }
void core_set_language(int lang) { s_req_lang = lang; }
static volatile int s_req_save = -1, s_req_load = -1, s_evt, s_playing, s_rewinding;
volatile int g_rewind_held;
volatile uint8_t g_rumble[2];                 /* quadros de vibracao pedidos para o jogador 1 e 2 */
void core_request_save(int slot) { s_req_save = slot; }
void core_request_load(int slot) { s_req_load = slot; }
int core_requests_pending(void) { return s_req_save >= 0 || s_req_load >= 0 || save_busy(); }
int core_take_event(void) { return __atomic_exchange_n(&s_evt, 0, __ATOMIC_ACQ_REL); }
int core_playing(void) { return s_playing; }
int core_rewinding(void) { return s_rewinding; }

void core_tick(void)
{
    int v = 0;
    sem_getvalue(&s_tick, &v);
    if (v < 2) sem_post(&s_tick);
}

static bool s_quick_wait;

static uint64_t now_us(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000u + (uint64_t)ts.tv_nsec / 1000u;
}

#include <exception>
#include <typeinfo>
#include <cxxabi.h>
static void b360_terminate(void)
{
    const std::type_info *t = abi::__cxa_current_exception_type();
    log_sync();
    xlog("core: std::terminate! excecao=%s ultima=$%06X", t ? t->name() : "(nenhuma)", (unsigned)nm_last_entry());
    for (;;) { struct timespec ts = { 1, 0 }; nanosleep(&ts, NULL); }
}

/* o que a tela pediu: vale com o jogo parado ou andando, sempre entre dois quadros */
/* A tela pergunta desde o primeiro quadro, antes de nm_power_on: sem a memoria do jogo ainda, ler derruba o console. */
extern "C" uint8_t *dk_arena;
unsigned core_section(void)
{
    if (__atomic_load_n(&dk_arena, __ATOMIC_ACQUIRE)) return nm_ram_read16(0xFFF602u);
    return 0;
}
static uint16_t s_auto_sec, s_hp[2], s_lv[2];
static uint8_t s_pl[2];
static void requests(void)
{
    const int lang = __atomic_exchange_n(&s_req_lang, -1, __ATOMIC_ACQ_REL);
    if (lang >= 0) rom_language(lang);
    if (s_req_save >= 0) {
        const int slot = s_req_save;
        int stride, w, h;
        const uint32_t *fb = nm_framebuffer(&stride, &w, &h);
        const uint64_t t0 = now_us();
        int rc = save_store(slot, fb, stride, w, h);
        const uint32_t us = (uint32_t)(now_us() - t0);
        s_quick_wait = !rc && slot == SAVE_QUICK;   /* o jogo nao espera o disco: o aviso sai quando gravar */
        if (!rc && slot != SAVE_AUTO && slot != SAVE_QUICK) rc = save_wait();
        xlog("save: espaco %d %s (%u us)", slot, rc ? "FALHOU" : "pedido", (unsigned)us);
        if (!s_quick_wait && (slot != SAVE_AUTO || rc)) s_evt = rc ? CORE_EVT_SAVE_FAIL : CORE_EVT_SAVED;
        s_req_save = -1;
    }
    if (s_quick_wait && !save_busy()) { s_quick_wait = false; s_evt = save_wait() ? CORE_EVT_SAVE_FAIL : CORE_EVT_SAVED; }
    if (s_req_load >= 0) {
        const int rc = save_restore(s_req_load);
        if (!rc) {
            rewind_clear();
            cfg_apply();   /* o estado traz as opcoes de quando foi salvo: valem as de agora */
            const int was = save_info(s_req_load)->game_lang;
            if (was != s_rom_lang) {
                std::vector<uint8_t> d;
                if (rom_build(was, d) == was) font_swap(d.data(), g_rom);
            }
            s_auto_sec = nm_ram_read16(0xFFF602u);
            s_pl[0] = s_pl[1] = 0;
        }
        s_evt = rc ? CORE_EVT_LOAD_FAIL : CORE_EVT_LOADED;
        xlog("save: espaco %d %s", s_req_load, rc ? "NAO carregou" : "carregado");
        s_req_load = -1;
    }
}

/* depois de cada quadro: fase nova = salva sozinho; energia que caiu = vibra */
static void watch_game(const uint32_t *fb, int stride, int w, int h, bool scripted)
{
    const uint16_t sec = nm_ram_read16(0xFFF602u);
    const uint8_t f1 = nm_ram_read8(0xFFF675u) & 1, f2 = nm_ram_read8(0xFFF6B5u) & 1;
    /* em jogo de verdade: um trecho de fase, sem escurecer nem clarear a tela, com alguem jogando */
    const int playing = sec >= 0x1100u && sec < 0x5000u && !nm_ram_read16(0xFFF702u) && (f1 | f2) && !nm_ram_read8(0xFFF6FEu);
    s_playing = playing;
    static int calm;
    calm = playing ? calm + 1 : 0;
    if (g_cfg.autosave && !scripted && calm == 45 && sec != s_auto_sec) {
        s_auto_sec = sec;
        if (!save_busy()) save_store(SAVE_AUTO, fb, stride, w, h);
    }
    for (int j = 0; j < 2; j++) {
        const uint32_t p = 0xFFF650u + 0x40u * (uint32_t)j;
        const uint8_t in = j ? f2 : f1;
        const uint16_t hp = nm_ram_read16(p + 4), lv = nm_ram_read16(p + 6);
        if (in && s_pl[j] && playing) {
            if (lv < s_lv[j]) g_rumble[j] = 45;
            else if (hp < s_hp[j]) { const int k = 8 + (s_hp[j] - hp) / 4; if (g_rumble[j] < k) g_rumble[j] = (uint8_t)(k > 30 ? 30 : k); }
        }
        s_pl[j] = in; s_hp[j] = hp; s_lv[j] = lv;
    }
}

static uint32_t game_main(void *)
{
    std::set_terminate(b360_terminate);
    snprintf(s_status, sizeof s_status, "procurando a ROM");
    if (!rom_find()) {
        snprintf(s_status, sizeof s_status, "ROM nao encontrada");
        xlog("core: nenhuma ROM valida (SHA-1 %s) em game:\\", ROM_SHA1);
        s_failed = 1;
        return 1;
    }
    cfg_apply();
    nm_power_on();
    nm_state_init();
    {
        HANDLE th;
        nm_render_helper_init();
        /* nucleos: 0 tela, 2 jogo, 4 sintese do som, 5 entrega do som (quase parado): sobram o 1 e o resto do 5 */
        if (!NT_SUCCESS(xsdk_thread_create_on(&th, 512u << 10, nm_margin_thread, NULL, 1)) ||
            !NT_SUCCESS(xsdk_thread_create_on(&th, 256u << 10, nm_render_thread, NULL, 5))) { g_b360_serial = 1; xlog("core: sem a thread de desenho"); }
    }
    nm_set_pad_types(g_cfg.six_button ? 1 : 0, g_cfg.six_button ? 1 : 0);
    nm_set_play(1);
    nm_set_render(1);
    hf_init();
    audio_mixer_init();
    s_audio_ok = audio_init(53267) == 0;   /* taxa do FM: o PSG e mudo */
    audio_thread_start();
    if (s_audio_ok) audio_set_playback_enabled(1);
    else xlog("core: sem audio");
    snprintf(s_status, sizeof s_status, "rodando");
    xlog("core: jogo iniciado");
    log_async();

    uint64_t t_last = now_us();
    uint32_t f_last = 0;
    uint64_t run_us = 0;
    uint64_t wait_us = 0;
    uint32_t frame = 0, worst_us = 0, slow = 0, slow_all = 0;
    for (;;) {
        s_stage = 1;
        uint64_t w0 = now_us();
        while (sem_wait(&s_tick) != 0) {}
        wait_us += now_us() - w0;
        if (s_paused) {
            audio_barrier();
            if (s_audio_ok) audio_set_playback_enabled(0);
            while (s_paused) {
                requests();
                struct timespec ts = { 0, 8000000 };
                nanosleep(&ts, NULL);
                while (sem_trywait(&s_tick) == 0) {}
            }
            if (s_audio_ok) audio_set_playback_enabled(1);
            continue;
        }
        requests();
        uint16_t p1 = g_pad_live[0], p2 = g_pad_live[1];
        /* rebobinar: um estado anterior a cada dois vblanks, com um quadro rodado so para ter a imagem */
        if (g_rewind_held && g_cfg.rewind && (s_playing || s_rewinding)) {
            static void *mute = snd_job_new();
            static int half;
            if (!s_rewinding) { s_rewinding = 1; audio_barrier(); if (s_audio_ok) audio_set_playback_enabled(0); }
            if ((half ^= 1) && rewind_step()) {
                nm_set_pads(0, 0);
                nm_run_frame();
                snd_job_take(mute);
                int stride, w, h;
                const uint32_t *fb = nm_framebuffer(&stride, &w, &h);
                video_submit(fb, stride, w, h);
            }
            continue;
        }
        if (s_rewinding) {
            s_rewinding = 0;
            s_pl[0] = s_pl[1] = 0;
            if (s_audio_ok) audio_set_playback_enabled(1);
        }
        if (g_cfg.turbo && (frame & 4)) {   /* tiro automatico: o botao segurado vira apertos, 7,5 por segundo */
            static const uint16_t tb[4] = { 0, GPAD_A, GPAD_B, GPAD_C };
            p1 &= (uint16_t)~tb[g_cfg.turbo & 3];
            p2 &= (uint16_t)~tb[g_cfg.turbo & 3];
        }
        const bool six = g_cfg.six_button != 0;
        nm_set_pads(six ? p1 : (uint16_t)(p1 & 0xFFu), six ? p2 : (uint16_t)(p2 & 0xFFu));
        s_stage = 2;
        __atomic_store_n(&s_working, 1, __ATOMIC_RELEASE);
        uint64_t r0 = now_us();
        nm_run_frame();
        s_stage = 3;
        if (nm_game_stopped()) {
            __atomic_store_n(&s_working, 0, __ATOMIC_RELEASE);
            snprintf(s_status, sizeof s_status, "o jogo parou");
            xlog("core: o jogo parou");
            s_failed = 2;
            for (;;) { struct timespec ts = { 1, 0 }; nanosleep(&ts, NULL); }
        }
        host_audio();
        title_logo(g_cfg.game_lang);   /* o idioma pedido, mesmo sem a traducao espanhola ao lado */
        s_stage = 4;
        { const uint64_t rt = tbnow(); rewind_frame(g_cfg.rewind && s_playing); s_rw_tb += tbnow() - rt; }
        int stride, w, h;
        const uint32_t *fb = nm_framebuffer(&stride, &w, &h);
        { const uint64_t vt = tbnow(); video_submit(fb, stride, w, h); g_b360_prof[5] += tbnow() - vt; }
        __atomic_store_n(&s_working, 0, __ATOMIC_RELEASE);
        {
            const uint32_t us = (uint32_t)(now_us() - r0);
            run_us += us;
            if (us > worst_us) worst_us = us;
            if (us > 16600u) { slow++; slow_all++; }
            if (g_diag) {   /* de que e' feito um quadro lento */
                static uint64_t was[24];
                if (us > 14000u && frame > 60) {
                    char buf[400];
                    int n = 0;
                    for (int i = 0; i < 24; i++) {
                        const double ms = (double)(g_b360_prof[i] - was[i]) / 49875.0;
                        if (ms >= 0.3) n += snprintf(buf + n, sizeof buf - n, " p%d=%.1f", i, ms);
                    }
                    buf[n] = 0;
                    xlog("quadro lento %u: %.1f ms secao %04X:%s", (unsigned)frame, us / 1000.0, core_section(), buf);
                }
                memcpy(was, (const void *)g_b360_prof, sizeof was);
            }
        }
        const bool scripted = false;
        watch_game(fb, stride, w, h, scripted);
        frame++;
        s_frames = frame;
        uint64_t t = now_us();
        if (t - t_last >= 1000000u) {
            s_fps = (float)(frame - f_last) * 1e6f / (float)(t - t_last);
            if (g_diag) {
                xlog("core: frame %u fps=%.1f jogo_ms/quadro=%.2f espera_ms/s=%u dim=%dx%d pior=%.2f lentos=%u total=%u", (unsigned)frame, s_fps,
                     (double)run_us / 1000.0 / (double)(frame - f_last), (unsigned)(wait_us / 1000), w, h, worst_us / 1000.0, (unsigned)slow, (unsigned)slow_all);
            }
            if (g_diag) {
                static uint64_t last[24];
                char buf[768];
                const double k = 1.0 / 49875.0 / (double)(frame - f_last);   /* ms/quadro */
                int n = 0;
                for (int i = 0; i < 24; i++) {
                    const uint64_t cur = g_b360_prof[i];
                    n += snprintf(buf + n, sizeof buf - n, " p%d=%.2f", i, (double)(cur - last[i]) * k);
                    last[i] = cur;
                }
                { AudioStats as; audio_get_stats(&as);
                  static uint64_t rw0; const uint64_t rw1 = nm_render_wait_tb();
                  xlog("desenho em 3 threads: espera %.2f ms/quadro%s", (double)(rw1 - rw0) * k, g_b360_serial ? " (DESLIGADO)" : ""); rw0 = rw1;
                  xlog("rebobinar: %.3f ms/quadro, %u KB por estado", (double)s_rw_tb * k, (unsigned)(rewind_state_bytes() >> 10)); s_rw_tb = 0;
                  xlog("audio: descargas=%u vazias(underrun)=%u descartadas=%u fila_min=%u B", (unsigned)as.total_flushes, (unsigned)as.underrun_flushes, (unsigned)as.dropped_flushes, (unsigned)(as.min_queued_bytes == 0xFFFFFFFFu ? 0u : as.min_queued_bytes)); }
                xlog("prof(ms/q):%s linhas refeitas: arte=%u trecho=%u outras=%u", buf, (unsigned)g_b360_rmiss[0], (unsigned)g_b360_rmiss[1], (unsigned)g_b360_rmiss[2]);
            }
            run_us = 0;
            worst_us = slow = 0;
            wait_us = 0;
            f_last = frame;
            t_last = t;
        }
    }
    return 0;
}

int core_start(void)
{
    sem_init(&s_tick, 0, 0);
    HANDLE th;
    NTSTATUS st = xsdk_thread_create_on(&th, 2u << 20, game_main, NULL, 2);
    if (!NT_SUCCESS(st)) {
        xlog("core: thread do jogo falhou: 0x%08X", (unsigned)st);
        return -1;
    }
    return 0;
}
