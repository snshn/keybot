#ifndef KEYBOT_UTIL_H
#define KEYBOT_UTIL_H

#include <stddef.h>
#include <stdint.h>

void keybot_msleep(int milliseconds);
void keybot_secure_zero(void *ptr, size_t len);
size_t keybot_codepoint_to_utf16(uint32_t codepoint, uint16_t out[2]);

#endif /* KEYBOT_UTIL_H */
