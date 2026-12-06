#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include "../samba_share_policy.h"

static int
samba_share_test_stream_has_section(const void *data, size_t length,
                                    const char *header)
{
	FILE *stream;
	int result;

	stream = tmpfile();
	if (!stream)
		return -1;
	if (length && fwrite(data, 1, length, stream) != length) {
		fclose(stream);
		return -1;
	}
	if (fflush(stream) != 0 || fseek(stream, 0L, SEEK_SET) != 0) {
		fclose(stream);
		return -1;
	}

	result = samba_share_config_stream_has_section(stream, header);
	if (fclose(stream) != 0)
		return -1;
	return result;
}


static int
test_physical_line_scanner_rejects_fragments_and_nul(void)
{
	static const char normal[] = "[global]\n[Media]\r\n";
	static const char final_line[] = "[media]";
	static const unsigned char embedded_nul[] = {
		'[','m','e','d','i','a',']','\0','x','\n'
	};
	char overlong[4095 + 8];
	char overlong_then_valid[4095 + 1 + 8];

	assert(samba_share_test_stream_has_section(
		normal, sizeof(normal) - 1, "[media]") == 1);
	assert(samba_share_test_stream_has_section(
		final_line, sizeof(final_line) - 1, "[media]") == 1);

	/* A continuation chunk containing a fake section is not a physical line. */
	memset(overlong, 'x', 4095);
	memcpy(overlong + 4095, "[media]\n", 8);
	assert(samba_share_test_stream_has_section(
		overlong, sizeof(overlong), "[media]") == 0);

	/* A subsequent valid physical line must still be considered. */
	memset(overlong_then_valid, 'x', 4095);
	overlong_then_valid[4095] = '\n';
	memcpy(overlong_then_valid + 4096, "[media]\n", 8);
	assert(samba_share_test_stream_has_section(
		overlong_then_valid, sizeof(overlong_then_valid), "[media]") == 1);

	/* Never accept a C-string prefix when the physical line contains NUL. */
	assert(samba_share_test_stream_has_section(
		embedded_nul, sizeof(embedded_nul), "[media]") == 0);
	return 0;
}


static void
test_acl_permission_result_status(void)
{
	int permission = 99;

	/* Valid rights and absent records retain the least-privilege policy. */
	assert(samba_acl_permission_result_status(0, 0, &permission) == 0);
	assert(permission == 0);
	assert(samba_acl_permission_result_status(3, 0, &permission) == 0);
	assert(permission == 3);
	assert(samba_acl_permission_result_status(-1, ENOENT, &permission) == 0);
	assert(permission == 0);

	/* Actual metadata I/O/parse failures must abort staged publication. */
	assert(samba_acl_permission_result_status(-1, EACCES, &permission) == EACCES);
	assert(permission == 0);
	assert(samba_acl_permission_result_status(-1, EIO, &permission) == EIO);
	assert(samba_acl_permission_result_status(-1, 0, &permission) == EIO);
	assert(samba_acl_permission_result_status(-1, EEXIST, &permission) == EEXIST);
	assert(samba_acl_permission_result_status(4, 0, &permission) == EINVAL);
	assert(samba_acl_permission_result_status(-1, ENOENT, NULL) == EINVAL);
}

