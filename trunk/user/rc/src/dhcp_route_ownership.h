/* SPDX-License-Identifier: GPL-2.0 */
#ifndef PADAVAN_DHCP_ROUTE_OWNERSHIP_H
#define PADAVAN_DHCP_ROUTE_OWNERSHIP_H

#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <net/if.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include "rc_io_retry_policy.h"
#include "config_file_sync.h"

#ifndef DHCP_ROUTE_OWNERSHIP_FLOCK
#define DHCP_ROUTE_OWNERSHIP_FLOCK flock
#endif

#ifndef DHCP_ROUTE_OWNERSHIP_FGETS
#define DHCP_ROUTE_OWNERSHIP_FGETS fgets
#endif

#ifndef DHCP_ROUTE_OWNERSHIP_FERROR
#define DHCP_ROUTE_OWNERSHIP_FERROR ferror
#endif

#define DHCP_ROUTE_OWNERSHIP_MAX_RECORDS 512U
#define DHCP_ROUTE_OWNERSHIP_MAGIC "PADAVAN-DHCP-ROUTES 2"

struct dhcp_route_ownership_entry {
	char ifname[IFNAMSIZ];
	char owner[16];
	int metric;
	char destination[INET_ADDRSTRLEN];
	char gateway[INET_ADDRSTRLEN];
	char netmask[INET_ADDRSTRLEN];
};

typedef int (*dhcp_route_ownership_operation)(
	void *context, const struct dhcp_route_ownership_entry *entry);

static inline int
dhcp_route_ownership_ifname_is_valid(const char *ifname)
{
	const unsigned char *p = (const unsigned char *)ifname;
	size_t length = 0;

	if (!p || !*p)
		return 0;
	for (length = 0; length < IFNAMSIZ; ++length) {
		if (p[length] == '\0')
			return length > 0;
		if (length >= IFNAMSIZ - 1)
			return 0;
		if (!((p[length] >= 'a' && p[length] <= 'z') ||
		      (p[length] >= 'A' && p[length] <= 'Z') ||
		      (p[length] >= '0' && p[length] <= '9') ||
		      p[length] == '_' || p[length] == '.' ||
		      p[length] == ':' || p[length] == '-'))
			return 0;
	}
	return 0;
}

static inline int
dhcp_route_ownership_owner_is_valid(const char *owner)
{
	const unsigned char *p = (const unsigned char *)owner;
	size_t length = 0;

	if (!p || !*p)
		return 0;
	for (length = 0;
	     length < sizeof(((struct dhcp_route_ownership_entry *)0)->owner);
	     ++length) {
		if (p[length] == '\0')
			return length > 0 && p[length - 1U] == '_';
		if (length >= 15U)
			return 0;
		if (!((p[length] >= 'a' && p[length] <= 'z') ||
		      (p[length] >= 'A' && p[length] <= 'Z') ||
		      (p[length] >= '0' && p[length] <= '9') ||
		      p[length] == '_'))
			return 0;
	}
	return 0;
}

static inline int
dhcp_route_ownership_ipv4_is_canonical(const char *text)
{
	struct in_addr address;
	char canonical[INET_ADDRSTRLEN];

	if (!text || inet_pton(AF_INET, text, &address) != 1)
		return 0;
	if (!inet_ntop(AF_INET, &address, canonical, sizeof(canonical)))
		return 0;
	return strcmp(text, canonical) == 0;
}

static inline int
dhcp_route_ownership_entry_is_valid(
	const struct dhcp_route_ownership_entry *entry)
{
	return entry != NULL &&
	       memchr(entry->ifname, '\0', sizeof(entry->ifname)) != NULL &&
	       memchr(entry->owner, '\0', sizeof(entry->owner)) != NULL &&
	       memchr(entry->destination, '\0', sizeof(entry->destination)) != NULL &&
	       memchr(entry->gateway, '\0', sizeof(entry->gateway)) != NULL &&
	       memchr(entry->netmask, '\0', sizeof(entry->netmask)) != NULL &&
	       dhcp_route_ownership_ifname_is_valid(entry->ifname) &&
	       dhcp_route_ownership_owner_is_valid(entry->owner) &&
	       entry->metric >= 0 && entry->metric < INT_MAX &&
	       dhcp_route_ownership_ipv4_is_canonical(entry->destination) &&
	       dhcp_route_ownership_ipv4_is_canonical(entry->gateway) &&
	       dhcp_route_ownership_ipv4_is_canonical(entry->netmask);
}

