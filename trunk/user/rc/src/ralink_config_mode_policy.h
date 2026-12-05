#ifndef RALINK_CONFIG_MODE_POLICY_H
#define RALINK_CONFIG_MODE_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <string.h>
#include <strings.h>

#define RALINK_CONFIG_ACL_LIST_SIZE 2048U
#define RALINK_CONFIG_ACL_MAC_SIZE 18U
#define RALINK_CONFIG_WDS_MAX_ENTRIES 4

/*
 * Resolve the radio ACL mode without turning a backend read error into
 * AccessPolicy=0 (which disables both allow and deny filtering).
 */
static inline int
ralink_config_acl_policy_resolve(int read_status, const char *mode,
                                 int *access_policy)
{
    if (!access_policy)
        return EINVAL;
    *access_policy = 0;
    if (read_status != 0)
        return read_status;
    if (!mode)
        return EINVAL;
    if (!*mode || strcmp(mode, "disabled") == 0)
        return 0;
    if (strcmp(mode, "allow") == 0) {
        *access_policy = 1;
        return 0;
    }
    if (strcmp(mode, "deny") == 0) {
        *access_policy = 2;
        return 0;
    }
    return EINVAL;
}

static inline int
ralink_config_acl_metadata_resolve(int count_status, int mac_count,
                                   int guest_status, int guest_macrule,
                                   int max_entries, int *resolved_count,
                                   int *resolved_guest_rule)
{
    if (!resolved_count || !resolved_guest_rule || max_entries <= 0)
        return EINVAL;
    *resolved_count = 0;
    *resolved_guest_rule = 0;
    if (count_status != 0)
        return count_status;
    if (guest_status != 0)
        return guest_status;
    if (mac_count < 0 || mac_count > max_entries)
        return ERANGE;
    if (guest_macrule != 0 && guest_macrule != 1)
        return EINVAL;
    *resolved_count = mac_count;
    *resolved_guest_rule = guest_macrule;
    return 0;
}

static inline int
ralink_config_bool_value_status(int value)
{
    return (value == 0 || value == 1) ? 0 : EINVAL;
}

/* The web UI exposes gmode values 0..6 on 2.4 GHz and 0..5 on 5 GHz. */
static inline int
ralink_config_gmode_status(int mode, int is_aband)
{
    if (is_aband != 0 && is_aband != 1)
        return EINVAL;
    if (mode < 0 || mode > (is_aband ? 5 : 6))
        return EINVAL;
    return 0;
}

/* The wireless UI exposes HT_BW 0..1 on 2.4 GHz and 0..3 on 5 GHz. */
static inline int
ralink_config_ht_bw_status(int bandwidth, int is_aband)
{
    if (is_aband != 0 && is_aband != 1)
        return EINVAL;
    if (bandwidth < 0 || bandwidth > (is_aband ? 3 : 1))
        return EINVAL;
    return 0;
}

/* The wireless UI accepts GTK rekey intervals from 0 (disabled) to 30 days. */
static inline int
ralink_config_gtk_rekey_status(int interval)
{
    return (interval >= 0 && interval <= 2592000) ? 0 : EINVAL;
}

/* Accept only the cipher spellings emitted by the wireless UI/driver. */
static inline int
ralink_config_crypto_status(const char *crypto)
{
    if (!crypto)
        return EINVAL;
    if (strcmp(crypto, "tkip") == 0 ||
        strcmp(crypto, "aes") == 0 ||
        strcmp(crypto, "tkip+aes") == 0)
        return 0;
    return EINVAL;
}

/*
 * gen_ralink_config() defaults to OPEN/NONE before mapping auth strings.
 * Reject unknown selectors and impossible WPA submodes before that fallback
 * can publish a weaker configuration.
 */
