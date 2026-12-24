/* $Id: upnpredirect.c,v 1.91 2016/02/16 12:15:02 nanard Exp $ */
/* vim: tabstop=4 shiftwidth=4 noexpandtab
 * MiniUPnP project
 * http://miniupnp.free.fr/ or http://miniupnp.tuxfamily.org/
 * (c) 2006-2016 Thomas Bernard
 * This software is subject to the conditions detailed
 * in the LICENCE file provided within the distribution */

#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <syslog.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <net/if.h>
#include <arpa/inet.h>

#include <stdio.h>
#include <ctype.h>
#include <unistd.h>
#include <fcntl.h>

#include "macros.h"
#include "config.h"
#include "upnpredirect.h"
#include "upnpglobalvars.h"
#include "upnpevents.h"
#include "portinuse.h"
#include "miniupnpd_lease_time_policy.h"
#include "miniupnpd_redirect_protocol_policy.h"
#include "miniupnpd_redirect_query_policy.h"
#include "miniupnpd_redirect_cleanup_policy.h"
#if defined(USE_NETFILTER)
#include "netfilter/iptcrdr.h"
#endif
#if defined(USE_PF)
#include "pf/obsdrdr.h"
#endif
#if defined(USE_IPF)
#include "ipf/ipfrdr.h"
#endif
#if defined(USE_IPFW)
#include "ipfw/ipfwrdr.h"
#endif
#ifdef USE_MINIUPNPDCTL
#include <stdio.h>
#include <unistd.h>
#endif
#ifdef ENABLE_LEASEFILE
#include <sys/stat.h>
#include "miniupnpd_lease_file_policy.h"
#include "miniupnpd_text_policy.h"
#endif

/* from <inttypes.h> */
#ifndef PRIu64
#define PRIu64 "llu"
#endif

/* proto_atoi()
 * convert the string "UDP" or "TCP" to IPPROTO_UDP and IPPROTO_UDP */
static int
proto_atoi(const char * protocol)
{
	int proto = IPPROTO_TCP;
	if(strcasecmp(protocol, "UDP") == 0)
		proto = IPPROTO_UDP;
#ifdef IPPROTO_UDPLITE
	else if(strcasecmp(protocol, "UDPLITE") == 0)
		proto = IPPROTO_UDPLITE;
#endif /* IPPROTO_UDPLITE */
	return proto;
}

/* proto_itoa()
 * convert IPPROTO_UDP, IPPROTO_UDP, etc. to "UDP", "TCP" */
static const char *
proto_itoa(int proto)
{
	const char * protocol;
	switch(proto) {
	case IPPROTO_UDP:
		protocol = "UDP";
		break;
	case IPPROTO_TCP:
		protocol = "TCP";
		break;
#ifdef IPPROTO_UDPLITE
	case IPPROTO_UDPLITE:
		protocol = "UDPLITE";
		break;
#endif /* IPPROTO_UDPLITE */
	default:
		protocol = "*UNKNOWN*";
	}
	return protocol;
}

#ifdef ENABLE_LEASEFILE
static const char * lease_file_append_target = NULL;

static int
lease_file_add(unsigned short eport,
               const char * iaddr,
               unsigned short iport,
               int proto,
               const char * desc,
               unsigned int timestamp)
{
	int fd;
	const char *append_path;
	char record[128];
	int record_length;
	int rollback_failed = 0;
	int saved_errno;
		struct miniupnpd_lease_append_ops append_ops = {
		lseek, write, ftruncate, fsync
	};

	append_path = miniupnpd_lease_active_path(lease_file, lease_file_append_target);
	if (append_path == NULL)
		return 0;

	record_length = miniupnpd_lease_record_format(
		record, sizeof(record), proto_itoa(proto), eport,
		iaddr, iport, timestamp, desc);
	if (record_length < 0)
		return -1;

	fd = open(append_path, O_WRONLY | O_APPEND | O_CREAT, 0666);
	if (fd < 0) {
		syslog(LOG_ERR, "could not open lease file %s: %s",
		       append_path, strerror(errno));
		return -1;
	}

	if (miniupnpd_lease_append_transaction(
		    fd, record, (size_t)record_length, &append_ops,
		    &rollback_failed) < 0) {
		saved_errno = errno ? errno : EIO;
		if (rollback_failed) {
			syslog(LOG_CRIT,
			       "could not roll back partial lease-file append for %s",
			       append_path);
		} else {
			syslog(LOG_ERR, "could not persist lease record in %s: %s",
			       append_path, strerror(saved_errno));
		}
		(void)close(fd);
		errno = saved_errno;
		return -1;
	}

	/* fsync() above establishes durability; a close error cannot undo it. */
	if (close(fd) < 0) {
		syslog(LOG_WARNING, "close lease file %s failed after successful fsync: %s",
		       append_path, strerror(errno));
	}
	return 0;
}

