/* vi: set sw=4 ts=4: */
/*
 * tiny fuser implementation
 *
 * Copyright 2004 Tony J. White
 *
 * Licensed under GPLv2, see file LICENSE in this source tree.
 */

//usage:#define fuser_trivial_usage
//usage:       "[OPTIONS] FILE or PORT/PROTO"
//usage:#define fuser_full_usage "\n\n"
//usage:       "Find processes which use FILEs or PORTs\n"
//usage:     "\n	-m	Find processes which use same fs as FILEs"
//usage:     "\n	-4,-6	Search only IPv4/IPv6 space"
//usage:     "\n	-s	Don't display PIDs"
//usage:     "\n	-k	Kill found processes"
//usage:     "\n	-SIGNAL	Signal to send (default: KILL)"

#include "libbb.h"
#include "fuser_scan_policy.h"
#include "procps_pidlist_policy.h"

#define MAX_LINE 255

#define OPTION_STRING "mks64"
enum {
	OPT_MOUNT  = (1 << 0),
	OPT_KILL   = (1 << 1),
	OPT_SILENT = (1 << 2),
	OPT_IP6    = (1 << 3),
	OPT_IP4    = (1 << 4),
};

typedef struct inode_list {
	struct inode_list *next;
	ino_t inode;
	dev_t dev;
} inode_list;

struct fuser_pid_match {
	pid_t pid;
	unsigned long long start_time;
};

struct globals {
	int recursion_depth;
	pid_t mypid;
	inode_list *inode_list_head;
	smallint kill_failed;
	int killsig;
	int scan_failed;
	int non_init_pid_seen;
	struct fuser_pid_match *matched_pids;
	unsigned int matched_pid_count;
	unsigned int matched_pid_capacity;
} FIX_ALIASING;
#define G (*(struct globals*)&bb_common_bufsiz1)
#define INIT_G() do { \
	G.recursion_depth = 0; \
	G.mypid = getpid(); \
	G.inode_list_head = NULL; \
	G.kill_failed = 0; \
	G.killsig = SIGKILL; \
	G.scan_failed = 0; \
	G.non_init_pid_seen = 0; \
	G.matched_pid_count = 0; \
	G.matched_pid_capacity = 1; \
	G.matched_pids = xzalloc(sizeof(*G.matched_pids)); \
} while (0)

static void add_inode(const struct stat *st)
{
	inode_list **curr = &G.inode_list_head;

	while (*curr) {
		if ((*curr)->dev == st->st_dev
		 && (*curr)->inode == st->st_ino
		) {
			return;
		}
		curr = &(*curr)->next;
	}

	*curr = xzalloc(sizeof(inode_list));
	(*curr)->dev = st->st_dev;
	(*curr)->inode = st->st_ino;
}

static smallint search_dev_inode(const struct stat *st)
{
	inode_list *ilist = G.inode_list_head;

	while (ilist) {
		if (ilist->dev == st->st_dev) {
			if (option_mask32 & OPT_MOUNT)
				return 1;
			if (ilist->inode == st->st_ino)
				return 1;
		}
		ilist = ilist->next;
	}
	return 0;
}

static int remember_pid(pid_t pid, unsigned long long start_time)
{
	struct fuser_pid_match *grown;
	size_t new_capacity;

	if (G.matched_pid_count == (unsigned int)-1) {
		errno = EOVERFLOW;
		return -1;
	}
	if (G.matched_pid_count >= G.matched_pid_capacity) {
		if (!fuser_scan_next_capacity(G.matched_pid_capacity,
					      G.matched_pid_count,
					      sizeof(*G.matched_pids),
					      &new_capacity)) {
			errno = EOVERFLOW;
			return -1;
		}
		grown = (struct fuser_pid_match *)realloc(
			G.matched_pids, new_capacity * sizeof(*G.matched_pids));
		if (!grown) {
			errno = ENOMEM;
			return -1;
		}
		G.matched_pids = grown;
		G.matched_pid_capacity = (unsigned int)new_capacity;
	}
	G.matched_pids[G.matched_pid_count].pid = pid;
	G.matched_pids[G.matched_pid_count].start_time = start_time;
	G.matched_pid_count++;
	return 0;
}

/*
 * /proc/PID/stat is small, but bound EINTR retries so a signal storm cannot
 * stall a destructive scan forever. Only ENOENT/ESRCH mean the task vanished.
 */