static inline int
ralink_config_auth_selector_status(const char *auth_mode, int wpa_mode,
                                   int wep_mode, const char *crypto)
{
    if (!auth_mode)
        return EINVAL;

    if (!*auth_mode || strcmp(auth_mode, "open") == 0)
        return (wep_mode >= 0 && wep_mode <= 2) ? 0 : EINVAL;
    if (strcmp(auth_mode, "shared") == 0 ||
        strcmp(auth_mode, "radius") == 0)
        return 0;

    if (strcmp(auth_mode, "psk") == 0) {
        if (wpa_mode < 0 || wpa_mode > 2)
            return EINVAL;
        return ralink_config_crypto_status(crypto);
    }
    if (strcmp(auth_mode, "wpa") == 0) {
        if (wpa_mode != 3 && wpa_mode != 4)
            return EINVAL;
        return ralink_config_crypto_status(crypto);
    }
    if (strcmp(auth_mode, "wpa2") == 0)
        return ralink_config_crypto_status(crypto);

    return EINVAL;
}

/* Guest SSIDs support only OPEN and WPA-Personal in the administration UI. */
static inline int
ralink_config_guest_auth_selector_status(const char *auth_mode, int wpa_mode,
                                         const char *crypto)
{
    if (!auth_mode)
        return EINVAL;
    if (!*auth_mode || strcmp(auth_mode, "open") == 0)
        return 0;
    if (strcmp(auth_mode, "psk") != 0)
        return EINVAL;
    if (wpa_mode < 0 || wpa_mode > 2)
        return EINVAL;
    return ralink_config_crypto_status(crypto);
}

/* AP-client mode exposes only OPEN and WPA/WPA2-Personal in its UI. */
static inline int
ralink_config_apcli_auth_selector_status(const char *auth_mode, int wpa_mode,
                                         const char *crypto)
{
    if (!auth_mode)
        return EINVAL;
    if (!*auth_mode || strcmp(auth_mode, "open") == 0)
        return 0;
    if (strcmp(auth_mode, "psk") != 0)
        return EINVAL;
    if (wpa_mode != 1 && wpa_mode != 2)
        return EINVAL;
    if (!crypto ||
        (strcmp(crypto, "tkip") != 0 && strcmp(crypto, "aes") != 0))
        return EINVAL;
    return 0;
}

static inline int
ralink_config_mode_x_status(int mode)
{
    return (mode >= 0 && mode <= 4) ? 0 : EINVAL;
}

static inline int
ralink_config_wds_apply_status(int apply)
{
    return (apply == 0 || apply == 1) ? 0 : EINVAL;
}

static inline int
ralink_config_wds_count_status(int count)
{
    if (count < 0 || count > RALINK_CONFIG_WDS_MAX_ENTRIES)
        return ERANGE;
    return 0;
}

/*
 * WDS peer records are consumed only by bridge/repeater modes with explicit
 * peer application enabled. Other wireless modes must not depend on stale
 * WDS list/count keys that the legacy generator never read.
 */
static inline int
ralink_config_wds_peer_list_required(int mode, int apply, int *required)
{
    int status;

    if (!required)
        return EINVAL;
    *required = 0;

    status = ralink_config_mode_x_status(mode);
    if (status != 0)
        return status;
    if (mode != 1 && mode != 2)
        return 0;

    status = ralink_config_wds_apply_status(apply);
    if (status != 0)
        return status;
    *required = (apply == 1);
    return 0;
}

/*
 * Match mac_conv() formatting while keeping the NVRAM read itself checked.
 * Missing, malformed, broadcast and all-zero entries are legitimate empty
 * slots and therefore omitted; transaction read errors are handled by caller.
 */
static inline int
ralink_config_acl_mac_hex_value(unsigned char value)
{
    if (value >= '0' && value <= '9')
        return value - '0';
    if (value >= 'A' && value <= 'F')
        return value - 'A' + 10;
    if (value >= 'a' && value <= 'f')
        return value - 'a' + 10;
    return -1;
}