static int
lease_file_rewrite_entry(const char *path, unsigned short eport, int proto,
                         const char *replacement, size_t replacement_length)
{
	FILE *fd = NULL;
	FILE *fdt = NULL;
	int tmp = -1;
	int status = 0;
	int tmp_created = 0;
	size_t path_length;
	char key[32];
	char tmpfilename[128];
	int key_length;

	if (path == NULL)
		return 0;
	if (replacement == NULL && replacement_length != 0) {
		errno = EINVAL;
		return -1;
	}

	path_length = strlen(path);
	if (path_length > sizeof(tmpfilename) - 7) {
		errno = ENAMETOOLONG;
		syslog(LOG_ERR, "Lease filename is too long");
		return -1;
	}
	memcpy(tmpfilename, path, path_length + 1);
	memcpy(tmpfilename + path_length, "XXXXXX", 7);

	key_length = snprintf(key, sizeof(key), "%s:%u",
	                      proto_itoa(proto), eport);
	if (key_length < 0 || (size_t)key_length >= sizeof(key)) {
		errno = EINVAL;
		return -1;
	}

	fd = fopen(path, "r");
	if (fd == NULL && errno != ENOENT) {
		int saved_errno = errno ? errno : EIO;
		syslog(LOG_ERR, "could not read lease file %s: %s",
		       path, strerror(saved_errno));
		errno = saved_errno;
		return -1;
	}
	if (fd == NULL && replacement == NULL)
		return 0;

	tmp = mkstemp(tmpfilename);
	if (tmp < 0) {
		status = errno ? errno : EIO;
		goto cleanup;
	}
	tmp_created = 1;
	if (fchmod(tmp, S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH) < 0) {
		status = errno ? errno : EIO;
		goto cleanup;
	}
	fdt = fdopen(tmp, "w");
	if (fdt == NULL) {
		status = errno ? errno : EIO;
		goto cleanup;
	}
	tmp = -1; /* fdopen() owns the descriptor from here. */

	if (miniupnpd_lease_file_rewrite(
		    fd, fdt, key, (size_t)key_length,
		    replacement, replacement_length) < 0) {
		status = errno ? errno : EIO;
		goto cleanup;
	}

	if (fd != NULL) {
		errno = 0;
		if (fclose(fd) != 0) {
			status = errno ? errno : EIO;
			fd = NULL;
			goto cleanup;
		}
		fd = NULL;
	}
	errno = 0;
	if (fflush(fdt) != 0)
		status = errno ? errno : EIO;
	if (status == 0) {
		errno = 0;
		if (fsync(fileno(fdt)) < 0)
			status = errno ? errno : EIO;
	}
	errno = 0;
	if (fclose(fdt) != 0 && status == 0)
		status = errno ? errno : EIO;
	fdt = NULL;

	if (status == 0) {
		errno = 0;
		if (rename(tmpfilename, path) < 0)
			status = errno ? errno : EIO;
		else
			tmp_created = 0;
	}

cleanup:
	if (fdt != NULL)
		(void)fclose(fdt);
	if (fd != NULL)
		(void)fclose(fd);
	if (tmp >= 0)
		(void)close(tmp);
	if (status != 0) {
		if (tmp_created && remove(tmpfilename) < 0 && errno != ENOENT)
			syslog(LOG_WARNING, "could not remove temporary lease file %s",
			       tmpfilename);
		syslog(LOG_ERR, "could not rewrite lease record %s: %s",
		       key, strerror(status));
		errno = status;
		return -1;
	}
	return 0;
}

static int
lease_file_remove(unsigned short eport, int proto)
{
	const char *path = miniupnpd_lease_active_path(
		lease_file, lease_file_append_target);

	return lease_file_rewrite_entry(path, eport, proto, NULL, 0);
}

static int
lease_file_replace(unsigned short eport, const char *iaddr,
                   unsigned short iport, int proto,
                   const char *desc, unsigned int timestamp)
{
	char record[128];
	const char *path = miniupnpd_lease_active_path(
		lease_file, lease_file_append_target);
	int record_length;

	record_length = miniupnpd_lease_record_format(
		record, sizeof(record), proto_itoa(proto), eport,
		iaddr, iport, timestamp, desc);
	if (record_length < 0)
		return -1;
	return lease_file_rewrite_entry(path, eport, proto, record,
	                                (size_t)record_length);
}

