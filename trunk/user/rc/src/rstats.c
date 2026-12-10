/*

	rstats
	Copyright (C) 2006-2009 Jonathan Zarate


	This program is free software; you can redistribute it and/or
	modify it under the terms of the GNU General Public License
	as published by the Free Software Foundation; either version 2
	of the License, or (at your option) any later version.

	This program is distributed in the hope that it will be useful,
	but WITHOUT ANY WARRANTY; without even the implied warranty of
	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
	GNU General Public License for more details.

*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <time.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/sysinfo.h>
#include <sys/stat.h>
#include <stdint.h>
#include <fcntl.h>
#include <limits.h>
#include <sys/select.h>

#include <bsd_queue.h>
#include <rstats.h>

#include "rc.h"
#include <process_pidfile.h>
#include "switch.h"
#include "rstats_file_policy.h"
#include "rstats_signal_policy.h"
#include "rstats_time_policy.h"
#include "rstats_persistence_policy.h"
#include "rstats_speed_ring_policy.h"
#include "rstats_ap_mode_policy.h"
#include "rstats_wisp_history_policy.h"

#define SMIN		60
#define SHOUR		(60 * 60)
#define SDAY		(60 * 60 * 24)

#define MAX_NSPEED	((24 * SHOUR) / RSTATS_INTERVAL)
#define MAX_NDAILY	62
#define MAX_NMONTHLY	25

#if !defined(RSTATS_SKIP_ESW)
#define MAX_SPEED_IF	(IFDESCS_MAX_NUM + BOARD_NUM_ETH_EPHY)
#else
#define MAX_SPEED_IF	IFDESCS_MAX_NUM
#endif

#if defined(USE_USB_SUPPORT)
#define MAX_HISTORY_IF	3
#else
#define MAX_HISTORY_IF	2
#endif

#define MAX_COUNTER	2
#define RX		0
#define TX		1

#define DAILY		0
#define MONTHLY		1

#define CURRENT_ID	0x31305352

typedef struct speed_item {
	SLIST_ENTRY(speed_item) entries;
	char ifdesc[16];
	int ifindex;
	int tail;
	int skips;
	unsigned char sampled;
	uint64_t last[MAX_COUNTER];
	uint32_t speed[MAX_NSPEED][MAX_COUNTER];
} speed_item_t;

typedef struct speed_item_list {
	SLIST_HEAD(, speed_item) head;
	int count;
	int tail;
} speed_item_list_t;

typedef struct {
	uint32_t xtime;
	uint64_t counter[MAX_COUNTER];
} data_t;

typedef struct {
	uint32_t id;
	data_t daily[MAX_NDAILY];
	int dailyp;
	data_t monthly[MAX_NMONTHLY];
	int monthlyp;
} history_t;

static speed_item_list_t g_speed_list;

static history_t *g_history = NULL;

static struct history_desc_t {
	const char *ifdesc;
	unsigned char is_wisp;
	unsigned char is_active;
} g_history_desc[MAX_HISTORY_IF] = {
	{IFDESC_WAN,  0, 0},
	{IFDESC_WISP, 1, 0},
#if defined(USE_USB_SUPPORT)
	{IFDESC_WWAN, 0, 0},
#endif
};

static int g_ap_mode = 0;
static int g_ap_mode_valid = 0;
static int g_ap_mode_error = 0;
static int g_wisp_history_error = 0;
static int g_history_loaded = 0;

static long g_uptime_now = 0;
static long g_uptime_old = 0;
static long g_store_cntr = 0;

static volatile sig_atomic_t rstats_pending_events = 0;

// ===========================================

static int f_read(const char *path, void *buffer, int max)
{
	int fd;
	int n, saved_errno, close_result, close_errno;

	if (!path || !*path || max < 0 || (!buffer && max > 0)) {
		errno = EINVAL;
		return -1;
	}

	fd = rstats_file_open_readonly(path);
	if (fd < 0)
		return -1;

	n = rstats_file_read_exact(fd, buffer, (size_t)max);
	saved_errno = errno;
	errno = 0;
	close_result = close(fd);
	close_errno = errno;
	return rstats_file_read_close_result(
		n, saved_errno, close_result, close_errno);
}

static int f_write(const char *path, const void *buffer, int len)
{
	if (len < 0) {
		errno = EINVAL;
		return -1;
	}
	return rstats_file_write_atomic(path, buffer, (size_t) len);
}

static int alloc_rstats(void)
{
	int i;
	size_t sz_history = MAX_HISTORY_IF * sizeof(history_t);

	SLIST_INIT(&g_speed_list.head);
	g_speed_list.count = 0;
	g_speed_list.tail = 0;

	g_history = malloc(sz_history);
	if (!g_history)
		return -1;

	memset(g_history, 0, sz_history);

	for (i = 0; i < MAX_HISTORY_IF; i++)
		g_history[i].id = CURRENT_ID;

	return 0;
}

static void free_rstats(void)
{
	speed_item_t *item, *next;

	SLIST_FOREACH_SAFE(item, &g_speed_list.head, entries, next) {
		free(item);
	}

	SLIST_INIT(&g_speed_list.head);
	g_speed_list.count = 0;
	g_speed_list.tail = 0;

	if (g_history) {
		free(g_history);
		g_history = NULL;
	}
}

static int is_history_active(const history_t *ph)
{
	int i;

	for (i = 0; i < MAX_NDAILY; i++) {
		if (ph->daily[i].xtime != 0)
			return 1;
	}

	for (i = 0; i < MAX_NMONTHLY; i++) {
		if (ph->monthly[i].xtime != 0)
			return 1;
	}

	return 0;
}

static void load_history_raw(void)
{
	char h_path[40];
	char *rstats_stored_text = NULL;
	int i, n_len;
	int rstats_stored_result, rstats_stored_errno, rstats_stored_status;
	int load_history = 0;
	history_t hist;

	if (!g_ap_mode_valid || g_ap_mode)
		return;

	errno = 0;
	rstats_stored_result = nvram_get_checked("rstats_stored", &rstats_stored_text);
	rstats_stored_errno = errno;
	rstats_stored_status = rstats_nvram_history_load_status(
		rstats_stored_result, rstats_stored_errno,
		rstats_stored_text, &load_history);
	if (rstats_stored_status != 0) {
		logmessage("rstats",
			   "cannot trust history load setting; skipping raw history load (status=%d)",
			   rstats_stored_status);
		return;
	}
	if (!load_history)
		return;

	snprintf(h_path, sizeof(h_path), "%s/%s", "/etc/storage", "rstats-history");
	for (i = 0; i < MAX_HISTORY_IF; i++) {
		if (i > 0)
			snprintf(h_path, sizeof(h_path), "%s/%s.%s", "/etc/storage", "rstats-history", g_history_desc[i].ifdesc);
		n_len = f_read(h_path, &hist, sizeof(history_t));
		if (n_len == sizeof(history_t) && hist.id == CURRENT_ID) {
			/*
			 * Ring cursors are persisted with the raw record. Validate both
			 * before copying them into live state: bump_history() indexes the
			 * arrays through these values without another bounds check.
			 */
			if (!rstats_history_ring_indices_valid(hist.dailyp, MAX_NDAILY,
						       hist.monthlyp, MAX_NMONTHLY)) {
				logmessage("rstats",
					   "discarding raw history with invalid ring indices: %s",
					   h_path);
				continue;
			}
			memcpy(&g_history[i], &hist, sizeof(history_t));
			if (is_history_active(&hist))
				g_history_desc[i].is_active = 1;
		}
	}
}

