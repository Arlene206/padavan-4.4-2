#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "shutils_chomp_policy.h"

static void
test_empty_and_null(void)
{
	char empty[] = "";

	assert(shutils_chomp(empty) == empty);
	assert(strcmp(empty, "") == 0);
	assert(shutils_chomp(NULL) == NULL);
}

static void
test_single_character_newlines(void)
{
	char lf[] = "\n";
	char cr[] = "\r";

	assert(strcmp(shutils_chomp(lf), "") == 0);
	assert(strcmp(shutils_chomp(cr), "") == 0);
}

static void
test_trailing_and_internal_bytes(void)
{
	char crlf[] = "line\r\n";
	char repeated[] = "line\r\n\n\r";
	char internal[] = "first\nsecond";
	char plain[] = "plain";

	assert(strcmp(shutils_chomp(crlf), "line") == 0);
	assert(strcmp(shutils_chomp(repeated), "line") == 0);
	assert(strcmp(shutils_chomp(internal), "first\nsecond") == 0);
	assert(strcmp(shutils_chomp(plain), "plain") == 0);
}

int
main(void)
{
	test_empty_and_null();
	test_single_character_newlines();
	test_trailing_and_internal_bytes();
	puts("Shared chomp empty/single-byte boundary policy: PASS");
	return 0;
}
