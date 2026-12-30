#include "util.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <errno.h>
#include <time.h>
#endif

void keybot_msleep(int milliseconds)
{
    if (milliseconds <= 0) {
        return;
    }

#ifdef _WIN32
    Sleep((DWORD)milliseconds);
#else
    struct timespec req;
    struct timespec rem;

    req.tv_sec = milliseconds / 1000;
    req.tv_nsec = (long)(milliseconds % 1000) * 1000000L;

    while (nanosleep(&req, &rem) == -1) {
        if (errno != EINTR) {
            break;
        }
        req = rem;
    }
#endif
}

void keybot_secure_zero(void *ptr, size_t len)
{
    if (ptr == NULL || len == 0) {
        return;
    }

#ifdef _WIN32
    SecureZeroMemory(ptr, len);
#else
    volatile unsigned char *p = (volatile unsigned char *)ptr;
    while (len-- > 0) {
        *p++ = 0;
    }
#endif
}

size_t keybot_codepoint_to_utf16(uint32_t codepoint, uint16_t out[2])
{
    if (codepoint > 0x10FFFFU || (codepoint >= 0xD800U && codepoint <= 0xDFFFU)) {
        return 0;
    }

    if (codepoint <= 0xFFFFU) {
        out[0] = (uint16_t)codepoint;
        return 1;
    }

    uint32_t v = codepoint - 0x10000U;
    out[0] = (uint16_t)(0xD800U + (v >> 10));
    out[1] = (uint16_t)(0xDC00U + (v & 0x3FFU));
    return 2;
}

void keybot_utf8_init(keybot_utf8_decoder_t *dec)
{
    dec->codepoint = 0;
    dec->min_codepoint = 0;
    dec->remaining = 0;
}

int keybot_utf8_feed(keybot_utf8_decoder_t *dec, unsigned char byte, uint32_t *out_codepoint)
{
    if (dec->remaining == 0) {
        if (byte <= 0x7FU) {
            *out_codepoint = (uint32_t)byte;
            return KEYBOT_UTF8_OK;
        }
        if (byte >= 0xC2U && byte <= 0xDFU) {
            dec->codepoint = (uint32_t)(byte & 0x1FU);
            dec->min_codepoint = 0x80U;
            dec->remaining = 1;
            return KEYBOT_UTF8_MORE;
        }
        if (byte >= 0xE0U && byte <= 0xEFU) {
            dec->codepoint = (uint32_t)(byte & 0x0FU);
            dec->min_codepoint = 0x800U;
            dec->remaining = 2;
            return KEYBOT_UTF8_MORE;
        }
        if (byte >= 0xF0U && byte <= 0xF4U) {
            dec->codepoint = (uint32_t)(byte & 0x07U);
            dec->min_codepoint = 0x10000U;
            dec->remaining = 3;
            return KEYBOT_UTF8_MORE;
        }
        return KEYBOT_UTF8_INVALID;
    }

    if ((byte & 0xC0U) != 0x80U) {
        keybot_utf8_init(dec);
        return KEYBOT_UTF8_TRUNCATED;
    }

    dec->codepoint = (dec->codepoint << 6) | (uint32_t)(byte & 0x3FU);
    dec->remaining--;

    if (dec->remaining > 0) {
        return KEYBOT_UTF8_MORE;
    }

    uint32_t cp = dec->codepoint;
    uint32_t min_cp = dec->min_codepoint;
    keybot_utf8_init(dec);

    if (cp < min_cp || cp > 0x10FFFFU || (cp >= 0xD800U && cp <= 0xDFFFU)) {
        return KEYBOT_UTF8_INVALID;
    }

    *out_codepoint = cp;
    return KEYBOT_UTF8_OK;
}

int keybot_utf8_flush(keybot_utf8_decoder_t *dec)
{
    if (dec->remaining != 0) {
        keybot_utf8_init(dec);
        return KEYBOT_UTF8_INVALID;
    }
    return 0;
}
