#ifndef PADAVAN_HOTPLUG_ACTION_POLICY_H
#define PADAVAN_HOTPLUG_ACTION_POLICY_H

#include <string.h>

#define HOTPLUG_ACTION_INVALID (-1)
#define HOTPLUG_ACTION_REMOVE 0
#define HOTPLUG_ACTION_ADD 1

/* Accept only the two mdev actions; every other token is a hard error. */
static inline int
hotplug_action_parse(const char *action)
{
	if (!action)
		return HOTPLUG_ACTION_INVALID;
	if (strcmp(action, "add") == 0)
		return HOTPLUG_ACTION_ADD;
	if (strcmp(action, "remove") == 0)
		return HOTPLUG_ACTION_REMOVE;
	return HOTPLUG_ACTION_INVALID;
}

#endif /* PADAVAN_HOTPLUG_ACTION_POLICY_H */
