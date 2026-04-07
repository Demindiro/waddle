AS = as
CC = gcc
CARGS = -Wall -Wextra -Os

ARCH = x86_64

waddle: waddle.c ../sys-$(ARCH).s ../sys.h ../util.h
	$(CC) -ffreestanding -nostdlib $(CARGS) waddle.c ../sys-$(ARCH).s -o $@

.PHONY: demo
