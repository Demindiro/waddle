#include "../sys.h"
#include "../util.h"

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
#define CONFIG_FLAG_NETNS        (1 << 1)


static int mount_bind(const char *source, const char *target) {
	if (mkdir(target, 0700) < 0)
		return -1;
	return mount(source, target, "", MS_BIND, NULL);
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
		if (streq(a, "--netns")) {
			conf->flags |= CONFIG_FLAG_NETNS;
		} else if (streq(a, "--mount-proc")) {
			conf->flags |= CONFIG_FLAG_MOUNT_PROC;
		} else if (streq(a, "--bind-ro")) {
			if (end - argv < 2)
				die("--bind-ro <target> <source>");
			conf->bind_mounts[conf->num_bind_mounts].target = *argv++;
			conf->bind_mounts[conf->num_bind_mounts].source = *argv++;
			++conf->num_bind_mounts;
		} else {
			die("argument");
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
		if (mount_bind(buf, x->target) < 0)
			die("mount_bind");
		++x;
	}
	return 0;
}

int main(int argc, char **argv, char **environ) {
	struct config conf;
	struct bind_mount *bind_mount;
	int ret, fd;

	if (parse_argc(argc, argv, &conf) < 0)
		return 1;
	if (conf.child_argc < 1)
		die("expect executable path and arguments");

	ret = unshare
		( CLONE_FS
		| CLONE_FILES
		| CLONE_NEWCGROUP
		| CLONE_NEWIPC
		| CLONE_NEWNS
		| CLONE_NEWPID
		| CLONE_NEWTIME
		| CLONE_NEWUSER
		| CLONE_NEWUTS
		| CLONE_SYSVSEM
		| (conf.flags & CONFIG_FLAG_NETNS ? CLONE_NEWNET : 0)
		);

	if (ret < 0)
		die("unshare");

	// create directory for putting mounts inside
	ret = mkdir("/tmp/waddle-newns", 0700);
	if (ret < 0 && ret != -EEXIST)
		die("mkdir");
	if (mount("waddle", "/tmp/waddle-newns", "tmpfs", 0, NULL) < 0)
		die("mount");

	if (write_file_str("/proc/self/uid_map", "0 1002 1") < 0)
		die("write /proc/self/uid_map");

	// necessary to write gid_map
	// https://unix.stackexchange.com/a/692194
	if (write_file_str("/proc/self/setgroups", "deny") < 0)
		die("write /proc/self/setgroups");

	if (write_file_str("/proc/self/gid_map", "0 998 1") < 0)
		die("write /proc/self/gid_map");

	if (mkdir("/tmp/waddle-newns/root", 0700) < 0)
		die("mkdir /tmp/waddle-newns/root");

	if (mount("none", "/", NULL, MS_REC|MS_PRIVATE, NULL) < 0)
		die("remount /");

	// fork to enter new PID namespace properly
	// also necessary to be able to mount the super-ultra-turbo-magic proc FS
	ret = fork();
	if (ret < 0)
		die("fork");
	if (ret != 0)
		return wait_all_descendants();

	if (pivot_root("/tmp/waddle-newns", "/tmp/waddle-newns/root") < 0)
		die("pivot_root");
	if (chdir("/") < 0)
		die("chdir /");

	// do not fucking change the location of this code
	// change it just a bit and EPERM EPERM EPERM EPERM
	// I'm losing my goddamn mind
	if (conf.flags & CONFIG_FLAG_MOUNT_PROC) {
		if (mkdir("/proc", 0700) < 0)
			die("mkdir /proc");
		if (mount("proc", "/proc", "proc", MS_NOSUID|MS_NODEV|MS_NOEXEC, NULL) < 0)
			die("mount /proc");
	}

	if (apply_bind_mounts(&conf) < 0)
		return -1;

	if (umount2("/root", MNT_DETACH) < 0)
		die("umount /root");

	execve(conf.child_argv[0], conf.child_argv, environ);
	die("exec");
}
