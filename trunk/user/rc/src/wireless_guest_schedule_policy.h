#ifndef WIRELESS_GUEST_SCHEDULE_POLICY_H
#define WIRELESS_GUEST_SCHEDULE_POLICY_H
#include <errno.h>
#include <stddef.h>
#include <string.h>

/* Copy a bounded NVRAM value without treating truncation as absence. */
static inline int
wireless_guest_schedule_value_copy_status(const char *value, char *buffer,
					  size_t buffer_size)
{
	size_t i;

	if (!value || !buffer || buffer_size == 0U)
		return EINVAL;
	buffer[0] = '\0';
	for (i = 0; i < buffer_size; ++i) {
		if (value[i] == '\0') {
			memcpy(buffer, value, i + 1U);
			return 0;
		}
	}
	return EOVERFLOW;
}

/* Check exact-width NVRAM values without an unbounded strlen() scan. */
static inline int
wireless_guest_schedule_string_length_is(const char *value, size_t expected_length)
{
	size_t i;

	if (!value)
		return 0;
	for (i = 0; i < expected_length; ++i)
		if (value[i] == '\0')
			return 0;
	return value[expected_length] == '\0';
}

/* A date mask contains exactly seven ASCII day-enable bits. */
static inline int
wireless_guest_schedule_date_valid(const char *date)
{
	size_t i;

	if (!wireless_guest_schedule_string_length_is(date, 7))
		return 0;
	for (i = 0; i < 7; ++i)
		if (date[i] != '0' && date[i] != '1')
			return 0;
	return 1;
}

/* Both schedule windows are encoded as HHMMHHMM and must be real times. */
static inline int
wireless_guest_schedule_time_valid(const char *time)
{
	size_t i;
	int begin_hour, begin_minute, end_hour, end_minute;

	if (!wireless_guest_schedule_string_length_is(time, 8))
		return 0;
	for (i = 0; i < 8; ++i)
		if (time[i] < '0' || time[i] > '9')
			return 0;

	begin_hour = (time[0] - '0') * 10 + time[1] - '0';
	begin_minute = (time[2] - '0') * 10 + time[3] - '0';
	end_hour = (time[4] - '0') * 10 + time[5] - '0';
	end_minute = (time[6] - '0') * 10 + time[7] - '0';
	return begin_hour <= 23 && begin_minute <= 59 &&
		end_hour <= 23 && end_minute <= 59;
}

/* Keep the legacy unrestricted default for absent or malformed schedules. */
/*
 * Checked guest startup requires a complete, valid schedule once the
 * guest enable flag is set. The older compatibility path retains its
 * permissive fallback, but missing/corrupt checked NVRAM values must never
 * silently turn an enabled guest AP on all day.
 */
static inline int
wireless_guest_schedule_config_status(const char *date,
                                      const char *weekday_time,
                                      const char *weekend_time)
{
	if (!wireless_guest_schedule_date_valid(date) ||
	    !wireless_guest_schedule_time_valid(weekday_time) ||
	    !wireless_guest_schedule_time_valid(weekend_time))
		return EINVAL;
	return 0;
}

