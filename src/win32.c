#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "platform.h"
#include "util.h"

#include <stdio.h>
#include <string.h>

static int map_special_vk(uint32_t codepoint, WORD *out_vk)
{
    switch (codepoint) {
        case '\n':
        case '\r':
            *out_vk = VK_RETURN;
            return 1;
        case '\t':
            *out_vk = VK_TAB;
            return 1;
        case '\b':
            *out_vk = VK_BACK;
            return 1;
        case 0x1BU:
            *out_vk = VK_ESCAPE;
            return 1;
        case 0x7FU:
            *out_vk = VK_DELETE;
            return 1;
        default:
            return 0;
    }
}

static int send_inputs(INPUT *inputs, UINT count)
{
    UINT sent = SendInput(count, inputs, (int)sizeof(INPUT));
    if (sent != count) {
        DWORD err = GetLastError();
        if (err == ERROR_ACCESS_DENIED || sent == 0) {
            fprintf(stderr,
                    "keybot: SendInput failed (error %lu). Input may be blocked by UIPI "
                    "if the target window runs with elevated privileges.\n",
                    (unsigned long)err);
        } else {
            fprintf(stderr, "keybot: SendInput sent %u of %u events (error %lu)\n",
                    sent, count, (unsigned long)err);
        }
        return -1;
    }
    return 0;
}

int platform_init(void)
{
    return 0;
}

int platform_type_codepoint(uint32_t codepoint, int press_delay_ms, int wait_delay_ms)
{
    WORD vk = 0;

    if (map_special_vk(codepoint, &vk)) {
        INPUT in;
        memset(&in, 0, sizeof(in));
        in.type = INPUT_KEYBOARD;
        in.ki.wVk = vk;
        in.ki.dwFlags = 0;

        if (send_inputs(&in, 1) != 0) {
            return -1;
        }
        keybot_msleep(press_delay_ms);

        in.ki.dwFlags = KEYEVENTF_KEYUP;
        if (send_inputs(&in, 1) != 0) {
            return -1;
        }
        keybot_msleep(wait_delay_ms);
        return 0;
    }

    uint16_t units[2];
    size_t unit_count = keybot_codepoint_to_utf16(codepoint, units);
    if (unit_count == 0) {
        return 0;
    }

    INPUT down_inputs[2];
    INPUT up_inputs[2];
    memset(down_inputs, 0, sizeof(down_inputs));
    memset(up_inputs, 0, sizeof(up_inputs));

    for (size_t i = 0; i < unit_count; i++) {
        down_inputs[i].type = INPUT_KEYBOARD;
        down_inputs[i].ki.wScan = (WORD)units[i];
        down_inputs[i].ki.dwFlags = KEYEVENTF_UNICODE;

        up_inputs[i].type = INPUT_KEYBOARD;
        up_inputs[i].ki.wScan = (WORD)units[i];
        up_inputs[i].ki.dwFlags = KEYEVENTF_UNICODE | KEYEVENTF_KEYUP;
    }

    if (send_inputs(down_inputs, (UINT)unit_count) != 0) {
        return -1;
    }
    keybot_msleep(press_delay_ms);

    if (send_inputs(up_inputs, (UINT)unit_count) != 0) {
        return -1;
    }
    keybot_msleep(wait_delay_ms);
    return 0;
}

void platform_cleanup(void)
{
}
