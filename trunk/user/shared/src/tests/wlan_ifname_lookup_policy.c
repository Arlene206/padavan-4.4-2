#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "../wlan_ifname_lookup_policy.h"

static const char *active_ifname;
static const char *present_ifname;
static size_t presence_probed_count;
static const char *probed_ifnames[16];
static size_t probed_count;

static int
fake_is_up(const char *ifname)
{
	assert(ifname != NULL);
	if (probed_count < sizeof(probed_ifnames) / sizeof(probed_ifnames[0]))
		probed_ifnames[probed_count++] = ifname;
	return active_ifname && strcmp(active_ifname, ifname) == 0;
}

static int
fake_is_present(const char *ifname)
{
	assert(ifname != NULL);
	++presence_probed_count;
	return present_ifname && strcmp(present_ifname, ifname) == 0;
}

static void
reset_probe(const char *active)
{
	active_ifname = active;
	present_ifname = NULL;
	probed_count = 0;
	presence_probed_count = 0;
	memset(probed_ifnames, 0, sizeof(probed_ifnames));
}

static void
set_present_ifname(const char *ifname)
{
	present_ifname = ifname;
}

static void
test_primary_interface_keeps_priority(void)
{
	static const char *const ifnames[] = {
		"ra0", "ra1", "apcli0", "wds0", "wds1", "wds2", "wds3"
	};

	reset_probe("ra0");
	assert(strcmp(wlan_ifname_find_first_up(
		ifnames, sizeof(ifnames) / sizeof(ifnames[0]), fake_is_up),
		"ra0") == 0);
	assert(probed_count == 1U);
}

static void
test_each_wds_interface_can_supply_radio_control_ifname(void)
{
	static const char *const ifnames[] = {
		"ra0", "ra1", "apcli0", "wds0", "wds1", "wds2", "wds3"
	};
	static const char *const wds_only[] = {
		"wds0", "wds1", "wds2", "wds3"
	};
	size_t i;

	for (i = 0; i < sizeof(wds_only) / sizeof(wds_only[0]); ++i) {
		const char *selected;

		reset_probe(wds_only[i]);
		selected = wlan_ifname_find_first_up(
			ifnames, sizeof(ifnames) / sizeof(ifnames[0]), fake_is_up);
		assert(selected != NULL && strcmp(selected, wds_only[i]) == 0);
		assert(probed_count == i + 4U);
	}
}

static void
test_later_active_vif_is_selected_after_inactive_prefix(void)
{
	static const char *const ifnames[] = {
		"rai0", "rai1", "apclii0", "wdsi0", "wdsi1", "wdsi2", "wdsi3"
	};

	reset_probe("wdsi3");
	assert(strcmp(wlan_ifname_find_first_up(
		ifnames, sizeof(ifnames) / sizeof(ifnames[0]), fake_is_up),
		"wdsi3") == 0);
	assert(probed_count == sizeof(ifnames) / sizeof(ifnames[0]));
}

static void
test_no_active_interface_returns_null(void)
{
	static const char *const ifnames[] = {
		"ra0", "ra1", "apcli0", "wds0", "wds1", "wds2", "wds3"
	};

	reset_probe(NULL);
	assert(wlan_ifname_find_first_up(
		ifnames, sizeof(ifnames) / sizeof(ifnames[0]), fake_is_up) == NULL);
	assert(probed_count == sizeof(ifnames) / sizeof(ifnames[0]));
}

static void
test_null_and_empty_inputs_fail_closed(void)
{
	static const char *const ifnames[] = { "ra0" };

	reset_probe("ra0");
	assert(wlan_ifname_find_first_up(NULL, 1U, fake_is_up) == NULL);
	assert(wlan_ifname_find_first_up(ifnames, 1U, NULL) == NULL);
	assert(wlan_ifname_find_first_up(ifnames, 0U, fake_is_up) == NULL);
	assert(wlan_ifname_find_first_up(NULL, 0U, NULL) == NULL);
	assert(probed_count == 0U);
}

static void
test_null_entries_are_skipped(void)
{
	static const char *const ifnames[] = { NULL, "wds2", "wds3" };

	reset_probe("wds2");
	assert(strcmp(wlan_ifname_find_first_up(
		ifnames, sizeof(ifnames) / sizeof(ifnames[0]), fake_is_up),
		"wds2") == 0);
	assert(probed_count == 1U);
	assert(strcmp(probed_ifnames[0], "wds2") == 0);
}


