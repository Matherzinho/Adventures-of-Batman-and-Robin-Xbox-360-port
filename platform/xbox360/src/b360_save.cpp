/* Jogos salvos e rebobinar: o estado inteiro da maquina (state.cpp do port de PC) em 4 espacos mais um automatico, no
 * HD ao lado do .xex, e um anel de estados na memoria para voltar no tempo.
 *
 * O estado leva a pilha da fibra do jogo, com enderecos do proprio programa: aqui ela, a RAM do jogo e a ROM ficam
 * sempre nos mesmos enderecos (fiber_compat.c, arena.cpp) e o .xex carrega sempre no mesmo lugar, entao um arquivo vale
 * de uma vez para a outra enquanto o programa for o mesmo. O cabecalho traz uma soma do codigo: um save de outra
 * versao do port nunca e' carregado como estado; ele ainda diz a fase, e o jogo pode comecar dela.
 *
 * Tudo aqui roda na thread do jogo, com a fibra parada entre dois quadros; so a gravacao no HD vai para outra thread. */
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#include <vector>

extern "C" {
#include "xsdk/kernel.h"
#include "xsdk/thread.h"
}
#include "b360.h"
#include "b360_save.h"
#include "native_machine.h"
#include "state.h"

extern "C" void nm_state_init(void);
extern "C" char __preinit_array_start[];
extern "C" int g_fiber_fixed;

#define SAVE_MAGIC 0x42333653u   /* B36S */
#define SAVE_VERSION 1u

struct SaveHead {
    uint32_t magic, version;
    uint64_t build;
    uint32_t bytes, fiber_fixed;
    uint64_t sum;                /* do estado */
    SaveInfo info;
    uint16_t thumb[SAVE_THUMB_W * SAVE_THUMB_H];
    uint64_t head_sum;           /* do cabecalho ate aqui */
};

static uint64_t s_build;
static SaveInfo s_info[SAVE_SLOTS];
static uint16_t s_thumb[SAVE_SLOTS][SAVE_THUMB_W * SAVE_THUMB_H];
static volatile uint32_t s_gen = 1;   /* muda quando um espaco muda (o menu recarrega as miniaturas) */

static uint64_t sum64(const void *p, size_t n)
{
    const uint8_t *b = (const uint8_t *)p;
    uint64_t h = 0xCBF29CE484222325ull ^ n;
    size_t k = 0;
    for (; k + 8 <= n; k += 8) {
        uint64_t w;
        memcpy(&w, b + k, 8);
        h = (h ^ w) * 0x9E3779B97F4A7C15ull;
        h ^= h >> 29;
    }
    for (; k < n; k++) h = (h ^ b[k]) * 0x100000001B3ull;
    return h;
}

static void slot_path(char *out, size_t n, int slot, const char *ext)
{
    if (slot == SAVE_AUTO) snprintf(out, n, "game:\\saves\\auto.%s", ext);
    else snprintf(out, n, "game:\\saves\\slot%d.%s", slot, ext);
}

static bool head_read(FILE *f, SaveHead &h)
{
    if (fread(&h, 1, sizeof h, f) != sizeof h) return false;
    return h.magic == SAVE_MAGIC && h.version == SAVE_VERSION && h.head_sum == sum64(&h, offsetof(SaveHead, head_sum)) &&
           h.bytes && h.bytes < (16u << 20);
}

static SaveHead s_head;   /* 18 KB: fora da pilha */

static void writer_ready(void);
void save_open(void)
{
    writer_ready();
    /* a soma do codigo e das constantes: identifica o programa */
    const uint8_t *lo = (const uint8_t *)0x82001000u, *hi = (const uint8_t *)__preinit_array_start;
    s_build = sum64(lo, (size_t)(hi - lo) & ~(size_t)0xFFFF);
    mkdir("game:\\saves", 0777);
    for (int i = 0; i < SAVE_SLOTS; i++) {
        char path[64];
        slot_path(path, sizeof path, i, "sav");
        memset(&s_info[i], 0, sizeof s_info[i]);
        FILE *f = fopen(path, "rb");
        if (!f) continue;
        if (head_read(f, s_head)) {
            s_info[i] = s_head.info;
            s_info[i].state = s_head.build == s_build ? SAVE_OK : SAVE_OTHER_BUILD;
            memcpy(s_thumb[i], s_head.thumb, sizeof s_thumb[i]);
        } else {
            xlog("save: %s danificado, ignorado", path);
        }
        fclose(f);
    }
    s_gen++;
}

