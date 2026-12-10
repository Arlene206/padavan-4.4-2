#include <assert.h>
#include <errno.h>
#include <stddef.h>
#include <string.h>
#include <sys/socket.h>
#include <linux/netlink.h>
#include <linux/rtnetlink.h>

#include "wsd_netlink_recv_policy.h"

#define TEST_BUFFER_SIZE 256

union netlink_buffer {
	struct nlmsghdr alignment;
	unsigned char bytes[TEST_BUFFER_SIZE];
};

static size_t
address_payload_offset(void)
{
	return NLMSG_HDRLEN + NLMSG_ALIGN(sizeof(struct ifaddrmsg));
}

static size_t
make_header(unsigned char *buffer, size_t length, unsigned short type)
{
	struct nlmsghdr header;

	memset(&header, 0, sizeof(header));
	header.nlmsg_len = (unsigned int)length;
	header.nlmsg_type = type;
	memcpy(buffer, &header, sizeof(header));
	return length;
}

static size_t
make_cacheinfo_message(unsigned char *buffer, size_t capacity,
                       size_t cache_payload_length,
                       unsigned long cstamp, unsigned long tstamp,
                       size_t padding)
{
	struct ifa_cacheinfo cache_info;
	struct rtattr attribute;
	struct nlmsghdr header;
	size_t offset = address_payload_offset();
	size_t attribute_length = sizeof(attribute) + cache_payload_length;
	size_t message_length = offset + attribute_length + padding;

	assert(capacity >= message_length);
	memset(buffer, 0, message_length);
	memset(&header, 0, sizeof(header));
	header.nlmsg_len = (unsigned int)message_length;
	header.nlmsg_type = RTM_NEWADDR;
	memcpy(buffer, &header, sizeof(header));

	memset(&attribute, 0, sizeof(attribute));
	attribute.rta_len = (unsigned short)attribute_length;
	attribute.rta_type = IFA_CACHEINFO;
	memcpy(buffer + offset, &attribute, sizeof(attribute));
	memset(&cache_info, 0, sizeof(cache_info));
	cache_info.cstamp = (unsigned int)cstamp;
	cache_info.tstamp = (unsigned int)tstamp;
	if (cache_payload_length >= sizeof(cache_info))
		memcpy(buffer + offset + sizeof(attribute), &cache_info,
		       sizeof(cache_info));
	return message_length;
}

static size_t
make_other_attribute_message(unsigned char *buffer, size_t capacity,
                             size_t attribute_length, size_t padding)
{
	struct rtattr attribute;
	struct nlmsghdr header;
	size_t offset = address_payload_offset();
	size_t message_length = offset + attribute_length + padding;

	assert(capacity >= message_length);
	memset(buffer, 0, message_length);
	memset(&header, 0, sizeof(header));
	header.nlmsg_len = (unsigned int)message_length;
	header.nlmsg_type = RTM_NEWADDR;
	memcpy(buffer, &header, sizeof(header));
	memset(&attribute, 0, sizeof(attribute));
	attribute.rta_type = IFA_ADDRESS;
	attribute.rta_len = (unsigned short)attribute_length;
	if (attribute_length >= sizeof(attribute))
		memcpy(buffer + offset, &attribute, sizeof(attribute));
	return message_length;
}

static void
test_kernel_netlink_sender_is_accepted(void)
{
	struct sockaddr_nl sender;

	memset(&sender, 0, sizeof(sender));
	sender.nl_family = AF_NETLINK;
	sender.nl_pid = 0;
	assert(wsd_netlink_sender_is_kernel(&sender, sizeof(sender)) == 1);
}

static void
test_userspace_netlink_sender_is_ignored(void)
{
	struct sockaddr_nl sender;

	memset(&sender, 0, sizeof(sender));
	sender.nl_family = AF_NETLINK;
	sender.nl_pid = 12345;
	assert(wsd_netlink_sender_is_kernel(&sender, sizeof(sender)) == 0);
}

static void
test_invalid_netlink_sender_metadata_is_rejected(void)
{
	struct sockaddr_nl sender;

	memset(&sender, 0, sizeof(sender));
	sender.nl_family = AF_NETLINK;
	sender.nl_pid = 0;
	errno = 0;
	assert(wsd_netlink_sender_is_kernel(&sender, sizeof(sender) - 1) == -1);
	assert(errno == EPROTO);

	sender.nl_family = AF_INET;
	errno = 0;
	assert(wsd_netlink_sender_is_kernel(&sender, sizeof(sender)) == -1);
	assert(errno == EPROTO);

	errno = 0;
	assert(wsd_netlink_sender_is_kernel(NULL, sizeof(sender)) == -1);
	assert(errno == EPROTO);
}