static int read_pid_start_time(pid_t pid, unsigned long long *start_time)
{
	char filename[64];
	char buffer[4096];
	int fd, saved_error = 0, close_error;
	int path_length;
	unsigned int interruptions = 0;
	size_t used = 0;

	path_length = snprintf(filename, sizeof(filename), "/proc/%u/stat",
			       (unsigned)pid);
	if (path_length < 0 || path_length >= (int)sizeof(filename)) {
		errno = ENAMETOOLONG;
		return -1;
	}
	fd = open(filename, O_RDONLY);
	if (fd < 0) {
		saved_error = errno ? errno : EIO;
		if (fuser_scan_error_is_gone(saved_error))
			return 0;
		errno = saved_error;
		return -1;
	}

	for (;;) {
		ssize_t length = read(fd, buffer + used, sizeof(buffer) - 1U - used);

		if (length < 0) {
			if (errno == EINTR && interruptions < 8U) {
				interruptions++;
				continue;
			}
			saved_error = errno ? errno : EIO;
			break;
		}
		interruptions = 0;
		if (length == 0)
			break;
		used += (size_t)length;
		if (used == sizeof(buffer) - 1U) {
			saved_error = EOVERFLOW;
			break;
		}
	}
	if (close(fd) != 0) {
		close_error = errno ? errno : EIO;
		if (saved_error == 0)
			saved_error = close_error;
	}
	if (saved_error != 0) {
		errno = saved_error;
		if (fuser_scan_error_is_gone(saved_error))
			return 0;
		return -1;
	}
	if (used == 0 ||
	    !fuser_scan_parse_start_time(buffer, used, pid, start_time)) {
		errno = EPROTO;
		return -1;
	}
	return 1;
}

/* Verify the whole staged inventory before allowing the first signal. */
static int validate_staged_pid_generations(void)
{
	unsigned int read_index, write_index = 0;

	for (read_index = 0; read_index < G.matched_pid_count; read_index++) {
		unsigned long long current_start_time;
		int status = read_pid_start_time(G.matched_pids[read_index].pid,
						&current_start_time);

		if (status == 0)
			continue;
		if (status < 0)
			return -1;
		if (current_start_time != G.matched_pids[read_index].start_time) {
			errno = EAGAIN;
			return -1;
		}
		G.matched_pids[write_index++] = G.matched_pids[read_index];
	}
	G.matched_pid_count = write_index;
	return 0;
}

enum {
	PROC_NET = 0,
	PROC_DIR,
	PROC_DIR_LINKS,
	PROC_SUBDIR_LINKS,
};

static enum fuser_scan_result
scan_proc_net_or_maps(const char *path, unsigned port)
{
	FILE *f;
	char line[MAX_LINE + 1], addr[68];
	int major, minor, r, saved_error = 0;
	long long uint64_inode;
	unsigned tmp_port;
	enum fuser_scan_result retval;
	struct stat statbuf;
	const char *fmt;
	void *fag, *sag;

	f = fopen_for_read(path);
	if (!f) {
		if (G.recursion_depth != PROC_NET &&
		    (errno == ENOENT || errno == ESRCH))
			return FUSER_SCAN_EMPTY;
		return FUSER_SCAN_ERROR;
	}

	if (G.recursion_depth == PROC_NET) {
		int fd, stat_status = 0, close_status = 0;
		int socket_error = 0, stat_error = 0, close_error = 0;

		errno = 0;
		fd = socket(AF_INET, SOCK_DGRAM, 0);
		if (fd < 0) {
			socket_error = errno;
		} else {
			errno = 0;
			stat_status = fstat(fd, &statbuf);
			if (stat_status != 0)
				stat_error = errno;
			errno = 0;
			close_status = close(fd);
			if (close_status != 0)
				close_error = errno;
		}
		saved_error = fuser_scan_socket_setup_error(
			fd, socket_error, stat_status, stat_error,
			close_status, close_error);
		if (saved_error != 0) {
			errno = 0;
			if (fclose(f) != 0)
				saved_error = fuser_scan_preserve_error(saved_error, errno);
			errno = saved_error;
			return FUSER_SCAN_ERROR;
		}
		fmt = "%*d: %64[0-9A-Fa-f]:%x %*x:%*x %*x "
			"%*x:%*x %*x:%*x %*x %*d %*d %llu";
		fag = addr;
		sag = &tmp_port;
	} else {
		fmt = "%*s %*s %*s %x:%x %llu";
		fag = &major;
		sag = &minor;
	}

	retval = FUSER_SCAN_EMPTY;
	for (;;) {
		errno = 0;
		if (!fgets(line, MAX_LINE, f))
			break;
		r = sscanf(line, fmt, fag, sag, &uint64_inode);
		if (r != 3)
			continue;
		statbuf.st_ino = uint64_inode;
		if (G.recursion_depth == PROC_NET) {
			r = strlen(addr);
			if (r == 8 && (option_mask32 & OPT_IP6))
				continue;
			if (r > 8 && (option_mask32 & OPT_IP4))
				continue;
			if (tmp_port == port)
				add_inode(&statbuf);
		} else if (major != 0 && minor != 0 && statbuf.st_ino != 0) {
			statbuf.st_dev = makedev(major, minor);
			retval = fuser_scan_result_merge(
				retval, search_dev_inode(&statbuf)
					? FUSER_SCAN_MATCH : FUSER_SCAN_EMPTY);
			if (retval == FUSER_SCAN_MATCH)
				break;
		}
	}
	if (ferror(f)) {
		saved_error = fuser_scan_preserve_error(saved_error, errno);
		retval = FUSER_SCAN_ERROR;
	}
	errno = 0;
	if (fclose(f) != 0) {
		saved_error = fuser_scan_preserve_error(saved_error, errno);
		retval = FUSER_SCAN_ERROR;
	}
	if (saved_error != 0)
		errno = saved_error;
	return retval;
}