static void save_history_raw(long ticks)
{
	char h_path[40];
	int i, rstats_stored, auto_save_th;
	int storage_status, storage_errno, elapsed_status;
	int history_write_status, history_write_result, history_write_errno, file_status;
	char *rstats_stored_text = NULL;
	int rstats_stored_result, rstats_stored_errno, rstats_stored_status;

	if (!g_ap_mode_valid || g_ap_mode)
		return;

	errno = 0;
	rstats_stored_result = nvram_get_checked("rstats_stored", &rstats_stored_text);
	rstats_stored_errno = errno;
	rstats_stored_status = rstats_nvram_storage_mode(
		rstats_stored_result, rstats_stored_errno,
		rstats_stored_text, &rstats_stored);
	if (rstats_stored_status != 0) {
		logmessage("rstats",
			   "cannot trust history storage mode; preserving pending writes (status=%d)",
			   rstats_stored_status);
		return;
	}
	if (rstats_stored < 1)
		return;

	history_write_status = 0;
	snprintf(h_path, sizeof(h_path), "%s/%s", "/etc/storage", "rstats-history");
	for (i = 0; i < MAX_HISTORY_IF; i++) {
		if (i > 0) {
			if (!g_history_desc[i].is_active)
				continue;
			snprintf(h_path, sizeof(h_path), "%s/%s.%s", "/etc/storage", "rstats-history", g_history_desc[i].ifdesc);
		}
		errno = 0;
		history_write_result = f_write(h_path, &g_history[i], sizeof(history_t));
		history_write_errno = errno;
		file_status = rstats_history_file_write_status(
			history_write_result, history_write_errno);
		if (file_status != 0) {
			if (history_write_status == 0)
				history_write_status = file_status;
			logmessage("rstats", "failed to publish raw history '%s' (status=%d)",
				   h_path, file_status);
		}
	}

	if (ticks < 1 || rstats_stored < 2)
		return;

	auto_save_th = 60 * 60 * 24 * 30;		// every month
	switch (rstats_stored)
	{
	case 3:
		auto_save_th = 60 * 60 * 24 * 14;	// every 2 weeks
		break;
	case 4:
		auto_save_th = 60 * 60 * 24 * 7;	// every week
		break;
	case 5:
		auto_save_th = 60 * 60 * 24 * 2;	// every 2 days
		break;
	case 6:
		auto_save_th = 60 * 60 * 24;		// every day
		break;
	case 7:
		auto_save_th = 60 * 60 * 12;		// every 12h
		break;
	}

	elapsed_status = rstats_storage_elapsed_accumulate(
		&g_store_cntr, ticks * RSTATS_INTERVAL, auto_save_th);
	if (elapsed_status != 0) {
		g_store_cntr = auto_save_th;
		logmessage("rstats",
			   "invalid history storage elapsed counter; forcing save (status=%d)",
			   elapsed_status);
	}
	if (g_store_cntr >= auto_save_th) {
		if (history_write_status != 0) {
			g_store_cntr = auto_save_th;
			logmessage("rstats",
				   "postponing flash commit until all raw history files are saved (status=%d)",
				   history_write_status);
			return;
		}
		/*
		 * Keep the periodic save due until the flash script confirms success.
		 * A transient MTD failure must be retried on the next rstats tick,
		 * not deferred for another full day/week/month.
		 */
		errno = 0;
		storage_status = write_storage_to_mtd();
		storage_errno = errno;
		storage_status = rstats_storage_save_result(
			&g_store_cntr, auto_save_th, storage_status, storage_errno);
		if (storage_status != 0)
			logmessage("rstats",
				   "automatic storage commit failed; will retry (status=%d)",
				   storage_status);
	}
}

