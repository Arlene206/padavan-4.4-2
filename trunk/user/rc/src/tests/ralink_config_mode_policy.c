#include <errno.h>
#include <limits.h>
#include <stdio.h>

#include "../ralink_config_mode_policy.h"
#include "../ralink_config_file.h"

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "%s:%d: check failed: %s\n", __FILE__, __LINE__, #condition); \
        return 1; \
    } \
} while (0)

static int
test_ap_mode_omits_mii_router_vlan(void)
{
    int vlan_enabled = 1;

    CHECK(ralink_config_mii_vlan_enabled_status(0, 1, &vlan_enabled) == 0);
    CHECK(vlan_enabled == 0);
    return 0;
}

static int
test_router_mode_enables_mii_vlan(void)
{
    int vlan_enabled = 0;

    CHECK(ralink_config_mii_vlan_enabled_status(0, 0, &vlan_enabled) == 0);
    CHECK(vlan_enabled == 1);
    return 0;
}

static int
test_unknown_mode_fails_closed_and_clears_output(void)
{
    int vlan_enabled = 1;

    CHECK(ralink_config_mii_vlan_enabled_status(EIO, 0, &vlan_enabled) == EIO);
    CHECK(vlan_enabled == 0);
    vlan_enabled = 1;
    CHECK(ralink_config_mii_vlan_enabled_status(EACCES, 1, &vlan_enabled) == EACCES);
    CHECK(vlan_enabled == 0);
    return 0;
}

static int
test_null_output_is_rejected(void)
{
    CHECK(ralink_config_mii_vlan_enabled_status(0, 0, NULL) == EINVAL);
    return 0;
}


static int
test_wep_key_type_resolve_detects_ascii_and_hex_lengths(void)
{
    int should_update = 0, key_type = -1;

    CHECK(ralink_config_wep_key_type_resolve(
        1, 0, "abcde", &should_update, &key_type) == 0);
    CHECK(should_update == 1 && key_type == 1);
    CHECK(ralink_config_wep_key_type_resolve(
        1, 0, "abcdefghijklm", &should_update, &key_type) == 0);
    CHECK(should_update == 1 && key_type == 1);
    CHECK(ralink_config_wep_key_type_resolve(
        1, 0, "0123456789", &should_update, &key_type) == 0);
    CHECK(should_update == 1 && key_type == 0);
    CHECK(ralink_config_wep_key_type_resolve(
        1, 0, "01234567890123456789012345", &should_update, &key_type) == 0);
    CHECK(should_update == 1 && key_type == 0);
    return 0;
}

static int
test_wep_key_type_resolve_preserves_absent_and_legacy_lengths(void)
{
    int should_update = 1, key_type = 1;

    CHECK(ralink_config_wep_key_type_resolve(
        0, 0, NULL, &should_update, &key_type) == 0);
    CHECK(should_update == 0 && key_type == 0);
    CHECK(ralink_config_wep_key_type_resolve(
        1, 0, "12345678", &should_update, &key_type) == 0);
    CHECK(should_update == 0 && key_type == 0);
    return 0;
}

static int
test_wep_key_type_resolve_fails_closed_on_backend_errors(void)
{
    int should_update = 1, key_type = 1;

    CHECK(ralink_config_wep_key_type_resolve(
        -1, EACCES, "abcde", &should_update, &key_type) == EACCES);
    CHECK(should_update == 0 && key_type == 0);
    CHECK(ralink_config_wep_key_type_resolve(
        -1, 0, NULL, &should_update, &key_type) == EIO);
    CHECK(should_update == 0 && key_type == 0);
    CHECK(ralink_config_wep_key_type_resolve(
        1, 0, NULL, &should_update, &key_type) == EIO);
    CHECK(should_update == 0 && key_type == 0);
    CHECK(ralink_config_wep_key_type_resolve(
        2, 0, "abcde", &should_update, &key_type) == EIO);
    CHECK(should_update == 0 && key_type == 0);
    CHECK(ralink_config_wep_key_type_resolve(
        1, 0, "abcde", NULL, &key_type) == EINVAL);
    CHECK(ralink_config_wep_key_type_resolve(
        1, 0, "abcde", &should_update, NULL) == EINVAL);
    return 0;
}


static int
test_nvram_read_status_distinguishes_absence_from_backend_failure(void)
{
    CHECK(ralink_config_nvram_read_status(0, 0, NULL) == 0);
    CHECK(ralink_config_nvram_read_status(1, 0, "configured") == 0);
    CHECK(ralink_config_nvram_read_status(-1, EACCES, NULL) == EACCES);
    CHECK(ralink_config_nvram_read_status(-1, 0, NULL) == EIO);
    CHECK(ralink_config_nvram_read_status(1, 0, NULL) == EIO);
    CHECK(ralink_config_nvram_read_status(2, 0, "invalid") == EIO);
    return 0;
}


static int
test_acl_policy_resolve_preserves_disabled_default_and_valid_modes(void)
{
    int access_policy = 99;
    CHECK(ralink_config_acl_policy_resolve(0, "disabled", &access_policy) == 0);
    CHECK(access_policy == 0);
    CHECK(ralink_config_acl_policy_resolve(0, "", &access_policy) == 0);
    CHECK(access_policy == 0);
    CHECK(ralink_config_acl_policy_resolve(0, "allow", &access_policy) == 0);
    CHECK(access_policy == 1);
    CHECK(ralink_config_acl_policy_resolve(0, "deny", &access_policy) == 0);
    CHECK(access_policy == 2);
    return 0;
}

static int
test_acl_policy_resolve_fails_closed_on_read_and_value_errors(void)
{
    int access_policy = 99;
    CHECK(ralink_config_acl_policy_resolve(EACCES, "deny", &access_policy) == EACCES);
    CHECK(access_policy == 0);
    CHECK(ralink_config_acl_policy_resolve(0, "unexpected", &access_policy) == EINVAL);
    CHECK(access_policy == 0);
    CHECK(ralink_config_acl_policy_resolve(0, NULL, &access_policy) == EINVAL);
    CHECK(access_policy == 0);
    CHECK(ralink_config_acl_policy_resolve(0, "deny", NULL) == EINVAL);
    return 0;
}

static int
test_acl_metadata_resolve_bounds_count_and_guest_selector(void)
{
    int count = -1, guest = -1;
    CHECK(ralink_config_acl_metadata_resolve(0, 2, 0, 1, 32, &count, &guest) == 0);
    CHECK(count == 2 && guest == 1);
    CHECK(ralink_config_acl_metadata_resolve(EIO, 2, 0, 1, 32, &count, &guest) == EIO);
    CHECK(count == 0 && guest == 0);
    CHECK(ralink_config_acl_metadata_resolve(0, -1, 0, 0, 32, &count, &guest) == ERANGE);
    CHECK(count == 0 && guest == 0);
    CHECK(ralink_config_acl_metadata_resolve(0, 33, 0, 0, 32, &count, &guest) == ERANGE);
    CHECK(ralink_config_acl_metadata_resolve(0, 1, EACCES, 1, 32, &count, &guest) == EACCES);
    CHECK(count == 0 && guest == 0);
    CHECK(ralink_config_acl_metadata_resolve(0, 1, 0, 2, 32, &count, &guest) == EINVAL);
    CHECK(count == 0 && guest == 0);
    return 0;
}

