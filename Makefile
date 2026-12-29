# Makefile for keybot - an automated keyboard input tool
# See LICENSE file for copyright and license details

PROGNAME = keybot
PREFIX  ?= /usr/local

CC      ?= cc
WARN_FLAGS = -std=c99 -pedantic -Wall -Wextra -Wfatal-errors -pedantic-errors
OPT_FLAGS  = -O3
DEFS       = -D_POSIX_C_SOURCE=200809L

ALL_CFLAGS  = $(WARN_FLAGS) $(OPT_FLAGS) $(DEFS) $(CFLAGS)
ALL_LDFLAGS = $(LDFLAGS)

UNAME_S := $(shell uname -s)

ifeq ($(UNAME_S),Darwin)
    PLATFORM_SRC = src/quartz.c
    LIBS = -framework ApplicationServices -framework Carbon -framework CoreFoundation
else
    PLATFORM_SRC = src/x11.c
    LIBS = -lX11 -lXtst
endif

SRCS = src/keybot.c src/util.c $(PLATFORM_SRC)
HDRS = src/platform.h src/util.h

.PHONY: all clean install uninstall

all: $(PROGNAME)

$(PROGNAME): $(SRCS) $(HDRS)
	$(CC) $(ALL_CFLAGS) $(ALL_LDFLAGS) -o $(PROGNAME) $(SRCS) $(LIBS)

clean:
	@rm -f $(PROGNAME)

install: all
	@echo installing executable file to $(DESTDIR)$(PREFIX)/bin
	@mkdir -p $(DESTDIR)$(PREFIX)/bin
	@cp -f $(PROGNAME) $(DESTDIR)$(PREFIX)/bin/$(PROGNAME)
	@chmod 755 $(DESTDIR)$(PREFIX)/bin/$(PROGNAME)

uninstall:
	@echo removing executable file from $(DESTDIR)$(PREFIX)/bin
	@rm -f $(DESTDIR)$(PREFIX)/bin/$(PROGNAME)