static void
test_truncation_flag(void)
{
	assert(!wsd_netlink_datagram_truncated(0));
	assert(!wsd_netlink_datagram_truncated(MSG_DONTWAIT));
	assert(wsd_netlink_datagram_truncated(MSG_TRUNC));
	assert(wsd_netlink_datagram_truncated(MSG_TRUNC | MSG_DONTWAIT));
}

static void
test_new_address_without_cacheinfo_triggers_refresh(void)
{
	union netlink_buffer buffer;
	size_t length = address_payload_offset();

	make_header(buffer.bytes, length, RTM_NEWADDR);
	assert(wsd_netlink_datagram_has_address_change(buffer.bytes, length) == 1);
}

static void
test_old_address_cacheinfo_is_ignored(void)
{
	union netlink_buffer buffer;
	size_t length = make_cacheinfo_message(buffer.bytes, sizeof(buffer.bytes),
					       sizeof(struct ifa_cacheinfo),
					       123, 124, 0);

	assert(wsd_netlink_datagram_has_address_change(buffer.bytes, length) == 0);
}

static void
test_new_address_cacheinfo_triggers_refresh(void)
{
	union netlink_buffer buffer;
	size_t length = make_cacheinfo_message(buffer.bytes, sizeof(buffer.bytes),
					       sizeof(struct ifa_cacheinfo),
					       123, 123, 0);

	assert(wsd_netlink_datagram_has_address_change(buffer.bytes, length) == 1);
}

static void
test_short_ifaddr_payload_is_rejected(void)
{
	union netlink_buffer buffer;
	size_t length = make_header(buffer.bytes, sizeof(struct nlmsghdr),
				    RTM_NEWADDR);
	errno = 0;
	assert(wsd_netlink_datagram_has_address_change(buffer.bytes, length) == -1);
	assert(errno == EPROTO);
}

static void
test_short_cacheinfo_payload_is_rejected(void)
{
	union netlink_buffer buffer;
	size_t length = make_cacheinfo_message(buffer.bytes, sizeof(buffer.bytes),
					       sizeof(unsigned int), 1, 1, 0);
	errno = 0;
	assert(wsd_netlink_datagram_has_address_change(buffer.bytes, length) == -1);
	assert(errno == EPROTO);
}

static void
test_attribute_header_and_length_are_validated(void)
{
	union netlink_buffer buffer;
	size_t offset = address_payload_offset();
	size_t length = make_other_attribute_message(buffer.bytes,
						    sizeof(buffer.bytes),
						    sizeof(struct rtattr), 0);
	struct rtattr attribute;

	attribute.rta_len = 1;
	attribute.rta_type = IFA_ADDRESS;
	memcpy(buffer.bytes + offset, &attribute, sizeof(attribute));
	((struct nlmsghdr *)buffer.bytes)->nlmsg_len = (unsigned int)length;
	errno = 0;
	assert(wsd_netlink_datagram_has_address_change(buffer.bytes, length) == -1);
	assert(errno == EPROTO);

	length = make_other_attribute_message(buffer.bytes, sizeof(buffer.bytes),
					      sizeof(struct rtattr), 0);
	attribute.rta_len = (unsigned short)(sizeof(attribute) + 8);
	attribute.rta_type = IFA_ADDRESS;
	memcpy(buffer.bytes + offset, &attribute, sizeof(attribute));
	errno = 0;
	assert(wsd_netlink_datagram_has_address_change(buffer.bytes, length) == -1);
	assert(errno == EPROTO);
}

static void
test_final_attribute_without_alignment_padding_is_valid(void)
{
	union netlink_buffer buffer;
	size_t length = make_other_attribute_message(buffer.bytes,
						    sizeof(buffer.bytes),
						    sizeof(struct rtattr) + 1, 0);

	assert(wsd_netlink_datagram_has_address_change(buffer.bytes, length) == 1);
}

static void
test_incomplete_alignment_padding_is_rejected(void)
{
	union netlink_buffer buffer;
	size_t length = make_other_attribute_message(buffer.bytes,
						    sizeof(buffer.bytes),
						    sizeof(struct rtattr) + 1, 1);
	errno = 0;
	assert(wsd_netlink_datagram_has_address_change(buffer.bytes, length) == -1);
	assert(errno == EPROTO);
}

