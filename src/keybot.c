#include "platform.h"
#include "util.h"

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <fcntl.h>
#include <io.h>
#include <wchar.h>
#else
#include <unistd.h>
#endif

#define KEYBOT_VERSION          "1.0.0"
#define DEFAULT_INITIAL_DELAY   0
#define DEFAULT_KEY_PRESS_DELAY 3
#define DEFAULT_KEY_PRESS_WAIT  10

typedef struct {
    int initial_delay_ms;
    int press_delay_ms;
    int wait_delay_ms;
    int no_newline;
    int dry_run;
    int show_help;
    int show_version;
} keybot_opts_t;

typedef struct {
    keybot_opts_t opts;
    keybot_utf8_decoder_t utf8;
    int strip_trailing_nl;
    int pending_cr;
    int pending_nl;
} keybot_typer_t;

static void print_usage(FILE *out, const char *prog)
{
    fprintf(out,
            "Usage: %s [OPTIONS] [--] [TEXT...]\n"
            "       echo \"secret\" | %s [OPTIONS]\n"
            "\n"
            "Automated keyboard text input utility.\n"
            "\n"
            "Options:\n"
            "  -d, --delay <ms>        Initial delay before typing (default: %d)\n"
            "  -p, --press-delay <ms>  Key hold duration in ms (default: %d)\n"
            "  -w, --wait <ms>         Delay between keystrokes in ms (default: %d)\n"
            "  -n, --no-newline        Strip a single trailing newline from stdin\n"
            "      --dry-run           Print decoded keys without typing\n"
            "  -h, --help              Show this help message and exit\n"
            "  -v, --version           Show version information and exit\n"
            "\n"
            "Multiple positional TEXT arguments are separated by a single space.\n",
            prog, prog,
            DEFAULT_INITIAL_DELAY, DEFAULT_KEY_PRESS_DELAY, DEFAULT_KEY_PRESS_WAIT);
}

static int parse_nonneg_int(const char *str, const char *opt_name, int *out_val)
{
    if (str == NULL || str[0] == '\0') {
        fprintf(stderr, "keybot: option %s requires a value\n", opt_name);
        return -1;
    }

    char *end = NULL;
    errno = 0;
    long val = strtol(str, &end, 10);
    if (errno != 0 || end == str || *end != '\0' || val < 0 || val > INT_MAX) {
        fprintf(stderr, "keybot: invalid value '%s' for %s (expected non-negative integer)\n",
                str, opt_name);
        return -1;
    }

    *out_val = (int)val;
    return 0;
}