int
reload_from_lease_file()
{
	FILE * fd;
	char * p;
	char *eport_field, *iport_field, *timestamp_field;
	size_t line_length, eport_length, iport_length, timestamp_length;
	unsigned int numeric_value;
	int line_status;
	unsigned short eport, iport;
	char * proto;
	char * iaddr;
	char * desc;
	char * rhost;
	unsigned int leaseduration;
	unsigned int timestamp;
	unsigned int current_time;
	char line[128];
	char staging_path[128];
	int r;
	int saved_errno;
	int staged_fd = -1;
	const char *previous_append_target;

	if(!lease_file) return -1;
	fd = fopen( lease_file, "r");
	if (fd==NULL) {
		syslog(LOG_DEBUG, "could not open lease file: %s", lease_file);
		return -1;
	}
	errno = 0;
	if (miniupnpd_lease_time_to_uint(time(NULL), &current_time) != 0) {
		saved_errno = errno ? errno : EIO;
		syslog(LOG_ERR, "could not read a valid system time before lease replay: %s",
		       strerror(saved_errno));
		(void)fclose(fd);
		errno = saved_errno;
		return -1;
	}
	staged_fd = miniupnpd_lease_replay_stage_create(
		lease_file, staging_path, sizeof(staging_path));
	if (staged_fd < 0) {
		saved_errno = errno ? errno : EIO;
		syslog(LOG_ERR, "could not create staged lease file for %s: %s",
		       lease_file, strerror(saved_errno));
		(void)fclose(fd);
		errno = saved_errno;
		return -1;
	}
	previous_append_target = lease_file_append_target;
	lease_file_append_target = staging_path;

	while ((line_status = miniupnpd_text_read_bounded_line(
		       fd, line, sizeof(line), &line_length)) !=
	       MINIUPNPD_TEXT_LINE_EOF) {
		if (line_status == MINIUPNPD_TEXT_LINE_INVALID) {
			syslog(LOG_ERR, "ignoring overlong or NUL-containing lease file record");
			continue;
		}
		if (line_status == MINIUPNPD_TEXT_LINE_ERROR) {
			saved_errno = errno ? errno : EIO;
			syslog(LOG_ERR, "failed while reading lease file %s: %s",
			       lease_file, strerror(saved_errno));
			goto replay_failed;
		}
		syslog(LOG_DEBUG, "parsing lease file line '%.*s'",
		       (int)line_length, line);
		proto = line;
		p = strchr(line, ':');
		if (!p) {
			syslog(LOG_ERR, "unrecognized data in lease file");
			continue;
		}
		*(p++) = '\0';
		if (strcasecmp(proto, "TCP") != 0 &&
		    strcasecmp(proto, "UDP") != 0
#ifdef IPPROTO_UDPLITE
		    && strcasecmp(proto, "UDPLITE") != 0
#endif
		   ) {
			syslog(LOG_ERR, "invalid protocol in lease file");
			continue;
		}

		eport_field = p;
		iaddr = strchr(eport_field, ':');
		if (!iaddr) {
			syslog(LOG_ERR, "unrecognized data in lease file");
			continue;
		}
		eport_length = (size_t)(iaddr - eport_field);
		*(iaddr++) = '\0';
		if (miniupnpd_text_parse_positive_uint_field(
			    eport_field, eport_length, USHRT_MAX,
			    &numeric_value) != 0) {
			syslog(LOG_ERR, "invalid external port in lease file");
			continue;
		}
		eport = (unsigned short)numeric_value;

		p = strchr(iaddr, ':');
		if (!p) {
			syslog(LOG_ERR, "unrecognized data in lease file");
			continue;
		}
		*(p++) = '\0';
		iport_field = p;
		p = strchr(iport_field, ':');
		if (!p) {
			syslog(LOG_ERR, "unrecognized data in lease file");
			continue;
		}
		iport_length = (size_t)(p - iport_field);
		*(p++) = '\0';
		if (miniupnpd_text_parse_positive_uint_field(
			    iport_field, iport_length, USHRT_MAX,
			    &numeric_value) != 0) {
			syslog(LOG_ERR, "invalid internal port in lease file");
			continue;
		}
		iport = (unsigned short)numeric_value;

		timestamp_field = p;
		desc = strchr(timestamp_field, ':');
		if (!desc) {
			syslog(LOG_ERR, "unrecognized data in lease file");
			continue;
		}
		timestamp_length = (size_t)(desc - timestamp_field);
		*(desc++) = '\0';
		if (miniupnpd_text_parse_uint_field(
			    timestamp_field, timestamp_length, UINT_MAX,
			    &timestamp) != 0) {
			syslog(LOG_ERR, "invalid timestamp in lease file");
			continue;
		}
		/* Trim only within the fgets buffer; empty fields are valid. */
		desc = miniupnpd_trim_delimited_text(
			line, sizeof(line), (size_t)(desc - line));
		if (desc == NULL) {
			syslog(LOG_ERR, "invalid or unterminated description in lease file");
			continue;
		}

		if(timestamp > 0) {
			if(timestamp <= (unsigned int)current_time) {
				syslog(LOG_NOTICE, "already expired lease in lease file");
				continue;
			} else {
				leaseduration = timestamp - current_time;
			}
		} else {
			leaseduration = 0;	/* default value */
		}
		rhost = NULL;
		r = upnp_redirect(rhost, eport, iaddr, iport, proto, desc, leaseduration);
		if (miniupnpd_lease_replay_should_abort(r)) {
			saved_errno = errno ? errno : EIO;
			syslog(LOG_ERR,
			       "Failed to restore lease %hu -> %s:%hu protocol %s; retaining previous lease snapshot: %s",
			       eport, iaddr, iport, proto, strerror(saved_errno));
			goto replay_failed;
		} else if(r == -2) {
			/* Preserve the original file unless every re-append succeeds. */
			if (lease_file_add(eport, iaddr, iport, proto_atoi(proto),
			                   desc, timestamp) < 0) {
				saved_errno = errno ? errno : EIO;
				syslog(LOG_ERR, "could not retain replayed lease record: %s",
				       strerror(saved_errno));
				goto replay_failed;
			}
		}
	}

	errno = 0;
	if (fclose(fd) != 0) {
		fd = NULL;
		saved_errno = errno ? errno : EIO;
		syslog(LOG_ERR, "could not finish reading lease file %s: %s",
		       lease_file, strerror(saved_errno));
		goto replay_failed;
	}
	fd = NULL;
	if (miniupnpd_lease_replay_stage_publish(
		    staging_path, lease_file, staged_fd) < 0) {
		staged_fd = -1; /* publish closes the descriptor on failure */
		saved_errno = errno ? errno : EIO;
		syslog(LOG_ERR, "could not publish replayed lease file %s: %s",
		       lease_file, strerror(saved_errno));
		goto replay_failed;
	}
	staged_fd = -1;
	lease_file_append_target = previous_append_target;
	return 0;

replay_failed:
	lease_file_append_target = previous_append_target;
	if (fd != NULL)
		(void)fclose(fd);
	if (miniupnpd_lease_replay_stage_discard(staging_path, staged_fd) < 0) {
		syslog(LOG_WARNING, "could not remove failed staged lease file %s: %s",
		       staging_path, strerror(errno));
	}
	errno = saved_errno;
	return -1;
}
#endif