static int
test_acl_mac_format_preserves_empty_slot_and_legacy_mac_semantics(void)
{
    char formatted[RALINK_CONFIG_ACL_MAC_SIZE];
    int include = 1;

    CHECK(ralink_config_acl_mac_format(
        "001122AABBCC", formatted, sizeof(formatted), &include) == 0);
    CHECK(include == 1);
    CHECK(strcmp(formatted, "00:11:22:AA:BB:CC") == 0);
    CHECK(ralink_config_acl_mac_format(
        "001122aabbcc", formatted, sizeof(formatted), &include) == 0);
    CHECK(include == 1);
    CHECK(strcmp(formatted, "00:11:22:AA:BB:CC") == 0);

    CHECK(ralink_config_acl_mac_format(
        "", formatted, sizeof(formatted), &include) == 0);
    CHECK(include == 0 && formatted[0] == '\0');
    CHECK(ralink_config_acl_mac_format(
        NULL, formatted, sizeof(formatted), &include) == 0);
    CHECK(include == 0 && formatted[0] == '\0');
    CHECK(ralink_config_acl_mac_format(
        "001122AABB", formatted, sizeof(formatted), &include) == 0);
    CHECK(include == 0 && formatted[0] == '\0');
    CHECK(ralink_config_acl_mac_format(
        "ffffffffffff", formatted, sizeof(formatted), &include) == 0);
    CHECK(include == 0 && formatted[0] == '\0');
    CHECK(ralink_config_acl_mac_format(
        "000000000000", formatted, sizeof(formatted), &include) == 0);
    CHECK(include == 0 && formatted[0] == '\0');

    CHECK(ralink_config_acl_mac_format(
        "001122AABBCC", formatted, 1U, &include) == EINVAL);
    CHECK(ralink_config_acl_mac_format(
        "001122AABBCC", formatted, sizeof(formatted), NULL) == EINVAL);
    return 0;
}

static int
test_acl_mac_format_rejects_non_hex_input(void)
{
    char formatted[RALINK_CONFIG_ACL_MAC_SIZE];
    int include = 1;

    CHECK(ralink_config_acl_mac_format(
        "001122AABBCG", formatted, sizeof(formatted), &include) == 0);
    CHECK(include == 0 && formatted[0] == '\0');

    include = 1;
    CHECK(ralink_config_acl_mac_format(
        "001122AABB/G", formatted, sizeof(formatted), &include) == 0);
    CHECK(include == 0 && formatted[0] == '\0');

    include = 1;
    CHECK(ralink_config_acl_mac_format(
        "001122AABB  ", formatted, sizeof(formatted), &include) == 0);
    CHECK(include == 0 && formatted[0] == '\0');
    return 0;
}

static int
test_acl_list_append_is_bounded_and_never_truncates(void)
{
    char list[40] = "";
    char small[8] = "";
    char edge[3] = "AB";
    size_t length = 0, small_length = 0, edge_length = 2;

    CHECK(ralink_config_acl_list_append(list, sizeof(list), &length, "00:11:22:33:44:55") == 0);
    CHECK(strcmp(list, "00:11:22:33:44:55") == 0);
    CHECK(ralink_config_acl_list_append(list, sizeof(list), &length, "AA:BB:CC:DD:EE:FF") == 0);
    CHECK(strcmp(list, "00:11:22:33:44:55;AA:BB:CC:DD:EE:FF") == 0);
    CHECK(length == strlen(list));
    CHECK(ralink_config_acl_list_append(small, sizeof(small), &small_length, "AA:BB:CC:DD:EE:FF") == ENOSPC);
    CHECK(small_length == 0 && small[0] == '\0');
    CHECK(ralink_config_acl_list_append(edge, sizeof(edge), &edge_length, "C") == ENOSPC);
    CHECK(edge_length == 2 && strcmp(edge, "AB") == 0);
    CHECK(ralink_config_acl_list_append(list, sizeof(list), &length, "") == EINVAL);
    CHECK(ralink_config_acl_list_append(list, sizeof(list), NULL, "00:11:22:33:44:55") == EINVAL);
    return 0;
}

static int
test_wpa_psk_snapshot_value_is_bounded_and_line_safe(void)
{
    char max_value[RALINK_CONFIG_WPA_PSK_MAX_LENGTH + 1U];
    char oversized[RALINK_CONFIG_WPA_PSK_MAX_LENGTH + 2U];
    size_t i;

    CHECK(ralink_config_wpa_psk_status("") == 0);
    CHECK(ralink_config_wpa_psk_status("12345678") == 0);
    CHECK(ralink_config_wpa_psk_status("0123456789abcdef") == 0);

    for (i = 0; i < RALINK_CONFIG_WPA_PSK_MAX_LENGTH; ++i)
        max_value[i] = 'A';
    max_value[RALINK_CONFIG_WPA_PSK_MAX_LENGTH] = '\0';
    CHECK(ralink_config_wpa_psk_status(max_value) == 0);

    for (i = 0; i < RALINK_CONFIG_WPA_PSK_MAX_LENGTH + 1U; ++i)
        oversized[i] = 'B';
    oversized[RALINK_CONFIG_WPA_PSK_MAX_LENGTH + 1U] = '\0';
    CHECK(ralink_config_wpa_psk_status(oversized) == ENAMETOOLONG);
    CHECK(ralink_config_wpa_psk_status("valid\nInjected=1") == EINVAL);
    CHECK(ralink_config_wpa_psk_status("valid\rInjected=1") == EINVAL);
    CHECK(ralink_config_wpa_psk_status(NULL) == EINVAL);
    return 0;
}

static int
test_wpa_psk_auth_mode_requires_ui_valid_credentials(void)
{
    char printable[64];
    char hex_key[65];
    char non_hex_key[65];
    char high_bit[9];
    char leading_quote[9];
    char with_tab[] = "Passwor\t";
    char with_newline[] = "pass\nword";
    size_t i;

    for (i = 0; i < 63U; ++i)
        printable[i] = 'P';
    printable[63] = '\0';

    for (i = 0; i < 64U; ++i) {
        hex_key[i] = "0123456789abcdef"[i % 16U];
        non_hex_key[i] = 'G';
    }
    hex_key[64] = '\0';
    non_hex_key[64] = '\0';

    for (i = 0; i < 7U; ++i) {
        high_bit[i] = 'P';
        leading_quote[i + 1U] = 'P';
    }
    high_bit[7] = (char)0x80;
    high_bit[8] = '\0';
    leading_quote[0] = '"';
    leading_quote[8] = '\0';

    CHECK(ralink_config_wpa_psk_auth_status("psk", "password") == 0);
    CHECK(ralink_config_wpa_psk_auth_status("psk", "        ") == 0);
    CHECK(ralink_config_wpa_psk_auth_status("psk", printable) == 0);
    CHECK(ralink_config_wpa_psk_auth_status("psk", hex_key) == 0);
    CHECK(ralink_config_wpa_psk_auth_status("psk", "") == EINVAL);
    CHECK(ralink_config_wpa_psk_auth_status("psk", "1234567") == EINVAL);
    CHECK(ralink_config_wpa_psk_auth_status("psk", non_hex_key) == EINVAL);
    CHECK(ralink_config_wpa_psk_auth_status("psk", high_bit) == EINVAL);
    CHECK(ralink_config_wpa_psk_auth_status("psk", with_tab) == EINVAL);
    CHECK(ralink_config_wpa_psk_auth_status("psk", leading_quote) == EINVAL);
    CHECK(ralink_config_wpa_psk_auth_status("psk", with_newline) == EINVAL);

    /* Empty/short legacy key fields remain harmless when PSK is not selected. */
    CHECK(ralink_config_wpa_psk_auth_status("open", "") == 0);
    CHECK(ralink_config_wpa_psk_auth_status("wpa", "short") == 0);
    CHECK(ralink_config_wpa_psk_auth_status(NULL, "password") == EINVAL);
    CHECK(ralink_config_wpa_psk_auth_status("psk", NULL) == EINVAL);
    return 0;
}

