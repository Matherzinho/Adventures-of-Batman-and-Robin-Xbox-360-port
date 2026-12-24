/* Controle: XamInput -> mascaras do Mega Drive (GPAD_*), com mapeamento configuravel. */
#include <string.h>

extern "C" {
#include "xsdk/kernel.h"
}
#include "b360.h"
#include "video/genesis_bus.h"

volatile uint16_t g_pad_live[2];

void pad_poll(XPad out[4])
{
    for (uint32_t i = 0; i < 4; i++) {
        INPUT_STATE in;
        memset(&in, 0, sizeof in);
        XPad &p = out[i];
        memset(&p, 0, sizeof p);
        if (XamInputGetState(0, i, &in) == ERROR_SUCCESS) {
            p.connected = 1;
            p.buttons = in.gamepad.buttons;
            p.lt = in.gamepad.left_trigger;
            p.rt = in.gamepad.right_trigger;
            p.lx = in.gamepad.thumb_lx;
            p.ly = in.gamepad.thumb_ly;
            p.rx = in.gamepad.thumb_rx;
            p.ry = in.gamepad.thumb_ry;
        }
    }
}

/* indices de map[]: 0 A, 1 B, 2 X, 3 Y, 4 LB, 5 RB, 6 LT, 7 RT, 8 Start, 9 Back, 10 nada */
static int xbox_down(const XPad *p, int idx)
{
    switch (idx) {
    case 0: return (p->buttons & INPUT_GAMEPAD_A) != 0;
    case 1: return (p->buttons & INPUT_GAMEPAD_B) != 0;
    case 2: return (p->buttons & INPUT_GAMEPAD_X) != 0;
    case 3: return (p->buttons & INPUT_GAMEPAD_Y) != 0;
    case 4: return (p->buttons & INPUT_GAMEPAD_LEFT_SHOULDER) != 0;
    case 5: return (p->buttons & INPUT_GAMEPAD_RIGHT_SHOULDER) != 0;
    case 6: return p->lt > 100;
    case 7: return p->rt > 100;
    case 8: return (p->buttons & INPUT_GAMEPAD_START) != 0;
    case 9: return (p->buttons & INPUT_GAMEPAD_BACK) != 0;
    default: return 0;
    }
}

int pad_rewind(const XPad *p)   /* LT, quando nenhum botao do jogo o usa */
{
    if (!p->connected || p->lt < 100) return 0;
    for (int i = 0; i < (g_cfg.six_button ? 8 : 4); i++)
        if (g_cfg.map[i] == 6) return 0;
    return 1;
}
int pad_quick(const XPad *p)
{
    if (!p->connected || p->rt < 100) return 0;
    for (int i = 0; i < (g_cfg.six_button ? 8 : 4); i++)
        if (g_cfg.map[i] == 7) return 0;
    return 1;
}
void pad_rumble(uint32_t user, uint16_t left, uint16_t right)
{
    static uint32_t last[4];
    const uint32_t v = (uint32_t)left << 16 | right;
    if (user > 3 || last[user] == v) return;
    last[user] = v;
    INPUT_VIBRATION vb = { left, right };
    XamInputSetState(user, 0, &vb);
}

uint16_t pad_to_genesis(const XPad *p)
{
    if (!p->connected) return 0;
    uint16_t m = 0;
    if (p->buttons & INPUT_GAMEPAD_DPAD_UP) m |= GPAD_UP;
    if (p->buttons & INPUT_GAMEPAD_DPAD_DOWN) m |= GPAD_DOWN;
    if (p->buttons & INPUT_GAMEPAD_DPAD_LEFT) m |= GPAD_LEFT;
    if (p->buttons & INPUT_GAMEPAD_DPAD_RIGHT) m |= GPAD_RIGHT;
    /* analogico esquerdo -> direcoes (zona morta em %, 8 direcoes) */
    const int dz = 32767 * g_cfg.deadzone / 100 + 3000;
    const int ax = p->lx, ay = p->ly;
    const int adx = ax < 0 ? -ax : ax, ady = ay < 0 ? -ay : ay;
    if (adx > dz || ady > dz) {
        /* 22,5 graus: o eixo menor so conta se passa de 41% do maior */
        if (adx > dz && adx * 100 > ady * 41) m |= ax > 0 ? GPAD_RIGHT : GPAD_LEFT;
        if (ady > dz && ady * 100 > adx * 41) m |= ay > 0 ? GPAD_UP : GPAD_DOWN;
    }
    static const uint16_t bit[8] = { GPAD_A, GPAD_B, GPAD_C, GPAD_START, GPAD_X, GPAD_Y, GPAD_Z, GPAD_MODE };
    const int quick = pad_quick(p);
    for (int i = 0; i < 8; i++)
        if (xbox_down(p, g_cfg.map[i]) && !(quick && (g_cfg.map[i] == 4 || g_cfg.map[i] == 5))) m |= bit[i];
    return m;
}
