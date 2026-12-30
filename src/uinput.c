#include "linux_backends.h"
#include "util.h"

#include <errno.h>
#include <fcntl.h>
#include <linux/input-event-codes.h>
#include <linux/uinput.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

#define UINPUT_SETTLE_DELAY_MS 100

static int uinput_fd = -1;

typedef struct {
    unsigned int code;
    int shift;
} uinput_key_t;

static int map_codepoint_to_key(uint32_t cp, uinput_key_t *out)
{
    unsigned int code = 0;
    int shift = 0;

    switch (cp) {
        case '\n': case '\r': code = KEY_ENTER; break;
        case '\t': code = KEY_TAB; break;
        case '\b': code = KEY_BACKSPACE; break;
        case 0x1BU: code = KEY_ESC; break;
        case 0x7FU: code = KEY_DELETE; break;
        case ' ': code = KEY_SPACE; break;

        case 'a': code = KEY_A; break; case 'A': code = KEY_A; shift = 1; break;
        case 'b': code = KEY_B; break; case 'B': code = KEY_B; shift = 1; break;
        case 'c': code = KEY_C; break; case 'C': code = KEY_C; shift = 1; break;
        case 'd': code = KEY_D; break; case 'D': code = KEY_D; shift = 1; break;
        case 'e': code = KEY_E; break; case 'E': code = KEY_E; shift = 1; break;
        case 'f': code = KEY_F; break; case 'F': code = KEY_F; shift = 1; break;
        case 'g': code = KEY_G; break; case 'G': code = KEY_G; shift = 1; break;
        case 'h': code = KEY_H; break; case 'H': code = KEY_H; shift = 1; break;
        case 'i': code = KEY_I; break; case 'I': code = KEY_I; shift = 1; break;
        case 'j': code = KEY_J; break; case 'J': code = KEY_J; shift = 1; break;
        case 'k': code = KEY_K; break; case 'K': code = KEY_K; shift = 1; break;
        case 'l': code = KEY_L; break; case 'L': code = KEY_L; shift = 1; break;
        case 'm': code = KEY_M; break; case 'M': code = KEY_M; shift = 1; break;
        case 'n': code = KEY_N; break; case 'N': code = KEY_N; shift = 1; break;
        case 'o': code = KEY_O; break; case 'O': code = KEY_O; shift = 1; break;
        case 'p': code = KEY_P; break; case 'P': code = KEY_P; shift = 1; break;
        case 'q': code = KEY_Q; break; case 'Q': code = KEY_Q; shift = 1; break;
        case 'r': code = KEY_R; break; case 'R': code = KEY_R; shift = 1; break;
        case 's': code = KEY_S; break; case 'S': code = KEY_S; shift = 1; break;
        case 't': code = KEY_T; break; case 'T': code = KEY_T; shift = 1; break;
        case 'u': code = KEY_U; break; case 'U': code = KEY_U; shift = 1; break;
        case 'v': code = KEY_V; break; case 'V': code = KEY_V; shift = 1; break;
        case 'w': code = KEY_W; break; case 'W': code = KEY_W; shift = 1; break;
        case 'x': code = KEY_X; break; case 'X': code = KEY_X; shift = 1; break;
        case 'y': code = KEY_Y; break; case 'Y': code = KEY_Y; shift = 1; break;
        case 'z': code = KEY_Z; break; case 'Z': code = KEY_Z; shift = 1; break;

        case '1': code = KEY_1; break; case '!': code = KEY_1; shift = 1; break;
        case '2': code = KEY_2; break; case '@': code = KEY_2; shift = 1; break;
        case '3': code = KEY_3; break; case '#': code = KEY_3; shift = 1; break;
        case '4': code = KEY_4; break; case '$': code = KEY_4; shift = 1; break;
        case '5': code = KEY_5; break; case '%': code = KEY_5; shift = 1; break;
        case '6': code = KEY_6; break; case '^': code = KEY_6; shift = 1; break;
        case '7': code = KEY_7; break; case '&': code = KEY_7; shift = 1; break;
        case '8': code = KEY_8; break; case '*': code = KEY_8; shift = 1; break;
        case '9': code = KEY_9; break; case '(': code = KEY_9; shift = 1; break;
        case '0': code = KEY_0; break; case ')': code = KEY_0; shift = 1; break;

        case '-': code = KEY_MINUS; break;      case '_': code = KEY_MINUS; shift = 1; break;
        case '=': code = KEY_EQUAL; break;      case '+': code = KEY_EQUAL; shift = 1; break;
        case '[': code = KEY_LEFTBRACE; break;  case '{': code = KEY_LEFTBRACE; shift = 1; break;
        case ']': code = KEY_RIGHTBRACE; break; case '}': code = KEY_RIGHTBRACE; shift = 1; break;
        case ';': code = KEY_SEMICOLON; break;  case ':': code = KEY_SEMICOLON; shift = 1; break;
        case '\'': code = KEY_APOSTROPHE; break; case '"': code = KEY_APOSTROPHE; shift = 1; break;
        case '`': code = KEY_GRAVE; break;      case '~': code = KEY_GRAVE; shift = 1; break;
        case '\\': code = KEY_BACKSLASH; break; case '|': code = KEY_BACKSLASH; shift = 1; break;
        case ',': code = KEY_COMMA; break;      case '<': code = KEY_COMMA; shift = 1; break;
        case '.': code = KEY_DOT; break;        case '>': code = KEY_DOT; shift = 1; break;
        case '/': code = KEY_SLASH; break;      case '?': code = KEY_SLASH; shift = 1; break;

        default:
            return -1;
    }

    out->code = code;
    out->shift = shift;
    return 0;
}

