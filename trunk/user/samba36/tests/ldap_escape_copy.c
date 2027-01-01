#include <assert.h>
#include <stddef.h>
#include <string.h>

static char *append_ldap_escape(char *p, const char *sub)
{
	memcpy(p, sub, 3);
	return p + 3;
}

int main(void)
{
	static const char *const escapes[] = {
		"\\2a",
		"\\28",
		"\\29",
		"\\5c"
	};
	static const char expected[] = "A\\2a\\28\\29\\5cZ";
	char output[sizeof(expected)];
	char *p = output;
	size_t i;

	*p++ = 'A';
	for (i = 0; i < sizeof(escapes) / sizeof(escapes[0]); ++i) {
		p = append_ldap_escape(p, escapes[i]);
	}
	*p++ = 'Z';
	*p = '\0';

	assert(strcmp(output, expected) == 0);
	assert((size_t)(p - output) == strlen(expected));
	assert(memcmp(output + 1, "\\2a", 3) == 0);
	assert(memcmp(output + 4, "\\28", 3) == 0);
	assert(memcmp(output + 7, "\\29", 3) == 0);
	assert(memcmp(output + 10, "\\5c", 3) == 0);
	return 0;
}
