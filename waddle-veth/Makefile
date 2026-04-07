AS = as
CC = gcc
CARGS = -Wall -Wextra -Os

ARCH = x86_64

waddle-veth: waddle-veth.c ../sys-$(ARCH).s ../sys.h
	$(CC) -ffreestanding -nostdlib $(CARGS) waddle-veth.c ../sys-$(ARCH).s -o $@

.PHONY: demo