static enum fuser_scan_result scan_recursive(const char *path)
{
	DIR *d;
	struct dirent *d_ent;
	int stop_scan = 0;
	int scan_error = 0;
	enum fuser_scan_result retval = FUSER_SCAN_EMPTY;

	d = opendir(path);
	if (d == NULL) {
		if (G.recursion_depth != PROC_NET &&
		    (errno == ENOENT || errno == ESRCH || errno == ENOTDIR))
			return FUSER_SCAN_EMPTY;
		return FUSER_SCAN_ERROR;
	}

	G.recursion_depth++;
	while (!stop_scan) {
		struct stat statbuf;
		pid_t pid;
		unsigned long long start_time;
		int identity_status;
		char *subpath;
		enum fuser_scan_result child_result;

		errno = 0;
		d_ent = readdir(d);
		if (d_ent == NULL) {
			if (errno != 0) {
				scan_error = fuser_scan_preserve_error(scan_error, errno);
				retval = FUSER_SCAN_ERROR;
			}
			break;
		}
		subpath = concat_subpath_file(path, d_ent->d_name);
		if (subpath == NULL)
			continue;

		switch (G.recursion_depth) {
		case PROC_DIR:
			pid = (pid_t)bb_strtou(d_ent->d_name, NULL, 10);
			if (errno != 0 || pid <= 0)
				break;
			if (procps_pidlist_inventory_counts_pid(pid, G.mypid))
				G.non_init_pid_seen = 1;
			if (pid == G.mypid)
				break;
			start_time = 0;
			if (option_mask32 & OPT_KILL) {
				identity_status = read_pid_start_time(pid, &start_time);
				if (identity_status == 0)
					break; /* process exited during /proc enumeration */
				if (identity_status < 0) {
					scan_error = fuser_scan_preserve_error(scan_error, errno);
					retval = FUSER_SCAN_ERROR;
					break;
				}
			}
			/* Keep the process generation for validation before signalling. */
			child_result = scan_recursive(subpath);
			if (child_result == FUSER_SCAN_ERROR) {
				scan_error = fuser_scan_preserve_error(scan_error, errno);
				retval = FUSER_SCAN_ERROR;
				break;
			}
			if (child_result == FUSER_SCAN_MATCH) {
				if (option_mask32 & OPT_KILL) {
					unsigned long long after_start_time;
					identity_status = read_pid_start_time(pid, &after_start_time);
					if (identity_status == 0)
						break; /* process disappeared while its links were scanned */
					if (identity_status < 0 ||
					    after_start_time != start_time) {
						if (identity_status > 0)
							errno = EAGAIN;
						scan_error = fuser_scan_preserve_error(scan_error, errno);
						retval = FUSER_SCAN_ERROR;
						break;
					}
				}
				if (remember_pid(pid, start_time) != 0) {
					scan_error = fuser_scan_preserve_error(scan_error, errno);
					retval = FUSER_SCAN_ERROR;
					break;
				}
				retval = fuser_scan_result_merge(retval, child_result);
			}
			break;

		case PROC_DIR_LINKS:
			switch (
				index_in_substrings(
					"cwd"  "\0" "exe"  "\0"
					"root" "\0" "fd"   "\0"
					"lib"  "\0" "mmap" "\0"
					"maps" "\0",
					d_ent->d_name
				)
			) {
			enum {
				CWD_LINK,
				EXE_LINK,
				ROOT_LINK,
				FD_DIR_LINKS,
				LIB_DIR_LINKS,
				MMAP_DIR_LINKS,
				MAPS,
			};
			case CWD_LINK:
			case EXE_LINK:
			case ROOT_LINK:
				goto scan_link;
			case FD_DIR_LINKS:
			case LIB_DIR_LINKS:
			case MMAP_DIR_LINKS:
				child_result = scan_recursive(subpath);
				if (child_result == FUSER_SCAN_ERROR)
					scan_error = fuser_scan_preserve_error(scan_error, errno);
				retval = fuser_scan_result_merge(retval, child_result);
				stop_scan = child_result != FUSER_SCAN_EMPTY;
				break;
			case MAPS:
				child_result = scan_proc_net_or_maps(subpath, 0);
				if (child_result == FUSER_SCAN_ERROR)
					scan_error = fuser_scan_preserve_error(scan_error, errno);
				retval = fuser_scan_result_merge(retval, child_result);
				stop_scan = child_result != FUSER_SCAN_EMPTY;
				break;
			default:
				break;
			}
			break;
		case PROC_SUBDIR_LINKS:
  scan_link:
			if (stat(subpath, &statbuf) < 0) {
				if (errno != ENOENT && errno != ESRCH) {
					scan_error = fuser_scan_preserve_error(scan_error, errno);
					retval = FUSER_SCAN_ERROR;
				}
				break;
			}
			if (search_dev_inode(&statbuf)) {
				retval = fuser_scan_result_merge(retval, FUSER_SCAN_MATCH);
				stop_scan = 1;
			}
			break;
		default:
			break;
		}
		free(subpath);
	}
	errno = 0;
	if (closedir(d) != 0) {
		scan_error = fuser_scan_preserve_error(scan_error, errno);
		retval = FUSER_SCAN_ERROR;
	}
	G.recursion_depth--;
	if (retval == FUSER_SCAN_ERROR)
		errno = scan_error ? scan_error : EIO;
	return retval;
}