static int parse_options(int argc, char **argv, keybot_opts_t *opts, int *first_pos_arg)
{
    opts->initial_delay_ms = DEFAULT_INITIAL_DELAY;
    opts->press_delay_ms = DEFAULT_KEY_PRESS_DELAY;
    opts->wait_delay_ms = DEFAULT_KEY_PRESS_WAIT;
    opts->no_newline = 0;
    opts->dry_run = 0;
    opts->show_help = 0;
    opts->show_version = 0;

    int i = 1;
    while (i < argc) {
        const char *arg = argv[i];

        if (strcmp(arg, "--") == 0) {
            i++;
            break;
        }
        if (arg[0] != '-' || arg[1] == '\0') {
            break;
        }

        if (strcmp(arg, "-h") == 0 || strcmp(arg, "--help") == 0) {
            opts->show_help = 1;
            i++;
        } else if (strcmp(arg, "-v") == 0 || strcmp(arg, "--version") == 0) {
            opts->show_version = 1;
            i++;
        } else if (strcmp(arg, "-n") == 0 || strcmp(arg, "--no-newline") == 0) {
            opts->no_newline = 1;
            i++;
        } else if (strcmp(arg, "--dry-run") == 0) {
            opts->dry_run = 1;
            i++;
        } else if (strcmp(arg, "-d") == 0 || strcmp(arg, "--delay") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "keybot: option %s requires an argument\n", arg);
                return -1;
            }
            if (parse_nonneg_int(argv[i + 1], arg, &opts->initial_delay_ms) != 0) {
                return -1;
            }
            i += 2;
        } else if (strncmp(arg, "--delay=", 8) == 0) {
            if (parse_nonneg_int(arg + 8, "--delay", &opts->initial_delay_ms) != 0) {
                return -1;
            }
            i++;
        } else if (strncmp(arg, "-d", 2) == 0 && arg[2] != '\0') {
            if (parse_nonneg_int(arg + 2, "-d", &opts->initial_delay_ms) != 0) {
                return -1;
            }
            i++;
        } else if (strcmp(arg, "-p") == 0 || strcmp(arg, "--press-delay") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "keybot: option %s requires an argument\n", arg);
                return -1;
            }
            if (parse_nonneg_int(argv[i + 1], arg, &opts->press_delay_ms) != 0) {
                return -1;
            }
            i += 2;
        } else if (strncmp(arg, "--press-delay=", 14) == 0) {
            if (parse_nonneg_int(arg + 14, "--press-delay", &opts->press_delay_ms) != 0) {
                return -1;
            }
            i++;
        } else if (strncmp(arg, "-p", 2) == 0 && arg[2] != '\0') {
            if (parse_nonneg_int(arg + 2, "-p", &opts->press_delay_ms) != 0) {
                return -1;
            }
            i++;
        } else if (strcmp(arg, "-w") == 0 || strcmp(arg, "--wait") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "keybot: option %s requires an argument\n", arg);
                return -1;
            }
            if (parse_nonneg_int(argv[i + 1], arg, &opts->wait_delay_ms) != 0) {
                return -1;
            }
            i += 2;
        } else if (strncmp(arg, "--wait=", 7) == 0) {
            if (parse_nonneg_int(arg + 7, "--wait", &opts->wait_delay_ms) != 0) {
                return -1;
            }
            i++;
        } else if (strncmp(arg, "-w", 2) == 0 && arg[2] != '\0') {
            if (parse_nonneg_int(arg + 2, "-w", &opts->wait_delay_ms) != 0) {
                return -1;
            }
            i++;
        } else {
            fprintf(stderr, "keybot: unknown option '%s' (use -- to pass text starting with '-')\n",
                    arg);
            return -1;
        }
    }

    *first_pos_arg = i;
    return 0;
}

static int emit_codepoint(const keybot_opts_t *opts, uint32_t cp)
{
    if (opts->dry_run) {
        if (cp >= 0x20U && cp <= 0x7EU) {
            printf("U+%04X '%c'\n", (unsigned int)cp, (char)cp);
        } else if (cp == '\n') {
            printf("U+000A <Enter>\n");
        } else if (cp == '\t') {
            printf("U+0009 <Tab>\n");
        } else if (cp == '\b') {
            printf("U+0008 <BackSpace>\n");
        } else if (cp == 0x1BU) {
            printf("U+001B <Escape>\n");
        } else if (cp == 0x7FU) {
            printf("U+007F <Delete>\n");
        } else {
            printf("U+%04X\n", (unsigned int)cp);
        }
        return 0;
    }

    return platform_type_codepoint(cp, opts->press_delay_ms, opts->wait_delay_ms);
}

static void typer_init(keybot_typer_t *t, const keybot_opts_t *opts, int strip_trailing_nl)
{
    t->opts = *opts;
    keybot_utf8_init(&t->utf8);
    t->strip_trailing_nl = strip_trailing_nl;
    t->pending_cr = 0;
    t->pending_nl = 0;
}

static int typer_handle_newline(keybot_typer_t *t)
{
    if (t->strip_trailing_nl) {
        if (t->pending_nl) {
            if (emit_codepoint(&t->opts, '\n') != 0) {
                return -1;
            }
        }
        t->pending_nl = 1;
        return 0;
    }
    return emit_codepoint(&t->opts, '\n');
}

