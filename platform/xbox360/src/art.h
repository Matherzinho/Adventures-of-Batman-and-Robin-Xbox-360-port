/* GERADO por tools/gen_art.py. Nao edite. */
#pragma once
#include <stdint.h>
enum { ART_LOGO, ART_LOGO_S = 3, ART_BAT = 6,   /* os logos: + LANG_* */ ART_BAT_S, ART_COUNT };
enum { BG_GOTHAM, BG_PARQUE, BG_VILOES, BG_GELO, BG_COUNT };
enum { ART_W = 1024, ART_H = 256, BG_W = 1280, BG_H = 720 };
static const struct { short x, y, w, h; } k_art[ART_COUNT] = { { 0, 0, 209, 222 }, { 212, 0, 209, 222 }, { 424, 0, 209, 222 }, { 640, 0, 111, 118 }, { 754, 0, 111, 118 }, { 868, 0, 111, 118 }, { 640, 124, 160, 102 }, { 808, 124, 50, 32 } };
extern "C" const uint32_t art_ui_px[ART_W * ART_H];
extern "C" const uint8_t art_bg_px[BG_COUNT][BG_W * BG_H / 2];