static void save_speed_json(long next_time)
{
	FILE *fp;
	speed_item_t *item, *sp;
	int i, j, k, p, tail;
	uint64_t total;
	uint32_t tnow, tmax;
	char ch, *netdev, *netdev_1st, *nvram_netdev = NULL;
	char netdev_text[sizeof(((speed_item_t *)0)->ifdesc)];
	char fn_tmp[PATH_MAX];
	size_t netdev_length;
	int netdev_read_result, netdev_read_errno, netdev_read_status;
	int netdev_write_result, netdev_write_errno, netdev_write_status;

	if (next_time < 1)
		next_time = 1;
	else if (next_time > RSTATS_INTERVAL)
		next_time = RSTATS_INTERVAL;

	/* A value-only read turns an NVRAM backend error into an empty selector.
	 * Do not persist a fallback unless the selector read is trustworthy: a
	 * transient read failure must never overwrite the user's interface choice. */
	errno = 0;
	netdev_read_result = nvram_get_checked(RSTATS_NVKEY_24, &nvram_netdev);
	netdev_read_errno = errno;
	netdev_read_status = rstats_nvram_read_status(
		netdev_read_result, netdev_read_errno);
	netdev_text[0] = '\0';
	if (netdev_read_status == 0 && netdev_read_result == 1) {
		if (!nvram_netdev) {
			netdev_read_status = EIO;
		} else {
			netdev_length = strlen(nvram_netdev);
			if (netdev_length >= sizeof(netdev_text))
				netdev_read_status = ENAMETOOLONG;
			else
				memcpy(netdev_text, nvram_netdev, netdev_length + 1U);
		}
	}
	if (netdev_read_status != 0) {
		netdev_text[0] = '\0';
		logmessage("rstats",
			   "cannot trust selected speed interface; using a temporary fallback without changing NVRAM (errno=%d)",
			   netdev_read_status);
	}
	netdev = netdev_text;
	netdev_1st = "";

	sp = NULL;
	SLIST_FOREACH(item, &g_speed_list.head, entries) {
		if (strcmp(item->ifdesc, netdev) == 0) {
			sp = item;
			break;
		}
		netdev_1st = item->ifdesc;
	}

	if (!sp) {
		netdev = netdev_1st;
		if (netdev_read_status == 0) {
			errno = 0;
			netdev_write_result = nvram_set(RSTATS_NVKEY_24, netdev);
			netdev_write_errno = errno;
			netdev_write_status = rstats_nvram_write_status(
				netdev_write_result, netdev_write_errno);
			if (netdev_write_status != 0)
				logmessage("rstats",
					   "cannot persist fallback speed interface '%s' (errno=%d); export continues",
					   netdev, netdev_write_status);
		}
	}

	tail = g_speed_list.tail;

	fp = rstats_file_open_stream(RSTATS_JS_SPEED, fn_tmp, sizeof(fn_tmp));
	if (!fp)
		return;

	i = 0;
	fprintf(fp, "\nnetdev = '%s';\n", netdev);
	fprintf(fp, "speed_history = {\n");
	SLIST_FOREACH(item, &g_speed_list.head, entries) {
		fprintf(fp, "%s'%s': {\n", (i) ? " },\n" : "", item->ifdesc);
		i++;
		if (strcmp(item->ifdesc, netdev) != 0)
			continue;
		for (j = 0; j < MAX_COUNTER; ++j) {
			total = 0;
			tmax = 0;
			fprintf(fp, "%sx: [", j ? ",\n t" : " r");
			p = tail;
			for (k = 0; k < MAX_NSPEED; ++k) {
				p = (p + 1) % MAX_NSPEED;
				tnow = item->speed[p][j];
				total += tnow;
				if (tnow > tmax)
					tmax = tnow;
				fprintf(fp, "%s%u", k ? "," : "", tnow);
			}
			fprintf(fp, "],\n");
			ch = j ? 't' : 'r';
			fprintf(fp, " %cx_avg: %llu,\n %cx_max: %u,\n %cx_total: %llu\n",
				ch, total / MAX_NSPEED, ch, tmax, ch, total * RSTATS_INTERVAL);
		}
	}
	fprintf(fp, "%s\n};\n", (i > 0) ? " }" : "");
	fprintf(fp, "data_period = %d;\npoll_next = %ld;\n", RSTATS_INTERVAL, next_time);

	if (rstats_file_publish_stream(fp, fn_tmp, RSTATS_JS_SPEED) != 0)
		perror("rstats: failed to publish speed history");
}

