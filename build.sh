#!/bin/sh

ARCH="${ARCH:-x86_64}"
CC="${CC:-gcc}"

set -xe

mkdir -p bin

for f in waddle waddle-veth
do
	"$CC" -ffreestanding -nostdlib -Wall -Wextra -Os -std=c89 $f/$f.c "sys-$ARCH.s" -o bin/$f
done
