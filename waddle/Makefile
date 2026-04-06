AS = as
CC = gcc
CARGS = -Wall -Wextra -Os

ARCH = x86_64

waddle: waddle.c waddle-$(ARCH).s
	$(CC) -ffreestanding -nostdlib $(CARGS) $^ -o $@

.PHONY: demo