static void save_data_js(FILE *fp, const history_t *ph, int mode)
{
	const data_t *data;
	int p, max, k;
	char comma = ' ';

	if (mode == DAILY) {
		data = ph->daily;
		p = ph->dailyp;
		max = MAX_NDAILY;
	} else {
		data = ph->monthly;
		p = ph->monthlyp;
		max = MAX_NMONTHLY;
	}

	fprintf(fp, "%s_history = [\n", (mode == DAILY) ? "daily" : "monthly");
	for (k = max; k > 0; --k) {
		p = (p + 1) % max;
		if (data[p].xtime == 0)
			continue;
		fprintf(fp, "%c[0x%lx,0x%llx,0x%llx]\n", comma,
			(unsigned long)data[p].xtime, (data[p].counter[0] >> 10), (data[p].counter[1] >> 10));
		if (comma != ',')
			comma = ',';
	}
	fprintf(fp, "];\n");
}

static void save_history_json(long next_time)
{
	FILE *fp;
	int i, wan_idx;
	char *netdev, *nvram_netdev = NULL;
	char netdev_text[sizeof(((speed_item_t *)0)->ifdesc)];
	const history_t *ph;
	char fn_tmp[PATH_MAX];
	int netdev_read_result, netdev_read_errno, netdev_read_status;

	if (next_time < 1)
		next_time = 1;
	else if (next_time > RSTATS_INTERVAL)
		next_time = RSTATS_INTERVAL;

	/* Preserve the published view if the selector cannot be trusted.
	 * nvram_get_checked() returns a shared-cache pointer; copy it now,
	 * before another NVRAM read can invalidate the value. Missing retains
	 * the legacy empty/default selection; backend/null/overlong is UNKNOWN. */
	errno = 0;
	netdev_read_result = nvram_get_checked(RSTATS_NVKEY_DM, &nvram_netdev);
	netdev_read_errno = errno;
	netdev_read_status = rstats_nvram_copy_selector(
		netdev_read_result, netdev_read_errno, nvram_netdev,
		netdev_text, sizeof(netdev_text));
	if (netdev_read_status != 0) {
		logmessage("rstats",
			   "cannot trust selected history interface; keeping last published view (errno=%d)",
			   netdev_read_status);
		return;
	}
	netdev = netdev_text;

	wan_idx = 0;
	for (i = 0; i < MAX_HISTORY_IF; i++) {
		if (strcmp(g_history_desc[i].ifdesc, netdev) == 0) {
			wan_idx = i;
			break;
		}
	}

	ph = &g_history[wan_idx];

	fp = rstats_file_open_stream(RSTATS_JS_HISTORY, fn_tmp, sizeof(fn_tmp));
	if (fp) {
		fprintf(fp, "\nnetdev = '%s';\n", g_history_desc[wan_idx].ifdesc);
		fprintf(fp, "netdevs = [");
		for (i = 0; i < MAX_HISTORY_IF; i++) {
			if (i > 0) {
				if (!g_history_desc[i].is_active)
					continue;
			}
			fprintf(fp, "%s'%s'", (i) ? "," : "", g_history_desc[i].ifdesc);
		}
		fprintf(fp, "];\n");
		save_data_js(fp, ph, DAILY);
		save_data_js(fp, ph, MONTHLY);
		fprintf(fp, "poll_next = %ld;\n", next_time);
		if (rstats_file_publish_stream(fp, fn_tmp, RSTATS_JS_HISTORY) != 0)
			perror("rstats: failed to publish history view");
	}
}

