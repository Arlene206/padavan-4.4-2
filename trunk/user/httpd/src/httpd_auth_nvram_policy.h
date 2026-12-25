#ifndef HTTPD_AUTH_NVRAM_POLICY_H
#define HTTPD_AUTH_NVRAM_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <string.h>
#include <stdlib.h>

typedef int (*httpd_auth_nvram_begin_fn)(void *context);
typedef int (*httpd_auth_nvram_get_fn)(void *context,
                                      const char *name, char **value);
typedef int (*httpd_auth_nvram_end_fn)(void *context);

/* A missing credential key retains the legacy empty-string default. */
static inline int
httpd_auth_nvram_read_status(int result, int saved_errno)
{
	if (result == 0 || result == 1)
		return 0;
	if (result < 0)
		return saved_errno > 0 ? saved_errno : EIO;
	return EIO;
}

static inline int
httpd_auth_nvram_copy_one(httpd_auth_nvram_get_fn get_value,
                          void *context, const char *name,
                          char *destination, size_t destination_size)
{
	char *value = NULL;
	size_t length;
	int result, saved_errno, status;

	errno = 0;
	result = get_value(context, name, &value);
	saved_errno = errno;
	status = httpd_auth_nvram_read_status(result, saved_errno);
	if (status != 0)
		return status;
	if (result == 0)
		value = "";
	else if (value == NULL)
		return EIO;

	length = strlen(value);
	if (length >= destination_size)
		return ENAMETOOLONG;
	memcpy(destination, value, length + 1);
	return 0;
}

/*
 * Read the username/password pair under one NVRAM transaction. Each value is
 * copied before the next ioctl can overwrite libnvram's shared cache. Any
 * read, validation or transaction-close failure invalidates the entire pair.
 */
static inline int
httpd_auth_nvram_snapshot_credentials(
        const char *username_name, const char *password_name,
        char *username, size_t username_size,
        char *password, size_t password_size,
        httpd_auth_nvram_begin_fn begin_transaction,
        httpd_auth_nvram_get_fn get_value,
        httpd_auth_nvram_end_fn end_transaction, void *context)
{
	int status, api_result, saved_errno, end_status;

	if (!username_name || !username_name[0] ||
	    !password_name || !password_name[0] ||
	    !username || username_size == 0 ||
	    !password || password_size == 0 ||
	    !begin_transaction || !get_value || !end_transaction) {
		if (username && username_size > 0)
			username[0] = '\0';
		if (password && password_size > 0)
			password[0] = '\0';
		return EINVAL;
	}

	username[0] = '\0';
	password[0] = '\0';

	errno = 0;
	api_result = begin_transaction(context);
	saved_errno = errno;
	if (api_result != 0)
		return saved_errno > 0 ? saved_errno : EIO;

	status = httpd_auth_nvram_copy_one(get_value, context, username_name,
					   username, username_size);
	if (status == 0)
		status = httpd_auth_nvram_copy_one(get_value, context, password_name,
					   password, password_size);

	errno = 0;
	end_status = end_transaction(context);
	saved_errno = errno;
	if (end_status != 0 && status == 0)
		status = saved_errno > 0 ? saved_errno : EIO;

	if (status != 0) {
		username[0] = '\0';
		password[0] = '\0';
	}
	return status;
}

typedef int (*httpd_auth_nvram_set_fn)(void *context,
                                      const char *name, const char *value);

static inline int
httpd_auth_nvram_write_status(int result, int saved_errno)
{
	if (result == 0)
		return 0;
	if (saved_errno > 0)
		return saved_errno;
	return result > 0 ? result : EIO;
}

static inline int
httpd_auth_nvram_copy_owned(httpd_auth_nvram_get_fn get_value,
                            void *context, const char *name, char **owned_value)
{
	char *value = NULL;
	char *copy;
	size_t length;
	int result, saved_errno, status;

	if (!get_value || !name || !name[0] || !owned_value)
		return EINVAL;
	*owned_value = NULL;
	errno = 0;
	result = get_value(context, name, &value);
	saved_errno = errno;
	status = httpd_auth_nvram_read_status(result, saved_errno);
	if (status != 0)
		return status;
	if (result == 0)
		return 0;
	if (!value)
		return EIO;
	length = strlen(value);
	if (length == (size_t)-1)
		return EOVERFLOW;
	copy = (char *)malloc(length + 1);
	if (!copy)
		return errno > 0 ? errno : ENOMEM;
	memcpy(copy, value, length + 1);
	*owned_value = copy;
	return 0;
}

