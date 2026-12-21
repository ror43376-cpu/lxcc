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

## Termux package
    ./pack.sh            # builds repo/lxcc.deb
    apt install ./lxcc.deb
    lxcc
