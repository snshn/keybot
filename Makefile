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

ALL_CFLAGS  = $(WARN_FLAGS) $(OPT_FLAGS) $(DEFS) $(CFLAGS)
ALL_LDFLAGS = $(LDFLAGS)

SRCS = src/keybot.c src/util.c $(PLATFORM_SRCS)
HDRS = src/platform.h src/util.h $(PLATFORM_HDRS)

.PHONY: all clean install uninstall

all: $(PROGNAME)

$(PROGNAME): $(SRCS) $(HDRS)
	$(CC) $(ALL_CFLAGS) $(ALL_LDFLAGS) -o $(PROGNAME) $(SRCS) $(LIBS)

clean:
	@rm -f $(PROGNAME) keybot keybot.exe

install: all
	@echo installing executable file to $(DESTDIR)$(PREFIX)/bin
	@mkdir -p $(DESTDIR)$(PREFIX)/bin
	@cp -f $(PROGNAME) $(DESTDIR)$(PREFIX)/bin/$(PROGNAME)
	@chmod 755 $(DESTDIR)$(PREFIX)/bin/$(PROGNAME)

uninstall:
	@echo removing executable file from $(DESTDIR)$(PREFIX)/bin
	@rm -f $(DESTDIR)$(PREFIX)/bin/$(PROGNAME)