/* upnp_redirect()
 * calls OS/fw dependant implementation of the redirection.
 * protocol should be the string "TCP" or "UDP"
 * returns: 0 on success
 *          -1 failed to redirect
 *          -2 already redirected
 *          -3 permission check failed
 *          -4 already redirected (other mechanism)
 */
static int
miniupnpd_set_lease_expiry(unsigned int leaseduration, unsigned int *timestamp)
{
	time_t current_time;

	if (timestamp == NULL) {
		errno = EINVAL;
		return -1;
	}
	if (leaseduration == 0) {
		*timestamp = 0;
		return 0;
	}
	errno = 0;
	current_time = time(NULL);
	return miniupnpd_lease_expiry_from_time(
		current_time, leaseduration, timestamp);
}

static int
miniupnpd_get_lease_remaining(unsigned int timestamp,
                              unsigned int *leaseduration)
{
	time_t current_time;

	if (leaseduration == NULL) {
		errno = EINVAL;
		return -1;
	}
	if (timestamp == 0) {
		*leaseduration = 0;
		return 0;
	}
	errno = 0;
	current_time = time(NULL);
	return miniupnpd_lease_remaining_from_time(
		current_time, timestamp, leaseduration);
}

int
upnp_redirect(const char * rhost, unsigned short eport,
              const char * iaddr, unsigned short iport,
              const char * protocol, const char * desc,
              unsigned int leaseduration)
{
	int proto, r;
#ifdef CHECK_PORTINUSE
	int port_status;
#endif
	char iaddr_old[32];
	char rhost_old[32];
	unsigned short iport_old;
	struct in_addr address;
	unsigned int timestamp;
#ifdef ENABLE_LEASEFILE
	char desc_old[128];
	unsigned int timestamp_old;
#endif

	proto = proto_atoi(protocol);
	if(inet_aton(iaddr, &address) <= 0) {
		syslog(LOG_ERR, "inet_aton(%s) FAILED", iaddr);
		return -1;
	}

	if(!check_upnp_rule_against_permissions(upnppermlist, num_upnpperm,
	                                        eport, address, iport)) {
		syslog(LOG_INFO, "redirection permission check failed for "
		                 "%hu->%s:%hu %s", eport, iaddr, iport, protocol);
		return -3;
	}
	/* IGDv1 (WANIPConnection:1 Service Template Version 1.01 / Nov 12, 2001)
	 * - 2.2.20.PortMappingDescription :
	 *  Overwriting Previous / Existing Port Mappings:
	 * If the RemoteHost, ExternalPort, PortMappingProtocol and InternalClient
	 * are exactly the same as an existing mapping, the existing mapping values
	 * for InternalPort, PortMappingDescription, PortMappingEnabled and
	 * PortMappingLeaseDuration are overwritten.
	 *  Rejecting a New Port Mapping:
	 * In cases where the RemoteHost, ExternalPort and PortMappingProtocol
	 * are the same as an existing mapping, but the InternalClient is
	 * different, the action is rejected with an appropriate error.
	 *  Add or Reject New Port Mapping behavior based on vendor implementation:
	 * In cases where the ExternalPort, PortMappingProtocol and InternalClient
	 * are the same, but RemoteHost is different, the vendor can choose to
	 * support both mappings simultaneously, or reject the second mapping
	 * with an appropriate error.
	 *
	 * - 2.4.16.AddPortMapping
	 * This action creates a new port mapping or overwrites an existing
	 * mapping with the same internal client. If the ExternalPort and
	 * PortMappingProtocol pair is already mapped to another internal client,
	 * an error is returned.
	 *
	 * IGDv2 (WANIPConnection:2 Service Standardized DCP (SDCP) Sep 10, 2010)
	 * Protocol ExternalPort RemoteHost InternalClient Result
	 *     =         =           ≠           ≠         Failure
	 *     =         =           ≠           =         Failure or success
	 *                                                 (vendor specific)
	 *     =         =           =           ≠         Failure
	 *     =         =           =           =         Success (overwrite)
	 */
	rhost_old[0] = '\0';
	errno = 0;
	r = get_redirect_rule(ext_if_name, eport, proto,
	                      iaddr_old, sizeof(iaddr_old), &iport_old,
#ifdef ENABLE_LEASEFILE
	                      desc_old, sizeof(desc_old),
#else
	                      0, 0,
#endif
	                      rhost_old, sizeof(rhost_old),
	                      &timestamp, 0, 0);
if (miniupnpd_redirect_query_is_backend_error(r, errno)) {
		syslog(LOG_ERR, "could not inspect existing UPnP mapping %hu/%d: %s",
		       eport, proto, strerror(errno));
		return -1;
	}
#ifdef ENABLE_LEASEFILE
	if (r == 0) {
		desc_old[sizeof(desc_old) - 1] = '\0';
		timestamp_old = timestamp;
	}
#endif
	if(r == 0) {
		if(strcmp(iaddr, iaddr_old)==0 &&
		   ((rhost == NULL && rhost_old[0]=='\0') ||
		    (rhost && (strcmp(rhost, "*") == 0) && rhost_old[0]=='\0') ||
		    (rhost && (strcmp(rhost, rhost_old) == 0)))) {
			syslog(LOG_INFO, "updating existing port mapping %hu %s (rhost '%s') => %s:%hu",
				eport, protocol, rhost_old, iaddr_old, iport_old);
			if (miniupnpd_set_lease_expiry(leaseduration, &timestamp) != 0) {
				syslog(LOG_ERR, "could not calculate UPnP lease expiry: %s", strerror(errno));
				return -1;
			}
			if(iport != iport_old) {
				r = update_portmapping(ext_if_name, eport, proto, iport, desc, timestamp);
			} else {
				r = update_portmapping_desc_timestamp(ext_if_name, eport, proto, desc, timestamp);
			}
#ifdef ENABLE_LEASEFILE
			if (r == 0 && lease_file_replace(
				    eport, iaddr, iport, proto, desc, timestamp) < 0) {
				int saved_errno = errno ? errno : EIO;
				int rollback_status;

				syslog(LOG_ERR,
				       "could not atomically persist updated UPnP lease for port %hu/%d",
				       eport, proto);
				if (iport != iport_old)
					rollback_status = update_portmapping(
						ext_if_name, eport, proto, iport_old,
						desc_old, timestamp_old);
				else
					rollback_status = update_portmapping_desc_timestamp(
						ext_if_name, eport, proto, desc_old, timestamp_old);
				if (rollback_status != 0)
					syslog(LOG_ERR,
					       "failed to restore UPnP mapping after lease replacement failure (port=%hu proto=%d status=%d)",
					       eport, proto, rollback_status);
				errno = saved_errno;
				return -1;
			}
#endif /* ENABLE_LEASEFILE */
			return r;
		} else {
			syslog(LOG_INFO, "port %hu %s (rhost '%s') already redirected to %s:%hu",
				eport, protocol, rhost_old, iaddr_old, iport_old);
			return -2;
		}
#ifdef CHECK_PORTINUSE
	} else if ((port_status = miniupnpd_port_probe_status(
			(errno = 0, port_in_use(ext_if_name, eport, proto, iaddr, iport)))) ==
		   MINIUPNPD_PORT_PROBE_OCCUPIED) {
		syslog(LOG_INFO, "port %hu protocol %s already in use",
		       eport, protocol);
		return -4;
	} else if (port_status == MINIUPNPD_PORT_PROBE_UNKNOWN) {
		if (errno == 0)
			errno = EIO;
		syslog(LOG_ERR, "could not verify port %hu availability: %s",
		       eport, strerror(errno));
		return -1;
#endif /* CHECK_PORTINUSE */
	} else {
		if (miniupnpd_set_lease_expiry(leaseduration, &timestamp) != 0) {
			syslog(LOG_ERR, "could not calculate UPnP lease expiry: %s", strerror(errno));
			return -1;
		}
		syslog(LOG_INFO, "redirecting port %hu to %s:%hu protocol %s for: %s",
			eport, iaddr, iport, protocol, desc);
		return upnp_redirect_internal(rhost, eport, iaddr, iport, proto,
		                              desc, timestamp);
	}
}

