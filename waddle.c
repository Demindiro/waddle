#include <stdint.h>       // SIZE_MAX
#include <sys/types.h>    // size_t, ssize_t

#define PATH_MAX  4096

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

#define NULL  ((void *)0)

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


#define MAX_BIND_MOUNTS   100

struct bind_mount {
	char *target, *source;
};

struct config {
	struct bind_mount bind_mounts[MAX_BIND_MOUNTS];
	char **child_argv;
	int child_argc;
	int num_bind_mounts;
	int flags;
};

#define CONFIG_FLAG_MOUNT_PROC   (1 << 0)


static int streq(const char *x, const char *y) {
	return strcmp(x, y) == 0;
}

static int write_str(int fd, const char *s) {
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


static int bind(const char *source, const char *target) {
	if (mkdir(target, 0700) < 0)
		return -1;
	return mount(source, target, "", MS_BIND, NULL);
}


static int fail(const char *s) {
	write_str(2, s);
	write_str(2, " failed\n");
	return -1;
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


static int wait_all_descendants(void) {
	while (wait4(-1, NULL, 0, NULL) >= 0)
		/* pass */;
	return 0;
}


static int parse_argc(int argc, char **argv, struct config *conf) {
	char **end = argv + argc, *a;

	memset(conf, 0, sizeof(conf));
	++argv;
	while (argv != end) {
		a = *argv++;
		if (streq(a, "--")) {
			break;
		}
		if (streq(a, "--mount-proc")) {
			conf->flags |= CONFIG_FLAG_MOUNT_PROC;
		} else if (streq(a, "--bind-ro")) {
			if (end - argv < 2)
				return fail("--bind-ro <target> <source>");
			conf->bind_mounts[conf->num_bind_mounts].target = *argv++;
			conf->bind_mounts[conf->num_bind_mounts].source = *argv++;
			++conf->num_bind_mounts;
		} else {
			return fail("argument");
		}
	}
	conf->child_argv = argv;
	conf->child_argc = end - argv;
	return 0;
}

static int apply_bind_mounts(struct config *conf) {
	struct bind_mount *x = conf->bind_mounts, *end = x + conf->num_bind_mounts;
	char buf[PATH_MAX];

	while (x != end) {
		strcpy(buf, "/root/");
		strcat(buf, x->source);
		if (bind(buf, x->target) < 0)
			return -fail("bind");
		++x;
	}
	return 0;
}

int main(int argc, char **argv) {
	struct config conf;
	struct bind_mount *bind_mount;
	int ret, fd;

	if (parse_argc(argc, argv, &conf) < 0)
		return 1;
	if (conf.child_argc < 1)
		return -fail("expect executable path and arguments");

	ret = unshare
		( CLONE_FS
		| CLONE_FILES
		| CLONE_NEWCGROUP
		| CLONE_NEWIPC
		| CLONE_NEWNET
		| CLONE_NEWNS
		| CLONE_NEWPID
		| CLONE_NEWTIME
		| CLONE_NEWUSER
		| CLONE_NEWUTS
		| CLONE_SYSVSEM
		);

	if (ret < 0)
		return -fail("unshare");

	// create directory for putting mounts inside
	ret = mkdir("/tmp/waddle-newns", 0700);
	if (ret < 0 && ret != -EEXIST)
		return -fail("mkdir");
	if (mount("waddle", "/tmp/waddle-newns", "tmpfs", 0, NULL) < 0)
		return -fail("mount");

	if (write_file_str("/proc/self/uid_map", "0 1002 1") < 0)
		return -fail("write /proc/self/uid_map");

	// necessary to write gid_map
	// https://unix.stackexchange.com/a/692194
	if (write_file_str("/proc/self/setgroups", "deny") < 0)
		return -fail("write /proc/self/setgroups");

	if (write_file_str("/proc/self/gid_map", "0 998 1") < 0)
		return -fail("write /proc/self/gid_map");

	if (mkdir("/tmp/waddle-newns/root", 0700) < 0)
		return -fail("mkdir /tmp/waddle-newns/root");

	if (mount("none", "/", NULL, MS_REC|MS_PRIVATE, NULL) < 0)
		return -fail("remount /");

	// fork to enter new PID namespace properly
	// also necessary to be able to mount the super-ultra-turbo-magic proc FS
	ret = fork();
	if (ret < 0)
		return -fail("fork");
	if (ret != 0)
		return wait_all_descendants();

	if (pivot_root("/tmp/waddle-newns", "/tmp/waddle-newns/root") < 0)
		return -fail("pivot_root");
	if (chdir("/") < 0)
		return -fail("chdir /");

	// do not fucking change the location of this code
	// change it just a bit and EPERM EPERM EPERM EPERM
	// I'm losing my goddamn mind
	if (conf.flags & CONFIG_FLAG_MOUNT_PROC) {
		if (mkdir("/proc", 0700) < 0)
			return -fail("mkdir /proc");
		if (mount("proc", "/proc", "proc", MS_NOSUID|MS_NODEV|MS_NOEXEC, NULL) < 0)
			return -fail("mount /proc");
	}

	if (apply_bind_mounts(&conf) < 0)
		return -1;

	if (umount2("/root", MNT_DETACH) < 0)
		return -fail("umount /root");

	execve(conf.child_argv[0], conf.child_argv, NULL);
	return -fail("exec");
}
