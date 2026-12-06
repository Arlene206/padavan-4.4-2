#ifndef NVRAM_SET_POLICY_H
#define NVRAM_SET_POLICY_H

/*
 * _nvram_realloc() measures a value before allocating its backing-pool slot.
 * A NULL value is not an unset request (nvram_unset() handles that operation)
 * and must be rejected before it can reach strlen().
 */
static inline int
nvram_set_value_valid(const char *value)
{
	return value != 0;
}

#endif /* NVRAM_SET_POLICY_H */
