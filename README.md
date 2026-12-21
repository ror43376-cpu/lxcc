# lxcc

A small, standalone open source OS (MIT): own bootloader and kernel, no libc, no Linux.

## Run
    qemu-system-i386 -drive format=raw,file=lxcc.img -nographic -rtc base=localtime

Exit: Ctrl+A then X.

## Build (gcc, binutils, make)
    make

## Layout
- `boot.S`      BIOS bootloader
- `kernel.c`    drivers, storage, login, file system
- `commands.h`  shell commands

## Add a command
1. In `commands.h`: `CMD(hello){ say("Hello!"); }`
2. Add `C(hello,"say hello")` to `cmds[]`, then `make`.

## Limits
BIOS/legacy only. Learning-grade security: the disk is not encrypted.

## Termux package (1.0): lxcc shell + Alpine userland
The kernel above stays as the standalone version. The package instead runs an
Alpine userland under proot (BusyBox commands and `apk`) with the lxcc login.

    ./pack.sh
    apt install ./repo/lxcc.deb
    lxcc
