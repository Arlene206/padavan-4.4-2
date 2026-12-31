#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "sestatus_tty_policy.h"

static void
test_missing_tty_uses_safe_placeholder(void)
{
	assert(strcmp(sestatus_tty_display_path(NULL), "(none)") == 0);
}

static void
test_empty_tty_uses_safe_placeholder(void)
{
	assert(strcmp(sestatus_tty_display_path(""), "(none)") == 0);
}

static void
test_present_tty_path_is_preserved(void)
{
	assert(strcmp(sestatus_tty_display_path("/dev/pts/0"),
	              "/dev/pts/0") == 0);
}

int
main(void)
{
	test_missing_tty_uses_safe_placeholder();
	test_empty_tty_uses_safe_placeholder();
	test_present_tty_path_is_preserved();
	puts("BusyBox sestatus missing controlling-terminal regression: PASS");
	return 0;
}
