#ifndef BB_PROCPS_NAME_POLICY_H
#define BB_PROCPS_NAME_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <string.h>

/*
 * Classify a current-name snapshot. read_status is 1 for a complete set of
 * procfs reads, 0 for a vanished process and -1 for an incomplete/error read.
 * The identity and stability arguments are boolean predicates established by
 * the caller from repeated stat/cmdline snapshots.
 */
static inline int
procps_name_match_decide(int read_status, int same_generation,
                         int stable_comm, int stable_cmdline,
                         int matches_name, int error)
{
	if (read_status == 0) {
		errno = 0;
		return 0;
	}
	if (read_status < 0) {
		errno = error ? error : EIO;
		return -1;
	}
	if (read_status != 1 ||
	    (same_generation != 0 && same_generation != 1) ||
	    (stable_comm != 0 && stable_comm != 1) ||
	    (stable_cmdline != 0 && stable_cmdline != 1) ||
	    (matches_name != 0 && matches_name != 1)) {
		errno = EINVAL;
		return -1;
	}
	if (!same_generation || !stable_comm || !stable_cmdline || !matches_name) {
		errno = 0;
		return 0;
	}
	errno = 0;
	return 1;
}

/*
 * Match one short-option value in a stable NUL-delimited argv snapshot.
 * This follows getopt's leading '+' behavior: stop at the first positional
 * argument or "--". Supports symlink and BusyBox applet invocations.
 */
static inline int
procps_argv_option_value_matches(const char *cmdline, size_t cmdline_length,
                                 const char *proc_name, const char *option,
                                 const char *expected_value,
                                 const char *default_value)
{
	const char *argument, *argument_end, *selected_value;
	size_t position = 0, argument_length;
	int found_option;

	if (!cmdline || !proc_name || !proc_name[0] || !option ||
	    !expected_value || !default_value || strlen(option) != 2 ||
	    option[0] != '-') {
		errno = EINVAL;
		return -1;
	}
	if (cmdline_length == 0)
		return 0;
	if (cmdline[cmdline_length - 1U] != '\0') {
		errno = EPROTO;
		return -1;
	}

	argument = cmdline;
	argument_end = (const char *)memchr(argument, '\0', cmdline_length);
	if (!argument_end) {
		errno = EPROTO;
		return -1;
	}
	argument_length = (size_t)(argument_end - argument);
	{
		const char *basename = argument;
		size_t basename_length = argument_length;
		size_t index;

		for (index = 0; index < argument_length; index++) {
			if (argument[index] == '/') {
				basename = argument + index + 1U;
				basename_length = argument_length - index - 1U;
			}
		}
		if (basename_length == strlen(proc_name) &&
		    memcmp(basename, proc_name, basename_length) == 0) {
			position = argument_length + 1U;
		} else if ((basename_length == sizeof("busybox") - 1U &&
		            memcmp(basename, "busybox", sizeof("busybox") - 1U) == 0) ||
		           (basename_length == sizeof("exe") - 1U &&
		            memcmp(basename, "exe", sizeof("exe") - 1U) == 0)) {
			size_t next_length;

			position = argument_length + 1U;
			if (position >= cmdline_length)
				return 0;
			argument = cmdline + position;
			argument_end = (const char *)memchr(argument, '\0',
			                                     cmdline_length - position);
			if (!argument_end) {
				errno = EPROTO;
				return -1;
			}
			next_length = (size_t)(argument_end - argument);
			if (next_length != strlen(proc_name) ||
			    memcmp(argument, proc_name, next_length) != 0)
				return 0;
			position += next_length + 1U;
		} else {
			return 0;
		}
	}

	selected_value = default_value;
	while (position < cmdline_length) {
		size_t next_position;
		argument = cmdline + position;
		argument_end = (const char *)memchr(argument, '\0',
		                                     cmdline_length - position);
		if (!argument_end) {
			errno = EPROTO;
			return -1;
		}
		argument_length = (size_t)(argument_end - argument);
		if (argument_length == 0)
			break;
		if (argument_length == 2U && argument[0] == '-' &&
		    argument[1] == '-')
			break;
		if (argument[0] != '-' || argument_length == 1U)
			break;

		found_option = 0;
		next_position = (size_t)(argument_end - cmdline) + 1U;
		{
			size_t index;

			for (index = 1U; index < argument_length; index++) {
				if (argument[index] == option[1]) {
					if (index + 1U < argument_length) {
						selected_value = argument + index + 1U;
					} else {
						const char *value_end;

						if (next_position >= cmdline_length)
							return 0;
						selected_value = cmdline + next_position;
						value_end = (const char *)memchr(
							selected_value, '\0',
							cmdline_length - next_position);
						if (!value_end) {
							errno = EPROTO;
							return -1;
						}
						next_position = (size_t)(value_end - cmdline) + 1U;
					}
					found_option = 1;
					break;
				}
				/* -r/-t/-u/-d/-m/-x also consume an argument. */
				if (strchr("rtudmx", argument[index]) != NULL) {
					if (index + 1U == argument_length) {
						const char *value_end;

						if (next_position >= cmdline_length)
							return 0;
						value_end = (const char *)memchr(
							cmdline + next_position, '\0',
							cmdline_length - next_position);
						if (!value_end) {
							errno = EPROTO;
							return -1;
						}
						next_position = (size_t)(value_end - cmdline) + 1U;
					}
					found_option = 2;
					break;
				}
			}
		}
		position = next_position;
		(void)found_option;
	}
	return strcmp(selected_value, expected_value) == 0 ? 1 : 0;
}

#endif /* BB_PROCPS_NAME_POLICY_H */