int main(void)
{
	assert(test_physical_line_scanner_rejects_fragments_and_nul() == 0);
	test_acl_permission_result_status();
	/* Public/guest SMB sessions must never inherit the management UID 0. */
	assert(strcmp(SAMBA_GUEST_ACCOUNT, "nobody") == 0);
	assert(strcmp(SAMBA_GUEST_ACCOUNT, "admin") != 0);

	assert(samba_config_value_is_safe("Padavan AX-3000"));
	assert(samba_config_value_is_safe(""));
	assert(!samba_config_value_is_safe(NULL));
	assert(!samba_config_value_is_safe("Workgroup\r\nsecurity = SHARE"));
	assert(!samba_config_value_is_safe("router\\name"));
	assert(!samba_config_value_is_safe("%U"));
	assert(samba_conf_text_is_safe("Padavan AX-3000"));
	assert(samba_conf_text_is_safe("/media/USB Disk"));
	assert(samba_conf_text_is_safe(""));
	assert(!samba_conf_text_is_safe(NULL));
	assert(!samba_conf_text_is_safe("model\r\nwriteable = yes"));
	assert(!samba_conf_text_is_safe("folder\n[global]"));
	assert(!samba_conf_text_is_safe("continued\\\ninclude = /tmp/evil.conf"));
	assert(!samba_conf_text_is_safe("share%U"));
	assert(!samba_conf_text_is_safe("tab\tvalue"));
	assert(!samba_conf_text_is_safe("del\177value"));

	assert(samba_share_name_is_safe("USB Disk"));
	assert(samba_share_section_header_matches("[Media]\n", "[media]"));
	assert(samba_share_section_header_matches("[media]\r\n", "[MEDIA]"));
	assert(samba_share_section_header_matches("[media]\r", "[media]"));
	assert(!samba_share_section_header_matches("[media]\rignored\n", "[media]"));
	assert(!samba_share_section_header_matches("[media]\r[global]\n", "[media]"));
	assert(!samba_share_section_header_matches("[Media2]\n", "[media]"));
	assert(!samba_share_section_header_matches("[m]", "[media]"));
	assert(!samba_share_section_header_matches("[Media] extra\n", "[media]"));
	assert(!samba_share_section_header_matches(NULL, "[media]"));
	assert(!samba_share_section_header_matches("[media]\n", NULL));
	assert(samba_share_name_is_safe("家庭照片"));
	assert(samba_share_name_is_safe("alpha(beta)"));
	assert(!samba_share_name_is_safe(NULL));
	assert(!samba_share_name_is_safe(""));
	assert(!samba_share_name_is_safe("."));
	assert(!samba_share_name_is_safe(".."));
	assert(!samba_share_name_is_safe("../outside"));
	assert(!samba_share_name_is_safe("disk] [global"));
	assert(!samba_share_name_is_safe("bad;name"));
	assert(!samba_share_name_is_safe("bad#name"));
	assert(!samba_share_name_is_safe("bad\n[global]"));
	{
		char too_long[257];
		int i;
		for (i = 0; i < 256; ++i)
			too_long[i] = 'a';
		too_long[256] = '\0';
		assert(!samba_share_name_is_safe(too_long));
	}

	assert(samba_mount_path_is_safe("/media/sda1"));
	assert(samba_mount_path_is_safe("/media/USB Disk"));
	assert(!samba_mount_path_is_safe(NULL));
	assert(!samba_mount_path_is_safe("/etc"));
	assert(!samba_mount_path_is_safe("/media/../etc"));
	assert(!samba_mount_path_is_safe("/media/disk/../etc"));
	assert(!samba_mount_path_is_safe("/media//disk"));
	assert(!samba_mount_path_is_safe("/media/disk\\payload"));
	assert(!samba_mount_path_is_safe("/media/disk%U"));
	assert(!samba_mount_path_is_safe("/media/disk\npath"));

	/* ACL rights from libdisk: 0=deny, 1=read, 2=write, 3=read/write. */
	assert(!samba_acl_right_can_read(-1));
	assert(!samba_acl_right_can_read(0));
	assert(samba_acl_right_can_read(1));
	assert(samba_acl_right_can_read(2));
	assert(samba_acl_right_can_read(3));
	assert(!samba_acl_right_can_read(4));
	assert(!samba_acl_right_can_write(-1));
	assert(!samba_acl_right_can_write(0));
	assert(!samba_acl_right_can_write(1));
	assert(samba_acl_right_can_write(2));
	assert(samba_acl_right_can_write(3));
	assert(!samba_acl_right_can_write(4));
	assert(samba_acl_right_is_denied(-1));
	assert(samba_acl_right_is_denied(0));
	assert(!samba_acl_right_is_denied(1));
	assert(!samba_acl_right_is_denied(2));
	assert(!samba_acl_right_is_denied(3));
	assert(samba_acl_right_is_denied(4));

	assert(samba_acl_user_is_safe("admin"));
	assert(samba_acl_user_is_safe("_svc-1.2"));
	assert(samba_acl_user_is_safe("user_2"));
	assert(!samba_acl_user_is_safe(NULL));
	assert(!samba_acl_user_is_safe(""));
	assert(!samba_acl_user_is_safe("-option"));
	assert(!samba_acl_user_is_safe("."));
	assert(!samba_acl_user_is_safe("user,other"));
	assert(!samba_acl_user_is_safe("user name"));
	assert(!samba_acl_user_is_safe("user\nread only = no"));
	assert(!samba_acl_user_is_safe("user%U"));
	assert(!samba_acl_user_is_safe("root"));
	assert(!samba_acl_user_is_safe("nobody"));
	assert(!samba_acl_user_is_safe("sshd"));
	assert(!samba_acl_user_is_safe("anonymous"));
	assert(!samba_acl_user_is_safe("用户"));

	puts("Samba share configuration token policy: PASS");
	return 0;
}