int
upnp_redirect_internal(const char * rhost, unsigned short eport,
                       const char * iaddr, unsigned short iport,
                       int proto, const char * desc,
                       unsigned int timestamp)
{
	int rollback_status;

	/*syslog(LOG_INFO, "redirecting port %hu to %s:%hu protocol %s for: %s",
		eport, iaddr, iport, protocol, desc);			*/
	errno = 0;
	if(add_redirect_rule2(ext_if_name, rhost, eport, iaddr, iport, proto,
	                      desc, timestamp) < 0) {
		errno = miniupnpd_record_first_failure_errno(0, errno);
		return -1;
	}

#ifdef ENABLE_LEASEFILE
	if (lease_file_add(eport, iaddr, iport, proto, desc, timestamp) < 0) {
		int saved_errno = errno ? errno : EIO;
		syslog(LOG_ERR, "could not persist new UPnP lease for port %hu/%d",
		       eport, proto);
		rollback_status = _upnp_delete_redir(eport, proto);
		if (rollback_status != 0) {
			syslog(LOG_ERR,
			       "failed to roll back UPnP mapping after lease-file write failure (port=%hu protocol=%d status=%d)",
			       eport, proto, rollback_status);
		}
		errno = saved_errno;
		return -1;
	}
#endif
/*	syslog(LOG_INFO, "creating pass rule to %s:%hu protocol %s for: %s",
		iaddr, iport, protocol, desc);*/
	errno = 0;
	if(add_filter_rule2(ext_if_name, rhost, iaddr, eport, iport, proto, desc) < 0) {
		int saved_errno = miniupnpd_record_first_failure_errno(0, errno);

		/* Roll back NAT, filter and lease-file state together. */
		rollback_status = _upnp_delete_redir(eport, proto);
		if (rollback_status != 0) {
			syslog(LOG_ERR,
			       "failed to roll back partially installed UPnP mapping on port %hu protocol %d (status=%d)",
			       eport, proto, rollback_status);
		}
		errno = saved_errno;
		return -1;
	}
	if(timestamp > 0) {
		if(!nextruletoclean_timestamp || (timestamp < nextruletoclean_timestamp))
			nextruletoclean_timestamp = timestamp;
	}
#ifdef ENABLE_EVENTS
	/* the number of port mappings changed, we must
	 * inform the subscribers */
	upnp_event_var_change_notify(EWanIPC);
#endif
	return 0;
}