static inline int
dhcp_route_ownership_entry_matches(
	const struct dhcp_route_ownership_entry *left,
	const struct dhcp_route_ownership_entry *right)
{
	return left && right &&
	       left->metric == right->metric &&
	       strcmp(left->ifname, right->ifname) == 0 &&
	       strcmp(left->owner, right->owner) == 0 &&
	       strcmp(left->destination, right->destination) == 0 &&
	       strcmp(left->gateway, right->gateway) == 0 &&
	       strcmp(left->netmask, right->netmask) == 0;
}

static inline int
dhcp_route_ownership_kernel_route_matches(
	const struct dhcp_route_ownership_entry *left,
	const struct dhcp_route_ownership_entry *right)
{
	/*
	 * Owner is deliberately excluded: two DHCP services can share one
	 * kernel route, and neither service may remove it while the other owns it.
	 */
	return left && right &&
	       left->metric == right->metric &&
	       strcmp(left->ifname, right->ifname) == 0 &&
	       strcmp(left->destination, right->destination) == 0 &&
	       strcmp(left->gateway, right->gateway) == 0 &&
	       strcmp(left->netmask, right->netmask) == 0;
}

/*
 * Route ownership state must live one level below a trusted sticky directory.
 * /var/run is deliberately world-writable without the sticky bit on this
 * firmware, so it cannot protect lock/manifest pathnames from replacement.
 */
static inline int
dhcp_route_ownership_parent_prepare(const char *path, int create)
{
	char parent[PATH_MAX], anchor[PATH_MAX];
	char *slash;
	struct stat st;
	size_t length;

	if (!path || path[0] != '/')
		return EINVAL;
	length = strlen(path);
	if (length >= sizeof(parent))
		return ENAMETOOLONG;
	memcpy(parent, path, length + 1U);
	slash = strrchr(parent, '/');
	if (!slash)
		return EINVAL;
	*slash = '\0';
	if (!parent[0]) {
		parent[0] = '/';
		parent[1] = '\0';
	}

	/*
	 * Restrict the state directory to one child below a root-owned sticky
	 * ancestor. This makes the final directory entry non-replaceable by
	 * other users even while the directory itself is being validated.
	 */
	memcpy(anchor, parent, strlen(parent) + 1U);
	slash = strrchr(anchor, '/');
	if (!slash)
		return EINVAL;
	if (slash == anchor)
		slash[1] = '\0';
	else
		*slash = '\0';
	if (lstat(anchor, &st) != 0)
		return errno ? errno : EIO;
	if (S_ISLNK(st.st_mode))
		return ELOOP;
	if (!S_ISDIR(st.st_mode))
		return ENOTDIR;
	if (st.st_uid != 0 ||
	    (st.st_mode & S_ISVTX) == 0 ||
	    (st.st_mode & (S_IWOTH | S_IXOTH)) != (S_IWOTH | S_IXOTH))
		return EPERM;

	if (lstat(parent, &st) != 0) {
		if (errno != ENOENT)
			return errno ? errno : EIO;
		if (!create)
			return ENOENT;
		if (mkdir(parent, S_IRWXU) != 0) {
			if (errno != EEXIST)
				return errno ? errno : EIO;
		} else if (chmod(parent, S_IRWXU) != 0) {
			return errno ? errno : EIO;
		}
		if (lstat(parent, &st) != 0)
			return errno ? errno : EIO;
	}
	if (S_ISLNK(st.st_mode))
		return ELOOP;
	if (!S_ISDIR(st.st_mode))
		return ENOTDIR;
	if (st.st_uid != geteuid())
		return EPERM;
	if ((st.st_mode & 077) != 0 ||
	    (st.st_mode & S_IRWXU) != S_IRWXU)
		return EACCES;
	return 0;
}

