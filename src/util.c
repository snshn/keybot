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