/* Firewall independant code which call the FW dependant code. */
int
upnp_get_redirection_infos(unsigned short eport, const char * protocol,
                           unsigned short * iport,
                           char * iaddr, int iaddrlen,
                           char * desc, int desclen,
                           char * rhost, int rhostlen,
                           unsigned int * leaseduration)
{
	int r;
	unsigned int timestamp;

	if(desc && (desclen > 0))
		desc[0] = '\0';
	if(rhost && (rhostlen > 0))
		rhost[0] = '\0';
	errno = 0;
	r = get_redirect_rule(ext_if_name, eport, proto_atoi(protocol),
	                      iaddr, iaddrlen, iport, desc, desclen,
	                      rhost, rhostlen, &timestamp,
	                      0, 0);
	if (r < 0) {
		if (miniupnpd_redirect_query_is_backend_error(r, errno)) {
			if (errno == 0)
				errno = EIO;
			if (leaseduration != NULL)
				*leaseduration = 0;
			return UPNP_REDIRECTION_INFO_BACKEND_ERROR;
		}
		errno = ENOENT;
	}
	if (r == 0) {
		if (miniupnpd_get_lease_remaining(timestamp, leaseduration) != 0) {
			syslog(LOG_ERR, "could not calculate remaining UPnP lease: %s",
			       strerror(errno));
			return UPNP_REDIRECTION_INFO_CLOCK_ERROR;
		}
	} else if (leaseduration != NULL) {
		*leaseduration = 0;
	}
	return r;
}
int
upnp_get_redirection_infos_by_index(int index,
                                    unsigned short * eport, char * protocol,
                                    size_t protocol_size,
                                    unsigned short * iport,
                                    char * iaddr, int iaddrlen,
                                    char * desc, int desclen,
                                    char * rhost, int rhostlen,
                                    unsigned int * leaseduration,
                                    unsigned int * lease_expiry)
{
	/*char ifname[IFNAMSIZ];*/
	int proto = 0;
	int r;
	unsigned int timestamp;

	if (lease_expiry != NULL)
		*lease_expiry = 0;
	if (protocol == NULL || protocol_size == 0) {
		errno = EINVAL;
		return UPNP_REDIRECTION_INFO_BUFFER_ERROR;
	}
	protocol[0] = '\0';
	if(desc && (desclen > 0))
		desc[0] = '\0';
	if(rhost && (rhostlen > 0))
		rhost[0] = '\0';
	errno = 0;
	r = get_redirect_rule_by_index(index, 0/*ifname*/, eport, iaddr, iaddrlen,
	                               iport, &proto, desc, desclen,
	                               rhost, rhostlen, &timestamp,
	                               0, 0);
	if (r < 0) {
		if (miniupnpd_redirect_query_is_backend_error(r, errno)) {
			if (errno == 0)
				errno = EIO;
			return UPNP_REDIRECTION_INFO_BACKEND_ERROR;
		}
		errno = ENOENT;
		return -1;
	}
	if (lease_expiry != NULL)
		*lease_expiry = timestamp;
	if (miniupnpd_get_lease_remaining(timestamp, leaseduration) != 0) {
		syslog(LOG_ERR, "could not calculate remaining UPnP lease: %s",
		       strerror(errno));
		return UPNP_REDIRECTION_INFO_CLOCK_ERROR;
	}
	if (miniupnpd_redirect_protocol_copy(proto, protocol, protocol_size) != 0) {
		syslog(LOG_ERR, "could not format UPnP protocol name: %s",
		       strerror(errno));
		return UPNP_REDIRECTION_INFO_BUFFER_ERROR;
	}
	return 0;
}

/* called from natpmp.c too */
int
_upnp_delete_redir(unsigned short eport, int proto)
{
	int r;
	int primary_removed = 0;
#ifdef ENABLE_LEASEFILE
	int lease_status = 0;
	int lease_errno = 0;
#endif
#if defined(__linux__)
	r = delete_redirect_and_filter_rules_ex(eport, proto, &primary_removed);
#elif defined(USE_PF)
	r = delete_redirect_and_filter_rules(ext_if_name, eport, proto);
	primary_removed = (r == 0);
#else
	r = delete_redirect_rule(ext_if_name, eport, proto);
	delete_filter_rule(ext_if_name, eport, proto);
	primary_removed = (r == 0);
#endif
	if (primary_removed)
	{
#ifdef ENABLE_LEASEFILE
		if (lease_file_remove(eport, proto) < 0) {
			lease_status = -1;
			lease_errno = errno ? errno : EIO;
			syslog(LOG_ERR,
			       "firewall mapping %hu/%d deleted but lease-file cleanup failed",
			       eport, proto);
		}
#endif
#ifdef ENABLE_EVENTS
		upnp_event_var_change_notify(EWanIPC);
#endif
	}
#ifdef ENABLE_LEASEFILE
	if (lease_status != 0) {
		errno = lease_errno;
		return -1;
	}
#endif
	return r;
}

int
upnp_delete_redirection(unsigned short eport, const char * protocol)
{
	syslog(LOG_INFO, "removing redirect rule port %hu %s", eport, protocol);
	return _upnp_delete_redir(eport, proto_atoi(protocol));
}

/* upnp_get_portmapping_number_of_entries()
 * TODO: improve this code. */