static inline int
ralink_config_acl_mac_format(const char *raw, char *formatted,
                             size_t formatted_size, int *include)
{
    static const char hex_digits[] = "0123456789ABCDEF";
    size_t source_index, destination_index = 0;
    int digit;

    if (!formatted || formatted_size < RALINK_CONFIG_ACL_MAC_SIZE || !include)
        return EINVAL;

    formatted[0] = '\0';
    *include = 0;
    if (!raw || strlen(raw) != 12U)
        return 0;

    for (source_index = 0; source_index < 12U; ++source_index) {
        digit = ralink_config_acl_mac_hex_value(
            (unsigned char)raw[source_index]);
        if (digit < 0) {
            formatted[0] = '\0';
            return 0;
        }
        if (source_index != 0 && source_index % 2U == 0)
            formatted[destination_index++] = ':';
        formatted[destination_index++] = hex_digits[digit];
    }
    formatted[destination_index] = '\0';

    if (strcmp(formatted, "FF:FF:FF:FF:FF:FF") == 0 ||
        strcmp(formatted, "00:00:00:00:00:00") == 0) {
        formatted[0] = '\0';
        return 0;
    }

    *include = 1;
    return 0;
}

/* Append one formatted MAC without ever publishing a truncated ACL. */
static inline int
ralink_config_acl_list_append(char *list, size_t list_size,
                              size_t *list_len, const char *mac)
{
    size_t mac_len, separator_len, available;

    if (!list || !list_len || list_size == 0 || !mac || !*mac)
        return EINVAL;
    if (*list_len >= list_size || list[*list_len] != '\0')
        return EINVAL;
    mac_len = strlen(mac);
    separator_len = (*list_len > 0) ? 1U : 0U;
    available = list_size - *list_len;
    if (available <= separator_len ||
        mac_len >= available - separator_len)
        return ENOSPC;
    if (separator_len)
        list[(*list_len)++] = ';';
    memcpy(list + *list_len, mac, mac_len);
    *list_len += mac_len;
    list[*list_len] = '\0';
    return 0;
}

/*
 * Preserve the legacy Ralink PHY-chain normalization: values below one become
 * one, values above the board's antenna count are clamped, and a zero-capacity
 * band remains unsupported (zero). A negative board limit is a build-policy
 * error rather than a value that can safely be serialized.
 */
static inline int
ralink_config_stream_count_resolve(int configured_count, int maximum_count,
                                   int *resolved_count)
{
    if (!resolved_count || maximum_count < 0)
        return EINVAL;

    if (configured_count < 1)
        configured_count = 1;
    if (configured_count > maximum_count)
        configured_count = maximum_count;

    *resolved_count = configured_count;
    return 0;
}

/* Invalid but parseable beacon intervals historically fall back to 100. */
static inline int
ralink_config_beacon_period_resolve(int configured_period, int *period)
{
    if (!period)
        return EINVAL;
    *period = (configured_period < 20 || configured_period > 1000) ?
              100 : configured_period;
    return 0;
}

/* Invalid but parseable DTIM intervals historically fall back to 1. */
static inline int
ralink_config_dtim_period_resolve(int configured_period, int *period)
{
    if (!period)
        return EINVAL;
    *period = (configured_period < 1 || configured_period > 255) ?
              1 : configured_period;
    return 0;
}

/* Invalid but parseable transmit-preamble selectors fall back to long (0). */
static inline int
ralink_config_tx_preamble_resolve(int configured_preamble, int *preamble)
{
    if (!preamble)
        return EINVAL;
    *preamble = (configured_preamble < 0 || configured_preamble > 1) ?
                0 : configured_preamble;
    return 0;
}

/* Invalid but parseable RTS thresholds retain the legacy 2347 default. */
static inline int
ralink_config_rts_threshold_resolve(int configured_threshold, int *threshold)
{
    if (!threshold)
        return EINVAL;
    *threshold = (configured_threshold < 1 || configured_threshold > 2347) ?
                 2347 : configured_threshold;
    return 0;
}

/* Invalid but parseable fragment thresholds retain the legacy 2346 default. */
static inline int
ralink_config_frag_threshold_resolve(int configured_threshold, int *threshold)
{
    if (!threshold)
        return EINVAL;
    *threshold = (configured_threshold < 256 || configured_threshold > 2346) ?
                 2346 : configured_threshold;
    return 0;
}

/*
 * Invalid but parseable HT MPDU density values outside [0,7] retain the
 * legacy fallback of 5. Zero is valid and remains the missing-key default.
 */
/*
 * The Ralink STBC selector is a two-bit flag: raw 1/3 enables HT STBC,
 * raw 2/3 enables VHT STBC. Keep both outputs derived from one checked read.
 */
