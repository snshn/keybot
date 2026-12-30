#ifndef KEYBOT_PLATFORM_H
#define KEYBOT_PLATFORM_H

#include <stdint.h>

int platform_init(void);
int platform_type_codepoint(uint32_t codepoint, int press_delay_ms, int wait_delay_ms);
void platform_cleanup(void);

#endif /* KEYBOT_PLATFORM_H */