static int typer_feed_codepoint(keybot_typer_t *t, uint32_t cp)
{
    if (t->pending_cr) {
        t->pending_cr = 0;
        if (cp == '\n') {
            return typer_handle_newline(t);
        }
        if (typer_handle_newline(t) != 0) {
            return -1;
        }
    }

    if (cp == '\r') {
        t->pending_cr = 1;
        return 0;
    }

    if (cp == '\n') {
        return typer_handle_newline(t);
    }

    if (t->pending_nl) {
        t->pending_nl = 0;
        if (emit_codepoint(&t->opts, '\n') != 0) {
            return -1;
        }
    }

    return emit_codepoint(&t->opts, cp);
}

static int typer_feed_bytes(keybot_typer_t *t, const unsigned char *buf, size_t len)
{
    for (size_t i = 0; i < len; i++) {
        unsigned char byte = buf[i];
        uint32_t cp = 0;

        for (;;) {
            int res = keybot_utf8_feed(&t->utf8, byte, &cp);
            if (res == KEYBOT_UTF8_OK) {
                if (typer_feed_codepoint(t, cp) != 0) {
                    return -1;
                }
                break;
            }
            if (res == KEYBOT_UTF8_MORE) {
                break;
            }
            fprintf(stderr, "keybot: skipping invalid UTF-8 byte sequence\n");
            if (res == KEYBOT_UTF8_TRUNCATED) {
                continue;
            }
            break;
        }
    }
    return 0;
}

static int typer_finish(keybot_typer_t *t)
{
    if (keybot_utf8_flush(&t->utf8) != 0) {
        fprintf(stderr, "keybot: skipping truncated UTF-8 sequence at end of input\n");
    }

    if (t->pending_cr) {
        t->pending_cr = 0;
        if (typer_handle_newline(t) != 0) {
            return -1;
        }
    }

    if (t->pending_nl && !t->strip_trailing_nl) {
        t->pending_nl = 0;
        if (emit_codepoint(&t->opts, '\n') != 0) {
            return -1;
        }
    }
    t->pending_nl = 0;
    return 0;
}

static int stdin_is_tty(void)
{
#ifdef _WIN32
    return _isatty(_fileno(stdin));
#else
    return isatty(STDIN_FILENO);
#endif
}

static int process_stdin(const keybot_opts_t *opts)
{
    keybot_typer_t typer;
    unsigned char buf[256];

#ifdef _WIN32
    (void)_setmode(_fileno(stdin), _O_BINARY);
#endif

    typer_init(&typer, opts, opts->no_newline);

    for (;;) {
#ifdef _WIN32
        int n = _read(_fileno(stdin), buf, (unsigned int)sizeof(buf));
#else
        ssize_t n = read(STDIN_FILENO, buf, sizeof(buf));
#endif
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
        if (typer_feed_bytes(&typer, buf, (size_t)n) != 0) {
            keybot_secure_zero(buf, sizeof(buf));
            return -1;
        }
    }

    keybot_secure_zero(buf, sizeof(buf));
    return typer_finish(&typer);
}

static char *copy_and_wipe_args(int argc, char **argv, int first_arg, size_t *out_len)
{
    size_t total = 0;
    int count = argc - first_arg;

    if (count <= 0) {
        *out_len = 0;
        return NULL;
    }

    for (int i = first_arg; i < argc; i++) {
        total += strlen(argv[i]);
    }
    total += (size_t)(count - 1);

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
    for (int i = first_arg; i < argc; i++) {
        if (i > first_arg) {
            copy[offset++] = ' ';
        }
        size_t len = strlen(argv[i]);
        memcpy(copy + offset, argv[i], len);
        keybot_secure_zero(argv[i], len);
        offset += len;
    }

    return copy;
}

