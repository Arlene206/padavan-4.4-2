# Session handoff — 2026-12-26

## Cross-session execution mandate

Continue as the same autonomous developer across conversations. Recover live repository state once, read this handoff, then implement the next concrete issue rather than repeating broad audits. For each logical slice: inspect source, callers and tests; fix a confirmed defect; add a focused regression; perform the narrowest useful validation; create all changed blobs and one complete Git tree; create one atomic main commit; and update `main` with `expected_sha` and `force=false`. Pending Actions do not block independent work. Do not force-push, create/use development branches or PRs, create partial multi-file commits, or claim unobserved test results.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; authorized development branch: `main`.
- Current main SHA: `684fd210d69b5b4a4a72fa7bfed333b14bfeace1`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. It was rechecked unchanged. Never modify, delete, rename, recreate, push to, or develop from it.
- Legacy PR #1 remains closed and unmerged. Its CA trust-store bootstrap work is already present on main; do not duplicate it.
- No local checkout, local compiler run, full firmware build outside Actions, or physical-router test is claimed. All repository writes in this session used GitHub Git Database blobs/tree/commit and compare-and-swap updates.
- Preserve Linux 4.4 / MIPS / uClibc and BusyBox ash compatibility.

## Active task

### VPN client route-selector validation — implementation and targeted regressions committed

Two caller-backed validation defects in the VPN client route configuration path were fixed.

1. `vpnc_dgw` is an HTML select limited to `0` or `1`, but `vpn_client_route_lease_build_record()` previously treated every value except the exact string `"1"` as disabled. Malformed NVRAM such as `"2"`, `"-1"`, or `"1x"` could therefore silently suppress the requested VPN default route and still allow a connected session to be published. The route-lease builder now uses the existing strict `vpn_client_nvram_read_bool_status()` parser; malformed values return an error before the route lease is published. GNU89 policy tests cover empty/default-off, zero, one, whitespace-padded one, malformed numeric/text values and null arguments.

2. `vpncli.asp::validForm()` previously called the remote-subnet validator only when `vpnc_rnet` was nonempty. A user could enter only `vpnc_rmsk`, pass frontend validation, save a half-configured route pair and then have the backend reject the VPN up callback. The form now invokes the pair validator when either field is present, so missing network or mask is rejected before submission. The source checker asserts this UI gate and the existing pair validator; the VPN workflow path filters include the UI file.

### Exact commits

- `745a73f3b38935431d1a47076c4dbeb9b7f80fb9` — product fix: strict fail-closed `vpnc_dgw` parsing, route-lease policy helper, GNU89 regression cases, and route-lease source checker.
- `fbd474471eec2433fd1fe76961f0f8d9a3d406b4` — checker-only fix: update `scripts/check_vpn_client_nvram_state.py` after it still required the removed direct `strcmp(default_gateway, "1")` assignment.
- `b01d28b263421e541919fabff8abafe161f29e26` — workflow-only fix: update the inline VPN route-builder assertion in `.github/workflows/wan-route-status.yml` to require the checked parser and normalized assignment.
- `684fd210d69b5b4a4a72fa7bfed333b14bfeace1` — UI fix: reject partial `vpnc_rnet` / `vpnc_rmsk` input and wire the UI source assertion plus path filters into `vpn-server-stability.yml`.

The two checker-only commits do not change production behavior. The UI commit is a separate user-input validation slice.

## Relevant source history

- The default-route selector and remote-subnet pair validation are implemented in `trunk/user/rc/src/vpn_client_route_lease_policy.h`; the caller-backed configuration snapshot is in `trunk/user/rc/src/vpn_client.c::vpn_client_route_lease_build_record()`.
- Tests: `trunk/user/rc/src/tests/vpn_client_route_lease_policy.c`.
- Source contracts: `scripts/check_vpn_client_route_lease.py` and `scripts/check_vpn_client_nvram_state.py`.
- UI: `trunk/user/www/n56u_ribbon_fixed/vpncli.asp::validForm()`.
- Workflow path filters and C/source checks: `.github/workflows/vpn-server-stability.yml`; related route-builder source contract is also exercised by `.github/workflows/wan-route-status.yml`.
- The earlier service-stop errno review found no new caller-backed defect; DNSMasq reload-pending ordering and detect-link/switch status reviews likewise found no confirmed new defect. Do not repeat those broad reviews without changed evidence.
- Earlier handoff work (detached Shadowsocks worker rollback diagnostics, XUPnPD/UDPXY listener collision policy, and related test-contract repairs) remains recorded in `dev_log.md`; do not reopen completed slices without fresh evidence.

