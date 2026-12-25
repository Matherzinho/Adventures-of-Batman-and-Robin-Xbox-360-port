/* Configuracao do port: valores padrao, batman360.ini, e a ponte para as opcoes do jogo (g_opt), audio e video. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "audio.h"
#include "b360.h"
#include "options.h"

extern "C" void b360_audio_set_gain(float gain);
extern "C" void audio_set_psg_vol_div(int d);
extern "C" void snd_set_gains(int music, int sfx);

Cfg g_cfg;

/* start_stage: o id da secao anterior (o jogo avanca a partir dele). 0 = o comeco do cartucho. */
struct StageDef { const char *key; unsigned before; };
static const StageDef k_stages[] = {
    { "0", 0 },           { "1-street", 0x0001 },     { "1-gem-expo", 0x1100 },  { "1-warehouse", 0x1300 },
    { "1-parade", 0x1301 }, { "2", 0x1400 },          { "2-lift", 0x0002 },      { "2-flight", 0x2100 },
    { "2-clouds", 0x2200 }, { "2-airship", 0x2300 },  { "2-beam-ship", 0x2400 }, { "3", 0x2401 },
    { "3-backlot", 0x0003 }, { "3-cat-head", 0x3100 }, { "3-mushrooms", 0x3101 }, { "3-spotted-room", 0x3200 },
    { "3-card-hall", 0x3300 }, { "3-hatter", 0x3400 }, { "4", 0x3401 },          { "4-hall", 0x0004 },
    { "4-lab", 0x4000 },  { "4-tube", 0x4300 },       { "4-freeze", 0x4400 },
};
extern "C" int b360_stage_count(void) { return (int)(sizeof k_stages / sizeof k_stages[0]); }

int g_start_override;   /* > 0: a fase do proximo jogo novo, so desta vez (save de outra versao) */
/* o trecho em que esta secao do jogo fica (indice em k_stages); 0 = nenhum. A secao de um trecho e' a "anterior" do
   seguinte na tabela. */
int cfg_stage_of(unsigned section)
{
    const int n = (int)(sizeof k_stages / sizeof k_stages[0]);
    for (int i = 1; i < n; i++)
        if ((i + 1 < n ? k_stages[i + 1].before : 0x4401u) == section) return i;
    return 0;
}

void cfg_defaults(void)
{
    memset(&g_cfg, 0, sizeof g_cfg);
    g_cfg.lang = LANG_PT;
    g_cfg.widescreen = 2;
    g_cfg.aspect = ASPECT_AUTO;
    g_cfg.filter = FILTER_SHARP;
    g_cfg.int_scale = 0;
    g_cfg.crt = CRT_OFF;
    g_cfg.scan_strength = 50;
    g_cfg.curvature = 25;
    g_cfg.bloom = 30;
    g_cfg.overscan = 0;
    g_cfg.saturation = 100;
    g_cfg.brightness = 100;
    g_cfg.contrast = 100;
    g_cfg.show_fps = 0;
    g_cfg.menu_art = 1;
    g_cfg.borders = 1;
    g_cfg.volume = 100;
    g_cfg.music_voices = 1;
    g_cfg.fm_ladder = 1;
    g_cfg.fm_filter = 0;
    g_cfg.psg_vol = 8;
    g_cfg.unlimited_sprites = 1;
    g_cfg.weapon_level = 0;
    g_cfg.lives = 0;
    g_cfg.weapon_loss = 0;
    g_cfg.damage = 100;
    g_cfg.credits = 0;
    g_cfg.flashes = 0;
    g_cfg.start_stage = 0;
    /* A, B, C, Start, X, Y, Z, Mode  ->  0 A,1 B,2 X,3 Y,4 LB,5 RB,6 LT,7 RT,8 Start,9 Back,10 nada */
    const int m[8] = { 2, 0, 1, 8, 3, 4, 5, 6 };
    memcpy(g_cfg.map, m, sizeof m);
    g_cfg.deadzone = 25;
    g_cfg.six_button = 0;
    g_cfg.game_lang = GLANG_ORIG;
    g_cfg.lang_ok = 0;
    g_cfg.vol_music = 100;
    g_cfg.vol_sfx = 100;
    g_cfg.rumble = 1;
    g_cfg.turbo = 0;
    g_cfg.autosave = 1;
    g_cfg.rewind = 1;
}

#define INI_PATH "game:\\batman360.ini"

