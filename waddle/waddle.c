#include "../sys.h"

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
