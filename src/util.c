#include "util.h"

#include <errno.h>
#include <time.h>

void keybot_msleep(int milliseconds)
{
    struct timespec req;
    struct timespec rem;

    if (milliseconds <= 0) {
        return;
    }

    req.tv_sec = milliseconds / 1000;
    req.tv_nsec = (long)(milliseconds % 1000) * 1000000L;

    while (nanosleep(&req, &rem) == -1) {
        if (errno != EINTR) {
            break;
        }
        req = rem;
    }
}

void keybot_secure_zero(void *ptr, size_t len)
{
    volatile unsigned char *p = (volatile unsigned char *)ptr;

    if (ptr == NULL) {
        return;
    }

    while (len-- > 0) {
        *p++ = 0;
    }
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