static inline int
wireless_guest_schedule_time_allowed(const char *date, const char *weekday_time,
				     const char *weekend_time, int weekday,
				     int hour, int minute)
{
	enum {
		DOW_MASK_SUN = 1 << 0,
		DOW_MASK_SAT = 1 << 6
	};
	int current_min, current_dow, previous_dow, scheduled_dow;
	int weekday_begin, weekday_end, weekend_begin, weekend_end;
	int today_begin, today_end, previous_begin, previous_end;
	int previous_is_weekend;
	int i;

	if (!wireless_guest_schedule_date_valid(date) ||
	    !wireless_guest_schedule_time_valid(weekday_time) ||
	    !wireless_guest_schedule_time_valid(weekend_time))
		return 1;
	if (strcmp(date, "1111111") == 0 &&
	    strcmp(weekday_time, "00002359") == 0 &&
	    strcmp(weekend_time, "00002359") == 0)
		return 1;
	if (weekday < 0 || weekday > 6 || hour < 0 || hour > 23 ||
	    minute < 0 || minute > 59)
		return 0;

	weekday_begin = ((weekday_time[0] - '0') * 10 +
			 (weekday_time[1] - '0')) * 60 +
			(weekday_time[2] - '0') * 10 + (weekday_time[3] - '0');
	weekday_end = ((weekday_time[4] - '0') * 10 +
		       (weekday_time[5] - '0')) * 60 +
		      (weekday_time[6] - '0') * 10 + (weekday_time[7] - '0');
	weekend_begin = ((weekend_time[0] - '0') * 10 +
			 (weekend_time[1] - '0')) * 60 +
			(weekend_time[2] - '0') * 10 + (weekend_time[3] - '0');
	weekend_end = ((weekend_time[4] - '0') * 10 +
		       (weekend_time[5] - '0')) * 60 +
		      (weekend_time[6] - '0') * 10 + (weekend_time[7] - '0');

	current_min = hour * 60 + minute;
	current_dow = 1 << weekday;
	previous_dow = weekday == 0 ? DOW_MASK_SAT : (current_dow >> 1);
	scheduled_dow = 0;
	for (i = 0; i < 7; ++i)
		if (date[i] == '1')
			scheduled_dow |= (1 << i);

	/*
	 * Evaluate the current day with its own weekday/weekend window. Any
	 * overnight carry-over belongs to the previous day and must use that
	 * day's window class instead of today's.
	 */
	if (weekday == 0 || weekday == 6) {
		today_begin = weekend_begin;
		today_end = weekend_end;
	} else {
		today_begin = weekday_begin;
		today_end = weekday_end;
	}

	previous_is_weekend = (weekday == 0 || weekday == 1);
	if (previous_is_weekend) {
		previous_begin = weekend_begin;
		previous_end = weekend_end;
	} else {
		previous_begin = weekday_begin;
		previous_end = weekday_end;
	}

	if (scheduled_dow & current_dow) {
		if (today_begin < today_end) {
			if (current_min >= today_begin && current_min <= today_end)
				return 1;
		} else if (current_min >= today_begin) {
			return 1;
		}
	}

	if ((scheduled_dow & previous_dow) &&
	    previous_begin >= previous_end && current_min <= previous_end)
		return 1;

	return 0;
}
/*
 * Keep NVRAM prefixes in one place: 5GHz keys use wl_*, 2.4GHz keys rt_*.
 */
static inline int
wireless_guest_schedule_band_keys(int is_5g, const char **enabled_key,
				  const char **date_key,
				  const char **weekday_time_key,
				  const char **weekend_time_key)
{
	if ((is_5g != 0 && is_5g != 1) || !enabled_key || !date_key ||
	    !weekday_time_key || !weekend_time_key)
		return EINVAL;
	if (is_5g) {
		*enabled_key = "wl_guest_enable";
		*date_key = "wl_guest_date_x";
		*weekday_time_key = "wl_guest_time_x";
		*weekend_time_key = "wl_guest_time2_x";
	} else {
		*enabled_key = "rt_guest_enable";
		*date_key = "rt_guest_date_x";
		*weekday_time_key = "rt_guest_time_x";
		*weekend_time_key = "rt_guest_time2_x";
	}
	return 0;
}

/* Do not collapse UNKNOWN NVRAM state into "guest AP may be started". */
static inline int
wireless_guest_schedule_resolve(int enable_status, int enabled,
				int schedule_status, int schedule_allowed,
				int *allowed)
{
	if (!allowed)
		return EINVAL;
	*allowed = 0;
	if (enable_status != 0)
		return enable_status;
	if (!enabled)
		return 0;
	if (schedule_status != 0)
		return schedule_status;
	*allowed = !!schedule_allowed;
	return 0;
}
/* Backend or snapshot-close errors must not become the legacy allow default. */
static inline int
wireless_guest_schedule_compat_resolve(int snapshot_status, int schedule_allowed)
{
	if (snapshot_status != 0)
		return 0;
	return !!schedule_allowed;
}

#endif