static int
test_wep_key_auth_status_matches_both_band_ui_rules(void)
{
    char wep128_ascii[] = "abcdefghijklm";
    char wep128_hex[] = "0123456789abcdef0123456789";
    char bad_wep128_hex[] = "0123456789abcdef012345678G";
    char high_bit_ascii[6] = {'a', 'b', 'c', 'd', (char)0x80, '\0'};
    char leading_quote[6] = {'"', 'b', 'c', 'd', 'e', '\0'};

    CHECK(ralink_config_wep_key_auth_status(0, "open", "") == 0);
    CHECK(ralink_config_wep_key_auth_status(0, "shared", "bad") == 0);

    CHECK(ralink_config_wep_key_auth_status(1, "open", "abcde") == 0);
    CHECK(ralink_config_wep_key_auth_status(1, "shared", "0123456789") == 0);
    CHECK(ralink_config_wep_key_auth_status(1, "open", "     ") == 0);
    CHECK(ralink_config_wep_key_auth_status(1, "open", "abcd") == EINVAL);
    CHECK(ralink_config_wep_key_auth_status(1, "open", "012345678G") == EINVAL);
    CHECK(ralink_config_wep_key_auth_status(1, "open", leading_quote) == EINVAL);
    CHECK(ralink_config_wep_key_auth_status(1, "open", high_bit_ascii) == EINVAL);

    CHECK(ralink_config_wep_key_auth_status(2, "open", wep128_ascii) == 0);
    CHECK(ralink_config_wep_key_auth_status(2, "shared", wep128_hex) == 0);
    CHECK(ralink_config_wep_key_auth_status(2, "open", "abcdefghijk") == EINVAL);
    CHECK(ralink_config_wep_key_auth_status(2, "open", bad_wep128_hex) == EINVAL);

    /* Other auth modes and RADIUS do not consume this WEP key field. */
    CHECK(ralink_config_wep_key_auth_status(1, "psk", "short") == 0);
    CHECK(ralink_config_wep_key_auth_status(2, "wpa", "") == 0);
    CHECK(ralink_config_wep_key_auth_status(2, "wpa2", "bad") == 0);
    CHECK(ralink_config_wep_key_auth_status(2, "radius", "bad") == 0);

    CHECK(ralink_config_wep_key_auth_status(-1, "open", "abcde") == EINVAL);
    CHECK(ralink_config_wep_key_auth_status(3, "open", "abcde") == EINVAL);
    CHECK(ralink_config_wep_key_auth_status(1, "unknown", "abcde") == EINVAL);
    CHECK(ralink_config_wep_key_auth_status(1, NULL, "abcde") == EINVAL);
    CHECK(ralink_config_wep_key_auth_status(1, "open", NULL) == EINVAL);
    return 0;
}

static int
test_wep_key_snapshot_value_is_bounded_and_line_safe(void)
{
    char maximum[RALINK_CONFIG_WEP_KEY_MAX_LENGTH + 1U];
    char oversized[RALINK_CONFIG_WEP_KEY_MAX_LENGTH + 2U];
    size_t i;

    CHECK(ralink_config_wep_key_value_status("") == 0);
    CHECK(ralink_config_wep_key_value_status("ABCDE") == 0);
    CHECK(ralink_config_wep_key_value_status("0123456789") == 0);

    for (i = 0; i < RALINK_CONFIG_WEP_KEY_MAX_LENGTH; ++i)
        maximum[i] = 'A';
    maximum[RALINK_CONFIG_WEP_KEY_MAX_LENGTH] = '\0';
    CHECK(ralink_config_wep_key_value_status(maximum) == 0);

    for (i = 0; i < RALINK_CONFIG_WEP_KEY_MAX_LENGTH + 1U; ++i)
        oversized[i] = 'B';
    oversized[RALINK_CONFIG_WEP_KEY_MAX_LENGTH + 1U] = '\0';
    CHECK(ralink_config_wep_key_value_status(oversized) == ENAMETOOLONG);
    CHECK(ralink_config_wep_key_value_status("abc\ndef") == EINVAL);
    CHECK(ralink_config_wep_key_value_status("abc\rdef") == EINVAL);
    CHECK(ralink_config_wep_key_value_status(NULL) == EINVAL);
    return 0;
}

static int
test_ssid_snapshot_value_is_bounded_and_line_safe(void)
{
    char maximum[RALINK_CONFIG_SSID_MAX_LENGTH + 1U];
    char oversized[RALINK_CONFIG_SSID_MAX_LENGTH + 2U];
    size_t i;

    CHECK(ralink_config_ssid_status("") == 0);
    CHECK(ralink_config_ssid_status("Padavan") == 0);
    for (i = 0; i < RALINK_CONFIG_SSID_MAX_LENGTH; ++i)
        maximum[i] = 'S';
    maximum[RALINK_CONFIG_SSID_MAX_LENGTH] = '\0';
    CHECK(ralink_config_ssid_status(maximum) == 0);
    for (i = 0; i < RALINK_CONFIG_SSID_MAX_LENGTH + 1U; ++i)
        oversized[i] = 'X';
    oversized[RALINK_CONFIG_SSID_MAX_LENGTH + 1U] = '\0';
    CHECK(ralink_config_ssid_status(oversized) == ENAMETOOLONG);
    CHECK(ralink_config_ssid_status("Main\nWPAPSK1=leak") == EINVAL);
    CHECK(ralink_config_ssid_status("Main\rWPAPSK1=leak") == EINVAL);
    CHECK(ralink_config_ssid_status(NULL) == EINVAL);
    return 0;
}

static int
test_ssid_character_policy_matches_browser_ascii_and_cjk_allowlist(void)
{
    CHECK(ralink_config_ssid_status("") == 0);
    CHECK(ralink_config_ssid_status("ASUS_5G") == 0);
    CHECK(ralink_config_ssid_status("\"quoted SSID\"") == 0);
    CHECK(ralink_config_ssid_status("\xE4\xB8\x80\xE9\xBE\xA5") == 0);
    CHECK(ralink_config_ssid_status("A\xE4\xB8\x80" "B") == 0);

    CHECK(ralink_config_ssid_status("\t") == EINVAL);
    CHECK(ralink_config_ssid_status("\x01") == EINVAL);
    CHECK(ralink_config_ssid_status("\x7f") == EINVAL);
    CHECK(ralink_config_ssid_status("\xC3\xA9") == EINVAL);
    CHECK(ralink_config_ssid_status("\xF0\x9F\x8C\x90") == EINVAL);
    CHECK(ralink_config_ssid_status("\xE9\xBE\xA6") == EINVAL);
    CHECK(ralink_config_ssid_status("\xE4\xB8") == EINVAL);
    CHECK(ralink_config_ssid_status("\xE4\x28\x80") == EINVAL);
    return 0;
}

