#ifndef WPA_BSS_REALLOC_POLICY_H
#define WPA_BSS_REALLOC_POLICY_H

/* Snapshot references to a BSS entry before realloc() invalidates its pointer. */
#define WPA_BSS_REALLOC_NO_SCAN_RESULT (~0U)

struct wpa_bss;

struct wpa_bss_realloc_refs {
	unsigned int last_scan_res_index;
	int current_bss_matches;
	int pending_connect_matches;
};

static inline void
wpa_bss_realloc_refs_capture(struct wpa_bss *const *last_scan_res,
			     unsigned int last_scan_res_used,
			     const struct wpa_bss *current_bss,
			     const struct wpa_bss *pending_connect_bss,
			     const struct wpa_bss *old_bss,
			     struct wpa_bss_realloc_refs *refs)
{
	unsigned int i;

	if (!refs)
		return;

	refs->last_scan_res_index = WPA_BSS_REALLOC_NO_SCAN_RESULT;
	refs->current_bss_matches = 0;
	refs->pending_connect_matches = 0;
	if (!old_bss)
		return;

	if (last_scan_res) {
		for (i = 0; i < last_scan_res_used; i++) {
			if (last_scan_res[i] == old_bss) {
				refs->last_scan_res_index = i;
				break;
			}
		}
	}

	refs->current_bss_matches = current_bss == old_bss;
	refs->pending_connect_matches = pending_connect_bss == old_bss;
}

#endif /* WPA_BSS_REALLOC_POLICY_H */
