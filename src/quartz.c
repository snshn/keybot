#include "platform.h"
#include "util.h"

#include <ApplicationServices/ApplicationServices.h>
#include <Carbon/Carbon.h>
#include <CoreFoundation/CoreFoundation.h>
#include <stdbool.h>
#include <stdio.h>

static CGEventSourceRef event_source = NULL;

static bool map_special_keycode(uint32_t codepoint, CGKeyCode *out_keycode)
{
    switch (codepoint) {
        case '\n':
        case '\r':
            *out_keycode = (CGKeyCode)kVK_Return;
            return true;
        case '\t':
            *out_keycode = (CGKeyCode)kVK_Tab;
            return true;
        case '\b':
            *out_keycode = (CGKeyCode)kVK_Delete;
            return true;
        case 0x1BU:
            *out_keycode = (CGKeyCode)kVK_Escape;
            return true;
        case 0x7FU:
            *out_keycode = (CGKeyCode)kVK_ForwardDelete;
            return true;
        default:
            return false;
    }
}

static int send_key_event(uint32_t codepoint, bool key_down)
{
    CGEventRef event = NULL;
    CGKeyCode special_key = 0;

    if (map_special_keycode(codepoint, &special_key)) {
        event = CGEventCreateKeyboardEvent(event_source, special_key, key_down);
    } else {
        uint16_t units[2];
        size_t unit_count = keybot_codepoint_to_utf16(codepoint, units);
        if (unit_count == 0) {
            return 0;
        }

        event = CGEventCreateKeyboardEvent(event_source, 0, key_down);
        if (event != NULL) {
            UniChar chars[2];
            chars[0] = (UniChar)units[0];
            chars[1] = (unit_count > 1) ? (UniChar)units[1] : 0;
            CGEventKeyboardSetUnicodeString(event, (UniCharCount)unit_count, chars);
        }
    }

    if (event == NULL) {
        fprintf(stderr, "keybot: failed to create CGEvent\n");
        return -1;
    }

    /* Prevent physically held modifier keys from altering injected input */
    CGEventSetFlags(event, 0);
    CGEventPost(kCGHIDEventTap, event);
    CFRelease(event);
    return 0;
}

int platform_init(void)
{
    if (!AXIsProcessTrusted()) {
        fprintf(stderr,
                "keybot: Accessibility permission is required on macOS.\n"
                "Grant permission in System Settings -> Privacy & Security -> Accessibility.\n");
        return -1;
    }

    event_source = CGEventSourceCreate(kCGEventSourceStatePrivate);
    if (event_source == NULL) {
        fprintf(stderr, "keybot: failed to create CGEventSource\n");
        return -1;
    }

    return 0;
}

int platform_type_codepoint(uint32_t codepoint, int press_delay_ms, int wait_delay_ms)
{
    if (send_key_event(codepoint, true) != 0) {
        return -1;
    }
    keybot_msleep(press_delay_ms);

    if (send_key_event(codepoint, false) != 0) {
        return -1;
    }
    keybot_msleep(wait_delay_ms);

    return 0;
}

void platform_cleanup(void)
{
    if (event_source != NULL) {
        CFRelease(event_source);
        event_source = NULL;
    }
}