const SaveInfo *save_info(int slot) { return &s_info[slot]; }
const uint16_t *save_thumb(int slot) { return s_thumb[slot]; }
uint32_t save_gen(void) { return s_gen; }

/* ---------------------------------------------------------------- gravar */
static pthread_mutex_t s_wm = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t s_wc = PTHREAD_COND_INITIALIZER;
static int s_wbusy, s_wslot, s_wthread;
static volatile int s_werr;
static SaveHead s_whead;
static Snapshot s_wsnap;
static std::vector<uint8_t> s_wblob;

static void thumb_make(uint16_t *out, const uint32_t *fb, int stride, int w, int h);
static std::vector<uint32_t> s_wfb;   /* a imagem do momento: a miniatura e' feita na thread que grava */
static int s_wfb_w, s_wfb_h;

static int write_file(void)
{
    thumb_make(s_whead.thumb, s_wfb.data(), s_wfb_w, s_wfb_w, s_wfb_h);
    char tmp[64], path[64];
    slot_path(tmp, sizeof tmp, s_wslot, "tmp");
    slot_path(path, sizeof path, s_wslot, "sav");
    state_serialize(s_wsnap, s_wblob);
    s_whead.bytes = (uint32_t)s_wblob.size();
    s_whead.sum = sum64(s_wblob.data(), s_wblob.size());
    s_whead.head_sum = sum64(&s_whead, offsetof(SaveHead, head_sum));
    FILE *f = fopen(tmp, "wb");
    if (!f) return -1;
    size_t ok = fwrite(&s_whead, 1, sizeof s_whead, f) == sizeof s_whead;
    ok = ok && fwrite(s_wblob.data(), 1, s_wblob.size(), f) == s_wblob.size();
    if (fclose(f) != 0) ok = 0;
    if (!ok) { unlink(tmp); return -2; }
    unlink(path);              /* o antigo so sai depois de o novo estar inteiro no disco */
    return rename(tmp, path) == 0 ? 0 : -3;
}

static void written(int err)
{
    if (err) xlog("save: gravar o espaco %d falhou (%d)", s_wslot, err);
    else {
        memcpy(s_thumb[s_wslot], s_whead.thumb, sizeof s_whead.thumb);
        s_info[s_wslot] = s_whead.info;
        s_info[s_wslot].state = SAVE_OK;
        s_gen++;
    }
    s_werr = err;
}

static uint32_t writer_main(void *)
{
    for (;;) {
        pthread_mutex_lock(&s_wm);
        while (!s_wbusy) pthread_cond_wait(&s_wc, &s_wm);
        pthread_mutex_unlock(&s_wm);
        written(write_file());
        pthread_mutex_lock(&s_wm);
        s_wbusy = 0;
        pthread_cond_broadcast(&s_wc);
        pthread_mutex_unlock(&s_wm);
    }
    return 0;
}

int save_busy(void) { return __atomic_load_n(&s_wbusy, __ATOMIC_ACQUIRE); }
int save_wait(void)
{
    pthread_mutex_lock(&s_wm);
    while (s_wbusy) pthread_cond_wait(&s_wc, &s_wm);
    pthread_mutex_unlock(&s_wm);
    return s_werr;
}

static void thumb_make(uint16_t *out, const uint32_t *fb, int stride, int w, int h)
{
    for (int y = 0; y < SAVE_THUMB_H; y++) {
        const int y0 = y * h / SAVE_THUMB_H, y1 = (y + 1) * h / SAVE_THUMB_H;
        for (int x = 0; x < SAVE_THUMB_W; x++) {
            const int x0 = x * w / SAVE_THUMB_W, x1 = (x + 1) * w / SAVE_THUMB_W;
            uint32_t r = 0, g = 0, b = 0, n = 0;
            for (int j = y0; j < (y1 > y0 ? y1 : y0 + 1); j++)
                for (int i = x0; i < (x1 > x0 ? x1 : x0 + 1); i++, n++) {
                    const uint32_t p = fb[j * stride + i];
                    r += p >> 16 & 255; g += p >> 8 & 255; b += p & 255;
                }
            out[y * SAVE_THUMB_W + x] = (uint16_t)((r / n) >> 3 << 11 | (g / n) >> 2 << 5 | (b / n) >> 3);
        }
    }
}