static int
test_radius_ipaddr_normalize_matches_ui_ipv4_rules(void)
{
    char address[RALINK_CONFIG_IPV4_TEXT_SIZE] = "";
    char leading_zeroes[] = "001.002.003.004";
    char loopback[] = "127.0.0.1";
    char all_zero[] = "0.1.2.3";
    char first_octet_zero[] = "000.1.2.3";
    char multicast[] = "224.0.0.1";
    char broadcast[] = "255.255.255.255";
    char octet_overflow[] = "192.168.1.256";
    char missing_octet[] = "192.168.1";
    char extra_octet[] = "192.168.1.1.1";
    char nondigit[] = "192.168.x.1";
    char leading_space[] = " 192.168.1.1";
    char too_long[] = "192.168.001.0001";
    char newline[] = "192.168.1.1\n";

    CHECK(ralink_config_radius_ipaddr_normalize(NULL, sizeof(address)) == EINVAL);
    CHECK(ralink_config_radius_ipaddr_normalize(address, sizeof(address)) == 0);
    CHECK(address[0] == '\0');

    strcpy(address, "192.168.1.1");
    CHECK(ralink_config_radius_ipaddr_normalize(address, sizeof(address)) == 0);
    CHECK(strcmp(address, "192.168.1.1") == 0);

    CHECK(ralink_config_radius_ipaddr_normalize(loopback, sizeof(loopback)) == 0);
    CHECK(strcmp(loopback, "127.0.0.1") == 0);
    CHECK(ralink_config_radius_ipaddr_normalize(leading_zeroes, sizeof(leading_zeroes)) == 0);
    CHECK(strcmp(leading_zeroes, "1.2.3.4") == 0);

    CHECK(ralink_config_radius_ipaddr_normalize(all_zero, sizeof(all_zero)) == EINVAL);
    CHECK(ralink_config_radius_ipaddr_normalize(first_octet_zero, sizeof(first_octet_zero)) == EINVAL);
    CHECK(ralink_config_radius_ipaddr_normalize(multicast, sizeof(multicast)) == EINVAL);
    CHECK(ralink_config_radius_ipaddr_normalize(broadcast, sizeof(broadcast)) == EINVAL);
    CHECK(ralink_config_radius_ipaddr_normalize(octet_overflow, sizeof(octet_overflow)) == EINVAL);
    CHECK(ralink_config_radius_ipaddr_normalize(missing_octet, sizeof(missing_octet)) == EINVAL);
    CHECK(ralink_config_radius_ipaddr_normalize(extra_octet, sizeof(extra_octet)) == EINVAL);
    CHECK(ralink_config_radius_ipaddr_normalize(nondigit, sizeof(nondigit)) == EINVAL);
    CHECK(ralink_config_radius_ipaddr_normalize(leading_space, sizeof(leading_space)) == EINVAL);
    CHECK(ralink_config_radius_ipaddr_normalize(too_long, sizeof(too_long)) == ENAMETOOLONG);
    CHECK(ralink_config_radius_ipaddr_normalize(newline, sizeof(newline)) == EINVAL);
    CHECK(ralink_config_radius_ipaddr_normalize(address, 8U) == EINVAL);
    return 0;
}

static int
test_lan_ipaddr_normalize_matches_ui_unicast_rules(void)
{
    char empty[] = "";
    char valid[] = "192.168.1.1";
    char leading_zeroes[] = "001.002.003.004";
    char loopback[] = "127.0.0.1";
    char first_a_endpoint[] = "1.0.0.0";
    char last_a_endpoint[] = "126.255.255.255";
    char first_c_endpoint[] = "128.0.0.0";
    char first_a_host[] = "1.0.0.1";
    char last_a_host[] = "126.255.255.254";
    char first_c_host[] = "128.0.0.1";
    char invalid_network[] = "224.0.0.1";

    CHECK(ralink_config_lan_ipaddr_normalize(NULL, 16U) == EINVAL);
    CHECK(ralink_config_lan_ipaddr_normalize(empty, sizeof(empty)) == EINVAL);
    CHECK(ralink_config_lan_ipaddr_normalize(valid, sizeof(valid)) == 0);
    CHECK(strcmp(valid, "192.168.1.1") == 0);
    CHECK(ralink_config_lan_ipaddr_normalize(leading_zeroes, sizeof(leading_zeroes)) == 0);
    CHECK(strcmp(leading_zeroes, "1.2.3.4") == 0);

    CHECK(ralink_config_lan_ipaddr_normalize(loopback, sizeof(loopback)) == EINVAL);
    CHECK(ralink_config_lan_ipaddr_normalize(first_a_endpoint, sizeof(first_a_endpoint)) == EINVAL);
    CHECK(ralink_config_lan_ipaddr_normalize(last_a_endpoint, sizeof(last_a_endpoint)) == EINVAL);
    CHECK(ralink_config_lan_ipaddr_normalize(first_c_endpoint, sizeof(first_c_endpoint)) == EINVAL);
    CHECK(ralink_config_lan_ipaddr_normalize(invalid_network, sizeof(invalid_network)) == EINVAL);
    CHECK(ralink_config_lan_ipaddr_normalize(first_a_host, sizeof(first_a_host)) == 0);
    CHECK(ralink_config_lan_ipaddr_normalize(last_a_host, sizeof(last_a_host)) == 0);
    CHECK(ralink_config_lan_ipaddr_normalize(first_c_host, sizeof(first_c_host)) == 0);
    return 0;
}

static int
test_radius_key_status_matches_ui_printable_string_rules(void)
{
    char maximum[RALINK_CONFIG_WPA_PSK_MAX_LENGTH + 1U];
    char oversized[RALINK_CONFIG_WPA_PSK_MAX_LENGTH + 2U];
    char embedded_quote[] = {'s', 'h', 'a', 'r', 'e', 'd', '"', 's', 'e', 'c', 'r', 'e', 't', '\0'};
    char leading_quote[] = {'"', 's', 'e', 'c', 'r', 'e', 't', '\0'};
    char tab_value[] = "shared\tsecret";
    char newline_value[] = "shared\nsecret";
    char carriage_return[] = "radius\rkey";
    char high_bit[] = {'s', 'h', 'a', 'r', 'e', 'd', (char)0x80, '\0'};
    size_t i;

    CHECK(ralink_config_radius_key_status(NULL) == EINVAL);
    CHECK(ralink_config_radius_key_status("") == 0);
    CHECK(ralink_config_radius_key_status("                ") == 0);
    CHECK(ralink_config_radius_key_status("shared-secret") == 0);
    CHECK(ralink_config_radius_key_status(embedded_quote) == 0);
    CHECK(ralink_config_radius_key_status(leading_quote) == EINVAL);
    CHECK(ralink_config_radius_key_status(tab_value) == EINVAL);
    CHECK(ralink_config_radius_key_status(newline_value) == EINVAL);
    CHECK(ralink_config_radius_key_status(carriage_return) == EINVAL);
    CHECK(ralink_config_radius_key_status(high_bit) == EINVAL);

    for (i = 0; i < RALINK_CONFIG_WPA_PSK_MAX_LENGTH; ++i)
        maximum[i] = 'R';
    maximum[RALINK_CONFIG_WPA_PSK_MAX_LENGTH] = '\0';
    CHECK(ralink_config_radius_key_status(maximum) == 0);

    for (i = 0; i < RALINK_CONFIG_WPA_PSK_MAX_LENGTH + 1U; ++i)
        oversized[i] = 'R';
    oversized[RALINK_CONFIG_WPA_PSK_MAX_LENGTH + 1U] = '\0';
    CHECK(ralink_config_radius_key_status(oversized) == ENAMETOOLONG);
    return 0;
}

static int
test_radius_port_bounds_preserve_valid_legacy_range(void)
{
    CHECK(ralink_config_radius_port_status(0) == 0);
    CHECK(ralink_config_radius_port_status(1812) == 0);
    CHECK(ralink_config_radius_port_status(65535) == 0);
    CHECK(ralink_config_radius_port_status(-1) == ERANGE);
    CHECK(ralink_config_radius_port_status(65536) == ERANGE);
    return 0;
}

static int
test_wds_peer_count_is_bounded_by_web_ui_capacity(void)
{
    CHECK(RALINK_CONFIG_WDS_MAX_ENTRIES == 4);
    CHECK(ralink_config_wds_count_status(-1) == ERANGE);
    CHECK(ralink_config_wds_count_status(0) == 0);
    CHECK(ralink_config_wds_count_status(1) == 0);
    CHECK(ralink_config_wds_count_status(4) == 0);
    CHECK(ralink_config_wds_count_status(5) == ERANGE);
    return 0;
}

static int
test_wireless_mode_selectors_are_bounded(void)
{
    CHECK(ralink_config_mode_x_status(0) == 0);
    CHECK(ralink_config_mode_x_status(1) == 0);
    CHECK(ralink_config_mode_x_status(2) == 0);
    CHECK(ralink_config_mode_x_status(3) == 0);
    CHECK(ralink_config_mode_x_status(4) == 0);
    CHECK(ralink_config_mode_x_status(-1) == EINVAL);
    CHECK(ralink_config_mode_x_status(5) == EINVAL);

    CHECK(ralink_config_wds_apply_status(0) == 0);
    CHECK(ralink_config_wds_apply_status(1) == 0);
    CHECK(ralink_config_wds_apply_status(-1) == EINVAL);
    CHECK(ralink_config_wds_apply_status(2) == EINVAL);
    return 0;
}

