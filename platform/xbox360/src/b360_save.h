/* Jogos salvos e rebobinar (b360_save.cpp). */
#pragma once
#include <stddef.h>
#include <stdint.h>

enum { SAVE_AUTO = 0, SAVE_QUICK = 5, SAVE_SLOTS = 6 };   /* 0 = automatico, 1-4 = do jogador, 5 = atalho RT + RB / RT + LB */
enum { SAVE_THUMB_W = 128, SAVE_THUMB_H = 72 };      /* RGB565 */
enum { SAVE_EMPTY = 0, SAVE_OK, SAVE_OTHER_BUILD };  /* OTHER_BUILD: gravado por outra versao do port (so a fase vale) */

typedef struct SaveInfo {
    int32_t state;
    uint16_t section, lives;
    int64_t when;                /* time() */
    uint8_t players, robin, game_lang, pad[5];
} SaveInfo;

void save_open(void);                      /* no comeco, antes da thread do jogo */
const SaveInfo *save_info(int slot);
const uint16_t *save_thumb(int slot);
uint32_t save_gen(void);
int  save_busy(void);
int  save_wait(void);                      /* espera a gravacao; 0 = foi para o disco */
int  save_store(int slot, const uint32_t *fb, int stride, int w, int h);
int  save_restore(int slot);
void save_delete(int slot);

void rewind_clear(void);
void rewind_frame(int enabled);
int  rewind_step(void);
size_t rewind_state_bytes(void);