/*
 * The Ralink LDPC selector mirrors the STBC bit-pair convention: raw 1/3
 * enables HT_LDPC, raw 2/3 enables VHT_LDPC, and all other values disable both.
 */
static inline int
ralink_config_ldpc_resolve(int configured_ldpc, int *ht_enabled,
                           int *vht_enabled)
{
    if (!ht_enabled || !vht_enabled)
        return EINVAL;
    *ht_enabled = (configured_ldpc == 1 || configured_ldpc == 3) ? 1 : 0;
    *vht_enabled = (configured_ldpc == 2 || configured_ldpc == 3) ? 1 : 0;
    return 0;
}

static inline int
ralink_config_stbc_resolve(int configured_stbc, int *ht_enabled,
                           int *vht_enabled)
{
    if (!ht_enabled || !vht_enabled)
        return EINVAL;
    *ht_enabled = (configured_stbc == 1 || configured_stbc == 3) ? 1 : 0;
    *vht_enabled = (configured_stbc == 2 || configured_stbc == 3) ? 1 : 0;
    return 0;
}

static inline int
ralink_config_ht_ba_win_size_resolve(int configured_window, int *window_size)
{
    if (!window_size)
        return EINVAL;
    *window_size = (configured_window < 1 || configured_window > 256) ?
                   256 : configured_window;
    return 0;
}

static inline int
ralink_config_ht_mpdu_density_resolve(int configured_density, int *density)
{
    if (!density)
        return EINVAL;
    *density = (configured_density < 0 || configured_density > 7) ?
               5 : configured_density;
    return 0;
}

/*
 * Preserve the legacy driver's boolean serialization: every non-zero NVRAM
 * integer enables the flag. Keep parsing errors separate in the checked
 * snapshot reader so only a successfully parsed integer reaches this helper.
 */
static inline int
ralink_config_nonzero_flag_resolve(int configured_value, int *enabled)
{
    if (!enabled)
        return EINVAL;
    *enabled = configured_value != 0 ? 1 : 0;
    return 0;
}

/* Preserve the driver's separate positive txbf and exact txbf_en gates. */
static inline int
ralink_config_txbf_resolve(int configured_txbf, int configured_enable,
                           int *enabled)
{
    if (!enabled)
        return EINVAL;
    *enabled = (configured_txbf > 0 && configured_enable == 1) ? 1 : 0;
    return 0;
}

/* Resolve Greenfield's checked raw selector against the selected PHY mode. */
static inline int
ralink_config_ht_opmode_resolve(int configured_value,
                                int phy_mode_supported, int *resolved_value)
{
    if (!resolved_value ||
        (phy_mode_supported != 0 && phy_mode_supported != 1))
        return EINVAL;
    *resolved_value = (configured_value != 0 && phy_mode_supported != 0) ?
                      1 : 0;
    return 0;
}

/*
 * Resolve the legacy Ralink BGProtection selector. Its only recognized values
 * are "auto" (0) and "on" (1); missing, empty or other strings retain "off"
 * (2). A NULL pointer is a caller error, not a missing NVRAM value.
 */
static inline int
ralink_config_bg_protection_resolve(const char *configured_value,
                                    int *resolved_value)
{
    if (!configured_value || !resolved_value)
        return EINVAL;
    if (strcmp(configured_value, "auto") == 0)
        *resolved_value = 0;
    else if (strcmp(configured_value, "on") == 0)
        *resolved_value = 1;
    else
        *resolved_value = 2;
    return 0;
}

/*
 * APSD is only effective when WME is enabled. Preserve the legacy integer
 * truthiness conversion while ensuring every emitted APSD field shares the
 * same validated WME/selector snapshot.
 */
static inline int
ralink_config_apsd_capable_resolve(int configured_value, int wme_enabled,
                                   int *enabled)
{
    if (!enabled || (wme_enabled != 0 && wme_enabled != 1))
        return EINVAL;
    *enabled = (configured_value != 0 && wme_enabled != 0) ? 1 : 0;
    return 0;
}

/*
 * Infer the WEP key encoding only from a successful NVRAM read. An absent
 * optional key or an unrecognized legacy length preserves the existing
 * key_type; a backend error must not publish a config based on stale state.
 */
