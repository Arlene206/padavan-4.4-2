#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <syslog.h>

static unsigned int log_events;
static char captured_ident[32];
static char captured_format[8];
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
	va_list args;

	assert(priority == 0);
	assert(strcmp(format, "%s") == 0);
	++log_events;
	strncpy(captured_format, format, sizeof(captured_format) - 1);
	captured_format[sizeof(captured_format) - 1] = '\0';
	va_start(args, format);
	vsnprintf(captured_message, sizeof(captured_message), format, args);
	va_end(args);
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
	const char *untrusted_value = "external %s %n 100%";

	errno = EACCES;
	logmessage("errno-test", "probe %d: %s", 17, untrusted_value);

	assert(log_events == 3);
	assert(strcmp(captured_ident, "errno-test") == 0);
	assert(strcmp(captured_format, "%s") == 0);
	assert(strcmp(captured_message,
		      "probe 17: external %s %n 100%") == 0);
	assert(errno == EACCES);
	puts("shutils logmessage uses a literal syslog format and preserves caller errno: PASS");
	return 0;
}
