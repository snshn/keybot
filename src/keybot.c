#include "platform.h"
#include "util.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define DEFAULT_KEY_PRESS_DELAY 3
#define DEFAULT_KEY_PRESS_WAIT  10

static int type_buffer(const unsigned char *buf, size_t len, int press_delay, int wait_delay)
{
    for (size_t i = 0; i < len; i++) {
        if (platform_type_codepoint((uint32_t)buf[i], press_delay, wait_delay) != 0) {
            return -1;
        }
    }
    return 0;
}

static int process_stdin(int press_delay, int wait_delay)
{
    unsigned char buf[256];

    for (;;) {
        ssize_t n = read(STDIN_FILENO, buf, sizeof(buf));
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            perror("keybot: read");
            keybot_secure_zero(buf, sizeof(buf));
            return -1;
        }
        if (n == 0) {
            break;
        }
        if (type_buffer(buf, (size_t)n, press_delay, wait_delay) != 0) {
            keybot_secure_zero(buf, sizeof(buf));
            return -1;
        }
    }

    keybot_secure_zero(buf, sizeof(buf));
    return 0;
}

static char *copy_and_wipe_args(int argc, char **argv, size_t *out_len)
{
    size_t total = 0;
    for (int i = 1; i < argc; i++) {
        total += strlen(argv[i]);
    }

    *out_len = total;
    if (total == 0) {
        return NULL;
    }

    char *copy = (char *)malloc(total);
    if (copy == NULL) {
        fprintf(stderr, "keybot: out of memory\n");
        return NULL;
    }

    size_t offset = 0;
    for (int i = 1; i < argc; i++) {
        size_t len = strlen(argv[i]);
        memcpy(copy + offset, argv[i], len);
        keybot_secure_zero(argv[i], len);
        offset += len;
    }

    return copy;
}

int main(int argc, char **argv)
{
    int has_stdin = !isatty(fileno(stdin));

    if (!has_stdin && argc < 2) {
        fprintf(stderr, "\n  Usage: %s \"string to type\"\n"
                "         cat ~/.ssh/id_rsa.pub | %s\n"
                "         %s \"string to type\" < ~/.ssh/id_rsa.pub\n\n",
                argv[0], argv[0], argv[0]);
        return EXIT_FAILURE;
    }

    size_t arg_len = 0;
    char *arg_buf = NULL;
    if (argc > 1) {
        arg_buf = copy_and_wipe_args(argc, argv, &arg_len);
        if (arg_len > 0 && arg_buf == NULL) {
            return EXIT_FAILURE;
        }
    }

    if (platform_init() != 0) {
        if (arg_buf != NULL) {
            keybot_secure_zero(arg_buf, arg_len);
            free(arg_buf);
        }
        return EXIT_FAILURE;
    }

    int rc = 0;
    if (has_stdin) {
        rc = process_stdin(DEFAULT_KEY_PRESS_DELAY, DEFAULT_KEY_PRESS_WAIT);
    }

    if (rc == 0 && arg_buf != NULL && arg_len > 0) {
        rc = type_buffer((const unsigned char *)arg_buf, arg_len,
                         DEFAULT_KEY_PRESS_DELAY, DEFAULT_KEY_PRESS_WAIT);
    }

    if (arg_buf != NULL) {
        keybot_secure_zero(arg_buf, arg_len);
        free(arg_buf);
    }

    platform_cleanup();
    return rc == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