static inline int
ralink_config_wep_key_type_resolve(int read_result, int read_errno,
                                   const char *key_value,
                                   int *should_update, int *key_type)
{
    if (!should_update || !key_type)
        return EINVAL;

    *should_update = 0;
    *key_type = 0;
    if (read_result < 0)
        return read_errno > 0 ? read_errno : EIO;
    if (read_result > 1 || (read_result == 1 && !key_value))
        return EIO;
    if (read_result == 0)
        return 0;

    switch (strlen(key_value)) {
    case 5:
    case 13:
        *key_type = 1;
        *should_update = 1;
        break;
    case 10:
    case 26:
        *key_type = 0;
        *should_update = 1;
        break;
    default:
        break;
    }
    return 0;
}

/*
 * The RT3352 MII iNIC config needs VLAN entries only in router mode.
 * An unknown router mode must not be treated as AP mode: callers must
 * preserve the currently published config and propagate the read error.
 */
static inline int
ralink_config_mii_vlan_enabled_status(int mode_status, int is_ap_mode,
                                      int *vlan_enabled)
{
    if (!vlan_enabled)
        return EINVAL;

    *vlan_enabled = 0;
    if (mode_status != 0)
        return mode_status;

    *vlan_enabled = !is_ap_mode;
    return 0;
}


#define RALINK_CONFIG_SSID_MAX_LENGTH 32U
#define RALINK_CONFIG_WPA_PSK_MAX_LENGTH 64U
#define RALINK_CONFIG_WEP_KEY_MAX_LENGTH 26U

static inline int
ralink_config_line_value_status(const char *value, size_t maximum_length)
{
    size_t length = 0;

    if (!value || maximum_length == 0)
        return EINVAL;
    while (value[length] != '\0') {
        if (value[length] == '\r' || value[length] == '\n')
            return EINVAL;
        if (length >= maximum_length)
            return ENAMETOOLONG;
        ++length;
    }
    return 0;
}

/*
 * Mirror validate_string_ssid(): printable ASCII plus U+4E00..U+9FA5.
 * The browser submits UTF-8 in NVRAM; decode only the allowed three-byte
 * CJK range and reject malformed, control, other Unicode and surrogate data.
 */
static inline int
ralink_config_ssid_status(const char *value)
{
    const unsigned char *bytes;
    size_t length, offset, codepoint;
    int status;

    status = ralink_config_line_value_status(value, RALINK_CONFIG_SSID_MAX_LENGTH);
    if (status != 0)
        return status;

    bytes = (const unsigned char *)value;
    length = strlen(value);
    for (offset = 0; offset < length;) {
        if (bytes[offset] >= 0x20U && bytes[offset] <= 0x7eU) {
            ++offset;
            continue;
        }

        if (bytes[offset] < 0xe0U || bytes[offset] > 0xefU ||
            length - offset < 3U ||
            (bytes[offset + 1U] & 0xc0U) != 0x80U ||
            (bytes[offset + 2U] & 0xc0U) != 0x80U)
            return EINVAL;

        codepoint = ((size_t)(bytes[offset] & 0x0fU) << 12) |
                    ((size_t)(bytes[offset + 1U] & 0x3fU) << 6) |
                    (size_t)(bytes[offset + 2U] & 0x3fU);
        if (codepoint < 0x4e00U || codepoint > 0x9fa5U)
            return EINVAL;
        offset += 3U;
    }

    return 0;
}

static inline int
ralink_config_wpa_psk_status(const char *value)
{
    return ralink_config_line_value_status(value, RALINK_CONFIG_WPA_PSK_MAX_LENGTH);
}

/*
 * Match the administration UI's validate_psk() contract for WPA-Personal:
 * 8-63 printable ASCII bytes (validate_string rejects a leading quote), or
 * exactly 64 hexadecimal digits. Other auth modes do not consume a PSK.
 */
