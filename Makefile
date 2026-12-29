# Makefile for keybot - an automated keyboard input tool for X11 and macOS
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
    LIBS = -framework ApplicationServices -framework Carbon -framework CoreFoundation
else
    LIBS = -lX11
endif

SRCS = src/keybot.c src/shared.c src/quartz.c src/x11.c

.PHONY: all clean install uninstall

all: $(PROGNAME)

$(PROGNAME): $(SRCS)
	$(CC) $(ALL_CFLAGS) $(ALL_LDFLAGS) -o $(PROGNAME) src/$(PROGNAME).c $(LIBS)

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