static inline int
httpd_auth_nvram_set_checked(httpd_auth_nvram_set_fn set_value,
                             void *context, const char *name,
                             const char *value)
{
	int result, saved_errno;

	errno = 0;
	result = set_value(context, name, value);
	saved_errno = errno;
	return httpd_auth_nvram_write_status(result, saved_errno);
}

/*
 * Update a related pair under one NVRAM transaction. A NULL requested value
 * means that field was not posted and must remain unchanged. If the second
 * write fails, restore both prior values before releasing the transaction.
 * "changed" is set when a write may have escaped a failed rollback/release.
 */
static inline int
httpd_auth_nvram_update_pair(
        const char *first_name, const char *first_value,
        const char *second_name, const char *second_value,
        httpd_auth_nvram_begin_fn begin_transaction,
        httpd_auth_nvram_get_fn get_value,
        httpd_auth_nvram_set_fn set_value,
        httpd_auth_nvram_end_fn end_transaction, void *context,
        int *changed)
{
	char *old_first = NULL, *old_second = NULL;
	int status = 0, end_status, rollback_first, rollback_second;
	int first_written = 0, second_written = 0;
	int rollback_failed;

	if (!changed)
		return EINVAL;
	*changed = 0;
	if (!first_name || !first_name[0] || !second_name || !second_name[0] ||
	    strcmp(first_name, second_name) == 0 ||
	    (!first_value && !second_value) ||
	    !begin_transaction || !get_value || !set_value || !end_transaction)
		return EINVAL;

	errno = 0;
	status = begin_transaction(context);
	if (status != 0) {
		int saved_errno = errno;
		if (saved_errno > 0)
			return saved_errno;
		return status > 0 ? status : EIO;
	}

	status = httpd_auth_nvram_copy_owned(
		get_value, context, first_name, &old_first);
	if (status == 0)
		status = httpd_auth_nvram_copy_owned(
			get_value, context, second_name, &old_second);
	if (status != 0)
		goto finish;

	if (first_value &&
	    strcmp(old_first ? old_first : "", first_value) != 0) {
		status = httpd_auth_nvram_set_checked(
			set_value, context, first_name, first_value);
		if (status != 0) {
			rollback_first = httpd_auth_nvram_set_checked(
				set_value, context, first_name, old_first);
			if (rollback_first != 0) {
				*changed = 1;
				status = EIO;
			}
			goto finish;
		}
		first_written = 1;
	}

	if (second_value &&
	    strcmp(old_second ? old_second : "", second_value) != 0) {
		status = httpd_auth_nvram_set_checked(
			set_value, context, second_name, second_value);
		if (status != 0) {
			int primary_status = status;

			/* Restore in reverse order; a failed ioctl may have applied. */
			rollback_second = httpd_auth_nvram_set_checked(
				set_value, context, second_name, old_second);
			rollback_first = first_written ?
				httpd_auth_nvram_set_checked(
					set_value, context, first_name, old_first) : 0;
			rollback_failed = (rollback_second != 0 ||
					   rollback_first != 0);
			if (rollback_failed) {
				*changed = 1;
				status = EIO;
			} else {
				status = primary_status;
			}
			first_written = 0;
			goto finish;
		}
		second_written = 1;
	}

	*changed = (first_written || second_written);

finish:
	errno = 0;
	end_status = end_transaction(context);
	if (end_status != 0 && status == 0) {
		int saved_errno = errno;
		status = saved_errno > 0 ? saved_errno :
			(end_status > 0 ? end_status : EIO);
		if (first_written || second_written)
			*changed = 1;
	}
	if (old_first)
		memset(old_first, 0, strlen(old_first) + 1);
	if (old_second)
		memset(old_second, 0, strlen(old_second) + 1);
	free(old_first);
	free(old_second);
	return status;
}

/* Map passwd/shadow update failures to a stable errno-style result. */
static inline int
httpd_auth_account_update_status(int operation_status, int saved_errno)
{
	if (operation_status == 0)
		return 0;
	if (saved_errno > 0)
		return saved_errno;
	return operation_status > 0 ? operation_status : EIO;
}

#endif /* HTTPD_AUTH_NVRAM_POLICY_H */
