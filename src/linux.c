#include "linux_backends.h"
#include "platform.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum {
    BACKEND_NONE = 0,
    BACKEND_X11,
    BACKEND_UINPUT
} linux_backend_t;

static linux_backend_t active_backend = BACKEND_NONE;

int platform_init(void)
{
    const char *override = getenv("KEYBOT_BACKEND");

    if (override != NULL && override[0] != '\0') {
        if (strcmp(override, "uinput") == 0) {
            active_backend = BACKEND_UINPUT;
        } else if (strcmp(override, "x11") == 0) {
#ifdef KEYBOT_NO_X11
            fprintf(stderr, "keybot: built without X11 support (KEYBOT_NO_X11)\n");
            return -1;
#else
            active_backend = BACKEND_X11;
#endif
        } else {
            fprintf(stderr, "keybot: unknown KEYBOT_BACKEND '%s' (expected 'x11' or 'uinput')\n",
                    override);
            return -1;
        }
    } else {
#ifdef KEYBOT_NO_X11
        active_backend = BACKEND_UINPUT;
#else
        const char *wayland = getenv("WAYLAND_DISPLAY");
        const char *x11_disp = getenv("DISPLAY");
        if ((wayland != NULL && wayland[0] != '\0') ||
            (x11_disp == NULL || x11_disp[0] == '\0')) {
            active_backend = BACKEND_UINPUT;
        } else {
            active_backend = BACKEND_X11;
        }
#endif
    }

    if (active_backend == BACKEND_UINPUT) {
        return uinput_platform_init();
    }

#ifndef KEYBOT_NO_X11
    return x11_platform_init();
#else
    return -1;
#endif
}

int platform_type_codepoint(uint32_t codepoint, int press_delay_ms, int wait_delay_ms)
{
    if (active_backend == BACKEND_UINPUT) {
        return uinput_platform_type_codepoint(codepoint, press_delay_ms, wait_delay_ms);
    }

#ifndef KEYBOT_NO_X11
    if (active_backend == BACKEND_X11) {
        return x11_platform_type_codepoint(codepoint, press_delay_ms, wait_delay_ms);
    }
#endif

    return -1;
}

void platform_cleanup(void)
{
    if (active_backend == BACKEND_UINPUT) {
        uinput_platform_cleanup();
    }
#ifndef KEYBOT_NO_X11
    else if (active_backend == BACKEND_X11) {
        x11_platform_cleanup();
    }
#endif
    active_backend = BACKEND_NONE;
}
