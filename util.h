#pragma once

#include "sys.h"

static inline int streq(const char *x, const char *y) {
	return strcmp(x, y) == 0;
}

static inline int write_str(int fd, const char *s) {
	return write(fd, s, strlen(s));
}

static inline int write_file_str(const char *path, const char *s) {
	int ret, fd;

	fd = open(path, O_WRONLY, 0);
	if (fd < 0)
		return -1;
	ret = write_str(fd, s);
	close(fd);
	return ret;
}

_Noreturn static void die(const char *msg) {
	write_str(2, msg);
	write_str(2, " failed\n");
	exit(1);
}