static int
test_wds_peer_list_is_only_required_for_explicit_bridge_modes(void)
{
    int required = -1;

    CHECK(ralink_config_wds_peer_list_required(0, 99, &required) == 0);
    CHECK(required == 0);
    CHECK(ralink_config_wds_peer_list_required(3, 99, &required) == 0);
    CHECK(required == 0);
    CHECK(ralink_config_wds_peer_list_required(4, -1, &required) == 0);
    CHECK(required == 0);

    CHECK(ralink_config_wds_peer_list_required(1, 0, &required) == 0);
    CHECK(required == 0);
    CHECK(ralink_config_wds_peer_list_required(2, 0, &required) == 0);
    CHECK(required == 0);
    CHECK(ralink_config_wds_peer_list_required(1, 1, &required) == 0);
    CHECK(required == 1);
    CHECK(ralink_config_wds_peer_list_required(2, 1, &required) == 0);
    CHECK(required == 1);

    CHECK(ralink_config_wds_peer_list_required(5, 0, &required) == EINVAL);
    CHECK(required == 0);
    CHECK(ralink_config_wds_peer_list_required(1, 2, &required) == EINVAL);
    CHECK(required == 0);
    CHECK(ralink_config_wds_peer_list_required(1, 0, NULL) == EINVAL);
    return 0;
}

static int
test_wps_pin_snapshot_value_accepts_only_valid_factory_pins(void)
{
    CHECK(ralink_config_wps_pin_status("") == 0);
    CHECK(ralink_config_wps_pin_status("1234") == 0);
    CHECK(ralink_config_wps_pin_status("12345670") == 0);
    CHECK(ralink_config_wps_pin_status("00000000") == 0);
    CHECK(ralink_config_wps_pin_status("12345671") == EINVAL);
    CHECK(ralink_config_wps_pin_status("123") == EINVAL);
    CHECK(ralink_config_wps_pin_status("12345") == EINVAL);
    CHECK(ralink_config_wps_pin_status("1234567") == EINVAL);
    CHECK(ralink_config_wps_pin_status("123456789") == EINVAL);
    CHECK(ralink_config_wps_pin_status("12A4") == EINVAL);
    CHECK(ralink_config_wps_pin_status("1234\nInjected=1") == EINVAL);
    CHECK(ralink_config_wps_pin_status(NULL) == EINVAL);
    return 0;
}

static int
test_boolean_access_policy_rejects_non_boolean_values(void)
{
    CHECK(ralink_config_bool_value_status(0) == 0);
    CHECK(ralink_config_bool_value_status(1) == 0);
    CHECK(ralink_config_bool_value_status(-1) == EINVAL);
    CHECK(ralink_config_bool_value_status(2) == EINVAL);
    return 0;
}

static int
test_gmode_matches_band_specific_wireless_ui_options(void)
{
    int mode;

    for (mode = 0; mode <= 6; ++mode)
        CHECK(ralink_config_gmode_status(mode, 0) == 0);
    for (mode = 0; mode <= 5; ++mode)
        CHECK(ralink_config_gmode_status(mode, 1) == 0);

    CHECK(ralink_config_gmode_status(-1, 0) == EINVAL);
    CHECK(ralink_config_gmode_status(7, 0) == EINVAL);
    CHECK(ralink_config_gmode_status(-1, 1) == EINVAL);
    CHECK(ralink_config_gmode_status(6, 1) == EINVAL);
    CHECK(ralink_config_gmode_status(0, -1) == EINVAL);
    CHECK(ralink_config_gmode_status(0, 2) == EINVAL);
    return 0;
}

static int
test_ht_bandwidth_matches_band_specific_wireless_ui_options(void)
{
    int mode;

    for (mode = 0; mode <= 1; ++mode)
        CHECK(ralink_config_ht_bw_status(mode, 0) == 0);
    for (mode = 0; mode <= 3; ++mode)
        CHECK(ralink_config_ht_bw_status(mode, 1) == 0);

    CHECK(ralink_config_ht_bw_status(-1, 0) == EINVAL);
    CHECK(ralink_config_ht_bw_status(2, 0) == EINVAL);
    CHECK(ralink_config_ht_bw_status(-1, 1) == EINVAL);
    CHECK(ralink_config_ht_bw_status(4, 1) == EINVAL);
    CHECK(ralink_config_ht_bw_status(0, -1) == EINVAL);
    CHECK(ralink_config_ht_bw_status(0, 2) == EINVAL);
    return 0;
}

static int
test_main_auth_selector_rejects_unknown_or_weaker_fallbacks(void)
{
    CHECK(ralink_config_auth_selector_status("", 99, 0, "") == 0);
    CHECK(ralink_config_auth_selector_status("open", 99, 2, "") == 0);
    CHECK(ralink_config_auth_selector_status("open", 99, 3, "") == EINVAL);
    CHECK(ralink_config_auth_selector_status("shared", 99, 99, "") == 0);
    CHECK(ralink_config_auth_selector_status("radius", 99, 99, "") == 0);

    CHECK(ralink_config_auth_selector_status("psk", 0, 0, "aes") == 0);
    CHECK(ralink_config_auth_selector_status("psk", 1, 0, "tkip") == 0);
    CHECK(ralink_config_auth_selector_status("psk", 2, 0, "tkip+aes") == 0);
    CHECK(ralink_config_auth_selector_status("psk", 3, 0, "aes") == EINVAL);
    CHECK(ralink_config_auth_selector_status("psk", 1, 0, "none") == EINVAL);

    CHECK(ralink_config_auth_selector_status("wpa", 3, 0, "aes") == 0);
    CHECK(ralink_config_auth_selector_status("wpa", 4, 0, "tkip+aes") == 0);
    CHECK(ralink_config_auth_selector_status("wpa", 2, 0, "aes") == EINVAL);
    CHECK(ralink_config_auth_selector_status("wpa2", 99, 0, "aes") == 0);
    CHECK(ralink_config_auth_selector_status("wpa2", 99, 0, "invalid") == EINVAL);
    CHECK(ralink_config_auth_selector_status("unsupported", 0, 0, "aes") == EINVAL);
    CHECK(ralink_config_auth_selector_status(NULL, 0, 0, "aes") == EINVAL);
    return 0;
}

static int
test_guest_auth_selector_rejects_unknown_or_weaker_fallbacks(void)
{
    CHECK(ralink_config_guest_auth_selector_status("", 99, "") == 0);
    CHECK(ralink_config_guest_auth_selector_status("open", 99, "") == 0);

    CHECK(ralink_config_guest_auth_selector_status("psk", 0, "tkip") == 0);
    CHECK(ralink_config_guest_auth_selector_status("psk", 1, "aes") == 0);
    CHECK(ralink_config_guest_auth_selector_status("psk", 2, "tkip+aes") == 0);
    CHECK(ralink_config_guest_auth_selector_status("psk", 3, "aes") == EINVAL);
    CHECK(ralink_config_guest_auth_selector_status("psk", 1, "invalid") == EINVAL);
    CHECK(ralink_config_guest_auth_selector_status("radius", 1, "aes") == EINVAL);
    CHECK(ralink_config_guest_auth_selector_status(NULL, 0, "aes") == EINVAL);
    return 0;
}

static int
test_apcli_auth_selector_rejects_unrecognized_fallbacks(void)
{
    CHECK(ralink_config_apcli_auth_selector_status("", 99, "") == 0);
    CHECK(ralink_config_apcli_auth_selector_status("open", 99, "invalid") == 0);
    CHECK(ralink_config_apcli_auth_selector_status("psk", 1, "tkip") == 0);
    CHECK(ralink_config_apcli_auth_selector_status("psk", 2, "aes") == 0);
    CHECK(ralink_config_apcli_auth_selector_status("psk", 0, "aes") == EINVAL);
    CHECK(ralink_config_apcli_auth_selector_status("psk", 2, "tkip+aes") == EINVAL);
    CHECK(ralink_config_apcli_auth_selector_status("unsupported", 1, "aes") == EINVAL);
    CHECK(ralink_config_apcli_auth_selector_status(NULL, 1, "aes") == EINVAL);
    return 0;
}