/* Re-scan one PID's resource references with the /proc/<pid> recursion level. */
static enum fuser_scan_result scan_pid_target_references(pid_t pid)
{
	char path[64];
	int path_length, saved_depth = G.recursion_depth;
	enum fuser_scan_result result;

	path_length = snprintf(path, sizeof(path), "/proc/%u", (unsigned)pid);
	if (pid <= 0 || path_length < 0 || path_length >= (int)sizeof(path)) {
		errno = pid <= 0 ? EINVAL : ENAMETOOLONG;
		return FUSER_SCAN_ERROR;
	}

	/* scan_recursive() increments depth before inspecting each directory. */
	G.recursion_depth = PROC_DIR;
	result = scan_recursive(path);
	G.recursion_depth = saved_depth;
	return result;
}

/* Return 1 if this exact process generation still references a target inode. */
static int fuser_pid_still_matches_target(pid_t pid,
					  unsigned long long expected_start_time)
{
	unsigned long long current_start_time;
	enum fuser_scan_result target_result;
	int status;

	status = read_pid_start_time(pid, &current_start_time);
	if (status == 0) {
		errno = 0;
		return 0;
	}
	if (status < 0)
		return -1;
	if (current_start_time != expected_start_time) {
		errno = EAGAIN;
		return -1;
	}

	target_result = scan_pid_target_references(pid);
	if (target_result == FUSER_SCAN_ERROR)
		return -1;

	/* Ensure the PID still belongs to the same task after the link walk. */
	status = read_pid_start_time(pid, &current_start_time);
	if (status == 0) {
		errno = 0;
		return 0;
	}
	if (status < 0)
		return -1;
	if (current_start_time != expected_start_time) {
		errno = EAGAIN;
		return -1;
	}

	if (target_result == FUSER_SCAN_EMPTY) {
		errno = 0;
		return 0;
	}
	errno = 0;
	return 1;
}

/* Revalidate all file/resource predicates before the first destructive signal. */
static int validate_staged_pid_matches(void)
{
	unsigned int read_index, write_index = 0;

	for (read_index = 0; read_index < G.matched_pid_count; read_index++) {
		int status = fuser_pid_still_matches_target(
			G.matched_pids[read_index].pid,
			G.matched_pids[read_index].start_time);

		if (status == 0)
			continue;
		if (status < 0)
			return -1;
		G.matched_pids[write_index++] = G.matched_pids[read_index];
	}
	G.matched_pid_count = write_index;
	return 0;
}