int
upnp_get_portmapping_number_of_entries()
{
	int n = 0, r = 0;
	unsigned short eport, iport;
	char protocol[MINIUPNPD_REDIRECT_PROTOCOL_NAME_CAPACITY], iaddr[32], desc[64], rhost[32];
	unsigned int leaseduration;
	do {
		protocol[0] = '\0'; iaddr[0] = '\0'; desc[0] = '\0';
		r = upnp_get_redirection_infos_by_index(n, &eport, protocol, sizeof(protocol), &iport,
		                                        iaddr, sizeof(iaddr),
		                                        desc, sizeof(desc),
		                                        rhost, sizeof(rhost),
		                                        &leaseduration, NULL);
		n++;
	} while(r==0);
	if (r == UPNP_REDIRECTION_INFO_CLOCK_ERROR ||
	    r == UPNP_REDIRECTION_INFO_BUFFER_ERROR ||
	    r == UPNP_REDIRECTION_INFO_BACKEND_ERROR)
		return r;
	return (n-1);
}

/* functions used to remove unused rules
 * As a side effect, delete expired rules (based on LeaseDuration) */
struct rule_state *
get_upnp_rules_state_list(int max_rules_number_target)
{
	/*char ifname[IFNAMSIZ];*/
	int proto;
	unsigned short iport;
	unsigned int timestamp;
	struct rule_state * tmp;
	struct rule_state * list = 0;
	struct rule_state * * p;
	int i = 0;
	int allocation_failed = 0;
	int snapshot_failed = 0;
	unsigned int current_time;
	int saved_errno = EIO;
	int lookup_result;
	int delete_status;
	int delete_errno;
	int cleanup_failed = 0;

	/*ifname[0] = '\0';*/
	nextruletoclean_timestamp = 0;
	errno = 0;
	if (miniupnpd_lease_time_to_uint(time(NULL), &current_time) != 0) {
		saved_errno = errno ? errno : EIO;
		syslog(LOG_ERR, "could not read a valid system time; skipping UPnP rule cleanup: %s",
		       strerror(saved_errno));
		errno = saved_errno;
		return 0;
	}
	tmp = malloc(sizeof(struct rule_state));
	if(!tmp) {
		saved_errno = errno ? errno : ENOMEM;
		nextruletoclean_timestamp = miniupnpd_redirect_cleanup_retry_timestamp(
			current_time, nextruletoclean_timestamp);
		syslog(LOG_ERR, "could not allocate UPnP rule snapshot; retrying cleanup: %s",
		       strerror(saved_errno));
		errno = saved_errno;
		return 0;
	}
	for (;;) {
		errno = 0;
		lookup_result = get_redirect_rule_by_index(
			i, /*ifname*/0, &tmp->eport, 0, 0,
			&iport, &proto, 0, 0, 0, 0, &timestamp,
			&tmp->packets, &tmp->bytes);
		if (lookup_result < 0) {
			if (miniupnpd_redirect_query_is_backend_error(
				    lookup_result, errno)) {
				snapshot_failed = 1;
				saved_errno = errno ? errno : EIO;
			}
			break;
		}
		tmp->is_peer = 0;
		tmp->to_remove = 0;
		if(timestamp > 0) {
			/* need to remove this port mapping ? */
			if(timestamp <= (unsigned int)current_time)
				tmp->to_remove = 1;
			else if((nextruletoclean_timestamp <= (unsigned int)current_time)
			       || (timestamp < nextruletoclean_timestamp))
				nextruletoclean_timestamp = timestamp;
		}
		tmp->proto = (short)proto;
		/* add tmp to list */
		tmp->next = list;
		list = tmp;
		/* prepare next iteration */
		i++;
		tmp = malloc(sizeof(struct rule_state));
		if(!tmp) {
			allocation_failed = 1;
			saved_errno = errno ? errno : ENOMEM;
			break;
		}
	}
#ifdef PCP_PEER
	/* Do not use a partial firewall snapshot for expiry decisions. */
	if (!allocation_failed && !snapshot_failed) {
		i=0;
		for (;;) {
			errno = 0;
			lookup_result = get_peer_rule_by_index(
				i, /*ifname*/0, &tmp->eport, 0, 0,
				&iport, &proto, 0, 0, 0, 0, 0, &timestamp,
				&tmp->packets, &tmp->bytes, &tmp->peer_key);
			if (lookup_result < 0) {
				if (miniupnpd_redirect_query_is_backend_error(
					    lookup_result, errno)) {
					snapshot_failed = 1;
					saved_errno = errno ? errno : EIO;
				}
				break;
			}
			tmp->is_peer = 1;
			tmp->to_remove = 0;
			if(timestamp > 0) {
				/* need to remove this port mapping ? */
				if(timestamp <= (unsigned int)current_time)
					tmp->to_remove = 1;
				else if((nextruletoclean_timestamp <= (unsigned int)current_time)
					   || (timestamp < nextruletoclean_timestamp))
					nextruletoclean_timestamp = timestamp;
			}
			tmp->proto = (short)proto;
			/* add tmp to list */
			tmp->next = list;
			list = tmp;
			/* prepare next iteration */
			i++;
			tmp = malloc(sizeof(struct rule_state));
			if(!tmp) {
				allocation_failed = 1;
				saved_errno = errno ? errno : ENOMEM;
				break;
			}
		}
	}
#endif
	free(tmp);
	if (snapshot_failed || allocation_failed) {
		/* An incomplete snapshot must never drive expiry/deletion decisions. */
		syslog(LOG_ERR, "could not complete UPnP rule snapshot; skipping cleanup");
		nextruletoclean_timestamp = miniupnpd_redirect_cleanup_retry_timestamp(
			current_time, nextruletoclean_timestamp);
		while (list) {
			tmp = list;
			list = tmp->next;
			free(tmp);
		}
		errno = saved_errno;
		return 0;
	}
	/* remove the redirections that need to be removed */
	for(p = &list, tmp = list; tmp; tmp = *p)
	{
		if(tmp->to_remove)
		{
			syslog(LOG_INFO, "remove port mapping %hu %s because it has expired",
			       tmp->eport, proto_itoa(tmp->proto));
			if (tmp->is_peer)
				delete_status = delete_peer_redirect_rule_ex(&tmp->peer_key);
			else
				delete_status = _upnp_delete_redir(tmp->eport, tmp->proto);
			if (delete_status >= 0) {
				*p = tmp->next;
				free(tmp);
				i--;
			} else {
				delete_errno = errno ? errno : EIO;
				if (!cleanup_failed)
					saved_errno = delete_errno;
				cleanup_failed = 1;
				nextruletoclean_timestamp =
					miniupnpd_redirect_cleanup_retry_timestamp(
						current_time, nextruletoclean_timestamp);
				syslog(LOG_ERR,
				       "failed to remove expired mapping %hu/%d; retry scheduled: %s",
				       tmp->eport, tmp->proto, strerror(delete_errno));
				p = &(tmp->next);
			}
		} else {
			p = &(tmp->next);
		}
	}
	if (cleanup_failed)
		errno = saved_errno;
	/* return empty list if not enough redirections */
	if(i<=max_rules_number_target)
		while(list)
		{
			tmp = list;
			list = tmp->next;
			free(tmp);
		}
	/* return list */
	return list;
}