static int is_system_time_valid(struct tm *tms)
{
	/* localtime() may return NULL for an unrepresentable time_t. */
	if (!rstats_time_has_valid_year(tms, SYS_START_YEAR))
		return 0;

#if !defined (USE_RTC_HCTOSYS)
	/* NTP client updated at least one time */
	if (!is_ntpc_updated())
		return 0;
#endif

	return 1;
}

static void bump_history(data_t *data, int *tail, int max, uint32_t xnow, uint64_t *diff)
{
	int t, i;

	t = *tail;
	if (data[t].xtime != xnow) {
		for (i = max - 1; i >= 0; --i) {
			if (data[i].xtime == xnow) {
				t = i;
				break;
			}
		}
		if (i < 0) {
			*tail = t = (t + 1) % max;
			data[t].xtime = xnow;
			memset(data[t].counter, 0, sizeof(data[0].counter));
		}
	}

	for (i = 0; i < MAX_COUNTER; ++i)
		data[t].counter[i] += diff[i];
}

static void fill_speed_gaps(speed_item_t *sp, int first_slot, int slot_count)
{
	int i, j, slot;

	slot = first_slot;
	for (j = 0; j < slot_count; ++j) {
		for (i = 0; i < MAX_COUNTER; ++i)
			sp->speed[slot][i] = 0;
		++slot;
		if (slot == MAX_NSPEED)
			slot = 0;
	}
}

static int iterate_netdev(const char *ifdesc, int ifindex, int wan_no, long ticks, uint64_t *counter)
{
	uint64_t diff[MAX_COUNTER];
	speed_item_t *item, *sp;
	int i, j, first_slot, slot_count, tail_new, slot, interface_changed;

	first_slot = 0;
	slot_count = 0;
	tail_new = g_speed_list.tail;
	if (ticks > 0 &&
	    rstats_speed_ring_window(g_speed_list.tail, ticks, MAX_NSPEED,
				     &first_slot, &slot_count, &tail_new) != 0)
		return 0;

	sp = NULL;
	SLIST_FOREACH(item, &g_speed_list.head, entries) {
		if (strcmp(item->ifdesc, ifdesc) == 0) {
			sp = item;
			break;
		}
	}

	if (!sp) {
		if (g_speed_list.count >= MAX_SPEED_IF)
			return 0;
		sp = malloc(sizeof(speed_item_t));
		if (sp) {
			memset(sp, 0, sizeof(speed_item_t));
			strcpy(sp->ifdesc, ifdesc);
			sp->ifindex = ifindex;
			sp->tail = tail_new;
			sp->sampled = (ticks > 0);
			memcpy(sp->last, counter, sizeof(sp->last));
			SLIST_INSERT_HEAD(&g_speed_list.head, sp, entries);
			g_speed_list.count++;
		}
		return 0;
	}

	if (ticks < 1)
		return 0;

	interface_changed = (sp->ifindex != ifindex);
	if (interface_changed)
		sp->ifindex = ifindex;

	for (i = 0; i < MAX_COUNTER; ++i) {
		diff[i] = rstats_speed_counter_delta(
			counter[i], sp->last[i], interface_changed);
		sp->last[i] = counter[i];
	}

	slot = first_slot;
	for (j = 0; j < slot_count; ++j) {
		for (i = 0; i < MAX_COUNTER; ++i)
			sp->speed[slot][i] = (uint32_t)(diff[i] / ticks / RSTATS_INTERVAL);
		++slot;
		if (slot == MAX_NSPEED)
			slot = 0;
	}

	sp->tail = tail_new;
	sp->sampled = 1;
	if (sp->skips)
		sp->skips = 0;

	/* A recreated interface contributes no bytes to its baseline interval. */
	if (interface_changed)
		return 1;

	if (wan_no > 0 && wan_no <= MAX_HISTORY_IF && !g_ap_mode) {
		time_t now;
		struct tm *tms;
		history_t *ph;
		
		if (g_history_desc[wan_no-1].is_wisp) {
			int wisp_active = 0;
			int history_eligible = 0;
			int wisp_status;

			wisp_status = get_wan_wisp_active_status(
				&wisp_active, NULL);
			wisp_status = rstats_wisp_history_status(
				wisp_status, wisp_active, &history_eligible);
			if (wisp_status != 0) {
				if (g_wisp_history_error != wisp_status)
					logmessage("rstats",
						   "cannot verify WISP state; skipping WAN history update (status=%d)",
						   wisp_status);
				g_wisp_history_error = wisp_status;
				return 1;
			}
			if (g_wisp_history_error != 0)
				logmessage("rstats", "WISP state query recovered");
			g_wisp_history_error = 0;
			if (!history_eligible)
				return 1;
		}
		
		now = time(NULL);
		tms = localtime(&now);
		
		if (is_system_time_valid(tms)) {
			ph = &g_history[wan_no-1];
			if (!g_history_desc[wan_no-1].is_active)
				g_history_desc[wan_no-1].is_active = 1;
			bump_history(ph->daily, &ph->dailyp, MAX_NDAILY, (tms->tm_year << 16) | ((uint32_t)tms->tm_mon << 8) | tms->tm_mday, diff);
			bump_history(ph->monthly, &ph->monthlyp, MAX_NMONTHLY, (tms->tm_year << 16) | ((uint32_t)tms->tm_mon << 8), diff);
		}
	}

	return 1;
}

