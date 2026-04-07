#include "../sys.h"
#include "../util.h"

#define PROCNAME       "create-veth"
#define IFNAME_PREFIX  "waddle-"
#define RANDOM_CHARS   "0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_-"

static void die(const char *msg) {
	fail(msg);
	exit(1);
}

static void usage(const char *procname) {
	write_str(2, "usage: ");
	write_str(2, procname ? procname : PROCNAME);
	write_str(2, " -- <exe> [args...]\n");
	exit(2);
}

static void generate_name(char out[16]) {
	size_t n;
	ssize_t ret;

	// "If the urandom source has been initialized, reads of up to 256 bytes
	// will always return as many bytes as requested and will not be interrupted
	// by signals."
	n = 16;
	if (getrandom(out, n, 0) < 0)
		die("getrandom failed");
	out[--n] = 0;
	while (n-- > 0)
		out[n] = RANDOM_CHARS[out[n] & 63];
	memcpy(out +  0, IFNAME_PREFIX, sizeof IFNAME_PREFIX - 1);
}

static void nlmsg_append(struct nlmsghdr *msg, const void *data, size_t n) {
	memcpy((char*)msg + msg->nlmsg_len, data, n);
	msg->nlmsg_len += n;
}
static void nlmsg_pad4(struct nlmsghdr *msg) {
	msg->nlmsg_len += 3;
	msg->nlmsg_len &= ~3;
}

static size_t  nla_start(struct nlmsghdr *msg, u16 type) {
	struct nlattr x;
	size_t offset;

	offset = msg->nlmsg_len;
	x.nla_len = -1;
	x.nla_type = type;
	nlmsg_append(msg, &x, sizeof x);
	return offset;
}
static void nla_end(struct nlmsghdr *msg, size_t offset) {
	((struct nlattr *)((char *)msg + offset))->nla_len = msg->nlmsg_len - offset;
	nlmsg_pad4(msg);
}

static void ifla_ifname(struct nlmsghdr *msg, const char *name) {
	size_t x;

	x = nla_start(msg, IFLA_IFNAME);
	nlmsg_append(msg, name, strlen(name) + 1);
	nla_end(msg, x);
}

static void ifla_info_kind(struct nlmsghdr *msg, const char *kind) {
	size_t x;

	x = nla_start(msg, IFLA_INFO_KIND);
	nlmsg_append(msg, kind, strlen(kind));
	nla_end(msg, x);
}

static void veth_peer_name(struct nlmsghdr *msg, const char *name) {
	size_t x;

	x = nla_start(msg, IFLA_IFNAME);
	nlmsg_append(msg, name, strlen(name) + 1);
	nla_end(msg, x);
}

static void veth_peer_netns_fd(struct nlmsghdr *msg, pid_t fd) {
	size_t x;

	x = nla_start(msg, IFLA_NET_NS_FD);
	nlmsg_append(msg, &fd, sizeof fd);
	nla_end(msg, x);
}

static void veth_peer(struct nlmsghdr *msg, const char *peer_name, int netns_fd) {
	// TODO figure out full format, strace just puts out plain bytes
	// samples:
	// `peer name abcdefghi` -> "\x24\x00\x01\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x0e\x00\x03\x00\x61\x62\x63\x64\x65\x66\x67\x68\x69\x00\x00\x00"
	// `peer name abcd`      -> "\x20\x00\x01\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x09\x00\x03\x00\x61\x62\x63\x64\x00\x00\x00\x00"
	// `peer name abc`       -> "\x1c\x00\x01\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x08\x00\x03\x00\x61\x62\x63\x00"
	// `peer name abc netns waddle`                         -> "\x24\x00\x01\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x08\x00\x1c\x00\x04\x00\x00\x00\x08\x00\x03\x00\x61\x62\x63\x00"
	// `peer name abc netns waddle 4</dev/null 5</dev/null` -> "\x24\x00\x01\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x08\x00\x1c\x00\x06\x00\x00\x00\x08\x00\x03\x00\x61\x62\x63\x00"

	char zeros[16];
	size_t x, y;

	x = nla_start(msg, IFLA_INFO_DATA);
	y = nla_start(msg, 1); // TODO magic constant
	memset(zeros, 0, sizeof zeros);
	nlmsg_append(msg, zeros, sizeof zeros);
	veth_peer_name(msg, peer_name);
	veth_peer_netns_fd(msg, netns_fd);
	nla_end(msg, y);
	nla_end(msg, x);
}

static void veth_linkinfo(struct nlmsghdr *msg, const char *kind, const char *peer, int netns_fd) {
	size_t x;

	x = nla_start(msg, IFLA_LINKINFO);
	ifla_info_kind(msg, kind);
	veth_peer(msg, peer, netns_fd);
	nla_end(msg, x);
}

int main(int argc, char **argv, char **environ) {
	int fd, netns_fd;
	ssize_t ret;
	struct sockaddr_nl addr;
	struct msghdr msg;
	struct iovec iov;
	struct {
		struct nlmsghdr   hdr;
		struct ifinfomsg  ifi;
		struct nlattr     nla[32];
	} nlmsg;
	char ifname[32];

	if (argc < 3 || !streq(argv[1], "--"))
		usage(argv[0]);

	argc -= 2, argv += 2;

	netns_fd = open("/proc/self/ns/net", O_RDONLY, 0);
	if (netns_fd < 0)
		die("open /proc/self/ns/net");

	if (unshare(CLONE_NEWNET) < 0)
		die("unshare CLONE_NEWNET");

	fd = socket(AF_NETLINK, SOCK_RAW | SOCK_CLOEXEC, NETLINK_ROUTE);
	if (fd < 0)
		return -fail("socket AF_NETLINK, NETLINK_ROUTE");

	{
		addr.nl_family = AF_NETLINK;
		addr.nl_pid = 0;
		addr.nl_groups = 0;
	}

	if (bind(fd, (const struct sockaddr *)&addr, sizeof addr) < 0)
		return -fail("bind AF_NETLINK");

	generate_name(ifname);

	{
		msg.msg_name = &addr;
		msg.msg_namelen = sizeof addr;
		msg.msg_iov = &iov;
		msg.msg_iovlen = 1;
		msg.msg_controllen = 0;
		msg.msg_flags = 0;
	}

	{
		nlmsg.hdr.nlmsg_len = 0;
		nlmsg.hdr.nlmsg_type = RTM_NEWLINK;
		nlmsg.hdr.nlmsg_flags = NLM_F_REQUEST | NLM_F_ACK | NLM_F_EXCL | NLM_F_CREATE;
		nlmsg.hdr.nlmsg_seq = 1337;
		nlmsg.hdr.nlmsg_pid = 0;

		nlmsg.ifi.ifi_family = AF_UNSPEC;
		nlmsg.ifi.ifi_type = ARPHRD_NETROM;
		nlmsg.ifi.ifi_index = 0;
		nlmsg.ifi.ifi_flags = 0;
		nlmsg.ifi.ifi_change = 0;

		nlmsg.hdr.nlmsg_len += sizeof(nlmsg.hdr) + sizeof(nlmsg.ifi);

		ifla_ifname(&nlmsg.hdr, "waddle");
		veth_linkinfo(&nlmsg.hdr, "veth", ifname, netns_fd);

		iov.iov_base = &nlmsg;
		iov.iov_len  = nlmsg.hdr.nlmsg_len;

		ret = sendmsg(fd, &msg, 0);
	}

	{
		iov.iov_base = &nlmsg;
		iov.iov_len  = sizeof nlmsg;

		ret = recvmsg(fd, &msg, 0);
	}

	execve(argv[0], argv, environ);
	die("execve");
}