static void
test_delete_address_requires_complete_ifaddr_header(void)
{
	union netlink_buffer buffer;
	size_t length = address_payload_offset();

	make_header(buffer.bytes, length, RTM_DELADDR);
	assert(wsd_netlink_datagram_has_address_change(buffer.bytes, length) == 1);
	make_header(buffer.bytes, sizeof(struct nlmsghdr), RTM_DELADDR);
	errno = 0;
	assert(wsd_netlink_datagram_has_address_change(buffer.bytes,
						      sizeof(struct nlmsghdr)) == -1);
	assert(errno == EPROTO);
}

static void
test_delete_address_rejects_malformed_attributes(void)
{
	union netlink_buffer buffer;
	size_t offset = address_payload_offset();
	size_t length = offset + sizeof(struct rtattr);
	struct nlmsghdr header;
	struct rtattr attribute;

	memset(buffer.bytes, 0, sizeof(buffer.bytes));
	memset(&header, 0, sizeof(header));
	header.nlmsg_len = (unsigned int)length;
	header.nlmsg_type = RTM_DELADDR;
	memcpy(buffer.bytes, &header, sizeof(header));
	attribute.rta_len = (unsigned short)(sizeof(attribute) + 4);
	attribute.rta_type = IFA_ADDRESS;
	memcpy(buffer.bytes + offset, &attribute, sizeof(attribute));
	errno = 0;
	assert(wsd_netlink_datagram_has_address_change(buffer.bytes, length) == -1);
	assert(errno == EPROTO);
}

static void
test_trailing_garbage_and_malformed_message_lengths_fail(void)
{
	union netlink_buffer buffer;
	size_t length = address_payload_offset();
	struct nlmsghdr header;

	make_header(buffer.bytes, length, RTM_NEWADDR);
	buffer.bytes[length] = 0xaa;
	errno = 0;
	assert(wsd_netlink_datagram_has_address_change(buffer.bytes, length + 1) == -1);
	assert(errno == EPROTO);

	memcpy(&header, buffer.bytes, sizeof(header));
	header.nlmsg_len = (unsigned int)(length + 8);
	memcpy(buffer.bytes, &header, sizeof(header));
	errno = 0;
	assert(wsd_netlink_datagram_has_address_change(buffer.bytes, length) == -1);
	assert(errno == EPROTO);
}

static void
test_multiple_messages_are_checked_and_combined(void)
{
	union netlink_buffer buffer;
	size_t first_length = sizeof(struct nlmsghdr);
	size_t second_length = address_payload_offset();
	size_t second_offset = NLMSG_ALIGN(first_length);
	size_t total = second_offset + second_length;

	memset(buffer.bytes, 0, sizeof(buffer.bytes));
	make_header(buffer.bytes, first_length, NLMSG_NOOP);
	make_header(buffer.bytes + second_offset, second_length, RTM_NEWADDR);
	assert(wsd_netlink_datagram_has_address_change(buffer.bytes, total) == 1);

	make_header(buffer.bytes + second_offset, second_length, RTM_DELADDR);
	assert(wsd_netlink_datagram_has_address_change(buffer.bytes, total) == 1);
}

static void
test_short_datagram_is_rejected(void)
{
	unsigned char byte = 0;
	errno = 0;
	assert(wsd_netlink_datagram_has_address_change(&byte, 1) == -1);
	assert(errno == EPROTO);
	assert(wsd_netlink_datagram_has_address_change(NULL, 0) == -1);
	assert(errno == EPROTO);
}

int
main(void)
{
	test_kernel_netlink_sender_is_accepted();
	test_userspace_netlink_sender_is_ignored();
	test_invalid_netlink_sender_metadata_is_rejected();
	test_truncation_flag();
	test_new_address_without_cacheinfo_triggers_refresh();
	test_old_address_cacheinfo_is_ignored();
	test_new_address_cacheinfo_triggers_refresh();
	test_short_ifaddr_payload_is_rejected();
	test_short_cacheinfo_payload_is_rejected();
	test_attribute_header_and_length_are_validated();
	test_final_attribute_without_alignment_padding_is_valid();
	test_incomplete_alignment_padding_is_rejected();
	test_delete_address_requires_complete_ifaddr_header();
	test_delete_address_rejects_malformed_attributes();
	test_trailing_garbage_and_malformed_message_lengths_fail();
	test_multiple_messages_are_checked_and_combined();
	test_short_datagram_is_rejected();
	return 0;
}