void
remove_unused_rules(struct rule_state * list)
{
	char ifname[IFNAMSIZ];
	unsigned short iport;
	struct rule_state * tmp;
	u_int64_t packets;
	u_int64_t bytes;
	unsigned int timestamp;
	int n = 0;

	while(list)
	{
		/* PEER counters are not available through the DNAT lookup API. */
		if (list->is_peer) {
			tmp = list;
			list = tmp->next;
			free(tmp);
			continue;
		}
		/* remove the rule if no traffic has used it */
		if(get_redirect_rule(ifname, list->eport, list->proto,
	                         0, 0, &iport, 0, 0, 0, 0, &timestamp,
		                     &packets, &bytes) >= 0)
		{
			if(packets == list->packets && bytes == list->bytes)
			{
				syslog(LOG_DEBUG, "removing unused mapping %hu %s : still "
				       "%" PRIu64 "packets %" PRIu64 "bytes",
				       list->eport, proto_itoa(list->proto),
				       packets, bytes);
				if(_upnp_delete_redir(list->eport, list->proto) >= 0)
					n++;
			}
		}
		tmp = list;
		list = tmp->next;
		free(tmp);
	}
	if(n>0)
		syslog(LOG_NOTICE, "removed %d unused rules", n);
}

/* upnp_get_portmappings_in_range()
 * return a list of all "external" ports for which a port
 * mapping exists */
unsigned short *
upnp_get_portmappings_in_range(unsigned short startport,
                               unsigned short endport,
                               const char * protocol,
                               unsigned int * number)
{
	int proto;
	proto = proto_atoi(protocol);
	if(!number)
		return NULL;
	return get_portmappings_in_range(startport, endport, proto, number);
}

/* stuff for miniupnpdctl */
#ifdef USE_MINIUPNPDCTL
void
write_ruleset_details(int s)
{
	int proto = 0;
	unsigned short eport, iport;
	char desc[64];
	char iaddr[32];
	char rhost[32];
	unsigned int timestamp;
	u_int64_t packets;
	u_int64_t bytes;
	int i = 0;
	int lookup_result;
	int lookup_errno;
	int error_number;
	char buffer[256];
	int n;

	write(s, "Ruleset :\n", 10);
	for (;;) {
		errno = 0;
		lookup_result = get_redirect_rule_by_index(
			i, 0/*ifname*/, &eport, iaddr, sizeof(iaddr),
			&iport, &proto, desc, sizeof(desc),
			rhost, sizeof(rhost), &timestamp, &packets, &bytes);
		lookup_errno = errno;
		if (lookup_result < 0) {
			if (miniupnpd_redirect_query_is_backend_error(
				    lookup_result, lookup_errno)) {
				error_number = lookup_errno ? lookup_errno : EIO;
				syslog(LOG_ERR,
				       "miniupnpdctl: ruleset snapshot incomplete after %d entries: %s",
				       i, strerror(error_number));
				n = snprintf(buffer, sizeof(buffer),
				             "Ruleset incomplete after %d entries: %s\n",
				             i, strerror(error_number));
				if (n > 0) {
					if (n >= (int)sizeof(buffer))
						n = (int)sizeof(buffer) - 1;
					(void)write(s, buffer, (size_t)n);
				}
			}
			break;
		}
		n = snprintf(buffer, sizeof(buffer),
		             "%2d %s %s:%hu->%s:%hu "
		             "'%s' %u %" PRIu64 " %" PRIu64 "\n",
		             i, proto_itoa(proto), rhost,
		             eport, iaddr, iport, desc, timestamp, packets, bytes);
		if (n > 0) {
			if (n >= (int)sizeof(buffer))
				n = (int)sizeof(buffer) - 1;
			(void)write(s, buffer, (size_t)n);
		}
		i++;
	}
}
#endif