static inline int
dhcp_route_ownership_lock(const char *lock_path)
{
	int fd, saved_errno, parent_status;
	struct stat st;
	unsigned int interruptions = 0;

	parent_status = dhcp_route_ownership_parent_prepare(lock_path, 1);
	if (parent_status != 0) {
		errno = parent_status;
		return -1;
	}
	fd = open(lock_path, O_RDWR | O_CREAT | O_NOFOLLOW | O_CLOEXEC, 0600);
	if (fd < 0)
		return -1;
	if (fstat(fd, &st) != 0)
		goto failed;
	if (!S_ISREG(st.st_mode) || st.st_uid != geteuid() ||
	    st.st_nlink != 1 || (st.st_mode & 077) != 0) {
		errno = !S_ISREG(st.st_mode) ? EINVAL :
			(st.st_uid != geteuid() ? EPERM :
			 (st.st_nlink != 1 ? EMLINK : EACCES));
		goto failed;
	}
	while (DHCP_ROUTE_OWNERSHIP_FLOCK(fd, LOCK_EX) != 0) {
		if (rc_io_retry_on_eintr(errno, &interruptions))
			continue;
		goto failed;
	}
	return fd;

failed:
	saved_errno = errno ? errno : EIO;
	(void)close(fd);
	errno = saved_errno;
	return -1;
}

static inline int
dhcp_route_ownership_unlock(int fd)
{
	int status = 0, saved_errno = 0;

	if (fd < 0) {
		errno = EINVAL;
		return EINVAL;
	}
	if (flock(fd, LOCK_UN) != 0) {
		status = errno ? errno : EIO;
		saved_errno = status;
	}
	if (close(fd) != 0 && status == 0) {
		status = errno ? errno : EIO;
		saved_errno = status;
	}
	if (status != 0)
		errno = saved_errno;
	return status;
}

static inline int
dhcp_route_ownership_load(
	const char *path,
	struct dhcp_route_ownership_entry *entries,
	size_t capacity,
	size_t *count)
{
	int fd, status = 0, parsed;
	char extra;
	char metric_text[16], *metric_end;
	long metric_value;
	struct stat st;
	FILE *stream;
	char line[128], canonical[128];
	struct dhcp_route_ownership_entry entry;
	size_t used = 0, i;

	int parent_status;

	if (!path || !path[0] || !entries || !count || capacity == 0)
		return EINVAL;
	*count = 0;
	parent_status = dhcp_route_ownership_parent_prepare(path, 1);
	if (parent_status != 0) {
		errno = parent_status;
		return parent_status;
	}
	fd = open(path, O_RDONLY | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC);
	if (fd < 0)
		return errno == ENOENT ? 0 : (errno ? errno : EIO);
	if (fstat(fd, &st) != 0) {
		status = errno ? errno : EIO;
		goto close_fd;
	}
	if (!S_ISREG(st.st_mode) || st.st_uid != geteuid() ||
	    st.st_nlink != 1 || (st.st_mode & 077) != 0) {
		status = !S_ISREG(st.st_mode) ? EINVAL :
			(st.st_uid != geteuid() ? EPERM :
			 (st.st_nlink != 1 ? EMLINK : EACCES));
		goto close_fd;
	}
	if (st.st_size < 0 ||
	    (unsigned long long)st.st_size >
	    (unsigned long long)capacity * sizeof(line)) {
		status = EOVERFLOW;
		goto close_fd;
	}
	stream = fdopen(fd, "r");
	if (!stream) {
		status = errno ? errno : EIO;
		goto close_fd;
	}
	fd = -1;
	errno = 0;
	if (DHCP_ROUTE_OWNERSHIP_FGETS(line, sizeof(line), stream) == NULL) {
		status = DHCP_ROUTE_OWNERSHIP_FERROR(stream) ?
			(errno ? errno : EIO) : EINVAL;
		goto close_stream;
	}
	if (strcmp(line, DHCP_ROUTE_OWNERSHIP_MAGIC "\n") != 0) {
		status = EINVAL;
		goto close_stream;
	}

	for (;;) {
		char *newline;

		errno = 0;
		if (DHCP_ROUTE_OWNERSHIP_FGETS(line, sizeof(line), stream) == NULL) {
			if (DHCP_ROUTE_OWNERSHIP_FERROR(stream))
				status = errno ? errno : EIO;
			break;
		}
		newline = strchr(line, '\n');

		if (!newline || newline[1] != '\0') {
			status = EINVAL;
			goto close_stream;
		}
		*newline = '\0';
		memset(&entry, 0, sizeof(entry));
		extra = 0;
		/* Parse the metric as text: scanf("%d") has undefined overflow behavior. */
		parsed = sscanf(line, "%15s %15s %15s %15s %15s %15s %c",
				entry.ifname, entry.owner, metric_text,
				entry.destination, entry.gateway, entry.netmask,
				&extra);
		if (parsed != 6) {
			status = EINVAL;
			goto close_stream;
		}
		errno = 0;
		metric_value = strtol(metric_text, &metric_end, 10);
		if (errno == ERANGE || metric_end == metric_text ||
		    *metric_end != '\0' || metric_value < 0 ||
		    metric_value >= INT_MAX) {
			status = EINVAL;
			goto close_stream;
		}
		entry.metric = (int)metric_value;
		if (!dhcp_route_ownership_entry_is_valid(&entry)) {
			status = EINVAL;
			goto close_stream;
		}
		if (snprintf(canonical, sizeof(canonical), "%s %s %d %s %s %s",
			     entry.ifname, entry.owner, entry.metric,
			     entry.destination, entry.gateway, entry.netmask) < 0 ||
		    strcmp(canonical, line) != 0) {
			status = EINVAL;
			goto close_stream;
		}
		if (used >= capacity) {
			status = ENOSPC;
			goto close_stream;
		}
		for (i = 0; i < used; ++i) {
			if (dhcp_route_ownership_entry_matches(&entries[i], &entry)) {
				status = EEXIST;
				goto close_stream;
			}
		}
		entries[used++] = entry;
	}
close_stream:
	if (fclose(stream) != 0 && status == 0)
		status = errno ? errno : EIO;
	if (status == 0)
		*count = used;
	else
		errno = status;
	return status;

close_fd:
	if (close(fd) != 0 && status == 0)
		status = errno ? errno : EIO;
	if (status != 0)
		errno = status;
	return status;
}

