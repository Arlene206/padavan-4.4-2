#include "wireless_restart_policy.h"
#include "wireless_radio_policy.h"

#include <stdio.h>
#include <string.h>

static int generator_calls;
static int generator_argument;
static int generator_status;
static int marker_calls;
static int marker_status;
static char marker_name[32];
static int marker_value;

static int
fake_write_marker(const char *name, int value)
{
    marker_calls++;
    snprintf(marker_name, sizeof(marker_name), "%s", name ? name : "");
    marker_value = value;
    return marker_status;
}

static int
fake_generate_config(int disable_autoscan)
{
    generator_calls++;
    generator_argument = disable_autoscan;
    return generator_status;
}

static int
test_no_reload_skips_generator(void)
{
    generator_calls = 0;
    if (wireless_restart_preflight(0, fake_generate_config) != 0)
        return 1;
    if (generator_calls != 0)
        return 1;
    if (wireless_restart_preflight(0, NULL) != 0)
        return 1;
    return 0;
}

static int
test_reload_generates_once_before_caller_continues(void)
{
    generator_calls = 0;
    generator_argument = -1;
    generator_status = 0;

    if (wireless_restart_preflight(1, fake_generate_config) != 0)
        return 1;
    if (generator_calls != 1 || generator_argument != 0)
        return 1;
    return 0;
}

static int
test_generation_failure_is_propagated(void)
{
    generator_calls = 0;
    generator_status = -5;

    if (wireless_restart_preflight(1, fake_generate_config) != -5)
        return 1;
    if (generator_calls != 1)
        return 1;
    return 0;
}

static int
test_missing_generator_fails_closed(void)
{
    if (wireless_restart_preflight(1, NULL) != -EINVAL)
        return 1;
    return 0;
}

static int
test_nonnegative_generator_status_is_preserved(void)
{
    generator_calls = 0;
    generator_status = 1;

    if (wireless_restart_preflight(1, fake_generate_config) != 1)
        return 1;
    if (generator_calls != 1)
        return 1;
    return 0;
}

static int
test_reload_marker_is_written_only_when_requested(void)
{
    marker_calls = 0;
    marker_status = 0;
    marker_name[0] = '\0';
    marker_value = 0;

    if (wireless_restart_publish_marker(0, NULL, NULL) != 0 ||
        marker_calls != 0)
        return 1;
    if (wireless_restart_publish_marker(
            1, "reload_svc_wl", fake_write_marker) != 0)
        return 1;
    return marker_calls != 1 ||
           strcmp(marker_name, "reload_svc_wl") != 0 ||
           marker_value != 1;
}

static int
test_reload_marker_write_failure_is_propagated(void)
{
    marker_calls = 0;
    marker_status = -EIO;
    if (wireless_restart_publish_marker(
            1, "reload_svc_rt", fake_write_marker) != -EIO)
        return 1;
    return marker_calls != 1 ||
           strcmp(marker_name, "reload_svc_rt") != 0 ||
           marker_value != 1;
}

static int
test_marker_failure_is_reported_without_suppressing_radio_recovery(void)
{
    int status;

    marker_calls = 0;
    marker_status = -EIO;
    status = wireless_restart_publish_marker(
        1, "reload_svc_wl", fake_write_marker);
    if (status != -EIO || marker_calls != 1)
        return 1;

    status = wireless_radio_restart_status(0, status);
    if (status != -EIO)
        return 1;

    /* A later successful startup step must not erase the marker failure. */
    status = wireless_radio_restart_status(status, 0);
    return status != -EIO;
}

static int
test_reload_marker_rejects_missing_writer_or_name(void)
{
    marker_calls = 0;
    if (wireless_restart_publish_marker(1, "reload_svc_wl", NULL) != -EINVAL ||
        wireless_restart_publish_marker(1, NULL, fake_write_marker) != -EINVAL ||
        wireless_restart_publish_marker(1, "", fake_write_marker) != -EINVAL)
        return 1;
    return marker_calls != 0;
}

static int
test_apcli_wan_reconnect_tracks_both_restarted_dbdc_bands(void)
{
    if (!wireless_restart_apcli_wan_reconnect_required(1, 1, 1, 0, 0))
        return 1;
    if (!wireless_restart_apcli_wan_reconnect_required(1, 0, 0, 1, 1))
        return 1;
    if (wireless_restart_apcli_wan_reconnect_required(1, 0, 0, 1, 0))
        return 1;
    if (wireless_restart_apcli_wan_reconnect_required(1, 0, 0, 0, 1))
        return 1;
    if (wireless_restart_apcli_wan_reconnect_required(1, 0, -1, 1, 1))
        return 1;
    if (wireless_restart_apcli_wan_reconnect_required(2, 1, 1, 1, 1))
        return 1;
    return 0;
}

int
main(void)
{
    if (test_no_reload_skips_generator() ||
        test_reload_generates_once_before_caller_continues() ||
        test_generation_failure_is_propagated() ||
        test_missing_generator_fails_closed() ||
        test_nonnegative_generator_status_is_preserved() ||
        test_reload_marker_is_written_only_when_requested() ||
        test_reload_marker_write_failure_is_propagated() ||
        test_marker_failure_is_reported_without_suppressing_radio_recovery() ||
        test_reload_marker_rejects_missing_writer_or_name() ||
        test_apcli_wan_reconnect_tracks_both_restarted_dbdc_bands()) {
        fprintf(stderr, "Wireless restart preflight regression: FAIL\n");
        return 1;
    }

    printf("Wireless restart config preflight preserves active radios on generation failure: PASS\n");
    return 0;
}
