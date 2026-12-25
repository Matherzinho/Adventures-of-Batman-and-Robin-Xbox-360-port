/* Batman 360: declaracoes comuns do port para Xbox 360 (xsdk). */
#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ---- log ---- */
void xlog(const char *fmt, ...) __attribute__((format(printf, 1, 2)));

/* ---- configuracao (batman360.ini ao lado do .xex) ---- */
enum { LANG_PT, LANG_EN, LANG_ES, LANG_COUNT };
enum { GLANG_ORIG, GLANG_ES, GLANG_PT, GLANG_COUNT };   /* textos do jogo: ROM, IPS espanhol, PT-BR do port */
enum { ASPECT_AUTO, ASPECT_43, ASPECT_169, ASPECT_SQUARE, ASPECT_COUNT };
enum { FILTER_SHARP, FILTER_BILINEAR, FILTER_NEAREST, FILTER_COUNT };
enum { CRT_OFF, CRT_SCANLINES, CRT_SLOT, CRT_APERTURE, CRT_LCD, CRT_COUNT };

typedef struct Cfg {
    int lang;               /* LANG_* */
    /* video */
    int widescreen;         /* 0 = 4:3 (a do cartucho), 1 = 16:9, 2 = 16:9 com jogabilidade larga */
    int aspect;             /* ASPECT_*: como a imagem ocupa a tela */
    int filter;             /* FILTER_* */
    int int_scale;          /* 0/1: escala inteira (multiplo inteiro do tamanho do jogo) */
    int crt;                /* CRT_*: efeito de tela */
    int scan_strength;      /* 0-100 */
    int curvature;          /* 0-100 */
    int bloom;              /* 0-100 brilho/mascara */
    int overscan;           /* 0-16 linhas cortadas em cima e embaixo */
    int saturation;         /* 50-150 */
    int brightness;         /* 50-150 */
    int contrast;           /* 50-150 */
    int show_fps;           /* 0/1 */
    int flashes;            /* reduzir claroes: 0 nao, 1 suave, 2 forte */
    int menu_art;           /* 0/1: fundos ilustrados no menu */
    int borders;            /* 0/1: bordas ilustradas quando a imagem nao enche a tela */
    /* audio */
    int volume;             /* 0-100 */
    int music_voices;       /* 0/1 */
    int fm_ladder;          /* 0/1 */
    int fm_filter;          /* 0/1 */
    int psg_vol;            /* 1-16 divisor */
    int vol_music, vol_sfx; /* 0-100, com as vozes de musica separadas */
    /* jogo */
    int unlimited_sprites;  /* 0/1 */
    int weapon_level;       /* 0-6 */
    int lives;              /* 0 = original, -1 = infinitas, N */
    int weapon_loss;        /* 0 metade, 1 um, 2 mantem */
    int damage;             /* dano recebido em %: 100 = original, 0 = nenhum */
    int credits;            /* fichas: 0 = original (6), -1 = infinitas, 1-9 */
    int start_stage;        /* indice em k_stages */
    /* controle */
    int map[8];             /* botao do Xbox para A,B,C,Start,X,Y,Z,Mode (indices em xpad.cpp) */
    int deadzone;           /* 0-50 */
    int six_button;         /* 0/1 */
    int rumble;             /* 0/1 */
    int turbo;              /* 0, ou 1 A, 2 B, 3 C: botao que atira sozinho enquanto segurado */
    int swap_pads;          /* 0/1: jogador 1 = controle 2 */
    /* sistema */
    int game_lang;          /* GLANG_* */
    int lang_ok;            /* 0 = o idioma ainda nao foi escolhido (primeira vez) */
    int autosave;           /* 0/1: salva sozinho a cada trecho e ao abrir o menu */
    int rewind;             /* 0/1: LT segurado volta no tempo */
} Cfg;

extern Cfg g_cfg;
void cfg_defaults(void);
void cfg_load(void);
void cfg_save(void);
void cfg_apply(void);        /* g_cfg -> g_opt, audio e video */

extern uint32_t g_same_frame, g_late_max_us;
uint32_t video_missed(void);
extern float g_rect_w, g_rect_h;   /* a imagem do jogo na tela, centrada (b360_video.cpp) */
unsigned core_section(void);

/* ---- controle ---- */
typedef struct XPad {
    int connected;
    uint16_t buttons;        /* INPUT_GAMEPAD_* */
    uint8_t lt, rt;
    int16_t lx, ly, rx, ry;
} XPad;
void pad_poll(XPad out[4]);
int  pad_quick(const XPad *p);             /* RT segurado, quando nenhum botao do jogo o usa: LB e RB sao os atalhos de save */
uint16_t pad_to_genesis(const XPad *p);   /* mascara GPAD_* do jogo */

/* ---- video ---- */
int  video_open(void);                    /* 0 = tela, 1 = offscreen (Xenia sem display) */
void video_close(void);
void video_submit(const uint32_t *argb, int stride, int w, int h);   /* thread do jogo */
/* thread principal, uma vez por vblank: video_begin espera a tela virar e pega o quadro que o jogo fez no vblank que
   passou; dai le-se o controle, core_tick pede o proximo, e video_present desenha */
void video_begin(void);
void video_present(void);
int core_working(void);
uint32_t video_frames_presented(void);

/* ---- menu ---- */
void menu_update(const XPad pads[4]);     /* thread principal, uma vez por vblank */
void menu_draw(uint32_t w, uint32_t h);   /* dentro do quadro, depois da imagem */
int  menu_is_open(void);
void menu_pad_lost(void);                 /* controle de um jogador desconectado: pausa */
void menu_boot(int ask);                  /* antes do primeiro quadro: idioma na primeira vez, e continuar */
int  menu_quit_requested(void);
int  menu_restart_requested(void);   /* reiniciar o jogo (relanca o .xex) */

/* ---- nucleo (thread do jogo) ---- */
int  core_start(void);                    /* sobe a thread do jogo: 0 ok */
void core_tick(void);                     /* um vblank da tela */
void core_set_paused(int paused);
uint32_t core_frames(void);
float core_fps(void);
const char *core_status(void);
int  core_failed(void);                   /* 0 ok, 1 sem ROM, 2 o jogo parou */
#ifdef __cplusplus
extern "C"
#endif
void log_sync(void);
extern int g_diag;                        /* profile.txt presente: medicoes no log */
int  core_ips_found(void);          /* batman_es.ips ao lado do jogo */
int  core_rom_language(void);
void core_set_language(int lang);   /* GLANG_*: troca os textos do jogo entre dois quadros */
enum { CORE_EVT_SAVED = 1, CORE_EVT_SAVE_FAIL, CORE_EVT_LOADED, CORE_EVT_LOAD_FAIL };
void core_request_save(int slot);
void core_request_load(int slot);
int  core_requests_pending(void);
int  core_take_event(void);         /* CORE_EVT_*, uma vez */
int  core_playing(void);            /* numa fase, com alguem jogando */
int  core_rewinding(void);
extern volatile int g_rewind_held;
extern volatile uint8_t g_rumble[2];
extern int g_start_override;
int  cfg_stage_of(unsigned section);

#ifdef __cplusplus
}
#endif
