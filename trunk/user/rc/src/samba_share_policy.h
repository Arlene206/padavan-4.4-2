#ifndef PADAVAN_SAMBA_SHARE_POLICY_H
#define PADAVAN_SAMBA_SHARE_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <router_account_policy.h>
#include "samba_config_value_policy.h"
/*
 * This firmware maps http_username to UID 0 in /etc/passwd. Anonymous SMB
 * sessions therefore must use the existing locked, non-root nobody account.
 */
#define SAMBA_GUEST_ACCOUNT "nobody"

/*
 * Validate values emitted into Samba/vsftpd configuration files.
 * Filesystem names can originate on removable media; a newline can turn a
 * name into another smb.conf directive, while backslashes and percent signs
 * have parser-specific escaping/substitution behavior.
 */
static int
samba_conf_text_is_safe(const char *value)
{
	return samba_config_value_is_safe(value);
}

/* A share label is also a path component supplied to generated config. */
static int
samba_share_name_is_safe(const char *name)
{
	const unsigned char *p;
	size_t length = 0;

	if (!name || !*name || !samba_conf_text_is_safe(name))
		return 0;
	if (name[0] == '.' && (name[1] == '\0' ||
	    (name[1] == '.' && name[2] == '\0')))
		return 0;

	for (p = (const unsigned char *)name; *p; ++p) {
		if (*p == '/' || *p == '[' || *p == ']' ||
		    *p == '#' || *p == ';')
			return 0;
		if (++length > 255)
			return 0;
	}

	return 1;
}

/* Storage shares must remain below the firmware's removable-media root. */
static int
samba_mount_path_is_safe(const char *path)
{
	const char *component, *p;

	if (!path || strncmp(path, "/media/", 7) != 0 ||
	    !path[7] || !samba_conf_text_is_safe(path))
		return 0;

	component = path + 7;
	for (p = component; ; ++p) {
		if (*p == '#' || *p == ';')
			return 0;
		if (*p == '/' || *p == '\0') {
			size_t length = (size_t)(p - component);

			if (length == 0 ||
			    (length == 1 && component[0] == '.') ||
			    (length == 2 && component[0] == '.' && component[1] == '.'))
				return 0;
			if (*p == '\0')
				break;
			component = p + 1;
		}
	}

	return 1;
}

/*
 * smb.conf section identifiers are case-insensitive. Generated share names
 * must be checked using the same rule or "Media" and "media" can publish
 * duplicate services that resolve to one share.
 */
static int
samba_share_section_header_matches(const char *line, const char *header)
{
	size_t i, line_length, header_length;

	if (!line || !header)
		return 0;
	line_length = strlen(line);
	header_length = strlen(header);
	if (header_length == 0 || line_length < header_length)
		return 0;
	for (i = 0; i < header_length; ++i) {
		unsigned char left = (unsigned char)line[i];
		unsigned char right = (unsigned char)header[i];

		if (left == '\0')
			return 0;
		if (left >= 'A' && left <= 'Z')
			left = (unsigned char)(left - 'A' + 'a');
		if (right >= 'A' && right <= 'Z')
			right = (unsigned char)(right - 'A' + 'a');
		if (left != right)
			return 0;
	}
	if (line[i] == '\0' || line[i] == '\n')
		return 1;
	/* A carriage return is only a line ending when no data follows it. */
	return line[i] == '\r' &&
	       (line[i + 1] == '\0' || line[i + 1] == '\n');
}


/*
 * Scan complete physical lines from a Samba configuration stream. A line
 * which exceeds the bounded buffer is discarded in full; continuation
 * chunks must never be mistaken for independent section headers. Embedded
 * NUL bytes are rejected rather than matching a C-string prefix.
 *
 * Return 1 when the section exists, 0 when absent, and -1 on read/argument
 * errors.
 */
static int
samba_share_config_stream_has_section(FILE *stream, const char *header)
{
	char line[4096];
	int ch, line_too_long = 0, found = 0;
	size_t line_length = 0;

	if (!stream || !header || !header[0])
		return -1;

	while ((ch = fgetc(stream)) != EOF) {
		if (ch == '\n') {
			if (!line_too_long) {
				line[line_length] = '\0';
				if (memchr(line, '\0', line_length) == NULL &&
				    samba_share_section_header_matches(line, header)) {
					found = 1;
					break;
				}
			}
			line_length = 0;
			line_too_long = 0;
			continue;
		}

		if (line_too_long)
			continue;
		if (line_length >= sizeof(line) - 1) {
			line_too_long = 1;
			continue;
		}
		line[line_length++] = (char)ch;
	}

	/* A final newline-free line is complete at EOF and may be a header. */
	if (!found && !line_too_long && line_length > 0 && !ferror(stream)) {
		line[line_length] = '\0';
		if (memchr(line, '\0', line_length) == NULL &&
		    samba_share_section_header_matches(line, header))
			found = 1;
	}

	return ferror(stream) ? -1 : found;
}


/*
 * get_permission() returns -1/ENOENT for an absent per-folder record. That
 * means no grant (right 0); every other negative result is an incomplete ACL
 * read and must stop config publication rather than masquerade as a denial.
 */
static inline int
samba_acl_permission_result_status(int lookup_result, int lookup_errno,
                                    int *permission)
{
	if (!permission)
		return EINVAL;
	*permission = 0;
	if (lookup_result >= 0 && lookup_result <= 3) {
		*permission = lookup_result;
		return 0;
	}
	if (lookup_result == -1 && lookup_errno == ENOENT)
		return 0;
	if (lookup_result < 0)
		return lookup_errno > 0 ? lookup_errno : EIO;
	return EINVAL;
}

/*
 * Disk-share rights are 0=none, 1=read, 2=write, 3=read/write.
 * Reject out-of-range and get_permission() error values rather than
 * accidentally treating them as grants.
 */
static int
samba_acl_right_can_read(int right)
{
	return right >= 1 && right <= 3;
}

static int
samba_acl_right_can_write(int right)
{
	return right >= 2 && right <= 3;
}

/*
 * Samba's invalid-users list denies login even when an account is in
 * valid-users or write-list. Keep write-only grants out of that deny list.
 * Unknown/error rights remain denied because neither permission is granted.
 */
static int
samba_acl_right_is_denied(int right)
{
	return !samba_acl_right_can_read(right) &&
	       !samba_acl_right_can_write(right);
}

/* User names are emitted as comma-separated Samba ACL tokens and argv. */
static int
samba_acl_user_is_safe(const char *name)
{
	if (!router_account_name_is_valid(name) ||
	    router_account_name_is_reserved(name, NULL) ||
	    !strcmp(name, "anonymous"))
		return 0;

	/* Samba list tokens must not begin with an option-like character. */
	return ((*name >= 'a' && *name <= 'z') ||
		(*name >= 'A' && *name <= 'Z') ||
		(*name >= '0' && *name <= '9') || *name == '_');
}

#endif /* PADAVAN_SAMBA_SHARE_POLICY_H */
