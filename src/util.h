#ifndef KEYBOT_UTIL_H
#define KEYBOT_UTIL_H

#include <stddef.h>

void keybot_msleep(int milliseconds);
void keybot_secure_zero(void *ptr, size_t len);

#endif /* KEYBOT_UTIL_H */
