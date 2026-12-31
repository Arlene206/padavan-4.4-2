#include <assert.h>
#include <stddef.h>

#include "bss_realloc_policy.h"

struct wpa_bss {
	unsigned int id;
};

int main(void)
{
	struct wpa_bss old_bss = { 1 };
	struct wpa_bss other_bss = { 2 };
	struct wpa_bss new_bss = { 3 };
	struct wpa_bss *last_scan_res[3];
	struct wpa_bss *current_bss;
	struct wpa_bss *pending_bss;
	struct wpa_bss_realloc_refs refs;

	last_scan_res[0] = &other_bss;
	last_scan_res[1] = &old_bss;
	last_scan_res[2] = &old_bss;
	current_bss = &old_bss;
	pending_bss = &old_bss;

	wpa_bss_realloc_refs_capture(last_scan_res, 3, current_bss,
				     pending_bss, &old_bss, &refs);
	assert(refs.last_scan_res_index == 1);
	assert(refs.current_bss_matches);
	assert(refs.pending_connect_matches);

	/* Apply saved references only after the old pointer is invalidated. */
	last_scan_res[refs.last_scan_res_index] = &new_bss;
	if (refs.current_bss_matches)
		current_bss = &new_bss;
	if (refs.pending_connect_matches)
		pending_bss = &new_bss;
	assert(last_scan_res[1] == &new_bss);
	assert(last_scan_res[2] == &old_bss); /* Preserve first-match behavior. */
	assert(current_bss == &new_bss);
	assert(pending_bss == &new_bss);

	/* Unrelated references must remain untouched. */
	wpa_bss_realloc_refs_capture(last_scan_res, 3, current_bss,
				     pending_bss, &old_bss, &refs);
	assert(refs.last_scan_res_index == 2);
	assert(!refs.current_bss_matches);
	assert(!refs.pending_connect_matches);

	/* Missing scan-result and pending references use a safe sentinel. */
	wpa_bss_realloc_refs_capture(last_scan_res, 1, &other_bss,
				     NULL, &old_bss, &refs);
	assert(refs.last_scan_res_index == WPA_BSS_REALLOC_NO_SCAN_RESULT);
	assert(!refs.current_bss_matches);
	assert(!refs.pending_connect_matches);

	/* A null scan array must not be dereferenced with a nonzero count. */
	wpa_bss_realloc_refs_capture(NULL, 3, &old_bss, &old_bss,
				     &old_bss, &refs);
	assert(refs.last_scan_res_index == WPA_BSS_REALLOC_NO_SCAN_RESULT);
	assert(refs.current_bss_matches);
	assert(refs.pending_connect_matches);

	wpa_bss_realloc_refs_capture(last_scan_res, 3, current_bss,
				     pending_bss, NULL, &refs);
	assert(refs.last_scan_res_index == WPA_BSS_REALLOC_NO_SCAN_RESULT);
	assert(!refs.current_bss_matches);
	assert(!refs.pending_connect_matches);

	return 0;
}