static inline int
ralink_config_wpa_psk_auth_status(const char *auth_mode, const char *value)
{
    size_t length, i;
    unsigned char character;
    int status;

    if (!auth_mode || !value)
        return EINVAL;

    status = ralink_config_wpa_psk_status(value);
    if (status != 0)
        return status;
    if (strcmp(auth_mode, "psk") != 0)
        return 0;

    length = strlen(value);
    if (length < 8U)
        return EINVAL;

    if (length == 64U) {
        for (i = 0; i < length; ++i) {
            character = (unsigned char)value[i];
            if (!((character >= '0' && character <= '9') ||
                  (character >= 'A' && character <= 'F') ||
                  (character >= 'a' && character <= 'f')))
                return EINVAL;
        }
        return 0;
    }

    if (length > 63U || value[0] == '"')
        return EINVAL;

    for (i = 0; i < length; ++i) {
        character = (unsigned char)value[i];
        if (character < ' ' || character > '~')
            return EINVAL;
    }
    return 0;
}

static inline int
ralink_config_wep_key_value_status(const char *value)
{
    return ralink_config_line_value_status(value, RALINK_CONFIG_WEP_KEY_MAX_LENGTH);
}

/*
 * Match both bands' validate_wlkey() rules for the active selected key.
 * WEP-64 accepts 5 printable ASCII bytes or 10 hex digits; WEP-128 accepts
 * 13 printable ASCII bytes or 26 hex digits. Keys are not consumed by WPA,
 * WPA2, Enterprise, 802.1X or disabled-WEP configurations.
 */
static inline int
ralink_config_wep_key_auth_status(int wep_mode, const char *auth_mode,
                                  const char *value)
{
    size_t length, i;
    unsigned char character;
    int ascii_length, hex_length;

    if (!auth_mode || !value || wep_mode < 0 || wep_mode > 2)
        return EINVAL;

    if (wep_mode == 0 || strcmp(auth_mode, "radius") == 0 ||
        strcmp(auth_mode, "psk") == 0 || strcmp(auth_mode, "wpa") == 0 ||
        strcmp(auth_mode, "wpa2") == 0)
        return 0;

    if (*auth_mode && strcmp(auth_mode, "open") != 0 &&
        strcmp(auth_mode, "shared") != 0)
        return EINVAL;

    length = strlen(value);
    ascii_length = (wep_mode == 1) ? 5 : 13;
    hex_length = (wep_mode == 1) ? 10 : 26;

    if ((int)length == ascii_length) {
        if (value[0] == '"')
            return EINVAL;
        for (i = 0; i < length; ++i) {
            character = (unsigned char)value[i];
            if (character < ' ' || character > '~')
                return EINVAL;
        }
        return 0;
    }

    if ((int)length == hex_length) {
        for (i = 0; i < length; ++i) {
            character = (unsigned char)value[i];
            if (!((character >= '0' && character <= '9') ||
                  (character >= 'A' && character <= 'F') ||
                  (character >= 'a' && character <= 'f')))
                return EINVAL;
        }
        return 0;
    }

    return EINVAL;
}

static inline int
ralink_config_radius_port_status(int port)
{
    if (port < 0 || port > 65535)
        return ERANGE;
    return 0;
}

#define RALINK_CONFIG_IPV4_TEXT_SIZE 16U

/*
 * Mirror parse_ipv4_addr()/validate_ipaddr_final(..., "radius_ipaddr"):
 * an empty value is allowed; otherwise four decimal octets must be in
 * 0..255, with first octet 0, 224 and 255 rejected by the UI. The browser
 * canonicalizes decimal octets before submit, so normalize legacy leading
 * zeroes here before publishing RADIUS_Server.
 */
