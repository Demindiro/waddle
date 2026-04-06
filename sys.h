#pragma once

#include <stdint.h>       // SIZE_MAX
#include <sys/types.h>    // size_t, ssize_t

#define NULL       ((void *)0)
#define PATH_MAX   4096

#ifdef __x86_64__
# define SYS_WRITE          1
# define SYS_OPEN           2
# define SYS_CLOSE          3
# define SYS_SENDFILE      40
# define SYS_CLONE         56
# define SYS_FORK          57
# define SYS_EXECVE        59
# define SYS_WAIT4         61
# define SYS_CHDIR         80
# define SYS_MKDIR         83
# define SYS_PIVOT_ROOT   155
# define SYS_CHROOT       161
# define SYS_MOUNT        165
# define SYS_UMOUNT2      166
# define SYS_UNSHARE      272
# define SYS_FSOPEN       430
# define SYS_FSCONFIG     431
# define SYS_FSMOUNT      432
static inline size_t syscall0(size_t id) {
	size_t ret;
	asm volatile ("syscall" : "=a"(ret) : "a"(id) : "rcx", "r11", "memory");
	return ret;
}
static inline size_t syscall1(size_t id, size_t a0) {
	size_t ret;
	asm volatile ("syscall" : "=a"(ret) : "a"(id), "D"(a0) : "rcx", "r11", "memory");
	return ret;
}
static inline size_t syscall2(size_t id, size_t a0, size_t a1) {
	size_t ret;
	asm volatile ("syscall" : "=a"(ret) : "a"(id), "D"(a0), "S"(a1) : "rcx", "r11", "memory");
	return ret;
}
static inline size_t syscall3(size_t id, size_t a0, size_t a1, size_t a2) {
	size_t ret;
	asm volatile ("syscall" : "=a"(ret) : "a"(id), "D"(a0), "S"(a1), "d"(a2) : "rcx", "r11", "memory");
	return ret;
}
static inline size_t syscall4(size_t id, size_t a0, size_t a1, size_t a2, size_t a3) {
	size_t ret;
	register size_t r10 asm("r10") = a3;
	asm volatile ("syscall" : "=a"(ret) : "a"(id), "D"(a0), "S"(a1), "d"(a2), "r"(r10) : "rcx", "r11", "memory");
	return ret;
}
static inline size_t syscall5(size_t id, size_t a0, size_t a1, size_t a2, size_t a3, size_t a4) {
	size_t ret;
	register size_t r10 asm("r10") = a3;
	register size_t r8  asm("r8" ) = a4;
	asm volatile ("syscall" : "=a"(ret) : "a"(id), "D"(a0), "S"(a1), "d"(a2), "r"(r10), "r"(r8) : "rcx", "r11", "memory");
	return ret;
}
#endif

#define EEXIST       17

#define CLONE_FS            0x00000200
#define CLONE_FILES         0x00000400
#define CLONE_NEWNS         0x00020000
#define CLONE_SYSVSEM       0x00040000
#define CLONE_NEWCGROUP     0x02000000
#define CLONE_NEWUTS        0x04000000
#define CLONE_NEWIPC        0x08000000
#define CLONE_NEWUSER       0x10000000
#define CLONE_NEWPID        0x20000000
#define CLONE_NEWNET        0x40000000
#define CLONE_NEWTIME       0x00000080

#define MS_RDONLY    1
#define MS_NOSUID    2
#define MS_NODEV     4
#define MS_NOEXEC    8
#define MS_BIND		4096
#define MS_REC		16384
#define MS_SILENT	32768

#define MS_UNBINDABLE	(1<<17)
#define MS_PRIVATE	(1<<18)
#define MS_SLAVE	(1<<19)
#define MS_SHARED	(1<<20)

#define MNT_DETACH  2

#define O_RDONLY  0000
#define O_WRONLY  0001
#define O_CREAT   0100
#define O_EXCL    0200

#define FSCONFIG_CMD_CREATE   6



static ssize_t write(int fd, const char *data, size_t n) {
	return syscall3(SYS_WRITE, fd, (size_t)data, n);
}
static int open(const char *path, int flags, int perm) {
	return syscall3(SYS_OPEN, (size_t)path, flags, perm);
}
static int close(int fd) {
	return syscall1(SYS_CLOSE, fd);
}
static ssize_t sendfile(int out_fd, int in_fd, off_t *offset, size_t count) {
	return syscall4(SYS_SENDFILE, out_fd, in_fd, (size_t)offset, count);
}
static int fork(void) {
	return syscall0(SYS_FORK);
}
static int chroot(const char *path) {
	return syscall1(SYS_CHROOT, (size_t)path);
}
static int clone(typeof(int (void*)) fn, void *stack, int flags, void *arg) {
	return syscall4(SYS_CLONE, (size_t)fn, (size_t)stack, flags, (size_t)arg);
}
static int execve(const char *path, char *const *argv, char *const *envp) {
	return syscall3(SYS_EXECVE, (size_t)path, (size_t)argv, (size_t)envp);
}
static int wait4(int pid, int *wstatus, int options, struct rusage *rusage) {
	return syscall4(SYS_WAIT4, pid, (size_t)wstatus, options, (size_t)rusage);
}
static int chdir(const char *path) {
	return syscall1(SYS_CHDIR, (size_t)path);
}
static int mkdir(const char *path, int mode) {
	return syscall2(SYS_MKDIR, (size_t)path, mode);
}
static int pivot_root(const char *new_root, const char *put_old) {
	return syscall2(SYS_PIVOT_ROOT, (size_t)new_root, (size_t)put_old);
}
static int mount
	( const char *source
	, const char *target
	, const char *filesystemtype
	, unsigned long mountflags
	, const void *data
	) {
	return syscall5
		( SYS_MOUNT
		, (size_t)source
		, (size_t)target
		, (size_t)filesystemtype
		, mountflags
		, (size_t)data
		);
}
static int umount2(const char *target, int flags) {
	return syscall2(SYS_UMOUNT2, (size_t)target, flags);
}
static int unshare(int flags) {
	return syscall1(SYS_UNSHARE, flags);
}
static int fsopen(const char *fsname, unsigned int flags) {
	return syscall2(SYS_FSOPEN, (size_t)fsname, flags);
}
static int fsconfig(int fd, unsigned int cmd, const char *key, const void *value, int aux) {
	return syscall5(SYS_FSCONFIG, fd, cmd, (size_t)key, (size_t)value, aux);
}
static int fsmount(int fsfd, unsigned int flags, unsigned int attr_flags) {
	return syscall3(SYS_FSMOUNT, fsfd, flags, attr_flags);
}


static size_t strlen(const char *s) {
	const char *e = s;

	while (*e)
		e++;
	return e - s;
}

static void *memcpy(void *dst, const void *src, size_t n) {
	char *d = dst, *e = d + n;
	const char *s = src;

	while (d != e)
		*d++ = *s++;
	return dst;
}

static void *memset(void *dst, int c, size_t n) {
	char *d = dst, *e = d + n;
	while (d != e)
		*d++ = c;
	return dst;
}

static int strcmp(const char *x, const char *y) {
	while (*x && *y && *x == *y)
		x++, y++;
	return (int)*x - (int)*y;
}

static void *strcpy(char *dst, const char *src) {
	return memcpy(dst, src, strlen(src) + 1);
}

static void *strcat(char *dst, const char *src) {
	return strcpy(dst + strlen(dst), src);
}