static int emit_event(unsigned short type, unsigned short code, int value)
{
    struct input_event ev;
    memset(&ev, 0, sizeof(ev));
    ev.type = type;
    ev.code = code;
    ev.value = value;

    const unsigned char *p = (const unsigned char *)&ev;
    size_t remaining = sizeof(ev);
    while (remaining > 0) {
        ssize_t n = write(uinput_fd, p, remaining);
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            perror("keybot: uinput write");
            return -1;
        }
        p += (size_t)n;
        remaining -= (size_t)n;
    }
    return 0;
}

int uinput_platform_init(void)
{
    static const unsigned int keybits[] = {
        KEY_ESC, KEY_1, KEY_2, KEY_3, KEY_4, KEY_5, KEY_6, KEY_7, KEY_8, KEY_9, KEY_0,
        KEY_MINUS, KEY_EQUAL, KEY_BACKSPACE, KEY_TAB,
        KEY_Q, KEY_W, KEY_E, KEY_R, KEY_T, KEY_Y, KEY_U, KEY_I, KEY_O, KEY_P,
        KEY_LEFTBRACE, KEY_RIGHTBRACE, KEY_ENTER,
        KEY_A, KEY_S, KEY_D, KEY_F, KEY_G, KEY_H, KEY_J, KEY_K, KEY_L,
        KEY_SEMICOLON, KEY_APOSTROPHE, KEY_GRAVE, KEY_LEFTSHIFT, KEY_BACKSLASH,
        KEY_Z, KEY_X, KEY_C, KEY_V, KEY_B, KEY_N, KEY_M,
        KEY_COMMA, KEY_DOT, KEY_SLASH, KEY_SPACE, KEY_DELETE
    };

    uinput_fd = open("/dev/uinput", O_WRONLY | O_NONBLOCK);
    if (uinput_fd < 0) {
        uinput_fd = open("/dev/input/uinput", O_WRONLY | O_NONBLOCK);
    }
    if (uinput_fd < 0) {
        fprintf(stderr,
                "keybot: unable to open /dev/uinput: %s\n"
                "Ensure the uinput kernel module is loaded and your user has write access\n"
                "(e.g. add your user to the 'input' group with a udev rule for /dev/uinput).\n",
                strerror(errno));
        return -1;
    }

    if (ioctl(uinput_fd, UI_SET_EVBIT, EV_KEY) < 0 ||
        ioctl(uinput_fd, UI_SET_EVBIT, EV_SYN) < 0) {
        perror("keybot: ioctl(UI_SET_EVBIT)");
        close(uinput_fd);
        uinput_fd = -1;
        return -1;
    }

    for (size_t i = 0; i < sizeof(keybits) / sizeof(keybits[0]); i++) {
        if (ioctl(uinput_fd, UI_SET_KEYBIT, keybits[i]) < 0) {
            perror("keybot: ioctl(UI_SET_KEYBIT)");
            close(uinput_fd);
            uinput_fd = -1;
            return -1;
        }
    }

#ifdef UI_DEV_SETUP
    struct uinput_setup usetup;
    memset(&usetup, 0, sizeof(usetup));
    usetup.id.bustype = BUS_USB;
    usetup.id.vendor = 0x1234;
    usetup.id.product = 0x5678;
    snprintf(usetup.name, sizeof(usetup.name), "keybot virtual keyboard");

    if (ioctl(uinput_fd, UI_DEV_SETUP, &usetup) < 0) {
        perror("keybot: ioctl(UI_DEV_SETUP)");
        close(uinput_fd);
        uinput_fd = -1;
        return -1;
    }
#else
    struct uinput_user_dev udev;
    memset(&udev, 0, sizeof(udev));
    udev.id.bustype = BUS_USB;
    udev.id.vendor = 0x1234;
    udev.id.product = 0x5678;
    snprintf(udev.name, sizeof(udev.name), "keybot virtual keyboard");

    if (write(uinput_fd, &udev, sizeof(udev)) != (ssize_t)sizeof(udev)) {
        perror("keybot: write(uinput_user_dev)");
        close(uinput_fd);
        uinput_fd = -1;
        return -1;
    }
#endif

    if (ioctl(uinput_fd, UI_DEV_CREATE) < 0) {
        perror("keybot: ioctl(UI_DEV_CREATE)");
        close(uinput_fd);
        uinput_fd = -1;
        return -1;
    }

    /* Give udev and the compositor time to attach the virtual keyboard */
    keybot_msleep(UINPUT_SETTLE_DELAY_MS);
    return 0;
}

