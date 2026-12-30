#include "linux_backends.h"
#include "util.h"

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/extensions/XTest.h>
#include <X11/keysym.h>
#include <stdio.h>

static Display *display = NULL;
static KeySym *keyboard_mapping = NULL;
static int min_keycode = 0;
static int max_keycode = 0;
static int keysyms_per_keycode = 0;
static KeyCode shift_keycode = 0;
static KeyCode mode_switch_keycode = 0;
static KeyCode level3_keycode = 0;

static KeySym codepoint_to_keysym(uint32_t codepoint)
{
    switch (codepoint) {
        case '\n':
        case '\r':
            return XK_Return;
        case '\t':
            return XK_Tab;
        case '\b':
            return XK_BackSpace;
        case 0x1BU:
            return XK_Escape;
        case 0x7FU:
            return XK_Delete;
        default:
            break;
    }

    if ((codepoint >= 0x20U && codepoint <= 0x7EU) ||
        (codepoint >= 0xA0U && codepoint <= 0xFFU)) {
        return (KeySym)codepoint;
    }

    if (codepoint >= 0x100U && codepoint <= 0x10FFFFU) {
        return (KeySym)(0x01000000UL | (unsigned long)codepoint);
    }

    return NoSymbol;
}

typedef struct {
    KeyCode keycode;
    KeyCode mod_keycode;
    int need_shift;
    int cost;
} key_lookup_t;

static void consider_candidate(key_lookup_t *best, KeyCode kc, KeyCode mod_kc,
                               int need_shift, int cost)
{
    if (kc == 0) {
        return;
    }
    if (best->keycode == 0 || cost < best->cost) {
        best->keycode = kc;
        best->mod_keycode = mod_kc;
        best->need_shift = need_shift;
        best->cost = cost;
    }
}

static int lookup_keysym(KeySym target, key_lookup_t *out)
{
    key_lookup_t best = { 0, 0, 0, 999 };
    int count = max_keycode - min_keycode + 1;

    if (keyboard_mapping == NULL || keysyms_per_keycode <= 0) {
        return -1;
    }

    for (int i = 0; i < count; i++) {
        KeyCode kc = (KeyCode)(min_keycode + i);
        const KeySym *syms = keyboard_mapping + (i * keysyms_per_keycode);

        /* Group 0: unshifted / shifted */
        KeySym s0 = syms[0];
        KeySym s1 = (keysyms_per_keycode > 1) ? syms[1] : NoSymbol;

        if (s0 != NoSymbol && s1 == NoSymbol) {
            KeySym lower = NoSymbol;
            KeySym upper = NoSymbol;
            XConvertCase(s0, &lower, &upper);
            if (lower == target) {
                consider_candidate(&best, kc, 0, 0, 0);
            } else if (upper == target && upper != lower && shift_keycode != 0) {
                consider_candidate(&best, kc, 0, 1, 1);
            }
        } else {
            if (s0 == target) {
                consider_candidate(&best, kc, 0, 0, 0);
            }
            if (s1 == target && shift_keycode != 0) {
                consider_candidate(&best, kc, 0, 1, 1);
            }
        }

        /* Group 1: Mode_switch (columns 2 and 3) */
        if (keysyms_per_keycode > 2 && mode_switch_keycode != 0) {
            KeySym s2 = syms[2];
            KeySym s3 = (keysyms_per_keycode > 3) ? syms[3] : NoSymbol;

            if (s2 != NoSymbol && s3 == NoSymbol) {
                KeySym lower = NoSymbol;
                KeySym upper = NoSymbol;
                XConvertCase(s2, &lower, &upper);
                if (lower == target) {
                    consider_candidate(&best, kc, mode_switch_keycode, 0, 2);
                } else if (upper == target && upper != lower && shift_keycode != 0) {
                    consider_candidate(&best, kc, mode_switch_keycode, 1, 3);
                }
            } else {
                if (s2 == target) {
                    consider_candidate(&best, kc, mode_switch_keycode, 0, 2);
                }
                if (s3 == target && shift_keycode != 0) {
                    consider_candidate(&best, kc, mode_switch_keycode, 1, 3);
                }
            }
        }

        /* Level 3/4: ISO_Level3_Shift / AltGr (columns 4 and 5) */
        if (keysyms_per_keycode > 4 && level3_keycode != 0) {
            KeySym s4 = syms[4];
            KeySym s5 = (keysyms_per_keycode > 5) ? syms[5] : NoSymbol;

            if (s4 == target) {
                consider_candidate(&best, kc, level3_keycode, 0, 4);
            }
            if (s5 == target && shift_keycode != 0) {
                consider_candidate(&best, kc, level3_keycode, 1, 5);
            }
        }
    }

    if (best.keycode == 0) {
        return -1;
    }

    *out = best;
    return 0;
}

