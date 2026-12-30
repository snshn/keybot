#ifndef KEYBOT_UTIL_H
#define KEYBOT_UTIL_H

#include <stddef.h>
#include <stdint.h>

#define KEYBOT_UTF8_MORE       0
#define KEYBOT_UTF8_OK         1
#define KEYBOT_UTF8_INVALID   -1
#define KEYBOT_UTF8_TRUNCATED -2

typedef struct {
    uint32_t codepoint;
    uint32_t min_codepoint;
    unsigned int remaining;
} keybot_utf8_decoder_t;

void keybot_msleep(int milliseconds);
void keybot_secure_zero(void *ptr, size_t len);
size_t keybot_codepoint_to_utf16(uint32_t codepoint, uint16_t out[2]);

void keybot_utf8_init(keybot_utf8_decoder_t *dec);
int keybot_utf8_feed(keybot_utf8_decoder_t *dec, unsigned char byte, uint32_t *out_codepoint);
int keybot_utf8_flush(keybot_utf8_decoder_t *dec);

#endif /* KEYBOT_UTIL_H */
