#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>

#include "httpd_command_stream_policy.h"

static void
test_command_output_is_read_from_pipe(void)
{
	FILE *stream;
	char line[64];
	int status;

	stream = httpd_command_stream_open("printf 'nat-table-row\\n'");
	assert(stream != NULL);
	assert(fgets(line, sizeof(line), stream) != NULL);
	assert(strcmp(line, "nat-table-row\n") == 0);
	status = httpd_command_stream_close(stream);
	assert(status >= 0 && WIFEXITED(status) && WEXITSTATUS(status) == 0);
}

static void
test_child_failure_status_is_preserved(void)
{
	FILE *stream;
	int status;

	stream = httpd_command_stream_open("exit 7");
	assert(stream != NULL);
	status = httpd_command_stream_close(stream);
	assert(status >= 0 && WIFEXITED(status) && WEXITSTATUS(status) == 7);
}

static void
test_invalid_commands_and_streams_are_rejected(void)
{
	errno = 0;
	assert(httpd_command_stream_open(NULL) == NULL);
	assert(errno == EINVAL);
	errno = 0;
	assert(httpd_command_stream_open("") == NULL);
	assert(errno == EINVAL);
	errno = 0;
	assert(httpd_command_stream_close(NULL) == -1);
	assert(errno == EINVAL);
}

int
main(void)
{
	test_command_output_is_read_from_pipe();
	test_child_failure_status_is_preserved();
	test_invalid_commands_and_streams_are_rejected();
	puts("HTTPD command output pipe and child-status policy: PASS");
	return 0;
}