#ifdef _WIN32
static char **get_utf8_argv(int *out_argc)
{
    int wargc = 0;
    LPWSTR *wargv = CommandLineToArgvW(GetCommandLineW(), &wargc);
    if (wargv == NULL || wargc <= 0) {
        return NULL;
    }

    char **uargv = (char **)calloc((size_t)wargc, sizeof(char *));
    if (uargv == NULL) {
        LocalFree(wargv);
        return NULL;
    }

    for (int i = 0; i < wargc; i++) {
        int needed = WideCharToMultiByte(CP_UTF8, 0, wargv[i], -1, NULL, 0, NULL, NULL);
        if (needed <= 0) {
            for (int j = 0; j < i; j++) {
                keybot_secure_zero(uargv[j], strlen(uargv[j]));
                free(uargv[j]);
            }
            free(uargv);
            LocalFree(wargv);
            return NULL;
        }
        uargv[i] = (char *)malloc((size_t)needed);
        if (uargv[i] == NULL) {
            for (int j = 0; j < i; j++) {
                keybot_secure_zero(uargv[j], strlen(uargv[j]));
                free(uargv[j]);
            }
            free(uargv);
            LocalFree(wargv);
            return NULL;
        }
        WideCharToMultiByte(CP_UTF8, 0, wargv[i], -1, uargv[i], needed, NULL, NULL);
        keybot_secure_zero(wargv[i], wcslen(wargv[i]) * sizeof(WCHAR));
    }

    LocalFree(wargv);
    *out_argc = wargc;
    return uargv;
}

static void free_utf8_argv(int argc, char **uargv)
{
    if (uargv == NULL) {
        return;
    }
    for (int i = 0; i < argc; i++) {
        if (uargv[i] != NULL) {
            keybot_secure_zero(uargv[i], strlen(uargv[i]));
            free(uargv[i]);
        }
    }
    free(uargv);
}
#endif

static int run_keybot(int argc, char **argv)
{
    keybot_opts_t opts;
    int first_pos_arg = 1;

    if (parse_options(argc, argv, &opts, &first_pos_arg) != 0) {
        return EXIT_FAILURE;
    }

    if (opts.show_help) {
        print_usage(stdout, argv[0]);
        return EXIT_SUCCESS;
    }

    if (opts.show_version) {
        printf("keybot %s\n", KEYBOT_VERSION);
        return EXIT_SUCCESS;
    }

    int has_stdin = !stdin_is_tty();
    int has_args = (first_pos_arg < argc);

    if (!has_stdin && !has_args) {
        print_usage(stderr, argv[0]);
        return EXIT_FAILURE;
    }

    size_t arg_len = 0;
    char *arg_buf = NULL;
    if (has_args) {
        arg_buf = copy_and_wipe_args(argc, argv, first_pos_arg, &arg_len);
        if (arg_len > 0 && arg_buf == NULL) {
            return EXIT_FAILURE;
        }
    }

    if (!opts.dry_run) {
        if (platform_init() != 0) {
            if (arg_buf != NULL) {
                keybot_secure_zero(arg_buf, arg_len);
                free(arg_buf);
            }
            return EXIT_FAILURE;
        }

        if (opts.initial_delay_ms > 0) {
            keybot_msleep(opts.initial_delay_ms);
        }
    }

    int rc = 0;
    if (has_stdin) {
        rc = process_stdin(&opts);
    }

    if (rc == 0 && arg_buf != NULL && arg_len > 0) {
        keybot_typer_t typer;
        typer_init(&typer, &opts, 0);
        rc = typer_feed_bytes(&typer, (const unsigned char *)arg_buf, arg_len);
        if (rc == 0) {
            rc = typer_finish(&typer);
        }
    }

    if (arg_buf != NULL) {
        keybot_secure_zero(arg_buf, arg_len);
        free(arg_buf);
    }

    if (!opts.dry_run) {
        platform_cleanup();
    }

    return rc == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}

int main(int argc, char **argv)
{
#ifdef _WIN32
    int uargc = 0;
    char **uargv = get_utf8_argv(&uargc);
    if (uargv != NULL) {
        for (int i = 1; i < argc; i++) {
            keybot_secure_zero(argv[i], strlen(argv[i]));
        }
        int exit_code = run_keybot(uargc, uargv);
        free_utf8_argv(uargc, uargv);
        return exit_code;
    }
#endif
    return run_keybot(argc, argv);
}
