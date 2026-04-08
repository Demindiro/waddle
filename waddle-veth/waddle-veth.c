#include "../sys.h"
#include "../util.h"

#define PROCNAME       "create-veth"
#define IFNAME         "waddle"
#define IFNAME_PREFIX  "waddle-"
#define RANDOM_CHARS   "0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_-"

static void usage(const char *procname) {
	write_str(2, "usage: ");
	write_str(2, procname ? procname : PROCNAME);
	write_str(2, " -- <exe> [args...]\n");
	exit(2);
}

static void generate_name(char out[16]) {
	size_t n;

	/* "If the urandom source has been initialized, reads of up to 256 bytes
	 * will always return as many bytes as requested and will not be interrupted
	 * by signals."
	 */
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
	while ((msg->nlmsg_len & 3) != 0)
		((char*)msg)[msg->nlmsg_len++] = 0;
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
static void nla_append_one(struct nlmsghdr *msg, u16 type, const void *data, size_t n) {
	size_t x;

	x = nla_start(msg, type);
	nlmsg_append(msg, data, n);
	nla_end(msg, x);
}

static void ifla_ifname(struct nlmsghdr *msg, const char *name) {
	nla_append_one(msg, IFLA_IFNAME, name, strlen(name) + 1);
}
static void ifla_info_kind(struct nlmsghdr *msg, const char *kind) {
	nla_append_one(msg, IFLA_INFO_KIND, kind, strlen(kind));
}
static void ifla_net_ns_pid(struct nlmsghdr *msg, pid_t pid) {
	nla_append_one(msg, IFLA_NET_NS_PID, &pid, sizeof pid);
}

static void veth_peer(struct nlmsghdr *msg, const char *peer_name, pid_t netns_pid) {
	struct ifinfomsg ifi;
	size_t x, y;

	x = nla_start(msg, IFLA_INFO_DATA);
	y = nla_start(msg, 1); /* TODO magic constant */
	memset(&ifi, 0, sizeof ifi);
	nlmsg_append(msg, &ifi, sizeof ifi);
	ifla_ifname(msg, peer_name);
	ifla_net_ns_pid(msg, netns_pid);
	nla_end(msg, y);
	nla_end(msg, x);
}

static void veth_linkinfo(struct nlmsghdr *msg, const char *kind, const char *peer, int netns_pid) {
	size_t x;

	x = nla_start(msg, IFLA_LINKINFO);
	ifla_info_kind(msg, kind);
	veth_peer(msg, peer, netns_pid);
	nla_end(msg, x);
}

static int netlink_connect(void) {
	struct sockaddr_nl addr;
	int fd;

	fd = socket(AF_NETLINK, SOCK_RAW | SOCK_CLOEXEC, NETLINK_ROUTE);
	if (fd < 0)
		die("socket AF_NETLINK, NETLINK_ROUTE");
	addr.nl_family = AF_NETLINK;
	addr.nl_pid = 0;
	addr.nl_groups = 0;
	if (bind(fd, (const struct sockaddr *)&addr, sizeof addr) < 0)
		die("bind AF_NETLINK");
	return fd;
}

static void netlink_send(int fd, const struct nlmsghdr *nlmsg) {
	struct sockaddr_nl addr;
	struct iovec iov;
	struct msghdr msg;
	ssize_t ret;

	addr.nl_family = AF_NETLINK;
	addr.nl_pid = 0;
	addr.nl_groups = 0;
	iov.iov_base = (void *)nlmsg;
	iov.iov_len  = nlmsg->nlmsg_len;
	msg.msg_name = &addr;
	msg.msg_namelen = sizeof addr;
	msg.msg_iov = &iov;
	msg.msg_iovlen = 1;
	msg.msg_controllen = 0;
	msg.msg_flags = 0;
	ret = sendmsg(fd, &msg, 0);
	if (ret < 0)
		die("sendmsg");
}

static void netlink_recv(int fd, struct nlmsghdr *nlmsg, size_t nlmsg_len) {
	struct sockaddr_nl addr;
	struct iovec iov;
	struct msghdr msg;
	ssize_t ret;

	iov.iov_base = nlmsg;
	iov.iov_len  = nlmsg_len;
	msg.msg_name = &addr;
	msg.msg_namelen = sizeof addr;
	msg.msg_iov = &iov;
	msg.msg_iovlen = 1;
	msg.msg_controllen = 0;
	msg.msg_flags = 0;
	ret = recvmsg(fd, &msg, 0);
	if (ret < 0)
		die("recvmsg");
}

static void rtm_create_veth(int fd, const char *ifname_a, const char *ifname_b) {
	struct {
		struct nlmsghdr   hdr;
		char              data[200];
	} nlmsg;
	struct ifinfomsg ifi;

	nlmsg.hdr.nlmsg_len = sizeof(nlmsg.hdr);
	nlmsg.hdr.nlmsg_type = RTM_NEWLINK;
	nlmsg.hdr.nlmsg_flags = NLM_F_REQUEST | NLM_F_ACK | NLM_F_EXCL | NLM_F_CREATE;
	nlmsg.hdr.nlmsg_seq = 0;
	nlmsg.hdr.nlmsg_pid = 0;

	ifi.ifi_family = 0;
	ifi.ifi_type   = 0;
	ifi.ifi_index  = 0;
	ifi.ifi_flags  = IFF_UP;
	ifi.ifi_change = IFF_UP;
	nlmsg_append(&nlmsg.hdr, &ifi, sizeof ifi);

	ifla_ifname(&nlmsg.hdr, ifname_a);
	veth_linkinfo(&nlmsg.hdr, "veth", ifname_b, getpid());

	netlink_send(fd, &nlmsg.hdr);
	netlink_recv(fd, &nlmsg.hdr, sizeof nlmsg);
}

static u32 rtm_link_index(int fd, const char *ifname) {
	struct {
		struct nlmsghdr   hdr;
		char              data[20000];
	} nlmsg;
	struct ifinfomsg ifi;

	nlmsg.hdr.nlmsg_len = sizeof(nlmsg.hdr);
	nlmsg.hdr.nlmsg_type = RTM_GETLINK;
	nlmsg.hdr.nlmsg_flags = NLM_F_REQUEST;
	nlmsg.hdr.nlmsg_seq = 0;
	nlmsg.hdr.nlmsg_pid = 0;

	ifi.ifi_family = AF_PACKET;
	ifi.ifi_type   = 0;
	ifi.ifi_index  = 0;
	ifi.ifi_flags  = 0;
	ifi.ifi_change = 0;
	nlmsg_append(&nlmsg.hdr, &ifi, sizeof ifi);

	nla_append_one(&nlmsg.hdr, IFLA_IFNAME, ifname, strlen(ifname) + 1);

	netlink_send(fd, &nlmsg.hdr);
	netlink_recv(fd, &nlmsg.hdr, sizeof nlmsg);

	if (nlmsg.hdr.nlmsg_type == NLMSG_ERROR)
		return 0;
	if (nlmsg.hdr.nlmsg_type != RTM_NEWLINK)
		die("rtm_link_index expected RTM_NEWLINK");

	memcpy(&ifi, nlmsg.data, sizeof ifi);
	return ifi.ifi_index;
}

static void rtm_link_up(int fd, u32 index) {
	struct {
		struct nlmsghdr   hdr;
		char              data[200];
	} nlmsg;
	struct ifinfomsg ifi;

	nlmsg.hdr.nlmsg_len = sizeof(nlmsg.hdr);
	nlmsg.hdr.nlmsg_type = RTM_SETLINK;
	nlmsg.hdr.nlmsg_flags = NLM_F_REQUEST | NLM_F_ACK;
	nlmsg.hdr.nlmsg_seq = 0;
	nlmsg.hdr.nlmsg_pid = 0;

	ifi.ifi_family = 0;
	ifi.ifi_type   = 0;
	ifi.ifi_index  = index;
	ifi.ifi_flags  = IFF_UP;
	ifi.ifi_change = IFF_UP;
	nlmsg_append(&nlmsg.hdr, &ifi, sizeof ifi);

	netlink_send(fd, &nlmsg.hdr);
	netlink_recv(fd, &nlmsg.hdr, sizeof nlmsg);
}

static void rtm_addr_add_inet(int fd, u32 index, u32 addr, u8 prefixlen) {
	struct {
		struct nlmsghdr   hdr;
		char              data[200];
	} nlmsg;
	struct ifaddrmsg ifa;

	nlmsg.hdr.nlmsg_len = sizeof(nlmsg.hdr);
	nlmsg.hdr.nlmsg_type = RTM_NEWADDR;
	nlmsg.hdr.nlmsg_flags = NLM_F_REQUEST | NLM_F_ACK | NLM_F_EXCL | NLM_F_CREATE;
	nlmsg.hdr.nlmsg_seq = 1338;
	nlmsg.hdr.nlmsg_pid = 0;

	ifa.ifa_family    = AF_INET;
	ifa.ifa_prefixlen = 28;
	ifa.ifa_flags     = 0;
	ifa.ifa_scope     = RT_SCOPE_UNIVERSE;
	ifa.ifa_index     = index;
	nlmsg_append(&nlmsg.hdr, &ifa, sizeof ifa);

	addr = htobe32(addr);
	nla_append_one(&nlmsg.hdr, IFA_LOCAL, &addr, sizeof addr);
	nla_append_one(&nlmsg.hdr, IFA_ADDRESS, &addr, sizeof addr);
	(void)prefixlen; /* FIXME we forgot about this */

	netlink_send(fd, &nlmsg.hdr);
	netlink_recv(fd, &nlmsg.hdr, sizeof nlmsg);
}

int main(int argc, char **argv, char **environ) {
	int fd, fd2;
	u32 index, index2;
	char ifname[16];

	if (argc < 3 || !streq(argv[1], "--"))
		usage(argv[0]);

	argc -= 2, argv += 2;

	fd = netlink_connect();

	if (unshare(CLONE_NEWNET) < 0)
		die("unshare CLONE_NEWNET");

	fd2 = netlink_connect();

	generate_name(ifname);
	rtm_create_veth(fd, ifname, IFNAME);

	index = rtm_link_index(fd, ifname);
	if (index == 0)
		die("interface not found");
	index2 = rtm_link_index(fd2, IFNAME);
	if (index2 == 0)
		die("interface not found");

	rtm_link_up(fd2, index2);
	rtm_addr_add_inet(fd, index, 0x0a000001, 29);
	rtm_addr_add_inet(fd2, index2, 0x0a000002, 29);

	execve(argv[0], argv, environ);
	die("execve");
}
