#include "platform.h"
#include "util.h"

#include <ApplicationServices/ApplicationServices.h>
#include <Carbon/Carbon.h>
#include <CoreFoundation/CoreFoundation.h>
#include <stdbool.h>

static void sim_key_press_or_release(UniChar ch, bool press)
{
    CGEventRef event;

    if (ch == '\n') {
        event = CGEventCreateKeyboardEvent(NULL, (CGKeyCode)kVK_Return, press);
    } else {
        event = CGEventCreateKeyboardEvent(NULL, 0, press);
        CGEventKeyboardSetUnicodeString(event, 1, &ch);
    }

    CGEventPost(kCGHIDEventTap, event);
    CFRelease(event);
}

int platform_init(void)
{
    return 0;
}

int platform_type_codepoint(uint32_t codepoint, int press_delay_ms, int wait_delay_ms)
{
    UniChar ch = (UniChar)codepoint;

    sim_key_press_or_release(ch, true);
    keybot_msleep(press_delay_ms);

    sim_key_press_or_release(ch, false);
    keybot_msleep(wait_delay_ms);

    return 0;
}

void platform_cleanup(void)
{
}