static void
test_radio_control_falls_back_to_registered_down_main(void)
{
	static const char *const ifnames[] = {
		"ra0", "ra1", "apcli0", "wds0", "wds1", "wds2", "wds3"
	};
	const char *selected;

	reset_probe(NULL);
	set_present_ifname("ra0");
	selected = wlan_ifname_find_for_radio_control(
		ifnames, sizeof(ifnames) / sizeof(ifnames[0]),
		fake_is_up, fake_is_present);
	assert(selected != NULL && strcmp(selected, "ra0") == 0);
	assert(probed_count == sizeof(ifnames) / sizeof(ifnames[0]));
	assert(presence_probed_count == 1U);
}

static void
test_radio_control_prefers_later_up_vif_over_down_primary(void)
{
	static const char *const ifnames[] = {
		"ra0", "ra1", "apcli0", "wds0", "wds1", "wds2", "wds3"
	};
	const char *selected;

	reset_probe("wds0");
	set_present_ifname("ra0");
	selected = wlan_ifname_find_for_radio_control(
		ifnames, sizeof(ifnames) / sizeof(ifnames[0]),
		fake_is_up, fake_is_present);
	assert(selected != NULL && strcmp(selected, "wds0") == 0);
	assert(probed_count == 4U);
	assert(presence_probed_count == 1U);
}

static void
test_radio_control_uses_first_registered_vif_when_main_is_missing(void)
{
	static const char *const ifnames[] = {
		"ra0", "ra1", "apcli0", "wds0", "wds1", "wds2", "wds3"
	};
	const char *selected;

	reset_probe(NULL);
	set_present_ifname("apcli0");
	selected = wlan_ifname_find_for_radio_control(
		ifnames, sizeof(ifnames) / sizeof(ifnames[0]),
		fake_is_up, fake_is_present);
	assert(selected != NULL && strcmp(selected, "apcli0") == 0);
	assert(probed_count == sizeof(ifnames) / sizeof(ifnames[0]));
	assert(presence_probed_count == 3U);
}

static void
test_radio_control_fails_closed_when_all_vifs_are_absent(void)
{
	static const char *const ifnames[] = {
		"ra0", "ra1", "apcli0", "wds0", "wds1", "wds2", "wds3"
	};

	reset_probe(NULL);
	assert(wlan_ifname_find_for_radio_control(
		ifnames, sizeof(ifnames) / sizeof(ifnames[0]),
		fake_is_up, fake_is_present) == NULL);
	assert(probed_count == sizeof(ifnames) / sizeof(ifnames[0]));
	assert(presence_probed_count == sizeof(ifnames) / sizeof(ifnames[0]));
}

static void
test_radio_control_lookup_rejects_invalid_inputs(void)
{
	static const char *const ifnames[] = { "ra0" };

	reset_probe("ra0");
	assert(wlan_ifname_find_for_radio_control(
		NULL, 1U, fake_is_up, fake_is_present) == NULL);
	assert(wlan_ifname_find_for_radio_control(
		ifnames, 1U, NULL, fake_is_present) == NULL);
	assert(wlan_ifname_find_for_radio_control(
		ifnames, 1U, fake_is_up, NULL) == NULL);
	assert(wlan_ifname_find_for_radio_control(
		ifnames, 0U, fake_is_up, fake_is_present) == NULL);
	assert(probed_count == 0U && presence_probed_count == 0U);
}

int
main(void)
{
	test_primary_interface_keeps_priority();
	test_each_wds_interface_can_supply_radio_control_ifname();
	test_later_active_vif_is_selected_after_inactive_prefix();
	test_no_active_interface_returns_null();
	test_null_and_empty_inputs_fail_closed();
	test_null_entries_are_skipped();
	test_radio_control_falls_back_to_registered_down_main();
	test_radio_control_prefers_later_up_vif_over_down_primary();
	test_radio_control_uses_first_registered_vif_when_main_is_missing();
	test_radio_control_fails_closed_when_all_vifs_are_absent();
	test_radio_control_lookup_rejects_invalid_inputs();
	puts("WLAN interface lookup policy regression: PASS");
	return 0;
}