int fuser_main(int argc, char **argv) MAIN_EXTERNALLY_VISIBLE;
int fuser_main(int argc UNUSED_PARAM, char **argv)
{
	char **pp;
	unsigned int i;
	enum fuser_scan_result scan_result;

	INIT_G();

	/* Handle -SIGNAL. Oh my... */
	pp = argv;
	while (*++pp) {
		int sig;
		char *arg = *pp;

		if (arg[0] != '-')
			continue;
		if (arg[1] == '-' && arg[2] == '\0') /* "--" */
			break;
		if ((arg[1] == '4' || arg[1] == '6') && arg[2] == '\0')
			continue; /* it's "-4" or "-6" */
		sig = get_signum(&arg[1]);
		if (sig < 0)
			continue;
		/* "-SIGNAL" option found. Remove it and bail out */
		G.killsig = sig;
		do {
			pp[0] = arg = pp[1];
			pp++;
		} while (arg);
		break;
	}

	opt_complementary = "-1"; /* at least one param */
	getopt32(argv, OPTION_STRING);
	argv += optind;

	pp = argv;
	while (*pp) {
		/* parse net arg */
		unsigned port;
		enum fuser_network_protocol protocol;
		const char *protocol_name;
		char path[sizeof("/proc/net/TCP6")];

		if (fuser_scan_parse_network_target(*pp, &port, &protocol) &&
		    (protocol_name = fuser_scan_network_protocol_name(protocol)) != NULL) {
			snprintf(path, sizeof(path), "/proc/net/%s", protocol_name);
			if (access(path, R_OK) == 0) {
				/* Only an exact PORT/PROTO token can select a proc-net table. */
				if (scan_proc_net_or_maps(path, port) == FUSER_SCAN_ERROR)
					G.scan_failed = 1;
				pp++;
				continue;
			}
		}

		/* Preserve file-target handling when the argument is not an accessible net target. */
		{
			struct stat statbuf;
			xstat(*pp, &statbuf);
			add_inode(&statbuf);
		}
		pp++;
	}

	scan_result = scan_recursive("/proc");
	if (G.scan_failed)
		scan_result = FUSER_SCAN_ERROR;
	scan_result = fuser_scan_require_non_init_inventory(
		scan_result, G.non_init_pid_seen);
	if (scan_result == FUSER_SCAN_MATCH && (option_mask32 & OPT_KILL)) {
		if (validate_staged_pid_generations() != 0 ||
		    validate_staged_pid_matches() != 0)
			scan_result = FUSER_SCAN_ERROR;
		else if (G.matched_pid_count == 0)
			scan_result = FUSER_SCAN_EMPTY;
	}
	if (scan_result == FUSER_SCAN_ERROR) {
		if (option_mask32 & OPT_KILL) {
			bb_error_msg("process scan incomplete; no processes signalled");
		} else {
			if (!(option_mask32 & OPT_SILENT)) {
				for (i = 0; i < G.matched_pid_count; i++)
					printf("%d ", (int)G.matched_pids[i].pid);
				if (G.matched_pid_count != 0)
					bb_putchar('\n');
			}
			bb_error_msg("process scan incomplete; results may be partial");
		}
		free(G.matched_pids);
		return EXIT_FAILURE;
	}

	if (fuser_scan_may_signal(scan_result)) {
		for (i = 0; i < G.matched_pid_count; i++) {
			if (option_mask32 & OPT_KILL) {
				int match_status = fuser_pid_still_matches_target(
					G.matched_pids[i].pid,
					G.matched_pids[i].start_time);

				if (match_status == 0)
					continue; /* process no longer references the requested target */
				if (match_status < 0) {
					bb_perror_msg("cannot revalidate pid %d before signal",
						      (int)G.matched_pids[i].pid);
					G.kill_failed = 1;
					break;
				}
				if (kill(G.matched_pids[i].pid, G.killsig) != 0) {
					bb_perror_msg("kill pid %d", (int)G.matched_pids[i].pid);
					G.kill_failed = 1;
				}
			}
			if (!(option_mask32 & OPT_SILENT))
				printf("%d ", (int)G.matched_pids[i].pid);
		}
		if (!(option_mask32 & OPT_SILENT))
			bb_putchar('\n');
		free(G.matched_pids);
		return G.kill_failed;
	}

	free(G.matched_pids);
	return EXIT_FAILURE;
}
