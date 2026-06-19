#!/bin/sh

ARCH="${ARCH:-x86_64}"
CC="${CC:-gcc}"

set -xe

mkdir -p bin

"$CC" -ffreestanding -nostdlib -Wall -Wextra -Os -std=c89 waddle.c "sys-$ARCH.s" -o bin/waddle
