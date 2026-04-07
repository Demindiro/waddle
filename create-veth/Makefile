AS = as
CC = gcc
CARGS = -Wall -Wextra -Os

ARCH = x86_64

create-veth: create-veth.c ../sys-$(ARCH).s ../sys.h
	$(CC) -ffreestanding -nostdlib $(CARGS) create-veth.c ../sys-$(ARCH).s -o $@

.PHONY: demo