static int
test_gtk_rekey_interval_matches_wireless_ui_bounds(void)
{
    CHECK(ralink_config_gtk_rekey_status(0) == 0);
    CHECK(ralink_config_gtk_rekey_status(1) == 0);
    CHECK(ralink_config_gtk_rekey_status(2592000) == 0);
    CHECK(ralink_config_gtk_rekey_status(-1) == EINVAL);
    CHECK(ralink_config_gtk_rekey_status(2592001) == EINVAL);
    CHECK(ralink_config_gtk_rekey_status(INT_MIN) == EINVAL);
    CHECK(ralink_config_gtk_rekey_status(INT_MAX) == EINVAL);
    return 0;
}

static int
test_stream_count_resolve_preserves_legacy_clamping(void)
{
    int resolved = -1;

    CHECK(ralink_config_stream_count_resolve(2, 3, &resolved) == 0);
    CHECK(resolved == 2);
    CHECK(ralink_config_stream_count_resolve(0, 3, &resolved) == 0);
    CHECK(resolved == 1);
    CHECK(ralink_config_stream_count_resolve(-4, 2, &resolved) == 0);
    CHECK(resolved == 1);
    CHECK(ralink_config_stream_count_resolve(8, 2, &resolved) == 0);
    CHECK(resolved == 2);
    CHECK(ralink_config_stream_count_resolve(1, 0, &resolved) == 0);
    CHECK(resolved == 0);
    CHECK(ralink_config_stream_count_resolve(1, -1, &resolved) == EINVAL);
    CHECK(ralink_config_stream_count_resolve(1, 2, NULL) == EINVAL);
    return 0;
}

static int
test_beacon_period_resolve_preserves_legacy_default_and_range(void)
{
    int period = -1;

    CHECK(ralink_config_beacon_period_resolve(20, &period) == 0);
    CHECK(period == 20);
    CHECK(ralink_config_beacon_period_resolve(100, &period) == 0);
    CHECK(period == 100);
    CHECK(ralink_config_beacon_period_resolve(1000, &period) == 0);
    CHECK(period == 1000);
    CHECK(ralink_config_beacon_period_resolve(19, &period) == 0);
    CHECK(period == 100);
    CHECK(ralink_config_beacon_period_resolve(1001, &period) == 0);
    CHECK(period == 100);
    CHECK(ralink_config_beacon_period_resolve(INT_MIN, &period) == 0);
    CHECK(period == 100);
    CHECK(ralink_config_beacon_period_resolve(INT_MAX, &period) == 0);
    CHECK(period == 100);
    CHECK(ralink_config_beacon_period_resolve(100, NULL) == EINVAL);
    return 0;
}

static int
test_dtim_period_resolve_preserves_legacy_default_and_range(void)
{
    int period = -1;

    CHECK(ralink_config_dtim_period_resolve(1, &period) == 0);
    CHECK(period == 1);
    CHECK(ralink_config_dtim_period_resolve(128, &period) == 0);
    CHECK(period == 128);
    CHECK(ralink_config_dtim_period_resolve(255, &period) == 0);
    CHECK(period == 255);
    CHECK(ralink_config_dtim_period_resolve(0, &period) == 0);
    CHECK(period == 1);
    CHECK(ralink_config_dtim_period_resolve(256, &period) == 0);
    CHECK(period == 1);
    CHECK(ralink_config_dtim_period_resolve(INT_MIN, &period) == 0);
    CHECK(period == 1);
    CHECK(ralink_config_dtim_period_resolve(INT_MAX, &period) == 0);
    CHECK(period == 1);
    CHECK(ralink_config_dtim_period_resolve(1, NULL) == EINVAL);
    return 0;
}

static int
test_tx_preamble_resolve_preserves_legacy_default_and_range(void)
{
    int preamble = -1;

    CHECK(ralink_config_tx_preamble_resolve(0, &preamble) == 0);
    CHECK(preamble == 0);
    CHECK(ralink_config_tx_preamble_resolve(1, &preamble) == 0);
    CHECK(preamble == 1);
    CHECK(ralink_config_tx_preamble_resolve(-1, &preamble) == 0);
    CHECK(preamble == 0);
    CHECK(ralink_config_tx_preamble_resolve(2, &preamble) == 0);
    CHECK(preamble == 0);
    CHECK(ralink_config_tx_preamble_resolve(INT_MIN, &preamble) == 0);
    CHECK(preamble == 0);
    CHECK(ralink_config_tx_preamble_resolve(INT_MAX, &preamble) == 0);
    CHECK(preamble == 0);
    CHECK(ralink_config_tx_preamble_resolve(1, NULL) == EINVAL);
    return 0;
}

static int
test_rts_threshold_resolve_preserves_default_and_range(void)
{
    int threshold = -1;

    CHECK(ralink_config_rts_threshold_resolve(1, &threshold) == 0);
    CHECK(threshold == 1);
    CHECK(ralink_config_rts_threshold_resolve(2347, &threshold) == 0);
    CHECK(threshold == 2347);
    CHECK(ralink_config_rts_threshold_resolve(500, &threshold) == 0);
    CHECK(threshold == 500);
    CHECK(ralink_config_rts_threshold_resolve(0, &threshold) == 0);
    CHECK(threshold == 2347);
    CHECK(ralink_config_rts_threshold_resolve(2348, &threshold) == 0);
    CHECK(threshold == 2347);
    CHECK(ralink_config_rts_threshold_resolve(INT_MIN, &threshold) == 0);
    CHECK(threshold == 2347);
    CHECK(ralink_config_rts_threshold_resolve(INT_MAX, &threshold) == 0);
    CHECK(threshold == 2347);
    CHECK(ralink_config_rts_threshold_resolve(1, NULL) == EINVAL);
    return 0;
}

static int
test_frag_threshold_resolve_preserves_default_and_range(void)
{
    int threshold = -1;

    CHECK(ralink_config_frag_threshold_resolve(256, &threshold) == 0);
    CHECK(threshold == 256);
    CHECK(ralink_config_frag_threshold_resolve(2346, &threshold) == 0);
    CHECK(threshold == 2346);
    CHECK(ralink_config_frag_threshold_resolve(1400, &threshold) == 0);
    CHECK(threshold == 1400);
    CHECK(ralink_config_frag_threshold_resolve(255, &threshold) == 0);
    CHECK(threshold == 2346);
    CHECK(ralink_config_frag_threshold_resolve(2347, &threshold) == 0);
    CHECK(threshold == 2346);
    CHECK(ralink_config_frag_threshold_resolve(INT_MIN, &threshold) == 0);
    CHECK(threshold == 2346);
    CHECK(ralink_config_frag_threshold_resolve(INT_MAX, &threshold) == 0);
    CHECK(threshold == 2346);
    CHECK(ralink_config_frag_threshold_resolve(256, NULL) == EINVAL);
    return 0;
}

static int
test_nonzero_flag_resolve_preserves_legacy_truthiness(void)
{
    int enabled = -1;

    CHECK(ralink_config_nonzero_flag_resolve(0, &enabled) == 0);
    CHECK(enabled == 0);
    CHECK(ralink_config_nonzero_flag_resolve(1, &enabled) == 0);
    CHECK(enabled == 1);
    CHECK(ralink_config_nonzero_flag_resolve(-1, &enabled) == 0);
    CHECK(enabled == 1);
    CHECK(ralink_config_nonzero_flag_resolve(INT_MIN, &enabled) == 0);
    CHECK(enabled == 1);
    CHECK(ralink_config_nonzero_flag_resolve(INT_MAX, &enabled) == 0);
    CHECK(enabled == 1);
    CHECK(ralink_config_nonzero_flag_resolve(0, NULL) == EINVAL);
    return 0;
}