static inline int
ralink_config_radius_ipaddr_normalize(char *value, size_t value_size)
{
    unsigned int octets[4], octet, digit;
    size_t length = 0, offset = 0, output = 0, i;
    char normalized[RALINK_CONFIG_IPV4_TEXT_SIZE];

    if (!value || value_size == 0U)
        return EINVAL;

    /*
     * Bound the read by the caller's actual buffer, not by the maximum
     * canonical IPv4 size: a valid short string such as 127.0.0.1 may live
     * in a correspondingly sized buffer.
     */
    while (length < value_size && value[length] != '\0') {
        if (value[length] == '\r' || value[length] == '\n')
            return EINVAL;
        if (length >= 15U)
            return ENAMETOOLONG;
        ++length;
    }
    if (length == value_size)
        return EINVAL;
    if (length == 0U)
        return 0;

    for (i = 0; i < 4U; ++i) {
        if (offset >= length || value[offset] < '0' || value[offset] > '9')
            return EINVAL;

        octet = 0;
        do {
            digit = (unsigned int)(value[offset] - '0');
            if (octet > 25U || (octet == 25U && digit > 5U))
                return EINVAL;
            octet = octet * 10U + digit;
            ++offset;
        } while (offset < length &&
                 value[offset] >= '0' && value[offset] <= '9');

        octets[i] = octet;
        if (i != 3U) {
            if (offset >= length || value[offset] != '.')
                return EINVAL;
            ++offset;
        }
    }

    if (offset != length || octets[0] == 0U ||
        octets[0] == 224U || octets[0] == 255U)
        return EINVAL;

    for (i = 0; i < 4U; ++i) {
        if (i != 0U)
            normalized[output++] = '.';
        if (octets[i] >= 100U) {
            normalized[output++] = (char)('0' + octets[i] / 100U);
            octets[i] %= 100U;
            normalized[output++] = (char)('0' + octets[i] / 10U);
            normalized[output++] = (char)('0' + octets[i] % 10U);
        } else if (octets[i] >= 10U) {
            normalized[output++] = (char)('0' + octets[i] / 10U);
            normalized[output++] = (char)('0' + octets[i] % 10U);
        } else {
            normalized[output++] = (char)('0' + octets[i]);
        }
    }
    normalized[output] = '\0';

    if (output + 1U > value_size)
        return ENOSPC;
    memcpy(value, normalized, output + 1U);
    return 0;
}

/*
 * Match the LAN address form's IPv4 parser and LAN-specific unicast rules.
 * The RADIUS parser already rejects 0/8, 224/4 and 255/8; LAN addresses
 * additionally forbid loopback and classful range endpoints.
 */
static inline int
ralink_config_lan_ipaddr_normalize(char *value, size_t value_size)
{
    int status;

    status = ralink_config_radius_ipaddr_normalize(value, value_size);
    if (status != 0)
        return status;
    if (!value[0] || strncmp(value, "127.", 4U) == 0 ||
        strcmp(value, "1.0.0.0") == 0 ||
        strcmp(value, "126.255.255.255") == 0 ||
        strcmp(value, "128.0.0.0") == 0)
        return EINVAL;
    return 0;
}

/*
 * The 2.4/5 GHz RADIUS pages validate the shared secret with validate_string:
 * printable ASCII only and no leading double quote, with a 64-byte HTML limit.
 */
static inline int
ralink_config_radius_key_status(const char *value)
{
    size_t length, i;
    unsigned char character;
    int status;

    status = ralink_config_line_value_status(
        value, RALINK_CONFIG_WPA_PSK_MAX_LENGTH);
    if (status != 0)
        return status;

    length = strlen(value);
    if (length != 0U && value[0] == '"')
        return EINVAL;

    for (i = 0; i < length; ++i) {
        character = (unsigned char)value[i];
        if (character < ' ' || character > '~')
            return EINVAL;
    }
    return 0;
}

/*
 * Factory WPS PINs may be four or eight decimal digits. Eight-digit values
 * must pass the WPS checksum; empty retains the disabled/unconfigured state.
 */
static inline int
ralink_config_wps_pin_status(const char *value)
{
    size_t length, i;
    unsigned int checksum = 0;

    if (!value)
        return EINVAL;
    length = strlen(value);
    if (length == 0U)
        return 0;
    if (length != 4U && length != 8U)
        return EINVAL;

    for (i = 0; i < length; ++i) {
        unsigned int digit;

        if (value[i] < '0' || value[i] > '9')
            return EINVAL;
        digit = (unsigned int)(value[i] - '0');
        if (length == 8U)
            checksum += (i % 2U == 0U) ? 3U * digit : digit;
    }

    if (length == 8U && checksum % 10U != 0U)
        return EINVAL;
    return 0;
}

#endif /* RALINK_CONFIG_MODE_POLICY_H */




