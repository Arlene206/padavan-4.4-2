/* $Id: upnppermissions.c,v 1.19 2014/03/13 10:11:24 nanard Exp $ */
/* MiniUPnP project
 * http://miniupnp.free.fr/ or http://miniupnp.tuxfamily.org/
 * (c) 2006-2014 Thomas Bernard
 * This software is subject to the conditions detailed
 * in the LICENCE file provided within the distribution */

#include <ctype.h>
#include <errno.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <syslog.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include "config.h"
#include "upnppermissions.h"

/* read_permission_line()
 * parse the a permission line which format is :
 * (deny|allow) [0-9]+(-[0-9]+) ip/mask [0-9]+(-[0-9]+)
 * ip/mask is either 192.168.1.1/24 or 192.168.1.1/255.255.255.0
 */
static char *
permission_skip_space(char *text)
{
	while (*text && isspace((unsigned char)*text))
		text++;
	return text;
}

static int
permission_next_token(char **cursor, char **token)
{
	char *start;

	if (cursor == NULL || *cursor == NULL || token == NULL)
		return -1;
	start = permission_skip_space(*cursor);
	if (*start == '\0')
		return -1;
	*token = start;
	while (*start && !isspace((unsigned char)*start))
		start++;
	if (*start)
		*start++ = '\0';
	*cursor = start;
	return 0;
}

static int
permission_parse_port_range(const char *token, u_short *minimum,
			    u_short *maximum)
{
	char *end;
	const char *second;
	unsigned long low, high;

	if (token == NULL || minimum == NULL || maximum == NULL ||
	    !isdigit((unsigned char)*token))
		return -1;
	errno = 0;
	low = strtoul(token, &end, 10);
	if (errno == ERANGE || end == token || low > 65535)
		return -1;
	high = low;
	if (*end == '-') {
		second = end + 1;
		if (!isdigit((unsigned char)*second))
			return -1;
		errno = 0;
		high = strtoul(second, &end, 10);
		if (errno == ERANGE || end == second || high > 65535)
			return -1;
	}
	if (*end != '\0' || low > high)
		return -1;
	*minimum = (u_short)low;
	*maximum = (u_short)high;
	return 0;
}

static int
permission_ipv4_text_valid(const char *text)
{
	const unsigned char *p = (const unsigned char *)text;

	if (p == NULL || *p == '\0')
		return 0;
	for (; *p; p++) {
		if (!isdigit(*p) && *p != '.')
			return 0;
	}
	return 1;
}

static int
permission_parse_address(char *token, struct in_addr *address,
			 struct in_addr *mask)
{
	char *mask_text;
	char *end;
	unsigned long prefix;

	if (token == NULL || address == NULL || mask == NULL)
		return -1;
	mask_text = strchr(token, '/');
	if (mask_text != NULL)
		*mask_text++ = '\0';
	if (!permission_ipv4_text_valid(token) ||
	    !inet_aton(token, address))
		return -1;
	if (mask_text == NULL) {
		mask->s_addr = htonl(0xffffffffu);
		return 0;
	}
	if (!permission_ipv4_text_valid(mask_text))
		return -1;
	if (strchr(mask_text, '.') != NULL)
		return inet_aton(mask_text, mask) ? 0 : -1;

	if (!isdigit((unsigned char)*mask_text))
		return -1;
	errno = 0;
	prefix = strtoul(mask_text, &end, 10);
	if (errno == ERANGE || end == mask_text || *end != '\0' ||
	    prefix > 32)
		return -1;
	mask->s_addr = htonl(prefix == 0 ? 0 : (0xffffffffu << (32 - prefix)));
	return 0;
}

