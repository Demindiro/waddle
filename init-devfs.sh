#!/bin/sh

# Needs to be run with cap_sys_admin (or root)

set -xe

mkdir "$1"
mount -t tmpfs devfs "$1"
cd "$1"
mknod -m 0666 null    c 1 3
mknod -m 0666 zero    c 1 5
mknod -m 0666 random  c 1 8
mknod -m 0666 urandom c 1 9
mknod -m 0666 tty     c 5 0
