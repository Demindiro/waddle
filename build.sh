#!/bin/sh

ARCH="${ARCH:-x86_64}"
CC="${CC:-gcc}"

set -xe

mkdir -p bin

for f in waddle waddle-veth
do
	"$CC" -ffreestanding -nostdlib -Wall -Wextra -Os $f/$f.c "sys-$ARCH.s" -o bin/$f
done
