#!/usr/bin/env python3
"""Verify wpa_supplicant redirects BSS references without using a realloc'd pointer."""

from pathlib import Path


SOURCE = Path("trunk/user/wpa_supplicant/src/wpa_supplicant/bss.c")


def main() -> None:
    source = SOURCE.read_text(encoding="utf-8")
    assert '#include "bss_realloc_policy.h"' in source

    start = source.index("static struct wpa_bss *\nwpa_bss_update(")
    end = source.index("\n\n/**", start)
    update = source[start:end]
    realloc_at = update.index("nbss = os_realloc(bss")
    capture_at = update.rindex("wpa_bss_realloc_refs_capture(", 0, realloc_at)
    pending_at = update.rindex("wpa_bss_get_pending_connect_work(", 0, realloc_at)
    assert pending_at < capture_at < realloc_at, (
        "all old-pointer reference lookups must precede realloc"
    )

    post_realloc = update[realloc_at:]
    realloc_success = post_realloc[:post_realloc.index("\n\t\t}")]
    assert "== bss" not in realloc_success
    assert "!= bss" not in realloc_success
    realloc_success_compact = " ".join(realloc_success.split())
    assert "wpa_s->last_scan_res[realloc_refs.last_scan_res_index] = nbss" in realloc_success_compact
    assert "if (realloc_refs.current_bss_matches)" in realloc_success
    assert "if (realloc_refs.pending_connect_matches)" in realloc_success
    assert "wpa_bss_update_pending_connect(pending_cwork, nbss)" in realloc_success

    print("wpa_supplicant BSS realloc reference integration: PASS")


if __name__ == "__main__":
    main()
