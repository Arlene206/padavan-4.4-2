#define _POSIX_C_SOURCE 200112L

#include <arpa/inet.h>
#include <netdb.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

struct port_case {
	uint16_t port;
	const char *text;
};

static int verify_port(const struct port_case *test_case)
{
	struct addrinfo hints;
	struct addrinfo *result = NULL;
	struct sockaddr_in *address;
	char port_str[6];
	int written;
	int status;

	written = snprintf(port_str, sizeof(port_str), "%u",
			   (unsigned int)test_case->port);
	if (written < 0 || (size_t)written >= sizeof(port_str)) {
		fprintf(stderr, "port %u did not fit the service buffer\n",
			(unsigned int)test_case->port);
		return 1;
	}
	if (strcmp(port_str, test_case->text) != 0) {
		fprintf(stderr, "port %u formatted as %s, expected %s\n",
			(unsigned int)test_case->port, port_str, test_case->text);
		return 1;
	}

	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;
	hints.ai_flags = AI_NUMERICHOST | AI_NUMERICSERV;
	status = getaddrinfo("127.0.0.1", port_str, &hints, &result);
	if (status != 0 || result == NULL) {
		fprintf(stderr, "getaddrinfo rejected service %s: %s\n",
			port_str, gai_strerror(status));
		if (result != NULL)
			freeaddrinfo(result);
		return 1;
	}

	if (result->ai_family != AF_INET ||
	    result->ai_addrlen < sizeof(*address)) {
		fprintf(stderr, "unexpected address for service %s\n", port_str);
		freeaddrinfo(result);
		return 1;
	}

	address = (struct sockaddr_in *)result->ai_addr;
	status = ntohs(address->sin_port) == test_case->port ? 0 : 1;
	if (status != 0) {
		fprintf(stderr, "service %s resolved to port %u, expected %u\n",
			port_str, (unsigned int)ntohs(address->sin_port),
			(unsigned int)test_case->port);
	}
	freeaddrinfo(result);
	return status;
}

int main(void)
{
	static const struct port_case cases[] = {
		{ 0, "0" },
		{ 80, "80" },
		{ 9999, "9999" },
		{ 10000, "10000" },
		{ 49152, "49152" },
		{ 65535, "65535" }
	};
	unsigned int i;

	for (i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
		if (verify_port(&cases[i]) != 0)
			return 1;
	}
	puts("Samba TSocket full uint16 service-port range: PASS");
	return 0;
}
