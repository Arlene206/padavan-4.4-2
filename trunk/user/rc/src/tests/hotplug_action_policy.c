#include <assert.h>
#include <stdio.h>

#include "hotplug_action_policy.h"

int
main(void)
{
	assert(hotplug_action_parse("add") == HOTPLUG_ACTION_ADD);
	assert(hotplug_action_parse("remove") == HOTPLUG_ACTION_REMOVE);
	assert(hotplug_action_parse(NULL) == HOTPLUG_ACTION_INVALID);
	assert(hotplug_action_parse("") == HOTPLUG_ACTION_INVALID);
	assert(hotplug_action_parse("ADD") == HOTPLUG_ACTION_INVALID);
	assert(hotplug_action_parse("Remove") == HOTPLUG_ACTION_INVALID);
	assert(hotplug_action_parse("change") == HOTPLUG_ACTION_INVALID);
	assert(hotplug_action_parse("remove-extra") == HOTPLUG_ACTION_INVALID);
	assert(hotplug_action_parse("add/remove") == HOTPLUG_ACTION_INVALID);
	puts("hotplug action parser exact add/remove policy: PASS");
	return 0;
}
