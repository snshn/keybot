#ifndef KEYBOT_LINUX_BACKENDS_H
#define KEYBOT_LINUX_BACKENDS_H

#include <stdint.h>

#ifndef KEYBOT_NO_X11
int x11_platform_init(void);
int x11_platform_type_codepoint(uint32_t codepoint, int press_delay_ms, int wait_delay_ms);
void x11_platform_cleanup(void);
#endif

int uinput_platform_init(void);
int uinput_platform_type_codepoint(uint32_t codepoint, int press_delay_ms, int wait_delay_ms);
void uinput_platform_cleanup(void);

#endif /* KEYBOT_LINUX_BACKENDS_H */
