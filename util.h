#pragma once

#include "sys.h"

static inline int streq(const char *x, const char *y) {
	return strcmp(x, y) == 0;
}

static inline int write_str(int fd, const char *s) {
	return write(fd, s, strlen(s));
}

static int write_file_str(const char *path, const char *s) {
	int ret, fd;

	fd = open(path, O_WRONLY, 0);
	if (fd < 0)
		return -1;
	ret = write_str(fd, s);
	close(fd);
	return ret;
}

static ssize_t copyfile(const char *out_path, const char *in_path) {
	ssize_t ret;
	int out_fd, in_fd;

	out_fd = open(out_path, O_WRONLY | O_CREAT | O_EXCL, 0700);
	if (out_fd < 0)
		return -1;
	in_fd = open(in_path, O_RDONLY, 0);
	if (in_fd < 0) {
		close(out_fd);
		return -1;
	}
	ret = sendfile(out_fd, in_fd, NULL, SIZE_MAX / 2);
	close(in_fd);
	close(out_fd);
	return ret;
}

static void die(const char *msg) {
	write_str(2, msg);
	write_str(2, " failed\n");
	exit(1);
}

static void printdec(int x) {
	int neg = x < 0;

	x = neg ? x : -x;
	char buf[32], *p = buf + sizeof buf;
	*--p = '\n';
	do {
		int c = x % 10;
		x /= 10;
		*--p = '0' - c;
	} while (x != 0);
	if (neg)
		*--p = '-';
	size_t l = (buf + sizeof buf) - p;
	write(2, p, l);
}
