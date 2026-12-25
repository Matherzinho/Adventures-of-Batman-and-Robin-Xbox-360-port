/* Batman & Robin 360: thread principal = video (720p, 60 Hz), controle e menu. Thread do jogo: b360_core.cpp. */
#include <stdio.h>
#include <string.h>
#include <time.h>

extern "C" {
#include "xsdk/kernel.h"
#include "xsdk/xam.h"
#include "xsdk/system.h"
}
#include "b360.h"
#include "b360_save.h"

int pad_rewind(const XPad *p);
void pad_rumble(uint32_t user, uint16_t left, uint16_t right);

extern volatile uint16_t g_pad_live[2];
extern "C" int g_b360_fits_collect;   /* widescreen.cpp: gera a tabela raster_fits.h (tools/fits) */

static uint64_t now_us(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000u + (uint64_t)ts.tv_nsec / 1000u;
}

int g_diag;

/* De quem e' cada controle: o jogador 1 fica com o primeiro que conectar (qualquer das 4 luzes), o 2 com o seguinte;
 * cada um mantem o seu. Um que caiu passa a outro controle livre quando esse aperta algo. */
static int s_slot[2] = { -1, -1 };
static int assign_pads(const XPad pads[4])
{
    static int was[2];
    int lost = 0;
    for (int j = 0; j < 2; j++) {
        /* o lugar do 2 so se preenche com o 1 presente: quem volta em outra luz continua sendo o jogador 1 */
        if (j == 1 && !was[0]) continue;
        if (s_slot[j] < 0 || !pads[s_slot[j]].connected)
            for (int i = 0; i < 4; i++)
                if (pads[i].connected && i != s_slot[!j] && (s_slot[j] < 0 || pads[i].buttons)) { s_slot[j] = i; break; }
        const int now = s_slot[j] >= 0 && pads[s_slot[j]].connected;
        if (was[j] && !now) lost = 1;
        was[j] = now;
    }
    return lost;
}
static uint16_t player_mask(const XPad pads[4], int j) { return s_slot[j] < 0 ? 0 : pad_to_genesis(&pads[s_slot[j]]); }

/* o guia do Xbox aberto para o jogo; fechado, ele continua */
static int guide_open(void)
{
    static HANDLE listener;
    static int tried, open;
    if (!tried) { tried = 1; listener = XamNotifyCreateListener(1ull, 2); }   /* a area 0: os avisos do sistema */
    uint32_t id, param;
    if (listener)
        while (XNotifyGetNext(listener, 0, &id, &param))
            if (id == 9u) open = param != 0;   /* XN_SYS_UI */
    return open;
}