int x11_platform_init(void)
{
    int event_base = 0;
    int error_base = 0;
    int major = 0;
    int minor = 0;

    display = XOpenDisplay(NULL);
    if (display == NULL) {
        fprintf(stderr, "keybot: unable to open X11 display\n");
        return -1;
    }

    if (!XTestQueryExtension(display, &event_base, &error_base, &major, &minor)) {
        fprintf(stderr, "keybot: XTest extension is not available on this X11 display\n");
        XCloseDisplay(display);
        display = NULL;
        return -1;
    }

    XDisplayKeycodes(display, &min_keycode, &max_keycode);
    keyboard_mapping = XGetKeyboardMapping(
        display, (KeyCode)min_keycode, max_keycode - min_keycode + 1,
        &keysyms_per_keycode);
    if (keyboard_mapping == NULL) {
        fprintf(stderr, "keybot: failed to query X11 keyboard mapping\n");
        XCloseDisplay(display);
        display = NULL;
        return -1;
    }

    shift_keycode = XKeysymToKeycode(display, XK_Shift_L);
    if (shift_keycode == 0) {
        shift_keycode = XKeysymToKeycode(display, XK_Shift_R);
    }
    mode_switch_keycode = XKeysymToKeycode(display, XK_Mode_switch);
#ifdef XK_ISO_Level3_Shift
    level3_keycode = XKeysymToKeycode(display, XK_ISO_Level3_Shift);
#endif

    return 0;
}

int x11_platform_type_codepoint(uint32_t codepoint, int press_delay_ms, int wait_delay_ms)
{
    KeySym sym = codepoint_to_keysym(codepoint);
    if (sym == NoSymbol) {
        fprintf(stderr, "keybot: skipping unsupported codepoint U+%04X\n",
                (unsigned int)codepoint);
        return 0;
    }

    key_lookup_t k;
    if (lookup_keysym(sym, &k) != 0) {
        fprintf(stderr, "keybot: codepoint U+%04X is not present in the active X11 keymap\n",
                (unsigned int)codepoint);
        return 0;
    }

    if (k.mod_keycode != 0) {
        XTestFakeKeyEvent(display, (unsigned int)k.mod_keycode, True, CurrentTime);
    }
    if (k.need_shift && shift_keycode != 0) {
        XTestFakeKeyEvent(display, (unsigned int)shift_keycode, True, CurrentTime);
    }

    XTestFakeKeyEvent(display, (unsigned int)k.keycode, True, CurrentTime);
    XFlush(display);
    keybot_msleep(press_delay_ms);

    XTestFakeKeyEvent(display, (unsigned int)k.keycode, False, CurrentTime);
    if (k.need_shift && shift_keycode != 0) {
        XTestFakeKeyEvent(display, (unsigned int)shift_keycode, False, CurrentTime);
    }
    if (k.mod_keycode != 0) {
        XTestFakeKeyEvent(display, (unsigned int)k.mod_keycode, False, CurrentTime);
    }
    XFlush(display);
    keybot_msleep(wait_delay_ms);

    return 0;
}

void x11_platform_cleanup(void)
{
    if (keyboard_mapping != NULL) {
        XFree(keyboard_mapping);
        keyboard_mapping = NULL;
    }
    if (display != NULL) {
        XSync(display, False);
        XCloseDisplay(display);
        display = NULL;
    }
}

#ifdef KEYBOT_X11_STANDALONE
#include "platform.h"

int platform_init(void)
{
    return x11_platform_init();
}

int platform_type_codepoint(uint32_t codepoint, int press_delay_ms, int wait_delay_ms)
{
    return x11_platform_type_codepoint(codepoint, press_delay_ms, wait_delay_ms);
}

void platform_cleanup(void)
{
    x11_platform_cleanup();
}
#endif
