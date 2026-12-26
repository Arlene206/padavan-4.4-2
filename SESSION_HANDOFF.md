# Cross-session execution mandate

Continue on live main as the same autonomous developer. Recover repository state once, then implement concrete defects. Every logical slice is one atomic main commit: create all required blobs, one complete Git tree and one commit, then update main using expected_sha and force=false. Pending Actions do not block independent work. Never force-push, mutate the frozen backup, create development branches or PRs, publish partial multi-file changes, ask what to do next, or claim unobserved results.

## Current repository state

- Repository: Arlene206/padavan-4.4-2. Only `main` is authorized for development.
- Current main before the guest-isolation gate repair: `221245753605fce530cea23c3bf608fdbe2f5e34`. The repair is published in THIS COMMIT; fetch live main before every later write.
- Frozen archive: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Its root preservation notice was checked. Never modify, recreate, delete, rename, or develop from it.
- Legacy PR #1 is closed/unmerged; its relevant CA bootstrap/HMAC helper changes are already on main. Do not create or use PRs.
- Preserve Linux 4.4, MIPS/uClibc, GNU89 and BusyBox ash. Physical-router L4 is not verified.

## Completed validation checkpoint

- Process lifecycle checker repair `221245753605fce530cea23c3bf608fdbe2f5e34` changed only the detached-helper source locator and its regression assertion, plus handoff/log docs.
- All 12 push-triggered workflows fetched for exact SHA `221245753605fce530cea23c3bf608fdbe2f5e34` completed successfully. Process inventory/lifecycle run `51929477242`, AI handoff docs `51929477295`, HTTPD `51929477232`, service lifecycle ESRCH `51929477238`, LLTD `51929477246`, 802.1x `51929477278`, and six MiniUPnP runs `51929477209`, `51929477245`, `51929477252`, `51929477262`, `51929477265`, `51929477267` all completed `success`.
- This closes the earlier validation-only failure on SHA `248b4969b2ba24ab0ebdc04e313aca724d3283ed`; do not repeat that audit without new failure evidence.

## Production defect repaired in THIS COMMIT

The live `init_bridge()` path in `trunk/user/rc/src/net_lan.c` previously set `lan_bridge_start_allowed=1` and brought `br0` UP before calling `restart_guest_lan_isolation()` and `wireless_guest_init_bridge_fail_closed()`. The return status from guest-AP down/detach/verify cleanup was only added to the degraded bridge status; it did not participate in the bridge-up gate. Failed containment could therefore leave `br0` already exposed, and subsequent `start_lan()` could retry activation because the global allow flag remained set.

Added `rc_bridge_init_bridge_up_block_status_after_guest_rollback()`, preserving required Ethernet-setup and wireless-readiness first-error precedence while blocking bridge activation when guest rollback/verification returns any failure. `init_bridge()` now waits for radio settle/config restoration, applies guest isolation, completes required guest rollback, and only then sets `lan_bridge_start_allowed` and raises `br0`. On rollback failure it explicitly leaves the allow flag false so `start_lan()` cannot re-enable the bridge. Added C policy regression tests and Process inventory source-order assertions.

## Verification boundary for THIS COMMIT

- L1 source-order verification: PASS in the edited content. Guest isolation, guest rollback, the new three-input gate, and the only `br0` UP operation occur in that order; the `start_lan()` allow-flag preflight remains before its own activation attempt.
- Regression coverage added for successful containment, positive/negative rollback errors, and setup/wait first-error precedence. Local C/Python test execution: NOT RUN (no local checkout/toolchain in this session).
- Exact-head push Actions for THIS COMMIT: PENDING. Inspect every run whose `head_sha` exactly equals the new main SHA; Process inventory/lifecycle and guest LAN isolation checks are priority. Diagnose any failure from its first causal job log; do not rely on older green SHAs.
- No new L3 firmware build or L4 hardware validation is claimed. Existing storage L3 evidence remains scoped to its separately recorded production SHA and does not apply here.

## Exact first action for the next GPT

Fetch live `main`, inspect every push-triggered Action run whose `head_sha` exactly equals THIS COMMIT, and confirm Process inventory/lifecycle, guest LAN isolation and other related checks pass. If one fails, inspect the first causal step/log and fix it in a separate atomic commit. Once green, resume the roadmap's P1 RC/PID 1 startup-result propagation work, then rotate to another caller-backed service lifecycle or network/router-state defect. Do not repeat the completed storage rollback or Process source-locator audit without new evidence.

## Mandatory handoff checkpoint

Before context exhaustion, compare live main, the last meaningful production-source baseline, exact-head Actions, validation boundaries, blockers and the next first action. Update this file only if those resumable facts materially change; never create a no-op commit merely to restate an unchanged handoff.