## Verification boundary

All statuses below are tied to their exact commit SHA.

### Product-source SHA `745a73f3b38935431d1a47076c4dbeb9b7f80fb9`

- VPN server lifecycle run `51917274099` failed only at the later `Verify VPN client runtime NVRAM/DNS integration` source check. All earlier persistent route-lease C regression, route-lease source checker, secure route-lease file test, and runtime NVRAM C test steps passed. The failure was a stale source assertion requiring the old direct `strcmp(default_gateway, "1")` expression.
- WAN route status run `51917274088` failed only at its inline source assertion requiring that same removed direct assignment. It was a stale test contract, not a C regression failure.
- The corresponding source assertions were corrected in `fbd4744` and `b01d28b`. These two failures remain failures on the original exact SHA; subsequent exact-head runs below pass with the corrected assertions.
- Process lifecycle regression `51917274594`, process inventory `51917274238`, DNSMasq lifecycle `51917274169`, NVRAM transaction audit `51917274074`, VPN client DNS restore `51917274117`, VPNC/xl2tpd attach `51917274217`, AP/router mode `51917274103`, PPP options `51917274083`, firewall startup `51917274118`, and HTTPD security `51917274149` passed.
- XY-C1 run `51917274097` was still in progress at the Build XY-C1 step at last poll. Do not infer its final result.

### Checker-fix SHA `fbd474471eec2433fd1fe76961f0f8d9a3d406b4`

- VPN server lifecycle run `51917406221` passed, including the updated runtime NVRAM/DNS source contract.
- HTTPD run `51917406242` was cancelled after the subsequent push superseded it; its later exact-head HTTPD run passed.

### Workflow-fix SHA `b01d28b263421e541919fabff8abafe161f29e26`

- WAN route status run `51917474142`, AI handoff documentation run `51917474117`, workflow-size guard `51917474119`, and HTTPD security run `51917474094` passed.
- XY-C1 run `51917474120` completed with overall success, but firmware-input detection found no firmware production input changes: Build XY-C1, TRX verification and artifact upload were skipped. Host-only validation passed; this is not an L3 firmware-build result.

### Current main SHA `684fd210d69b5b4a4a72fa7bfed333b14bfeace1`

- VPN server lifecycle run `51917704721` passed. The exact steps for persistent VPN client route-lease regression, remote-route selector source validation, secure route-lease file regression, runtime NVRAM policy C test, and runtime NVRAM/DNS source integration all passed.
- Process inventory run `51917704665`, HTTPD security run `51917704678`, AI handoff documentation run `51917704708`, and workflow-size guard `51917704688` passed.
- XY-C1 run `51917704666` was IN_PROGRESS at the Build XY-C1 step at the last poll; TRX verification and artifact upload were still pending. Poll this exact run before making any firmware-build claim.
- The frozen backup was rechecked as `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- No local build, physical router boot, wireless, IPTV or hardware shutdown behavior is verified in this session.

## Exact first action for the next GPT

1. Fetch live `main` and inspect exact-SHA XY-C1 run `51917704666` for head SHA `684fd210d69b5b4a4a72fa7bfed333b14bfeace1`. Verify Build XY-C1, TRX verification and artifact-upload step conclusions. If it fails, inspect the failing job logs and fix the cause. If it remains pending, continue independent work; do not wait idle.
2. Then trace `vpn_client.c::ipup_vpnc_main()` route-application failure handling. It accumulates a route-apply error and still publishes `vpnc_state_t=1`; inspect every state consumer and PPP callback contract to determine whether this denotes tunnel establishment (which may remain true despite a route failure) or successful end-to-end routing. Do not change this behavior unless the intended state semantics and a caller-backed defect are confirmed. Add a focused regression if it is wrong.
3. Keep using small atomic main commits, preserve the frozen backup, and re-fetch live main immediately before every compare-and-swap update.

## Mandatory handoff checkpoint — end-of-session accuracy checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state before ending. Before context exhaustion, refresh this handoff when source baseline, exact Actions evidence, validation boundary, or the first action changes materially. Before handing off, re-fetch live main and its parent/tree. Record the engineering/source baseline separately from checker-only commits; record exact push statuses and the first concrete next action. If all handoff facts remain accurate, leave this file unchanged and make no no-op commit.
