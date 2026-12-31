#ifndef RC_WIRELESS_MODULE_LOAD_POLICY_H
#define RC_WIRELESS_MODULE_LOAD_POLICY_H

#include <errno.h>
#include <limits.h>
#include <stddef.h>

typedef struct {
	int (*load)(const char *module_name, const char *module_param);
	/* 1 = loaded, 0 = absent, negative errno = probe failed. */
	int (*is_loaded)(const char *module_name);
} rc_module_load_ops_t;

typedef rc_module_load_ops_t rc_wireless_module_load_ops_t;

/*
 * Kernel module names use '-' and '_' interchangeably at the modprobe
 * interface, but sysfs exposes the canonical underscore spelling.
 */
static inline int
rc_module_name_sysfs_normalize(const char *module_name, char *normalized,
			       size_t normalized_size)
{
	size_t i;

	if (!normalized || normalized_size == 0)
		return EINVAL;
	normalized[0] = '\0';
	if (!module_name || !module_name[0])
		return EINVAL;

	for (i = 0; module_name[i] != '\0'; ++i) {
		unsigned char c = (unsigned char)module_name[i];

		if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
		      (c >= '0' && c <= '9') || c == '_' || c == '-'))
			return EINVAL;
	}
	if (i >= normalized_size)
		return ENAMETOOLONG;

	for (i = 0; module_name[i] != '\0'; ++i)
		normalized[i] = module_name[i] == '-' ? '_' : module_name[i];
	normalized[i] = '\0';
	return 0;
}

/*
 * Only a confirmed ABSENT (0) sysfs state permits a new modprobe request.
 * A loaded module (1) or an unreadable/unknown state (negative errno) must
 * not be collapsed into the legacy boolean "not loaded" result.
 */
static inline int
rc_module_load_probe_allows_attempt(int module_status)
{
	return module_status == 0;
}

/*
 * Probe callbacks report negative errno values. INT_MIN cannot be negated
 * into a positive int; treat that invalid callback result as an I/O failure
 * rather than invoking signed-overflow undefined behavior.
 */
static inline int
rc_module_probe_error_errno(int probe_status)
{
	return probe_status == INT_MIN ? EIO : -probe_status;
}

/*
 * module_smart_load() is not a reliable success indicator: it returns zero
 * both when a module is already present and when modprobe fails. Probe first:
 * only a confirmed ABSENT state permits a new load request, while an already
 * loaded module is an idempotent success. Verify the post-load state as well.
 */
static inline int
rc_module_load_verified(const char *module_name, const char *module_param,
			const rc_module_load_ops_t *ops)
{
	int loaded;

	if (!module_name || module_name[0] == '\0' ||
	    !ops || !ops->load || !ops->is_loaded)
		return EINVAL;

	loaded = ops->is_loaded(module_name);
	if (loaded < 0)
		return rc_module_probe_error_errno(loaded);
	if (loaded == 1)
		return 0;
	if (!rc_module_load_probe_allows_attempt(loaded))
		return EIO;

	(void)ops->load(module_name, module_param);
	loaded = ops->is_loaded(module_name);
	if (loaded < 0)
		return rc_module_probe_error_errno(loaded);
	return loaded == 1 ? 0 : EIO;
}


typedef struct {
	const char *module_name;
	const char *module_param;
	int required;
} rc_module_load_requirement_t;

/* Try every configured requirement and retain the first load/probe failure. */
static inline int
rc_module_load_requirements_apply(const rc_module_load_requirement_t *requirements,
				  size_t requirement_count,
				  const rc_module_load_ops_t *ops)
{
	size_t i;
	int first_status = 0;

	if ((!requirements && requirement_count != 0) ||
	    !ops || !ops->load || !ops->is_loaded)
		return EINVAL;

	for (i = 0; i < requirement_count; ++i) {
		int status;
		if (!requirements[i].required)
			continue;
		status = rc_module_load_verified(requirements[i].module_name,
						 requirements[i].module_param, ops);
		if (first_status == 0 && status != 0)
			first_status = status;
	}
	return first_status;
}

typedef struct {
	int (*unload)(const char *module_name, int recurse_unload);
	/* 1 = loaded, 0 = absent, negative errno = probe failed. */
	int (*is_loaded)(const char *module_name);
} rc_module_unload_ops_t;

/*
 * The initial probe must be exactly LOADED (1) or ABSENT (0); unexpected
 * positive values are unknown and must not authorize an unload. The post-load
 * unload probe likewise accepts only the documented states.
 */
static inline int
rc_module_unload_verified(const char *module_name, int recurse_unload,
			  const rc_module_unload_ops_t *ops)
{
	int loaded;

	if (!module_name || module_name[0] == '\0' ||
	    !ops || !ops->unload || !ops->is_loaded)
		return EINVAL;

	loaded = ops->is_loaded(module_name);
	if (loaded < 0)
		return rc_module_probe_error_errno(loaded);
	if (loaded == 0)
		return 0;
	if (loaded != 1)
		return EIO;

	(void)ops->unload(module_name, recurse_unload);
	loaded = ops->is_loaded(module_name);
	if (loaded < 0)
		return rc_module_probe_error_errno(loaded);
	if (loaded == 1)
		return EBUSY;
	return loaded == 0 ? 0 : EIO;
}

/* Preserve the existing call shape for wireless-driver users. */
static inline int
rc_wireless_module_load_verified(const char *module_name,
				 const rc_wireless_module_load_ops_t *ops)
{
	return rc_module_load_verified(module_name, NULL, ops);
}

#endif
