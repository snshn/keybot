#include "platform.h"
#include "util.h"

#include <X11/Xlib.h>
#include <X11/keysym.h>

static Display *display = NULL;
static Window rootWin = 0;
static Window focWin = 0;
static int revert = 0;

static char requires_shift_modifier(char c)
{
    switch (c) {
        case '~': case '!': case '@': case '#': case '$': case '%': case '^':
        case '&': case '*': case '(': case ')': case '_': case '+':
        case 'Q': case 'W': case 'E': case 'R': case 'T': case 'Y': case 'U':
        case 'I': case 'O': case 'P': case '{': case '}': case '|':
        case 'A': case 'S': case 'D': case 'F': case 'G': case 'H': case 'J':
        case 'K': case 'L': case ':': case '"':
        case 'Z': case 'X': case 'C': case 'V': case 'B': case 'N': case 'M':
        case '<': case '>': case '?':
            return 1;
        default:
            return 0;
    }
}

static XKeyEvent create_key_event(int type, int keycode, unsigned int modifiers)
{
    XKeyEvent event;

    event.type        = type;
    event.display     = display;
    event.window      = focWin;
    event.root        = rootWin;
    event.subwindow   = None;
    event.time        = CurrentTime;
    event.x           = 1;
    event.y           = 1;
    event.x_root      = 1;
    event.y_root      = 1;
    event.state       = modifiers;
    event.keycode     = XKeysymToKeycode(display, (KeySym)keycode);
    event.same_screen = True;

    return event;
}

static void sim_key_press_or_release(char ch, unsigned int modifiers, Bool press)
{
    int type = press ? KeyPress : KeyRelease;

    XKeyEvent event = create_key_event(type, (unsigned char)ch, modifiers);
    XSendEvent(event.display, event.window, True,
               KeyPressMask, (XEvent *)&event);
}

int platform_init(void)
{
    display = XOpenDisplay(NULL);
    if (display == NULL) {
        return -1;
    }

    rootWin = XDefaultRootWindow(display);
    XGetInputFocus(display, &focWin, &revert);
    return 0;
}

int platform_type_codepoint(uint32_t codepoint, int press_delay_ms, int wait_delay_ms)
{
    char ch = (char)codepoint;
    unsigned int modifiers = requires_shift_modifier(ch) ? ShiftMask : 0;

    sim_key_press_or_release(ch, modifiers, True);
    keybot_msleep(press_delay_ms);

    sim_key_press_or_release(ch, modifiers, False);
    keybot_msleep(wait_delay_ms);

    return 0;
}

void platform_cleanup(void)
{
    if (display != NULL) {
        XCloseDisplay(display);
        display = NULL;
    }
}
