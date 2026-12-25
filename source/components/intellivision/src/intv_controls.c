// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      intv_controls.c
//      Purpose :   The hand controllers : the keyboard and gamepads, or control.py.
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Each has a keypad, a disc with 16 directions, and three buttons. All of them are switches on the same eight
//      wires of a PSG port, where pressed is 0, so several pressed together are ANDed, as they are here.
//
//      The left one is gamepad 1 (or the keyboard's stand in, WASD and KMIJ) with the keyboard's digits, - and =
//      as its keypad ; the right one is gamepad 2.
//

#include "intv_local.h"
#include "hid_module.h"
#include "keyboard_module.h"
#include "stic_module.h"
#include "usb_keycodes.h"
#include <ctype.h>
#include <string.h>

static const uint8_t keypadCode[12] = {                                             // 0-9, Clear, Enter
    0xB7,0x7E,0xBE,0xDE,0x7D,0xBD,0xDD,0x7B,0xBB,0xDB,0x77,0xD7
};
static const uint8_t discCode[16] = {                                               // 16 directions, from up, clockwise
    0xFB,0xEB,0xE9,0xF9,0xFD,0xED,0xEC,0xFC,0xFE,0xEE,0xE6,0xF6,0xF7,0xE7,0xE3,0xF3
};
#define KEYPAD_CLEAR        (10)
#define KEYPAD_ENTER        (11)
#define BUTTON_TOP          (0x5F)
#define BUTTON_LOWER_LEFT   (0x9F)
#define BUTTON_LOWER_RIGHT  (0x3F)
#define NOTHING             (0xFF)

static bool waiting = false;                                                        // For what is down to be let go
static uint8_t held[2] = { NOTHING,NOTHING };                                       // From control.py
static int heldFrames[2];                                                           // 0 : until changed
static uint8_t heldKey = 0;                                                         // An ECS key held (tests)
static bool autoPlay = false;

void INVWaitControls(void) { waiting = true; }
void INVSetAutoPlay(bool on) { autoPlay = on; }

void INVHoldControls(int player,uint8_t value,int frames) {
    held[player & 1] = value;heldFrames[player & 1] = frames;
}

void INVControlsFrame(void) {
    for (int i = 0;i < 2;i++) if (heldFrames[i] > 0 && --heldFrames[i] == 0) held[i] = NOTHING;
}

/**
 * @brief      The controls pressed, to get into games (tests). For the first 20s, keypad 1 then Enter every 2
 *             seconds (most games start so) ; then, in blocks of 8 frames, a fixed pseudo random choice :
 *             nothing, the disc, the disc and a button, a button, or a key (1, Enter or another).
 */
static uint8_t _AutoPlay(int player) {
    static const uint8_t buttons[3] = { BUTTON_TOP,BUTTON_LOWER_LEFT,BUTTON_LOWER_RIGHT };
    const uint32_t f = (uint32_t)STICFrameCount();
    if (f < 1200) {
        const uint32_t p = f % 120;
        if (p < 8) return keypadCode[1];
        return (p >= 60 && p < 68) ? keypadCode[KEYPAD_ENTER] : NOTHING;
    }
    uint32_t h = (f / 8 + (uint32_t)player * 7919u) * 2654435761u;
    h ^= h >> 15;
    const uint32_t pick = h % 100;
    const uint8_t disc = discCode[(h >> 8) & 15],button = buttons[(h >> 12) % 3];
    if (pick < 30) return NOTHING;
    if (pick < 60) return disc;
    if (pick < 75) return disc & button;
    if (pick < 85) return button;
    if (pick < 90) return keypadCode[1];
    if (pick < 95) return keypadCode[KEYPAD_ENTER];
    return keypadCode[(h >> 16) % 10];
}

/**
 * @brief      After the menu : is anything still down ? It isn't the game's, until it has been let go.
 */
static bool _IsWaiting(void) {
    if (!waiting) return false;
    waiting = false;
    for (int i = 0;i < 256;i++) waiting |= KBDIsUSBKeyDown(i);
    for (int i = 0;i < 2;i++) {
        const HIDGAMEPAD *pad = HIDReadGamepad(i);
        if (pad != NULL && (pad->a || pad->b || pad->x || pad->y || pad->dx != 0 || pad->dy != 0)) waiting = true;
    }
    return waiting;
}

/**
 * @brief      What a hand controller puts on its port.
 *
 * @param[in]  player  0 the left one, 1 the right.
 */
uint8_t INVReadController(int player) {
    uint8_t v = held[player] & (autoPlay ? _AutoPlay(player) : NOTHING);
    if (_IsWaiting()) return v;
    const HIDGAMEPAD *pad = HIDReadGamepad(player);
    if (pad != NULL) {
        if (pad->dx != 0 || pad->dy != 0) {                                         // The disc : 8 directions, and with SHIFT, CTRL or ALT
            static const int direction[3][3] = { { 14,0,2 },{ 12,-1,4 },{ 10,8,6 } };// the one clockwise of it : all 16
            int d = direction[pad->dy + 1][pad->dx + 1];
            if (KBDIsKeyDown(KBD_MODIFIER)) d = (d + 1) & 15;
            v &= discCode[d];
        }
        if (pad->a) v &= BUTTON_LOWER_RIGHT;
        if (pad->b) v &= BUTTON_LOWER_LEFT;
        if (pad->x) v &= BUTTON_TOP;
        if (pad->y) v &= keypadCode[KEYPAD_ENTER];
    }
    if (player != 0) return v;
    for (int i = 0;i < 10;i++) if (KBDIsKeyDown('0' + i)) v &= keypadCode[i];       // The keypad, on the keyboard.
    if (KBDIsKeyDown('-') || KBDIsKeyDown(KBD_BACKSPACE)) v &= keypadCode[KEYPAD_CLEAR];
    if (KBDIsKeyDown('=') || KBDIsKeyDown(KBD_RETURN)) v &= keypadCode[KEYPAD_ENTER];
    return v;
}

// *******************************************************************************************
//
//                                   The ECS's keyboard
//
// *******************************************************************************************

bool INVIsKeyDown(uint8_t code) { return code == heldKey || (!_IsWaiting() && KBDIsUSBKeyDown(code)); }

/**
 * @brief      Hold an ECS key down all the time (tests) : a letter, digit, one of , . ; or space, enter, esc, shift,
 *             ctrl, up, down, left, right.
 *
 * @return     false if there is no such key.
 */
bool INVHoldKey(const char *name) {
    static const struct { const char *name;uint8_t key; } names[] = {
        { "space",KEY_SPACE },{ "enter",KEY_ENTER },{ "esc",KEY_ESC },{ "shift",KEY_LEFTSHIFT },
        { "ctrl",KEY_LEFTCTRL },{ "up",KEY_UP },{ "down",KEY_DOWN },{ "left",KEY_LEFT },
        { "right",KEY_RIGHT },{ ",",KEY_COMMA },{ ".",KEY_DOT },{ ";",KEY_SEMICOLON },{ NULL,0 } };
    heldKey = 0;
    const char c = (char)tolower((unsigned char)name[0]);
    if (name[1] == '\0' && c >= 'a' && c <= 'z') heldKey = KEY_A + (c - 'a');
    if (name[1] == '\0' && c >= '1' && c <= '9') heldKey = KEY_1 + (c - '1');
    if (name[1] == '\0' && c == '0') heldKey = KEY_0;
    for (int i = 0;names[i].name != NULL;i++) if (strcmp(name,names[i].name) == 0) heldKey = names[i].key;
    return heldKey != 0;
}