int main(void)
{
    xlog("batman360: The Adventures of Batman & Robin 360 (batmanrobin-pc + xsdk)");
    cfg_defaults();
    cfg_load();
    { FILE *f = fopen("game:\\fits_collect.txt", "r"); if (f) { g_b360_fits_collect = 1; fclose(f); } }
    { FILE *f = fopen("game:\\profile.txt", "r"); if (f) { g_diag = 1; fclose(f); } }
    save_open();
    if (!g_cfg.lang_ok) {   /* primeira vez: comeca pelo idioma do console */
        const uint32_t l = XGetLanguage();
        g_cfg.lang = l == XSDK_LANGUAGE_PORTUGUESE ? LANG_PT : l == XSDK_LANGUAGE_SPANISH ? LANG_ES : LANG_EN;
        g_cfg.game_lang = g_cfg.lang == LANG_PT ? GLANG_PT : g_cfg.lang == LANG_ES && core_ips_found() ? GLANG_ES : GLANG_ORIG;
    }
    int ask = 1;
    menu_boot(ask);
    int video = video_open();
    xlog("main: video %s", video == 0 ? "aberto" : video == 1 ? "offscreen (sem display)" : "indisponivel");
    if (core_start() != 0) xlog("main: nao consegui subir o jogo");

    uint32_t shown = 0;
    uint64_t last_us = now_us();
    uint32_t last_frames = 0;
    unsigned beat = 0;
    for (;;) {
        XPad pads[4];
        video_begin();
        const uint64_t l0 = now_us();
        pad_poll(pads);
        if (assign_pads(pads)) menu_pad_lost();
        menu_update(pads);
        if (menu_quit_requested() || menu_restart_requested()) break;
        {
            /* controles -> Mega Drive. O menu aberto come a entrada, e o que estava apertado ao fechar so volta a
               valer depois de solto (senao o B que fecha o menu vira golpe e o Start pausa a fase) */
            static uint16_t held[2];
            static int was_open;   /* o aperto que fecha o menu chega neste mesmo quadro */
            const int eat = menu_is_open() || was_open;
            was_open = menu_is_open();
            const int sw = g_cfg.swap_pads != 0;
            for (int j = 0; j < 2; j++) {
                const uint16_t m = player_mask(pads, sw ? !j : j);
                if (eat) { held[j] = m; g_pad_live[j] = 0; continue; }
                held[j] &= m;
                g_pad_live[j] = (uint16_t)(m & ~held[j]);
            }
            g_rewind_held = !eat && s_slot[0] >= 0 && pad_rewind(&pads[s_slot[0]]);
            /* vibracao: pedida pela thread do jogo, em quadros */
            for (int j = 0; j < 2; j++) {
                const int at = s_slot[sw ? !j : j];
                const int k = g_rumble[j];
                if (k) g_rumble[j] = (uint8_t)(k - 1);
                if (at < 0) continue;
                const int on = k && g_cfg.rumble && !eat;
                pad_rumble((uint32_t)at, (uint16_t)(on ? (k > 30 ? 52000 : 34000) : 0), (uint16_t)(on ? 26000 : 0));
            }
        }
        {   /* guia aberto = jogo parado, sem abrir o nosso menu */
            static int by_guide;
            const int g = guide_open();
            if (g && !by_guide && !menu_is_open()) { by_guide = 1; core_set_paused(1); }
            else if (!g && by_guide) { by_guide = 0; if (!menu_is_open()) core_set_paused(0); }
        }
        const uint64_t l1 = now_us();
        core_tick();
        video_present();
        if (g_diag) {
            static uint32_t miss, same;
            const uint32_t m = video_missed(), sm = g_same_frame;
            const uint64_t l2 = now_us();
            if ((m != miss || sm != same) && shown > 60)
                xlog("tela: imagem %u: perdidos +%u, sem quadro novo +%u (entrada e menu %.1f ms, desenho %.1f ms, jogo no quadro %u) totais %u e %u, maior espera %u us",
                     (unsigned)shown, (unsigned)(m - miss), (unsigned)(sm - same), (double)(l1 - l0) / 1000.0, (double)(l2 - l1) / 1000.0,
                     (unsigned)core_frames(), (unsigned)m, (unsigned)sm, (unsigned)g_late_max_us);
            miss = m;
            same = sm;
        }
        shown++;
        const uint64_t t = now_us();
        if (t - last_us >= 1000000u) {
            const uint32_t f = core_frames();
            const float fps = (float)(f - last_frames) * 1000000.0f / (float)(t - last_us);
            last_frames = f;
            last_us = t;
            if (++beat % (g_diag ? 5u : 60u) == 0)   /* gravar no HD pode custar um quadro */
                xlog("main: jogo %.1f fps  apresentados=%u quadros=%u  %s", fps, (unsigned)shown, (unsigned)f, core_status());
            if (g_diag && beat % 5u == 0)
                xlog("tela: total imagem %u: perdidos %u, sem quadro novo %u, maior espera %u us", (unsigned)shown, (unsigned)video_missed(), (unsigned)g_same_frame, (unsigned)g_late_max_us);
        }
    }
    core_set_paused(1);
    for (uint32_t i = 0; i < 4; i++) pad_rumble(i, 0, 0);
    log_sync();
    save_wait();
    cfg_save();
    const int restart = menu_restart_requested();
    video_close();
    if (restart) {
        xlog("main: reiniciando");
        xsdk_launch(ExLoadedImageName, NULL, 0);
    }
    xlog("main: fim");
    return 0;
}