static void process_rstats(void)
{
	struct rstats_netdev_sample {
		const char *ifdesc;
		int ifindex;
		int wan_no;
		uint64_t counter[MAX_COUNTER];
	} samples[MAX_SPEED_IF];
	FILE *fp;
	char buf[RSTATS_NETDEV_LINE_SIZE], ifname[16];
	speed_item_t *item, *next;
	uint64_t counter[MAX_COUNTER];
	long tick, ticks;
	size_t sample_count = 0, sample_index;
	int i, ifindex, wan_no, tail_new, ring_first, ring_slots;
	int read_failed = 0, read_errno = 0;
	int close_status, close_errno, snapshot_status;
	int ap_mode_value = 0, ap_mode_status;

	/*
	 * Interface ownership and history eligibility depend on current router/AP
	 * mode. Refresh it on every sample and skip this sample on read failure;
	 * a one-time legacy fallback could leave the daemon misclassifying
	 * interfaces for its entire lifetime after a transient NVRAM error.
	 */
	ap_mode_status = get_ap_mode_status(&ap_mode_value);
	ap_mode_status = rstats_ap_mode_cache_update(
		ap_mode_status, ap_mode_value, &g_ap_mode, &g_ap_mode_valid);
	if (ap_mode_status != 0) {
		if (g_ap_mode_error != ap_mode_status)
			logmessage("rstats",
				   "cannot refresh router/AP mode; skipping sample (status=%d)",
				   ap_mode_status);
		g_ap_mode_error = ap_mode_status;
		return;
	}
	if (g_ap_mode_error != 0)
		logmessage("rstats", "router/AP mode read recovered");
	g_ap_mode_error = 0;

	if (!g_ap_mode && !g_history_loaded) {
		load_history_raw();
		g_history_loaded = 1;
	}

	tick = g_uptime_now - g_uptime_old;
	ticks = tick / RSTATS_INTERVAL;

	fp = fopen("/proc/net/dev", "r");
	if (!fp) {
		int saved_errno = errno ? errno : EIO;
		logmessage("rstats", "cannot read /proc/net/dev; preserving speed history (status=%d)",
			   saved_errno);
		return;
	}

	/* Both pseudo-file headers and every complete data row are required. */
	for (i = 0; i < 2; ++i) {
		errno = 0;
		if (!fgets(buf, sizeof(buf), fp)) {
			read_failed = 1;
			read_errno = errno ? errno : EIO;
			break;
		}
		if (!strchr(buf, '\n')) {
			read_failed = 1;
			read_errno = EIO;
			break;
		}
	}

	while (!read_failed) {
		const char *ifdesc;
		int parse_status;
		size_t line_length;

		errno = 0;
		if (!fgets(buf, sizeof(buf), fp))
			break;
		line_length = strlen(buf);
		if (line_length == 0 || buf[line_length - 1] != '\n') {
			read_failed = 1;
			read_errno = EIO;
			break;
		}
		if (buf[0] == '\n')
			continue;

		parse_status = rstats_netdev_parse_record(
			buf, ifname, sizeof(ifname), &counter[0], &counter[1]);
		if (parse_status != 0) {
			read_failed = 1;
			read_errno = parse_status;
			break;
		}
		if (strcmp(ifname, "lo") == 0)
			continue;

		wan_no = 0;
		ifindex = 0;
		ifdesc = get_ifname_descriptor(ifname, g_ap_mode, &ifindex, &wan_no);
		if (!ifdesc)
			continue;

		/* Keep one final sample per published descriptor, as the old loop did. */
		for (sample_index = 0; sample_index < sample_count; ++sample_index) {
			if (strcmp(samples[sample_index].ifdesc, ifdesc) == 0)
				break;
		}
		if (sample_index == sample_count) {
			if (sample_count >= MAX_SPEED_IF) {
				read_failed = 1;
				read_errno = EOVERFLOW;
				break;
			}
			++sample_count;
		}
		samples[sample_index].ifdesc = ifdesc;
		samples[sample_index].ifindex = ifindex;
		samples[sample_index].wan_no = wan_no;
		memcpy(samples[sample_index].counter, counter, sizeof(counter));
	}

	if (ferror(fp)) {
		read_failed = 1;
		if (read_errno == 0)
			read_errno = errno ? errno : EIO;
	}
	errno = 0;
	close_status = fclose(fp);
	close_errno = errno;
	snapshot_status = rstats_netdev_snapshot_status(
		read_failed, read_errno, close_status, close_errno);
	if (snapshot_status != 0) {
		logmessage("rstats",
			   "incomplete /proc/net/dev snapshot; preserving speed history (status=%d)",
			   snapshot_status);
		return;
	}

	/* Commit the fully-read snapshot only after read and close succeeded. */
	ring_first = 0;
	ring_slots = 0;
	tail_new = g_speed_list.tail;
	if (ticks > 0) {
		if (rstats_speed_ring_window(g_speed_list.tail, ticks, MAX_NSPEED,
					     &ring_first, &ring_slots, &tail_new) != 0) {
			int saved_errno = errno ? errno : EINVAL;
			logmessage("rstats", "cannot advance speed history ring (status=%d)",
				   saved_errno);
			return;
		}
		SLIST_FOREACH(item, &g_speed_list.head, entries)
			item->sampled = 0;
	}
	for (sample_index = 0; sample_index < sample_count; ++sample_index) {
		if (!iterate_netdev(samples[sample_index].ifdesc,
				    samples[sample_index].ifindex,
				    samples[sample_index].wan_no, ticks,
				    samples[sample_index].counter))
			continue;
	}

#if !defined(RSTATS_SKIP_ESW)
	for (i = 0; i < BOARD_NUM_ETH_EPHY; i++) {
		if (phy_status_port_bytes(i, &counter[0], &counter[1]) < 0)
			continue;
		snprintf(buf, sizeof(buf), "ESW_P%d", i);
		if (!iterate_netdev(buf, 0, 0, ticks, counter))
			continue;
	}
#endif

	if (ticks > 0) {
		SLIST_FOREACH_SAFE(item, &g_speed_list.head, entries, next) {
			if (!item->sampled) {
				int expired = rstats_speed_gap_expired(
					item->skips, ticks, MAX_NSPEED);
				if (expired != 0) {
					if (expired < 0)
						logmessage("rstats",
							   "discarding invalid speed-history gap state for '%s'",
							   item->ifdesc);
					SLIST_REMOVE(&g_speed_list.head, item, speed_item, entries);
					free(item);
					continue;
				}
				fill_speed_gaps(item, ring_first, ring_slots);
				item->tail = tail_new;
				/* Expiry validation proves narrowing and addition remain < capacity. */
				item->skips += (int)ticks;
			}
		}
		g_speed_list.tail = tail_new;
		g_uptime_old += (ticks * RSTATS_INTERVAL);
		
		save_history_raw(ticks);
	}
}

