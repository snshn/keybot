# keybot

[![CI](https://github.com/snshn/keybot/actions/workflows/ci.yml/badge.svg)](https://github.com/snshn/keybot/actions/workflows/ci.yml)

Automated keyboard text input utility for **macOS**, **GNU/Linux** (X11 & Wayland), and **Windows**.

Comes in handy:
- for GUI automation
- when you need to input keys, passwords, and other sensitive information into GUI applications

<sub>Note: Command-line arguments are briefly visible in the process list and shell history. Prefer piping sensitive values via `stdin` (e.g. `keybot -n < secret.txt`).</sub>

## Usage

```sh
keybot -d 5000 "john.doe@mywebsite.net"
```

or from `stdin`:

```sh
cat ~/.ssh/id_rsa.pub | keybot -d 5000 -n
```

### Options

| Flag | Description |
| --- | --- |
| `-d`, `--delay <ms>` | Initial delay before typing (default: `0`) |
| `-p`, `--press-delay <ms>` | Key hold duration in milliseconds (default: `3`) |
| `-w`, `--wait <ms>` | Delay between keystrokes in milliseconds (default: `10`) |
| `-n`, `--no-newline` | Strip a single trailing newline (`\n` or `\r\n`) from `stdin` |
| `--dry-run` | Print decoded keys/codepoints without sending OS keyboard events |
| `-h`, `--help` | Show usage and exit |
| `-v`, `--version` | Show version and exit |
| `--` | Stop parsing options (pass text starting with `-`) |

Multiple positional arguments are separated by a single space. UTF-8 text is supported on macOS, Windows, and mapped X11 layouts.

## Platform Notes

- **macOS (Quartz)**: Requires Accessibility permission for your terminal app (*System Settings -> Privacy & Security -> Accessibility*).
- **Linux (X11 & Wayland)**: Automatically selects X11 (`XTest`) when `$DISPLAY` is set without `$WAYLAND_DISPLAY`, and `/dev/uinput` on Wayland or TTY consoles. Override with `KEYBOT_BACKEND=x11` or `KEYBOT_BACKEND=uinput`. Using `/dev/uinput` requires write permission to `/dev/uinput` (e.g. via the `input` group and a udev rule).
- **Windows (Win32)**: Uses `SendInput` with `KEYEVENTF_UNICODE` (layout-independent Unicode). Windows UIPI prevents non-elevated processes from sending keystrokes to elevated (Administrator) windows.

## Build

### macOS & Linux

```sh
make
```

On Linux, install `libx11-dev` and `libxtst-dev` for full X11 + Wayland support, or build a zero-dependency Wayland/uinput-only binary:

```sh
make BACKEND=uinput
```

### Windows

With MinGW-w64 / MSYS2:

```sh
make CC=gcc
```

With MSVC (`cl`):

```cmd
cl /nologo /W4 /O2 /Fe:keybot.exe src\keybot.c src\util.c src\win32.c user32.lib shell32.lib
```

## Test

```sh
make test
```

## Install / Uninstall

Installs to `/usr/local/bin` by default (override with `PREFIX=...` and/or `DESTDIR=...`):

```sh
make install
make uninstall
```

## License

<a href="https://creativecommons.org/publicdomain/zero/1.0/">
    <img src="https://i.creativecommons.org/p/zero/1.0/88x31.png" alt="CC0" />
</a>
<br />
To the extent possible under law, the author(s) have dedicated all copyright related and neighboring rights to this software to the public domain worldwide.
This software is distributed without any warranty.