int uinput_platform_type_codepoint(uint32_t codepoint, int press_delay_ms, int wait_delay_ms)
{
    uinput_key_t k;
    if (map_codepoint_to_key(codepoint, &k) != 0) {
        fprintf(stderr, "keybot: uinput backend does not support codepoint U+%04X\n",
                (unsigned int)codepoint);
        return 0;
    }

    if (k.shift) {
        if (emit_event(EV_KEY, KEY_LEFTSHIFT, 1) != 0) {
            return -1;
        }
    }
    if (emit_event(EV_KEY, (unsigned short)k.code, 1) != 0 ||
        emit_event(EV_SYN, SYN_REPORT, 0) != 0) {
        return -1;
    }

    keybot_msleep(press_delay_ms);

    if (emit_event(EV_KEY, (unsigned short)k.code, 0) != 0) {
        return -1;
    }
    if (k.shift) {
        if (emit_event(EV_KEY, KEY_LEFTSHIFT, 0) != 0) {
            return -1;
        }
    }
    if (emit_event(EV_SYN, SYN_REPORT, 0) != 0) {
        return -1;
    }

    keybot_msleep(wait_delay_ms);
    return 0;
}

void uinput_platform_cleanup(void)
{
    if (uinput_fd >= 0) {
        (void)ioctl(uinput_fd, UI_DEV_DESTROY);
        close(uinput_fd);
        uinput_fd = -1;
    }
}