static void catch_sig_rstats(int sig)
{
	rstats_record_signal(&rstats_pending_events, sig);
}

int notify_rstats_time(void)
{
	return process_pidfile_signal(RSTATS_PID_FILE, "rstats", SIGHUP);
}

int rstats_main(int argc, char *argv[])
{
	pid_t pid;
	struct sigaction sa;
	sigset_t managed_signals, original_mask, wait_mask;
	long z;
	int stopping = 0;
	int exit_status = 0;
	int saved_errno = 0;
	sig_atomic_t events;

	(void) argc;
	(void) argv;

	/*
	 * Keep service signals blocked during normal work. pselect() atomically
	 * exposes them while waiting and restores the blocked mask before event
	 * dispatch, so handlers never perform I/O, allocation or cleanup.
	 */
	sigemptyset(&managed_signals);
	sigaddset(&managed_signals, SIGHUP);
	sigaddset(&managed_signals, SIGUSR1);
	sigaddset(&managed_signals, SIGUSR2);
	sigaddset(&managed_signals, SIGTERM);
	if (sigprocmask(SIG_BLOCK, &managed_signals, &original_mask) < 0) {
		perror("rstats: block signals");
		return 1;
	}

	memset(&sa, 0, sizeof(sa));
	sa.sa_handler = catch_sig_rstats;
	sa.sa_mask = managed_signals;
	if (sigaction(SIGHUP, &sa, NULL) < 0 ||
	    sigaction(SIGUSR1, &sa, NULL) < 0 ||
	    sigaction(SIGUSR2, &sa, NULL) < 0 ||
	    sigaction(SIGTERM, &sa, NULL) < 0) {
		saved_errno = errno;
		(void) sigprocmask(SIG_SETMASK, &original_mask, NULL);
		errno = saved_errno;
		perror("rstats: install signal handlers");
		return 1;
	}

	memset(&sa, 0, sizeof(sa));
	sa.sa_handler = SIG_IGN;
	sigemptyset(&sa.sa_mask);
	if (sigaction(SIGPIPE, &sa, NULL) < 0) {
		saved_errno = errno;
		(void) sigprocmask(SIG_SETMASK, &original_mask, NULL);
		errno = saved_errno;
		perror("rstats: ignore SIGPIPE");
		return 1;
	}

	printf("rstats\nCopyright (C) 2006-2009 Jonathan Zarate\n\n");

	if (daemon(0, 0) < 0) {
		saved_errno = errno;
		(void) sigprocmask(SIG_SETMASK, &original_mask, NULL);
		errno = saved_errno;
		perror("daemon");
		return saved_errno;
	}

	if (alloc_rstats() < 0) {
		free_rstats();
		return 1;
	}

	pid = getpid();

	/* never invoke oom killer */
	oom_score_adjust(pid, OOM_SCORE_ADJ_MIN);

	/* Publish PID and start_time before accepting notifications. */
	if (process_pidfile_write(RSTATS_PID_FILE, "rstats") < 0) {
		saved_errno = errno ? errno : EIO;
		free_rstats();
		(void)sigprocmask(SIG_SETMASK, &original_mask, NULL);
		errno = saved_errno;
		perror("rstats pid file");
		return saved_errno;
	}

	/*
	 * process_rstats() performs a checked mode refresh before loading history
	 * or sampling interfaces. Do not seed a lifetime cache from the legacy
	 * Boolean fallback here.
	 */

	z = uptime();
	g_uptime_now = z;
	g_uptime_old = z;

	while (!stopping) {
		while (g_uptime_now < z) {
			struct timespec timeout;
			long wait_seconds = z - g_uptime_now;

			wait_mask = original_mask;
			sigdelset(&wait_mask, SIGHUP);
			sigdelset(&wait_mask, SIGUSR1);
			sigdelset(&wait_mask, SIGUSR2);
			sigdelset(&wait_mask, SIGTERM);
			timeout.tv_sec = wait_seconds;
			timeout.tv_nsec = 0;

			if (pselect(0, NULL, NULL, NULL, &timeout, &wait_mask) < 0 &&
			    errno != EINTR) {
				perror("rstats: wait for events");
				exit_status = 1;
				stopping = 1;
				break;
			}

			events = rstats_take_pending_events(&rstats_pending_events);
			if (events & RSTATS_PENDING_TERMINATE) {
				stopping = 1;
				break;
			}
			if (events & RSTATS_PENDING_TIME_REFRESH)
				setenv_tz();
			if (events & RSTATS_PENDING_SPEED_EXPORT)
				save_speed_json(z - uptime());
			if (events & RSTATS_PENDING_HISTORY_EXPORT)
				save_history_json(z - uptime());

			g_uptime_now = uptime();
		}

		if (stopping)
			break;
		process_rstats();
		z += RSTATS_INTERVAL;
	}

	if (stopping)
		save_history_raw(0);
	free_rstats();

	if (sigprocmask(SIG_SETMASK, &original_mask, NULL) < 0 && exit_status == 0)
		exit_status = 1;

	return exit_status;
}
