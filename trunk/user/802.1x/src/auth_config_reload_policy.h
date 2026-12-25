#ifndef PADAVAN_AUTH_CONFIG_RELOAD_POLICY_H
#define PADAVAN_AUTH_CONFIG_RELOAD_POLICY_H

#include <errno.h>

#define AUTH_CONFIG_RELOAD_CANDIDATE_ACTIVE 0
#define AUTH_CONFIG_RELOAD_PREVIOUS_RESTORED 1
#define AUTH_CONFIG_RELOAD_ROLLBACK_FAILED (-1)
#define AUTH_CONFIG_RELOAD_INVALID (-2)

struct auth_config_reload_ops {
	void (*clear_radius)(void *context);
	void (*free_stations)(void *context);
	void (*set_config)(void *context, void *config);
	int (*init_radius)(void *context);
	void (*free_config)(void *context, void *config);
};

/*
 * Replace a live RADIUS configuration transactionally. The current
 * configuration remains owned until the candidate sockets and timers have
 * initialized successfully. If candidate initialization fails, clear any
 * partially created candidate state and restore the previous configuration.
 * The caller must terminate the authenticator when restoration also fails.
 */
static inline int
auth_config_reload_with_rollback(
	void *previous_config, void *candidate_config,
	const struct auth_config_reload_ops *ops, void *context,
	int *candidate_error_out, int *restore_error_out)
{
	int candidate_status;
	int candidate_error;
	int restore_status;
	int restore_error;

	if (candidate_error_out)
		*candidate_error_out = 0;
	if (restore_error_out)
		*restore_error_out = 0;

	if (!previous_config || !candidate_config ||
	    previous_config == candidate_config || !ops ||
	    !ops->clear_radius || !ops->free_stations ||
	    !ops->set_config || !ops->init_radius || !ops->free_config) {
		errno = EINVAL;
		return AUTH_CONFIG_RELOAD_INVALID;
	}

	ops->clear_radius(context);
	ops->free_stations(context);
	ops->set_config(context, candidate_config);
	errno = 0;
	candidate_status = ops->init_radius(context);
	if (candidate_status == 0) {
		ops->free_config(context, previous_config);
		return AUTH_CONFIG_RELOAD_CANDIDATE_ACTIVE;
	}

	candidate_error = errno > 0 ? errno : EIO;
	ops->clear_radius(context);
	ops->set_config(context, previous_config);
	errno = 0;
	restore_status = ops->init_radius(context);
	if (restore_status == 0) {
		ops->free_config(context, candidate_config);
		if (candidate_error_out)
			*candidate_error_out = candidate_error;
		errno = candidate_error;
		return AUTH_CONFIG_RELOAD_PREVIOUS_RESTORED;
	}

	restore_error = errno > 0 ? errno : EIO;
	ops->clear_radius(context);
	ops->free_config(context, candidate_config);
	if (candidate_error_out)
		*candidate_error_out = candidate_error;
	if (restore_error_out)
		*restore_error_out = restore_error;
	errno = candidate_error;
	return AUTH_CONFIG_RELOAD_ROLLBACK_FAILED;
}

#endif /* PADAVAN_AUTH_CONFIG_RELOAD_POLICY_H */
