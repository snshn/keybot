# Makefile for keybot - an automated keyboard input tool
# See LICENSE file for copyright and license details

PREFIX  ?= /usr/local
BACKEND ?= auto

CC      ?= cc
WARN_FLAGS = -std=c99 -pedantic -Wall -Wextra -Wfatal-errors -pedantic-errors
OPT_FLAGS  = -O3
DEFS       =

ifeq ($(OS),Windows_NT)
    EXEEXT = .exe
    PLATFORM_SRCS = src/win32.c
    PLATFORM_HDRS =
    LIBS = -luser32 -lshell32
else
    UNAME_S := $(shell uname -s)
    EXEEXT =
    DEFS += -D_POSIX_C_SOURCE=200809L

    ifeq ($(UNAME_S),Darwin)
        PLATFORM_SRCS = src/quartz.c
        PLATFORM_HDRS =
        LIBS = -framework ApplicationServices -framework Carbon -framework CoreFoundation
    else ifeq ($(UNAME_S),Linux)
        PLATFORM_HDRS = src/linux_backends.h
        ifeq ($(BACKEND),uinput)
            DEFS += -DKEYBOT_NO_X11
            PLATFORM_SRCS = src/linux.c src/uinput.c
            LIBS =
        else
            PLATFORM_SRCS = src/linux.c src/x11.c src/uinput.c
            LIBS = -lX11 -lXtst
        endif
    else ifneq (,$(findstring MINGW,$(UNAME_S))$(findstring MSYS,$(UNAME_S))$(findstring CYGWIN,$(UNAME_S)))
        EXEEXT = .exe
        DEFS :=
        PLATFORM_SRCS = src/win32.c
        PLATFORM_HDRS =
        LIBS = -luser32 -lshell32
    else
        PLATFORM_SRCS = src/x11.c
        PLATFORM_HDRS = src/linux_backends.h
        DEFS += -DKEYBOT_X11_STANDALONE
        LIBS = -lX11 -lXtst
    endif
endif

PROGNAME = keybot$(EXEEXT)
TESTBIN  = tests/test_keybot$(EXEEXT)

ALL_CFLAGS  = $(WARN_FLAGS) $(OPT_FLAGS) $(DEFS) $(CFLAGS)
ALL_LDFLAGS = $(LDFLAGS)

SRCS = src/keybot.c src/util.c $(PLATFORM_SRCS)
HDRS = src/platform.h src/util.h $(PLATFORM_HDRS)

.PHONY: all clean install uninstall test

all: $(PROGNAME)

$(PROGNAME): $(SRCS) $(HDRS)
	$(CC) $(ALL_CFLAGS) $(ALL_LDFLAGS) -o $(PROGNAME) $(SRCS) $(LIBS)

$(TESTBIN): tests/test_keybot.c src/util.c src/util.h
	$(CC) $(ALL_CFLAGS) $(ALL_LDFLAGS) -o $(TESTBIN) tests/test_keybot.c src/util.c

test: $(PROGNAME) $(TESTBIN)
	./$(TESTBIN)
	./$(PROGNAME) --version >/dev/null
	./$(PROGNAME) --help >/dev/null
	test "$$(printf 'hi\r\n\360\237\230\200\n' | ./$(PROGNAME) --dry-run -n | tr -d '\r')" = "$$(printf "U+0068 'h'\nU+0069 'i'\nU+000A <Enter>\nU+1F600")"
	test "$$(./$(PROGNAME) --dry-run -- -a b < /dev/null | tr -d '\r')" = "$$(printf "U+002D '-'\nU+0061 'a'\nU+0020 ' '\nU+0062 'b'")"
	! ./$(PROGNAME) --unknown-flag 2>/dev/null

clean:
	@rm -f $(PROGNAME) keybot keybot.exe $(TESTBIN) tests/test_keybot tests/test_keybot.exe

install: all
	@echo installing executable file to $(DESTDIR)$(PREFIX)/bin
	@mkdir -p $(DESTDIR)$(PREFIX)/bin
	@cp -f $(PROGNAME) $(DESTDIR)$(PREFIX)/bin/$(PROGNAME)
	@chmod 755 $(DESTDIR)$(PREFIX)/bin/$(PROGNAME)

uninstall:
	@echo removing executable file from $(DESTDIR)$(PREFIX)/bin
	@rm -f $(DESTDIR)$(PREFIX)/bin/$(PROGNAME)