static int
test_txbf_resolve_preserves_both_legacy_gates(void)
{
    int enabled = -1;

    CHECK(ralink_config_txbf_resolve(0, 1, &enabled) == 0);
    CHECK(enabled == 0);
    CHECK(ralink_config_txbf_resolve(-1, 1, &enabled) == 0);
    CHECK(enabled == 0);
    CHECK(ralink_config_txbf_resolve(1, 0, &enabled) == 0);
    CHECK(enabled == 0);
    CHECK(ralink_config_txbf_resolve(1, -1, &enabled) == 0);
    CHECK(enabled == 0);
    CHECK(ralink_config_txbf_resolve(1, 2, &enabled) == 0);
    CHECK(enabled == 0);
    CHECK(ralink_config_txbf_resolve(1, 1, &enabled) == 0);
    CHECK(enabled == 1);
    CHECK(ralink_config_txbf_resolve(7, 1, &enabled) == 0);
    CHECK(enabled == 1);
    CHECK(ralink_config_txbf_resolve(0, 0, NULL) == EINVAL);
    return 0;
}

static int
test_bg_protection_resolve_preserves_legacy_mapping(void)
{
    int resolved = -1;

    CHECK(ralink_config_bg_protection_resolve("auto", &resolved) == 0);
    CHECK(resolved == 0);
    CHECK(ralink_config_bg_protection_resolve("on", &resolved) == 0);
    CHECK(resolved == 1);
    CHECK(ralink_config_bg_protection_resolve("", &resolved) == 0);
    CHECK(resolved == 2);
    CHECK(ralink_config_bg_protection_resolve("off", &resolved) == 0);
    CHECK(resolved == 2);
    CHECK(ralink_config_bg_protection_resolve("invalid", &resolved) == 0);
    CHECK(resolved == 2);
    CHECK(ralink_config_bg_protection_resolve(NULL, &resolved) == EINVAL);
    CHECK(ralink_config_bg_protection_resolve("auto", NULL) == EINVAL);
    return 0;
}

static int
test_apsd_capable_resolve_preserves_wme_gate(void)
{
    int enabled = -1;

    CHECK(ralink_config_apsd_capable_resolve(0, 0, &enabled) == 0);
    CHECK(enabled == 0);
    CHECK(ralink_config_apsd_capable_resolve(1, 0, &enabled) == 0);
    CHECK(enabled == 0);
    CHECK(ralink_config_apsd_capable_resolve(-7, 0, &enabled) == 0);
    CHECK(enabled == 0);
    CHECK(ralink_config_apsd_capable_resolve(0, 1, &enabled) == 0);
    CHECK(enabled == 0);
    CHECK(ralink_config_apsd_capable_resolve(1, 1, &enabled) == 0);
    CHECK(enabled == 1);
    CHECK(ralink_config_apsd_capable_resolve(-7, 1, &enabled) == 0);
    CHECK(enabled == 1);
    CHECK(ralink_config_apsd_capable_resolve(INT_MIN, 1, &enabled) == 0);
    CHECK(enabled == 1);
    CHECK(ralink_config_apsd_capable_resolve(INT_MAX, 1, &enabled) == 0);
    CHECK(enabled == 1);
    CHECK(ralink_config_apsd_capable_resolve(1, -1, &enabled) == EINVAL);
    CHECK(ralink_config_apsd_capable_resolve(1, 2, &enabled) == EINVAL);
    CHECK(ralink_config_apsd_capable_resolve(1, 1, NULL) == EINVAL);
    return 0;
}

static int
test_ht_opmode_resolve_preserves_phy_mode_gate(void)
{
    int resolved = -1;

    CHECK(ralink_config_ht_opmode_resolve(0, 1, &resolved) == 0);
    CHECK(resolved == 0);
    CHECK(ralink_config_ht_opmode_resolve(1, 1, &resolved) == 0);
    CHECK(resolved == 1);
    CHECK(ralink_config_ht_opmode_resolve(-9, 1, &resolved) == 0);
    CHECK(resolved == 1);
    CHECK(ralink_config_ht_opmode_resolve(INT_MIN, 1, &resolved) == 0);
    CHECK(resolved == 1);
    CHECK(ralink_config_ht_opmode_resolve(INT_MAX, 1, &resolved) == 0);
    CHECK(resolved == 1);
    CHECK(ralink_config_ht_opmode_resolve(1, 0, &resolved) == 0);
    CHECK(resolved == 0);
    CHECK(ralink_config_ht_opmode_resolve(0, 0, &resolved) == 0);
    CHECK(resolved == 0);
    CHECK(ralink_config_ht_opmode_resolve(1, -1, &resolved) == EINVAL);
    CHECK(ralink_config_ht_opmode_resolve(1, 2, &resolved) == EINVAL);
    CHECK(ralink_config_ht_opmode_resolve(1, 1, NULL) == EINVAL);
    return 0;
}

static int
test_ht_mpdu_density_resolve_preserves_legacy_range(void)
{
    int density = -1;

    CHECK(ralink_config_ht_mpdu_density_resolve(0, &density) == 0);
    CHECK(density == 0);
    CHECK(ralink_config_ht_mpdu_density_resolve(7, &density) == 0);
    CHECK(density == 7);
    CHECK(ralink_config_ht_mpdu_density_resolve(3, &density) == 0);
    CHECK(density == 3);
    CHECK(ralink_config_ht_mpdu_density_resolve(-1, &density) == 0);
    CHECK(density == 5);
    CHECK(ralink_config_ht_mpdu_density_resolve(8, &density) == 0);
    CHECK(density == 5);
    CHECK(ralink_config_ht_mpdu_density_resolve(INT_MIN, &density) == 0);
    CHECK(density == 5);
    CHECK(ralink_config_ht_mpdu_density_resolve(INT_MAX, &density) == 0);
    CHECK(density == 5);
    CHECK(ralink_config_ht_mpdu_density_resolve(0, NULL) == EINVAL);
    return 0;
}

static int
test_ht_ba_win_size_resolve_preserves_legacy_range(void)
{
    int window_size = -1;

    CHECK(ralink_config_ht_ba_win_size_resolve(1, &window_size) == 0);
    CHECK(window_size == 1);
    CHECK(ralink_config_ht_ba_win_size_resolve(256, &window_size) == 0);
    CHECK(window_size == 256);
    CHECK(ralink_config_ht_ba_win_size_resolve(128, &window_size) == 0);
    CHECK(window_size == 128);
    CHECK(ralink_config_ht_ba_win_size_resolve(0, &window_size) == 0);
    CHECK(window_size == 256);
    CHECK(ralink_config_ht_ba_win_size_resolve(-1, &window_size) == 0);
    CHECK(window_size == 256);
    CHECK(ralink_config_ht_ba_win_size_resolve(257, &window_size) == 0);
    CHECK(window_size == 256);
    CHECK(ralink_config_ht_ba_win_size_resolve(INT_MIN, &window_size) == 0);
    CHECK(window_size == 256);
    CHECK(ralink_config_ht_ba_win_size_resolve(INT_MAX, &window_size) == 0);
    CHECK(window_size == 256);
    CHECK(ralink_config_ht_ba_win_size_resolve(1, NULL) == EINVAL);
    return 0;
}

