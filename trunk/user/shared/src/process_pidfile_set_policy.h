#ifndef PROCESS_PIDFILE_SET_POLICY_H
#define PROCESS_PIDFILE_SET_POLICY_H

#include <errno.h>
#include <string.h>
#include "process_inventory.h"

struct process_pidfile_set_state {
	int saw_absent;
	int saw_retryable_unknown;
	int permanent_error;
};

static inline void
process_pidfile_set_state_init(struct process_pidfile_set_state *state)
{
	if (state)
		memset(state, 0, sizeof(*state));
}

static inline int
process_pidfile_set_state_record(struct process_pidfile_set_state *state,
				 enum process_presence presence, int error)
{
	if (!state) {
		errno = EINVAL;
		return -1;
	}
	switch (presence) {
	case PROCESS_PRESENCE_RUNNING:
		return 0;
	case PROCESS_PRESENCE_ABSENT:
		state->saw_absent = 1;
		return 0;
	case PROCESS_PRESENCE_UNKNOWN:
		if (error <= 0)
			error = EIO;
		if (error == EAGAIN)
			state->saw_retryable_unknown = 1;
		else if (state->permanent_error == 0)
			state->permanent_error = error;
		return 0;
	default:
		if (state->permanent_error == 0)
			state->permanent_error = EIO;
		return 0;
	}
}

static inline enum process_presence
process_pidfile_set_state_result(const struct process_pidfile_set_state *state,
				 int *state_error)
{
	if (!state || !state_error) {
		if (state_error)
			*state_error = EINVAL;
		errno = EINVAL;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (state->permanent_error != 0) {
		*state_error = state->permanent_error;
		errno = *state_error;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (state->saw_retryable_unknown) {
		*state_error = EAGAIN;
		errno = EAGAIN;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (state->saw_absent) {
		*state_error = 0;
		errno = 0;
		return PROCESS_PRESENCE_ABSENT;
	}
	*state_error = 0;
	errno = 0;
	return PROCESS_PRESENCE_RUNNING;
}

#endif