struct Key { const char *name; int *val; int lo, hi; };
static Key keys[] = {
    { "lang", &g_cfg.lang, 0, LANG_COUNT - 1 },
    { "widescreen", &g_cfg.widescreen, 0, 2 },
    { "aspect", &g_cfg.aspect, 0, ASPECT_COUNT - 1 },
    { "filter", &g_cfg.filter, 0, FILTER_COUNT - 1 },
    { "int_scale", &g_cfg.int_scale, 0, 1 },
    { "crt", &g_cfg.crt, 0, CRT_COUNT - 1 },
    { "scan_strength", &g_cfg.scan_strength, 0, 100 },
    { "curvature", &g_cfg.curvature, 0, 100 },
    { "bloom", &g_cfg.bloom, 0, 100 },
    { "overscan", &g_cfg.overscan, 0, 16 },
    { "saturation", &g_cfg.saturation, 50, 150 },
    { "brightness", &g_cfg.brightness, 50, 150 },
    { "contrast", &g_cfg.contrast, 50, 150 },
    { "show_fps", &g_cfg.show_fps, 0, 1 },
    { "menu_art", &g_cfg.menu_art, 0, 1 },
    { "borders", &g_cfg.borders, 0, 1 },
    { "volume", &g_cfg.volume, 0, 100 },
    { "music_voices", &g_cfg.music_voices, 0, 1 },
    { "fm_ladder", &g_cfg.fm_ladder, 0, 1 },
    { "fm_filter", &g_cfg.fm_filter, 0, 1 },
    { "psg_vol", &g_cfg.psg_vol, 1, 16 },
    { "unlimited_sprites", &g_cfg.unlimited_sprites, 0, 1 },
    { "weapon_level", &g_cfg.weapon_level, 0, 6 },
    { "lives", &g_cfg.lives, -1, 99 },
    { "weapon_loss", &g_cfg.weapon_loss, 0, 2 },
    { "damage", &g_cfg.damage, 0, 200 },
    { "credits", &g_cfg.credits, -1, 9 },
    { "reduce_flashes", &g_cfg.flashes, 0, 2 },
    { "start_stage", &g_cfg.start_stage, 0, 22 },
    { "deadzone", &g_cfg.deadzone, 0, 50 },
    { "six_button", &g_cfg.six_button, 0, 1 },
    { "swap_pads", &g_cfg.swap_pads, 0, 1 },
    { "game_lang", &g_cfg.game_lang, 0, GLANG_COUNT - 1 },
    { "lang_ok", &g_cfg.lang_ok, 0, 1 },
    { "vol_music", &g_cfg.vol_music, 0, 100 },
    { "vol_sfx", &g_cfg.vol_sfx, 0, 100 },
    { "rumble", &g_cfg.rumble, 0, 1 },
    { "turbo", &g_cfg.turbo, 0, 3 },
    { "autosave", &g_cfg.autosave, 0, 1 },
    { "rewind", &g_cfg.rewind, 0, 1 },
    { "map_a", &g_cfg.map[0], 0, 10 },
    { "map_b", &g_cfg.map[1], 0, 10 },
    { "map_c", &g_cfg.map[2], 0, 10 },
    { "map_start", &g_cfg.map[3], 0, 10 },
    { "map_x", &g_cfg.map[4], 0, 10 },
    { "map_y", &g_cfg.map[5], 0, 10 },
    { "map_z", &g_cfg.map[6], 0, 10 },
    { "map_mode", &g_cfg.map[7], 0, 10 },
};

void cfg_load(void)
{
    cfg_defaults();
    FILE *f = fopen(INI_PATH, "r");
    if (!f) {
        xlog("cfg: sem %s, usando o padrao", INI_PATH);
        return;
    }
    char line[160];
    while (fgets(line, sizeof line, f)) {
        char *eq = strchr(line, '=');
        if (!eq || line[0] == '#') continue;
        *eq = 0;
        int v = atoi(eq + 1);
        for (Key &k : keys)
            if (!strcmp(line, k.name)) {
                if (v < k.lo) v = k.lo;
                if (v > k.hi) v = k.hi;
                *k.val = v;
            }
    }
    fclose(f);
    xlog("cfg: lido %s", INI_PATH);
}

void cfg_save(void)
{
    FILE *f = fopen(INI_PATH, "w");
    if (!f) {
        xlog("cfg: nao consegui gravar %s", INI_PATH);
        return;
    }
    fprintf(f, "# Batman & Robin 360 - configuracao (gerada pelo menu)\n");
    for (const Key &k : keys) fprintf(f, "%s=%d\n", k.name, *k.val);
    fclose(f);
}

/* g_cfg -> o que o jogo, o som e a imagem leem. Pode ser chamada com o jogo rodando (inteiros simples). */
void cfg_apply(void)
{
    g_opt.widescreen = g_cfg.widescreen >= 1;
    g_opt.widescreen_gameplay = g_cfg.widescreen == 2;
    g_opt.high_fps = 0;
    g_opt.unlimited_sprites = g_cfg.unlimited_sprites;
    g_opt.music_voices = g_cfg.music_voices;
    g_opt.fm_ladder = g_cfg.fm_ladder;
    g_opt.fm_filter = g_cfg.fm_filter;
    g_opt.weapon_level = g_cfg.weapon_level;
    g_opt.lives = g_cfg.lives;
    g_opt.weapon_loss = g_cfg.weapon_loss;
    int idx = g_cfg.start_stage;
    if (idx < 0 || idx >= b360_stage_count()) idx = 0;
    if (g_start_override > 0) idx = g_start_override;
    g_opt.start_section = (int)k_stages[idx].before;
    core_set_language(g_cfg.game_lang);
    snd_set_gains(g_cfg.vol_music * 256 / 100, g_cfg.vol_sfx * 256 / 100);
    b360_audio_set_gain((float)g_cfg.volume / 100.0f);
    audio_set_psg_vol_div(g_cfg.psg_vol);
}
