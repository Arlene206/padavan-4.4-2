#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <syslog.h>

static unsigned int log_events;
static char captured_ident[32];
static char captured_message[64];

void
openlog(const char *ident, int option, int facility)
{
	assert(option == 0);
	assert(facility == 0);
	++log_events;
	strncpy(captured_ident, ident, sizeof(captured_ident) - 1);
	captured_ident[sizeof(captured_ident) - 1] = '\0';
	errno = EBUSY;
}

void
syslog(int priority, const char *format, ...)
{
	assert(priority == 0);
	++log_events;
	strncpy(captured_message, format, sizeof(captured_message) - 1);
	captured_message[sizeof(captured_message) - 1] = '\0';
	errno = ENOMEM;
}

void
closelog(void)
{
	++log_events;
	errno = ENOSPC;
}

extern void logmessage(char *logheader, char *fmt, ...);

int
main(void)
{
	errno = EACCES;
	logmessage("errno-test", "probe %d", 17);

	assert(log_events == 3);
	assert(strcmp(captured_ident, "errno-test") == 0);
	assert(strcmp(captured_message, "probe 17") == 0);
	assert(errno == EACCES);
	puts("shutils logmessage preserves caller errno across syslog failures: PASS");
	return 0;
}