static inline int
dhcp_route_ownership_save_ex(
	const char *path,
	const struct dhcp_route_ownership_entry *entries,
	size_t count,
	int *published)
{
	static const char suffix[] = ".tmp.XXXXXX";
	char *staged_path;
	struct stat st;
	FILE *stream;
	int fd = -1, status = 0, saved_errno = 0, parent_status;
	size_t path_length, i;

	if (published)
		*published = 0;
	if (!path || !path[0] || (count > 0 && !entries) ||
	    count > DHCP_ROUTE_OWNERSHIP_MAX_RECORDS)
		return EINVAL;
	parent_status = dhcp_route_ownership_parent_prepare(path, 1);
	if (parent_status != 0) {
		errno = parent_status;
		return parent_status;
	}
	if (lstat(path, &st) == 0) {
		if (!S_ISREG(st.st_mode) || st.st_uid != geteuid() ||
		    st.st_nlink != 1 || (st.st_mode & 077) != 0)
			return !S_ISREG(st.st_mode) ? EINVAL :
				(st.st_uid != geteuid() ? EPERM :
				 (st.st_nlink != 1 ? EMLINK : EACCES));
	} else if (errno != ENOENT) {
		return errno ? errno : EIO;
	}

	path_length = strlen(path);
	if (path_length > (size_t)-1 - sizeof(suffix))
		return EOVERFLOW;
	staged_path = (char *)malloc(path_length + sizeof(suffix));
	if (!staged_path)
		return ENOMEM;
	if (snprintf(staged_path, path_length + sizeof(suffix),
		     "%s%s", path, suffix) < 0) {
		status = EIO;
		goto out;
	}
	fd = mkstemp(staged_path);
	if (fd < 0) {
		status = errno ? errno : EIO;
		goto out;
	}
	if (fchmod(fd, S_IRUSR | S_IWUSR) != 0) {
		status = errno ? errno : EIO;
		goto out;
	}
	stream = fdopen(fd, "w");
	if (!stream) {
		status = errno ? errno : EIO;
		goto out;
	}
	fd = -1;
	if (fprintf(stream, "%s\n", DHCP_ROUTE_OWNERSHIP_MAGIC) < 0)
		status = errno ? errno : EIO;
	for (i = 0; status == 0 && i < count; ++i) {
		if (!dhcp_route_ownership_entry_is_valid(&entries[i])) {
			status = EINVAL;
			break;
		}
		if (fprintf(stream, "%s %s %d %s %s %s\n",
			    entries[i].ifname, entries[i].owner, entries[i].metric,
			    entries[i].destination, entries[i].gateway,
			    entries[i].netmask) < 0)
			status = errno ? errno : EIO;
	}
	if (status == 0 && fflush(stream) != 0)
		status = errno ? errno : EIO;
	if (status == 0 && config_file_sync_fd(fileno(stream)) != 0)
		status = errno ? errno : EIO;
	if (fclose(stream) != 0 && status == 0)
		status = errno ? errno : EIO;
	if (status != 0)
		goto out;
	if (rename(staged_path, path) != 0) {
		status = errno ? errno : EIO;
		goto out;
	}
	/* The complete new manifest is now visible, even if dir fsync fails. */
	if (published)
		*published = 1;
	/* Persist the directory entry as well as the manifest's file contents. */
	if (config_file_sync_parent(path) != 0) {
		status = errno ? errno : EIO;
		goto out;
	}

out:
	saved_errno = errno;
	if (fd >= 0)
		(void)close(fd);
	if (status != 0)
		(void)unlink(staged_path);
	free(staged_path);
	if (status != 0)
		errno = saved_errno ? saved_errno : status;
	return status;
}

