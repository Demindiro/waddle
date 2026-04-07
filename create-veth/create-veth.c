#include "../sys.h"
#include "../util.h"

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

static void ifla_info_data(struct nlmsghdr *msg, const char *data, size_t n) {
	size_t x;

	x = nla_start(msg, IFLA_INFO_DATA);
	nlmsg_append(msg, data, n);
	nla_end(msg, x);
}

static void ifla_linkinfo(struct nlmsghdr *msg, const char *kind) {//, const void *data, size_t data_n) {
	size_t x;

	x = nla_start(msg, IFLA_LINKINFO);
	ifla_info_kind(msg, kind);
	//ifla_info_data(msg, data, data_n);
	nla_end(msg, x);
}

int main(int argc, char **argv) {
	int fd;
	ssize_t ret;
	struct sockaddr_nl addr;
	struct msghdr msg;
	struct iovec iov;
	struct {
		struct nlmsghdr   hdr;
		struct ifinfomsg  ifi;
		struct nlattr     nla[32];
	} nlmsg;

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

	/* sample from `ip l add ...`

	sendmsg(3, {
		msg_name={sa_family=AF_NETLINK, nl_pid=0, nl_groups=00000000},
		msg_namelen=12,
		msg_iov=[{
			iov_base=[{
				nlmsg_len=56,
				nlmsg_type=RTM_NEWLINK,
				nlmsg_flags=NLM_F_REQUEST|NLM_F_ACK|NLM_F_EXCL|NLM_F_CREATE,
				nlmsg_seq=1775564211,
				nlmsg_pid=0
			}, {
				ifi_family=AF_UNSPEC,
				ifi_type=ARPHRD_NETROM,
				ifi_index=0,
				ifi_flags=0,
				ifi_change=0
			}, [
				[{nla_len=9, nla_type=IFLA_IFNAME}, "test"],
				[{nla_len=12, nla_type=IFLA_LINKINFO},
					[{nla_len=8, nla_type=IFLA_INFO_KIND}, "veth"...]
				]
			]],
			iov_len=56
		}],
		msg_iovlen=1,
		msg_controllen=0,
		msg_flags=0
	}, 0) = 56
	 */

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

		ifla_ifname(&nlmsg.hdr, "waddle-veth");
		ifla_linkinfo(&nlmsg.hdr, "veth");

		iov.iov_base = &nlmsg;
		iov.iov_len  = nlmsg.hdr.nlmsg_len;

		ret = sendmsg(fd, &msg, 0);
	}

	{
		iov.iov_base = &nlmsg;
		iov.iov_len  = sizeof nlmsg;

		ret = recvmsg(fd, &msg, 0);
	}

	return 0;
}