static int
test_stbc_resolve_preserves_ht_and_vht_selector_bits(void)
{
    int ht_enabled = -1;
    int vht_enabled = -1;

    CHECK(ralink_config_stbc_resolve(0, &ht_enabled, &vht_enabled) == 0);
    CHECK(ht_enabled == 0 && vht_enabled == 0);
    CHECK(ralink_config_stbc_resolve(1, &ht_enabled, &vht_enabled) == 0);
    CHECK(ht_enabled == 1 && vht_enabled == 0);
    CHECK(ralink_config_stbc_resolve(2, &ht_enabled, &vht_enabled) == 0);
    CHECK(ht_enabled == 0 && vht_enabled == 1);
    CHECK(ralink_config_stbc_resolve(3, &ht_enabled, &vht_enabled) == 0);
    CHECK(ht_enabled == 1 && vht_enabled == 1);
    CHECK(ralink_config_stbc_resolve(-1, &ht_enabled, &vht_enabled) == 0);
    CHECK(ht_enabled == 0 && vht_enabled == 0);
    CHECK(ralink_config_stbc_resolve(4, &ht_enabled, &vht_enabled) == 0);
    CHECK(ht_enabled == 0 && vht_enabled == 0);
    CHECK(ralink_config_stbc_resolve(INT_MIN, &ht_enabled, &vht_enabled) == 0);
    CHECK(ht_enabled == 0 && vht_enabled == 0);
    CHECK(ralink_config_stbc_resolve(INT_MAX, &ht_enabled, &vht_enabled) == 0);
    CHECK(ht_enabled == 0 && vht_enabled == 0);
    CHECK(ralink_config_stbc_resolve(3, NULL, &vht_enabled) == EINVAL);
    CHECK(ralink_config_stbc_resolve(3, &ht_enabled, NULL) == EINVAL);
    return 0;
}

static int
test_ldpc_resolve_preserves_ht_and_vht_selector_bits(void)
{
    int ht_enabled = -1;
    int vht_enabled = -1;

    CHECK(ralink_config_ldpc_resolve(0, &ht_enabled, &vht_enabled) == 0);
    CHECK(ht_enabled == 0 && vht_enabled == 0);
    CHECK(ralink_config_ldpc_resolve(1, &ht_enabled, &vht_enabled) == 0);
    CHECK(ht_enabled == 1 && vht_enabled == 0);
    CHECK(ralink_config_ldpc_resolve(2, &ht_enabled, &vht_enabled) == 0);
    CHECK(ht_enabled == 0 && vht_enabled == 1);
    CHECK(ralink_config_ldpc_resolve(3, &ht_enabled, &vht_enabled) == 0);
    CHECK(ht_enabled == 1 && vht_enabled == 1);
    CHECK(ralink_config_ldpc_resolve(-1, &ht_enabled, &vht_enabled) == 0);
    CHECK(ht_enabled == 0 && vht_enabled == 0);
    CHECK(ralink_config_ldpc_resolve(4, &ht_enabled, &vht_enabled) == 0);
    CHECK(ht_enabled == 0 && vht_enabled == 0);
    CHECK(ralink_config_ldpc_resolve(INT_MIN, &ht_enabled, &vht_enabled) == 0);
    CHECK(ht_enabled == 0 && vht_enabled == 0);
    CHECK(ralink_config_ldpc_resolve(INT_MAX, &ht_enabled, &vht_enabled) == 0);
    CHECK(ht_enabled == 0 && vht_enabled == 0);
    CHECK(ralink_config_ldpc_resolve(3, NULL, &vht_enabled) == EINVAL);
    CHECK(ralink_config_ldpc_resolve(3, &ht_enabled, NULL) == EINVAL);
    return 0;
}

int
main(void)
{
    CHECK(test_ap_mode_omits_mii_router_vlan() == 0);
    CHECK(test_router_mode_enables_mii_vlan() == 0);
    CHECK(test_unknown_mode_fails_closed_and_clears_output() == 0);
    CHECK(test_null_output_is_rejected() == 0);
    CHECK(test_wep_key_type_resolve_detects_ascii_and_hex_lengths() == 0);
    CHECK(test_wep_key_type_resolve_preserves_absent_and_legacy_lengths() == 0);
    CHECK(test_wep_key_type_resolve_fails_closed_on_backend_errors() == 0);
    CHECK(test_nvram_read_status_distinguishes_absence_from_backend_failure() == 0);
    CHECK(test_acl_policy_resolve_preserves_disabled_default_and_valid_modes() == 0);
    CHECK(test_acl_policy_resolve_fails_closed_on_read_and_value_errors() == 0);
    CHECK(test_acl_metadata_resolve_bounds_count_and_guest_selector() == 0);
    CHECK(test_acl_mac_format_preserves_empty_slot_and_legacy_mac_semantics() == 0);
    CHECK(test_acl_mac_format_rejects_non_hex_input() == 0);
    CHECK(test_acl_list_append_is_bounded_and_never_truncates() == 0);
    CHECK(test_wpa_psk_snapshot_value_is_bounded_and_line_safe() == 0);
    CHECK(test_wpa_psk_auth_mode_requires_ui_valid_credentials() == 0);
    CHECK(test_wep_key_auth_status_matches_both_band_ui_rules() == 0);
    CHECK(test_wep_key_snapshot_value_is_bounded_and_line_safe() == 0);
    CHECK(test_ssid_snapshot_value_is_bounded_and_line_safe() == 0);
    CHECK(test_ssid_character_policy_matches_browser_ascii_and_cjk_allowlist() == 0);
    CHECK(test_radius_ipaddr_normalize_matches_ui_ipv4_rules() == 0);
    CHECK(test_lan_ipaddr_normalize_matches_ui_unicast_rules() == 0);
    CHECK(test_radius_key_status_matches_ui_printable_string_rules() == 0);
    CHECK(test_radius_port_bounds_preserve_valid_legacy_range() == 0);
    CHECK(test_wds_peer_count_is_bounded_by_web_ui_capacity() == 0);
    CHECK(test_wireless_mode_selectors_are_bounded() == 0);
    CHECK(test_wds_peer_list_is_only_required_for_explicit_bridge_modes() == 0);
    CHECK(test_wps_pin_snapshot_value_accepts_only_valid_factory_pins() == 0);
    CHECK(test_boolean_access_policy_rejects_non_boolean_values() == 0);
    CHECK(test_gmode_matches_band_specific_wireless_ui_options() == 0);
    CHECK(test_ht_bandwidth_matches_band_specific_wireless_ui_options() == 0);
    CHECK(test_main_auth_selector_rejects_unknown_or_weaker_fallbacks() == 0);
    CHECK(test_guest_auth_selector_rejects_unknown_or_weaker_fallbacks() == 0);
    CHECK(test_apcli_auth_selector_rejects_unrecognized_fallbacks() == 0);
    CHECK(test_gtk_rekey_interval_matches_wireless_ui_bounds() == 0);
    CHECK(test_stream_count_resolve_preserves_legacy_clamping() == 0);
    CHECK(test_beacon_period_resolve_preserves_legacy_default_and_range() == 0);
    CHECK(test_dtim_period_resolve_preserves_legacy_default_and_range() == 0);
    CHECK(test_tx_preamble_resolve_preserves_legacy_default_and_range() == 0);
    CHECK(test_rts_threshold_resolve_preserves_default_and_range() == 0);
    CHECK(test_frag_threshold_resolve_preserves_default_and_range() == 0);
    CHECK(test_nonzero_flag_resolve_preserves_legacy_truthiness() == 0);
    CHECK(test_txbf_resolve_preserves_both_legacy_gates() == 0);
    CHECK(test_bg_protection_resolve_preserves_legacy_mapping() == 0);
    CHECK(test_apsd_capable_resolve_preserves_wme_gate() == 0);
    CHECK(test_ht_opmode_resolve_preserves_phy_mode_gate() == 0);
    CHECK(test_ht_mpdu_density_resolve_preserves_legacy_range() == 0);
    CHECK(test_ht_ba_win_size_resolve_preserves_legacy_range() == 0);
    CHECK(test_stbc_resolve_preserves_ht_and_vht_selector_bits() == 0);
    CHECK(test_ldpc_resolve_preserves_ht_and_vht_selector_bits() == 0);
    puts("Ralink checked auth, WEP and MAC ACL policy: PASS");
    return 0;
}
