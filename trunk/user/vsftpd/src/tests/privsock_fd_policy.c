#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>

#include "vsf_privsock_fd_policy.h"

union control_buffer {
	struct cmsghdr alignment;
	char bytes[CMSG_SPACE(sizeof(int)) * 2];
};

static struct cmsghdr *
prepare_single_rights(struct msghdr *message, union control_buffer *buffer)
{
	struct cmsghdr *header;

	memset(message, 0, sizeof(*message));
	memset(buffer, 0, sizeof(*buffer));
	message->msg_control = buffer->bytes;
	message->msg_controllen = CMSG_SPACE(sizeof(int));
	header = CMSG_FIRSTHDR(message);
	assert(header != NULL);
	header->cmsg_level = SOL_SOCKET;
	header->cmsg_type = SCM_RIGHTS;
	header->cmsg_len = CMSG_LEN(sizeof(int));
	return header;
}

static void
test_one_well_formed_passed_descriptor_is_accepted(void)
{
	struct msghdr message;
	union control_buffer buffer;
	struct cmsghdr *header;

	header = prepare_single_rights(&message, &buffer);
	assert(vsf_privsock_fd_message_is_valid(&message, header));
}

static void
test_truncated_control_data_is_rejected(void)
{
	struct msghdr message;
	union control_buffer buffer;
	struct cmsghdr *header;

	header = prepare_single_rights(&message, &buffer);
	message.msg_flags |= MSG_CTRUNC;
	assert(!vsf_privsock_fd_message_is_valid(&message, header));
}

static void
test_missing_or_wrong_control_type_is_rejected(void)
{
	struct msghdr message;
	union control_buffer buffer;
	struct cmsghdr *header;

	header = prepare_single_rights(&message, &buffer);
	assert(!vsf_privsock_fd_message_is_valid(&message, NULL));

	header->cmsg_type = 0;
	assert(!vsf_privsock_fd_message_is_valid(&message, header));
	header->cmsg_type = SCM_RIGHTS;
	header->cmsg_level = 0;
	assert(!vsf_privsock_fd_message_is_valid(&message, header));
}

static void
test_malformed_control_length_is_rejected(void)
{
	struct msghdr message;
	union control_buffer buffer;
	struct cmsghdr *header;

	header = prepare_single_rights(&message, &buffer);
	header->cmsg_len = CMSG_LEN(sizeof(int)) - 1;
	assert(!vsf_privsock_fd_message_is_valid(&message, header));

	header->cmsg_len = CMSG_LEN(sizeof(int)) + 1;
	assert(!vsf_privsock_fd_message_is_valid(&message, header));
}

static void
test_additional_control_message_is_rejected(void)
{
	struct msghdr message;
	union control_buffer buffer;
	struct cmsghdr *header;
	struct cmsghdr *extra;

	header = prepare_single_rights(&message, &buffer);
	message.msg_controllen = sizeof(buffer.bytes);
	extra = CMSG_NXTHDR(&message, header);
	assert(extra != NULL);
	extra->cmsg_level = SOL_SOCKET;
	extra->cmsg_type = SCM_RIGHTS;
	extra->cmsg_len = CMSG_LEN(sizeof(int));
	assert(!vsf_privsock_fd_message_is_valid(&message, header));
}

static void
test_interrupted_descriptor_io_is_retryable(void)
{
	assert(vsf_privsock_io_was_interrupted(-1, EINTR));
	assert(!vsf_privsock_io_was_interrupted(-1, EAGAIN));
	assert(!vsf_privsock_io_was_interrupted(-1, EIO));
	assert(!vsf_privsock_io_was_interrupted(-1, 0));
	assert(!vsf_privsock_io_was_interrupted(0, EINTR));
	assert(!vsf_privsock_io_was_interrupted(1, EINTR));
}

int
main(void)
{
	test_one_well_formed_passed_descriptor_is_accepted();
	test_truncated_control_data_is_rejected();
	test_missing_or_wrong_control_type_is_rejected();
	test_malformed_control_length_is_rejected();
	test_additional_control_message_is_rejected();
	test_interrupted_descriptor_io_is_retryable();
	puts("vsftpd privilege-socket descriptor validation policy: PASS");
	return 0;
}
