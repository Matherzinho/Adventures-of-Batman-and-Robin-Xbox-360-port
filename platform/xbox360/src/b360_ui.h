/* Desenho 2D do menu: retangulos, formas, sombras e texto (atlas de fonte Roboto) por cima do quadro do jogo. */
#pragma once
#include <stdint.h>

#include "art.h"
#include "ui_atlas.h"

#ifdef __cplusplus
extern "C" {
#endif

#define UI_ARGB(a, r, g, b) (((uint32_t)(a) << 24) | ((uint32_t)(r) << 16) | ((uint32_t)(g) << 8) | (uint32_t)(b))

int  ui_init(void);                                   /* depois de xsdk_gpu_open; 0 = ok */
void ui_begin(uint32_t w, uint32_t h);
void ui_end(void);                                    /* emite o desenho */

void ui_rect(float x, float y, float w, float h, uint32_t argb);
void ui_image_set(int idx, const uint16_t *rgb565);   /* miniatura 128x72, idx 0-7 */
void ui_image(int idx, float x, float y, float w, float h, uint32_t argb);
void ui_art(int idx, float x, float y, uint32_t argb);  /* ART_*: no tamanho em que foi feita */
/* o fundo BG_* na tela inteira (sw x sh), so o pedaco x y w h dela; cor em cima e embaixo */
void ui_bg(int idx, float sw, float sh, float x, float y, float w, float h, uint32_t top, uint32_t bottom);
void ui_rect_v(float x, float y, float w, float h, uint32_t top, uint32_t bottom);
void ui_rect_h(float x, float y, float w, float h, uint32_t left, uint32_t right);
void ui_round(float x, float y, float w, float h, float radius, uint32_t argb);
void ui_shadow(float x, float y, float w, float h, float spread, uint32_t argb);
void ui_shape(int shape, float x, float y, float w, float h, uint32_t argb);   /* UI_SH_CIRCLE, UI_SH_TRI_L ... */

float ui_text_width(int font, const char *utf8);
float ui_text(float x, float y, int font, uint32_t argb, const char *utf8);    /* y = topo da linha; devolve x final */
float ui_text_center(float cx, float y, int font, uint32_t argb, const char *utf8);
float ui_text_right(float rx, float y, int font, uint32_t argb, const char *utf8);
int   ui_line_height(int font);
/* quebra o texto em linhas de no maximo max_w pixels e desenha; devolve a altura usada */
float ui_text_wrap(float x, float y, float max_w, int font, uint32_t argb, const char *utf8);
float ui_text_wrap_center(float cx, float y, float max_w, int font, uint32_t argb, const char *s);   /* cada linha centrada em cx */
float ui_text_wrap_height(float max_w, int font, const char *utf8);   /* so mede */

#ifdef __cplusplus
}
#endif
