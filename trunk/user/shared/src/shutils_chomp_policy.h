#ifndef PADAVAN_SHUTILS_CHOMP_POLICY_H
#define PADAVAN_SHUTILS_CHOMP_POLICY_H

#include <stddef.h>
#include <string.h>

/* Strip every trailing CR/LF byte without underflowing on empty strings. */
static inline char *
shutils_chomp(char *string)
{
	size_t length;

	if (!string)
		return NULL;

	length = strlen(string);
	while (length > 0U &&
	       (string[length - 1U] == '\n' || string[length - 1U] == '\r')) {
		string[--length] = '\0';
	}
	return string;
}

#endif /* PADAVAN_SHUTILS_CHOMP_POLICY_H */
