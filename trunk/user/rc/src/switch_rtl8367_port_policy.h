#ifndef SWITCH_RTL8367_PORT_POLICY_H
#define SWITCH_RTL8367_PORT_POLICY_H

#include <stddef.h>

/* One authoritative UAPI selector-to-name map serves validation and output. */
typedef struct switch_rtl8367_port_entry_s {
	unsigned int selector;
	const char *name;
} switch_rtl8367_port_entry_t;

static inline const char *
switch_rtl8367_find_port_name(unsigned int selector,
                              const switch_rtl8367_port_entry_t *entries,
                              unsigned int entry_count)
{
	unsigned int index;

	if (!entries)
		return NULL;

	for (index = 0; index < entry_count; ++index) {
		if (entries[index].selector == selector)
			return entries[index].name;
	}

	return NULL;
}

#endif /* SWITCH_RTL8367_PORT_POLICY_H */