int
read_permission_line(struct upnpperm *perm, char *line)
{
	char *cursor, *token;

	if (perm == NULL || line == NULL)
		return -1;
	memset(perm, 0, sizeof(*perm));
	cursor = line;

	/* First token: exact "allow" or "deny". */
	if (permission_next_token(&cursor, &token) != 0)
		return -1;
	if (strcmp(token, "allow") == 0)
		perm->type = UPNPPERM_ALLOW;
	else if (strcmp(token, "deny") == 0)
		perm->type = UPNPPERM_DENY;
	else
		return -1;

	/* Second token: external port or a bounded inclusive range. */
	if (permission_next_token(&cursor, &token) != 0 ||
	    permission_parse_port_range(token, &perm->eport_min,
					&perm->eport_max) != 0)
		return -1;

	/* Third token: IPv4 address with optional CIDR or dotted mask. */
	if (permission_next_token(&cursor, &token) != 0 ||
	    permission_parse_address(token, &perm->address, &perm->mask) != 0)
		return -1;

	/* Fourth token: internal port or a bounded inclusive range. */
	if (permission_next_token(&cursor, &token) != 0 ||
	    permission_parse_port_range(token, &perm->iport_min,
					&perm->iport_max) != 0)
		return -1;

	/* Reject hidden fields rather than silently accepting a prefix. */
	if (permission_next_token(&cursor, &token) == 0)
		return -1;
#ifdef DEBUG
	printf("perm rule added : %s %hu-%hu %08x/%08x %hu-%hu\n",
	       (perm->type == UPNPPERM_ALLOW) ? "allow" : "deny",
	       perm->eport_min, perm->eport_max,
	       ntohl(perm->address.s_addr), ntohl(perm->mask.s_addr),
	       perm->iport_min, perm->iport_max);
#endif
	return 0;
}


#ifdef USE_MINIUPNPDCTL
void
write_permlist(int fd, const struct upnpperm * permary,
               int nperms)
{
	int l;
	const struct upnpperm * perm;
	int i;
	char buf[128];
	write(fd, "Permissions :\n", 14);
	for(i = 0; i<nperms; i++)
	{
		perm = permary + i;
		l = snprintf(buf, sizeof(buf), "%02d %s %hu-%hu %08x/%08x %hu-%hu\n",
	       i,
    	   (perm->type==UPNPPERM_ALLOW)?"allow":"deny",
	       perm->eport_min, perm->eport_max, ntohl(perm->address.s_addr),
	       ntohl(perm->mask.s_addr), perm->iport_min, perm->iport_max);
		if(l<0)
			return;
		write(fd, buf, l);
	}
}
#endif

/* match_permission()
 * returns: 1 if eport, address, iport matches the permission rule
 *          0 if no match */
static int
match_permission(const struct upnpperm * perm,
                 u_short eport, struct in_addr address, u_short iport)
{
	if( (eport < perm->eport_min) || (perm->eport_max < eport))
		return 0;
	if( (iport < perm->iport_min) || (perm->iport_max < iport))
		return 0;
	if( (address.s_addr & perm->mask.s_addr)
	   != (perm->address.s_addr & perm->mask.s_addr) )
		return 0;
	return 1;
}

#if 0
/* match_permission_internal()
 * returns: 1 if address, iport matches the permission rule
 *          0 if no match */
static int
match_permission_internal(const struct upnpperm * perm,
                          struct in_addr address, u_short iport)
{
	if( (iport < perm->iport_min) || (perm->iport_max < iport))
		return 0;
	if( (address.s_addr & perm->mask.s_addr)
	   != (perm->address.s_addr & perm->mask.s_addr) )
		return 0;
	return 1;
}
#endif

int
check_upnp_rule_against_permissions(const struct upnpperm * permary,
                                    int n_perms,
                                    u_short eport, struct in_addr address,
                                    u_short iport)
{
	int i;
	for(i=0; i<n_perms; i++)
	{
		if(match_permission(permary + i, eport, address, iport))
		{
			syslog(LOG_DEBUG,
			       "UPnP permission rule %d matched : port mapping %s",
			       i, (permary[i].type == UPNPPERM_ALLOW)?"accepted":"rejected"
			       );
			return (permary[i].type == UPNPPERM_ALLOW);
		}
	}
	syslog(LOG_DEBUG, "no permission rule matched : accept by default (n_perms=%d)", n_perms);
	return 1;	/* Default : accept */
}

