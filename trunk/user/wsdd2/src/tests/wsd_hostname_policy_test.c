#include <assert.h>
#include <errno.h>
#include <string.h>

#include "wsd_hostname_policy.h"

static void
test_accepts_hostname_at_full_limit(void)
{
	char hostname[65];

	memset(hostname, 'r', sizeof(hostname));
	hostname[sizeof(hostname) - 1] = '\0';
	assert(wsd_hostname_is_terminated(hostname, sizeof(hostname)) == 1);
}

static void
test_rejects_unterminated_hostname(void)
{
	char hostname[65];

	memset(hostname, 'x', sizeof(hostname));
	errno = 0;
	assert(wsd_hostname_is_terminated(hostname, sizeof(hostname)) == 0);
	assert(errno == ENAMETOOLONG);
}

static void
test_rejects_invalid_spans(void)
{
	char hostname[] = "router";

	errno = 0;
	assert(wsd_hostname_is_terminated(NULL, sizeof(hostname)) == 0);
	assert(errno == EINVAL);

	errno = 0;
	assert(wsd_hostname_is_terminated(hostname, 0) == 0);
	assert(errno == EINVAL);
}

int
main(void)
{
	test_accepts_hostname_at_full_limit();
	test_rejects_unterminated_hostname();
	test_rejects_invalid_spans();
	return 0;
}