/* a thread e a memoria, antes do jogo: o primeiro save no meio de uma fase custa o mesmo que os outros */
static void writer_ready(void)
{
    if (s_wthread) return;
    HANDLE th;
    if (NT_SUCCESS(xsdk_thread_create_on(&th, 256u << 10, writer_main, NULL, 3))) s_wthread = 1;
    s_wfb.resize(480u * 240u);
    s_wsnap.bytes.resize(1u << 20);
}

/* ate aqui: rapido (copia de memoria); o disco fica com a outra thread */
int save_store(int slot, const uint32_t *fb, int stride, int w, int h)
{
    if (!g_fiber_fixed) return -10;
    writer_ready();
    save_wait();
    SaveInfo &in = s_whead.info;
    memset(&s_whead, 0, sizeof s_whead);
    s_whead.magic = SAVE_MAGIC;
    s_whead.version = SAVE_VERSION;
    s_whead.build = s_build;
    s_whead.fiber_fixed = 1;
    in.section = nm_ram_read16(0xFFF602u);
    in.when = (int64_t)time(NULL);
    in.game_lang = (uint8_t)core_rom_language();
    in.players = (uint8_t)((nm_ram_read8(0xFFF675u) & 1) + (nm_ram_read8(0xFFF6B5u) & 1));
    in.lives = nm_ram_read16(0xFFF656u);
    in.robin = (uint8_t)((nm_ram_read8(0xFFF675u) >> 3) & 1);
    s_wfb.resize((size_t)w * (size_t)h);
    for (int y = 0; y < h; y++) memcpy(&s_wfb[(size_t)y * (size_t)w], fb + y * stride, (size_t)w * 4);
    s_wfb_w = w;
    s_wfb_h = h;
    s_wslot = slot;
    state_save(s_wsnap);
    if (!s_wthread) { written(write_file()); return s_werr; }
    pthread_mutex_lock(&s_wm);
    s_wbusy = 1;
    pthread_cond_broadcast(&s_wc);
    pthread_mutex_unlock(&s_wm);
    return 0;
}

void save_delete(int slot)
{
    save_wait();
    char path[64];
    slot_path(path, sizeof path, slot, "sav");
    unlink(path);
    s_info[slot].state = SAVE_EMPTY;
    s_gen++;
}

int save_restore(int slot)
{
    save_wait();
    char path[64];
    slot_path(path, sizeof path, slot, "sav");
    FILE *f = fopen(path, "rb");
    if (!f) return -1;
    int rc = -2;
    if (head_read(f, s_head) && s_head.build == s_build) {
        static std::vector<uint8_t> blob;
        static Snapshot snap;
        blob.resize(s_head.bytes);
        rc = -3;
        if (fread(blob.data(), 1, blob.size(), f) == blob.size() && sum64(blob.data(), blob.size()) == s_head.sum) {
            rc = -4;
            if (state_deserialize(blob.data(), blob.size(), snap)) { state_load(snap); rc = 0; }
        }
    }
    fclose(f);
    if (rc) xlog("save: carregar o espaco %d falhou (%d)", slot, rc);
    return rc;
}

/* ---------------------------------------------------------------- rebobinar */
enum { RW_MAX = 90, RW_EVERY = 8 };   /* 90 estados, um a cada 8 quadros: 12 s */
static Snapshot *s_ring;
static int s_rn, s_rhead, s_rtick;

void rewind_clear(void) { s_rn = 0; s_rtick = 0; }
void rewind_frame(int enabled)
{
    if (!enabled) { s_rn = 0; return; }
    if (++s_rtick < RW_EVERY) return;
    s_rtick = 0;
    if (!s_ring) s_ring = new Snapshot[RW_MAX];
    state_save(s_ring[s_rhead]);
    s_rhead = (s_rhead + 1) % RW_MAX;
    if (s_rn < RW_MAX) s_rn++;
}
/* volta ao estado anterior do anel; o mais antigo fica (segurar o botao no fim so para) */
int rewind_step(void)
{
    if (!s_rn) return 0;
    if (s_rn > 1) { s_rhead = (s_rhead + RW_MAX - 1) % RW_MAX; s_rn--; }
    state_load(s_ring[(s_rhead + RW_MAX - 1) % RW_MAX]);
    s_rtick = 0;
    return 1;
}
size_t rewind_state_bytes(void) { return s_ring && s_rn ? s_ring[(s_rhead + RW_MAX - 1) % RW_MAX].bytes.size() : 0; }