static inline int
dhcp_route_ownership_save(
	const char *path,
	const struct dhcp_route_ownership_entry *entries,
	size_t count)
{
	return dhcp_route_ownership_save_ex(path, entries, count, NULL);
}

/*
 * Record only routes newly created by this DHCP owner. EEXIST remains an
 * idempotent install result, but an untracked pre-existing route is never
 * claimed and therefore cannot be deleted by a later DHCP teardown.
 */
static inline int
dhcp_route_ownership_add_ex(
	const char *path,
	const struct dhcp_route_ownership_entry *entry,
	dhcp_route_ownership_operation add_operation,
	dhcp_route_ownership_operation delete_operation,
	void *context,
	int *rollback_status)
{
	struct dhcp_route_ownership_entry entries[DHCP_ROUTE_OWNERSHIP_MAX_RECORDS];
	char *lock_path;
	size_t count = 0, i, path_length;
	int lock_fd = -1, status, saved_errno, delete_status;
	int shared_route = 0, manifest_published = 0;

	if (rollback_status)
		*rollback_status = 0;
	if (!path || !path[0] || !dhcp_route_ownership_entry_is_valid(entry) ||
	    !add_operation || !delete_operation)
		return EINVAL;
	path_length = strlen(path);
	if (path_length > (size_t)-1 - sizeof(".lock"))
		return EOVERFLOW;
	lock_path = (char *)malloc(path_length + sizeof(".lock"));
	if (!lock_path)
		return ENOMEM;
	(void)snprintf(lock_path, path_length + sizeof(".lock"), "%s.lock", path);
	lock_fd = dhcp_route_ownership_lock(lock_path);
	free(lock_path);
	if (lock_fd < 0)
		return errno ? errno : EIO;

	status = dhcp_route_ownership_load(path, entries,
					   DHCP_ROUTE_OWNERSHIP_MAX_RECORDS,
					   &count);
	if (status != 0)
		goto out;
	for (i = 0; i < count; ++i) {
		if (dhcp_route_ownership_entry_matches(&entries[i], entry))
			break;
		if (strcmp(entries[i].owner, entry->owner) != 0 &&
		    dhcp_route_ownership_kernel_route_matches(&entries[i], entry))
			shared_route = 1;
	}
	/*
	 * Do not install a route that cannot be recorded. This check must happen
	 * before the kernel side effect; a best-effort delete after ENOSPC could
	 * itself fail and leave an untracked route behind.
	 */
	if (i == count && count >= DHCP_ROUTE_OWNERSHIP_MAX_RECORDS) {
		status = ENOSPC;
		goto out;
	}
	status = add_operation(context, entry);
	if (status == EEXIST) {
		if (i < count) {
			/* The same owner already has this exact manifest record. */
			status = 0;
			goto out;
		}
		if (!shared_route) {
			/* An untracked pre-existing route belongs to somebody else. */
			status = 0;
			goto out;
		}

		/*
		 * A different DHCP owner already tracks this exact kernel route.
		 * Record this owner too, but never roll back the shared route if
		 * persisting the additional reference fails.
		 */
		entries[count++] = *entry;
		status = dhcp_route_ownership_save(path, entries, count);
		goto out;
	}
	if (status != 0 || i < count)
		goto out;
	entries[count++] = *entry;
	status = dhcp_route_ownership_save_ex(
		path, entries, count, &manifest_published);
	if (status != 0) {
		saved_errno = status;
		/*
		 * A shared route must remain for its existing manifest owner. If
		 * rename already published this entry, retain the new route too:
		 * rolling it back would leave a stale manifest owner that could
		 * later delete an unrelated route with the same tuple. A failed
		 * parent-directory fsync is still reported to the caller, but it
		 * is not a pre-publication failure.
		 */
		if (!shared_route && !manifest_published) {
			delete_status = delete_operation(context, entry);
			if (rollback_status && delete_status != 0 &&
			    delete_status != ESRCH && delete_status != ENOENT)
				*rollback_status = delete_status;
		}
		status = saved_errno;
	}

out:
	if (lock_fd >= 0) {
		saved_errno = dhcp_route_ownership_unlock(lock_fd);
		if (status == 0 && saved_errno != 0)
			status = saved_errno;
	}
	return status;
}

static inline int
dhcp_route_ownership_add(
	const char *path,
	const struct dhcp_route_ownership_entry *entry,
	dhcp_route_ownership_operation add_operation,
	dhcp_route_ownership_operation delete_operation,
	void *context)
{
	return dhcp_route_ownership_add_ex(
		path, entry, add_operation, delete_operation, context, NULL);
}

/*
 * Teardown selects the DHCP service owner, not its current interface or metric:
 * either may have changed since the previous lease. Failed deletes remain
 * recorded for a later retry; absent routes are complete.
 */
static inline int
dhcp_route_ownership_cleanup_snapshot_ex(
	const char *path,
	const char *owner,
	dhcp_route_ownership_operation add_operation,
	dhcp_route_ownership_operation delete_operation,
	void *context,
	struct dhcp_route_ownership_entry **snapshot_entries,
	size_t *snapshot_count,
	int *rollback_status)
{
	struct dhcp_route_ownership_entry entries[DHCP_ROUTE_OWNERSHIP_MAX_RECORDS];
	struct dhcp_route_ownership_entry remaining[DHCP_ROUTE_OWNERSHIP_MAX_RECORDS];
	struct dhcp_route_ownership_entry deleted[DHCP_ROUTE_OWNERSHIP_MAX_RECORDS];
	struct dhcp_route_ownership_entry *snapshot = NULL;
	char *lock_path;
	size_t count = 0, kept = 0, deleted_count = 0, snapshot_used = 0;
	size_t i, j, path_length;
	int lock_fd = -1, status, delete_status, save_status, restore_status, saved_errno;
	int shared_route, manifest_published = 0;

	if (rollback_status)
		*rollback_status = 0;
	if (snapshot_entries)
		*snapshot_entries = NULL;
	if (snapshot_count)
		*snapshot_count = 0;
	if ((snapshot_entries == NULL) != (snapshot_count == NULL) ||
	    !path || !path[0] ||
	    !dhcp_route_ownership_owner_is_valid(owner) || !delete_operation)
		return EINVAL;
	path_length = strlen(path);
	if (path_length > (size_t)-1 - sizeof(".lock"))
		return EOVERFLOW;
	lock_path = (char *)malloc(path_length + sizeof(".lock"));
	if (!lock_path)
		return ENOMEM;
	(void)snprintf(lock_path, path_length + sizeof(".lock"), "%s.lock", path);
	lock_fd = dhcp_route_ownership_lock(lock_path);
	free(lock_path);
	if (lock_fd < 0)
		return errno ? errno : EIO;

	status = dhcp_route_ownership_load(path, entries,
					   DHCP_ROUTE_OWNERSHIP_MAX_RECORDS,
					   &count);
	if (status != 0)
		goto out;

	/*
	 * Saved DHCP option strings do not prove installed state: they may
	 * remain after dynamic-route installation is disabled. Copy only this
	 * owner's manifest entries under the cleanup lock and before the first
	 * kernel mutation, providing an immutable rollback image.
	 */
	if (snapshot_entries) {
		for (i = 0; i < count; ++i) {
			if (strcmp(entries[i].owner, owner) == 0)
				++snapshot_used;
		}
		if (snapshot_used != 0) {
			snapshot = (struct dhcp_route_ownership_entry *)malloc(
				snapshot_used * sizeof(*snapshot));
			if (!snapshot) {
				status = ENOMEM;
				goto out;
			}
			snapshot_used = 0;
			for (i = 0; i < count; ++i) {
				if (strcmp(entries[i].owner, owner) == 0)
					snapshot[snapshot_used++] = entries[i];
			}
		}
		*snapshot_entries = snapshot;
		*snapshot_count = snapshot_used;
	}
	status = 0;
	for (i = 0; i < count; ++i) {
		if (strcmp(entries[i].owner, owner) != 0) {
			remaining[kept++] = entries[i];
			continue;
		}
		/*
		 * Drop this owner's reference without deleting the kernel route
		 * while any other owner still records the same route tuple.
		 */
		shared_route = 0;
		for (j = 0; j < count; ++j) {
			if (i != j && strcmp(entries[j].owner, owner) != 0 &&
			    dhcp_route_ownership_kernel_route_matches(
				    &entries[i], &entries[j])) {
				shared_route = 1;
				break;
			}
		}
		if (shared_route)
			continue;

		delete_status = delete_operation(context, &entries[i]);
		if (delete_status == 0) {
			deleted[deleted_count++] = entries[i];
			continue;
		}
		if (delete_status == ESRCH || delete_status == ENOENT) {
			/*
			 * This owner row was stale: the route was already absent before
			 * teardown. Do not include it in the rollback image, or a later
			 * failure on another route would resurrect it.
			 */
			if (snapshot) {
				for (j = 0; j < snapshot_used; ++j) {
					if (!dhcp_route_ownership_entry_matches(
						    &snapshot[j], &entries[i]))
						continue;
					if (j + 1U < snapshot_used)
						memmove(&snapshot[j], &snapshot[j + 1U],
							(snapshot_used - j - 1U) *
							sizeof(*snapshot));
					--snapshot_used;
					break;
				}
			}
			continue;
		}
		if (status == 0)
			status = delete_status;
		remaining[kept++] = entries[i];
	}
	save_status = dhcp_route_ownership_save_ex(
		path, remaining, kept, &manifest_published);
	if (save_status != 0) {
		/*
		 * If the staged manifest never became visible, the old manifest
		 * still claims every route we just deleted. Restore those routes
		 * before releasing the manifest lock so another owner cannot
		 * inherit a stale ownership record and later delete its route.
		 *
		 * A post-rename directory-sync error is different: the new
		 * manifest is already visible, so its route removals must remain.
		 */
		if (!manifest_published && add_operation) {
			for (i = deleted_count; i > 0; --i) {
				restore_status = add_operation(
					context, &deleted[i - 1U]);
				if (restore_status != 0 && restore_status != EEXIST &&
				    rollback_status && *rollback_status == 0)
					*rollback_status = restore_status;
			}
		}
		if (status == 0)
			status = save_status;
	}

out:
	if (snapshot_count)
		*snapshot_count = snapshot_used;
	if (lock_fd >= 0) {
		saved_errno = dhcp_route_ownership_unlock(lock_fd);
		if (status == 0 && saved_errno != 0)
			status = saved_errno;
	}
	return status;
}

static inline int
dhcp_route_ownership_cleanup_ex(
	const char *path,
	const char *owner,
	dhcp_route_ownership_operation add_operation,
	dhcp_route_ownership_operation delete_operation,
	void *context,
	int *rollback_status)
{
	return dhcp_route_ownership_cleanup_snapshot_ex(
		path, owner, add_operation, delete_operation, context,
		NULL, NULL, rollback_status);
}

static inline int
dhcp_route_ownership_cleanup(
	const char *path,
	const char *owner,
	dhcp_route_ownership_operation delete_operation,
	void *context)
{
	return dhcp_route_ownership_cleanup_ex(
		path, owner, NULL, delete_operation, context, NULL);
}


#endif /* PADAVAN_DHCP_ROUTE_OWNERSHIP_H */
