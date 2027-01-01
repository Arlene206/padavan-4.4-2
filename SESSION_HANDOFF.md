# Cross-session execution mandate

## Current repository state

- Current production/test source baseline: `9bac56eb575a582504396b6eda874e5459da383b`. This end-of-session checkpoint is documentation-only and is based directly on that source/test SHA; fetch live `main` before any future write.
- `main` before this documentation checkpoint: `9bac56eb575a582504396b6eda874e5459da383b`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged, immutable and read-only.
- Three logical source slices were committed in this session: `c369eb9239e4b52b15346f1ece7300f423ff70e4`, `dfe41e02341e0a4999d353f51d2dd6ec1219d321`, and `9bac56eb575a582504396b6eda874e5459da383b`.
- Development is on `main` only. Every multi-file change was one complete Git tree and one commit, followed by a non-forced expected-SHA ref update. No force-push or partial per-file commits.
- No local full checkout, cross-toolchain or physical router was available. Do not claim a local firmware build or physical hardware validation.

## Completed source slices

### Firewall boot authorization grant validation

- `c369eb9239e4b52b15346f1ece7300f423ff70e4` — `fix(firewall): reject noncanonical boot authorization grants`.
- Added `firewall_startup_policy_boolean_grant_is_allowed()`; only integer `1` is an authorization grant. The UPnP and VPN boot setters no longer convert arbitrary nonzero values to permission.
- Added GNU89 regression coverage for `1`, `0`, `2`, `-1`, and `INT_MIN`; updated the remote-service source checker to enforce both setter contracts.
- This is separate from the earlier `c34c4f099213572e6cc0e534af429b6118840fc4` listener-mode authorization fix, which also requires exact `== 1` at the protected-listener start/revoke boundary.

### PID-file signal authority revalidation

- `dfe41e02341e0a4999d353f51d2dd6ec1219d321` — `fix(process): revalidate PID-file authority after ESRCH`.
- A path-backed `kill`/`killpg` returning `ESRCH` now triggers a fresh PID-file authority read before stop completion is reported. A live/replacement authority remains retryable (`EAGAIN`); unknown state preserves its read error or maps to `EIO`; confirmed absence retains `ESRCH`.
- Added policy regression cases and an ordering assertion that the authority read occurs before snapshot release.

- `9bac56eb575a582504396b6eda874e5459da383b` — `fix(process): recheck PID-file authority after identity loss`.
- Extended the same authority revalidation to both earlier exits where procfs identity validation finds the snapshotted PID absent. Those exits previously rechecked only the old PID; that alone could miss a newer live PID-file generation.
- Consolidated all three path-backed absence checks through `process_pidfile_signal_path_absence_errno()`; updated the integration checker to require all three checks and their ordering.

### Earlier validated foundations retained

- The preceding process/service lifecycle work already covers snapshot-release errno preservation, same-name process replacement validation, signal delivery identity checks, and PID 1's bounded reaper. Do not reopen those completed fixes without new reproducible evidence.
- The roadmap already records the prior WAN/DHCP/WINS identity snapshots, Networkmap ARP snapshot, GPIO/RC LED, MiniUPnP SSDP framing, Samba WINS reconciliation, and wireless PID 1 queue work. Continue from remaining partial areas rather than repeating those slices.

## Verification boundary

## Exact-head CI for production/test SHA `9bac56eb575a582504396b6eda874e5459da383b`

PASS:
- Process inventory and lifecycle fail-closed regression `#53206463207`: PASS; 159 of 159 job steps succeeded, no failed or skipped steps.
- Service lifecycle ESRCH race regression `#53206463133`.
- Firewall Startup Stability Regression `#53205148801` on the firewall source slice.
- HTTPD Authentication/Security `#53206463084`.
- VPN server lifecycle stability `#53206463127`.
- `detect_link` signal lifecycle stability `#53206463143`.
- AP/router mode checked-consumer regression `#53206463192`.
- Process lifecycle inventory `#53206463128`.
- LLTD daemon lifecycle stability `#53206463152`.
- Watchdog signal lifecycle stability `#53206463118`.
- NVRAM transaction boundary audit `#53206463115`.

IN PROGRESS at checkpoint (both runs report exact `head_sha=9bac56eb575a582504396b6eda874e5459da383b`):
- XY-C1 Firmware Validation `#53206463147`: the `Build XY-C1` step is in progress; TRX verification and artifact upload have not completed yet.
- Wireless DBDC production cross-build `#53206463081`.

Do not claim L3 yet. L3 requires a single exact production-source SHA to complete Build XY-C1, TRX verification, and artifact upload. The current XY-C1 run has not reached the latter two steps. Physical-router L4 remains NOT VERIFIED. A host-side focused GNU89/ASan/UBSan check was performed on an isolated copy of the PID-file errno policy helper; that is not a full target build and must not be represented as one.

## Active task

### Continue a distinct P1 after exact-head firmware validation

The firewall grant and PID-file signal authority slices above are committed and their focused source/host regression workflows passed. The XY-C1 and DBDC runs remain pending; PENDING does not block independent work.

The next distinct review target is the remaining LAN DHCP integration in `trunk/user/rc/src/net_lan.c` and `trunk/user/rc/src/net_lan6.c`: trace DHCPv4 multi-WAN and DHCPv6 callback status propagation, rollback, and address/config snapshot ownership end-to-end. Existing LAN status snapshot and DHCPv6 IA teardown/Reply error-propagation fixes are already present; do not redo them. Change source only when a concrete defect is demonstrated, then add a regression and focused source checker as appropriate.

## Exact first action for the next GPT

1. Fetch live `main` and the frozen backup ref. Do not assume the documentation checkpoint commit remains the live head.
2. Poll XY-C1 `#53206463147` and Wireless DBDC `#53206463081`; verify each exact `head_sha`. On failure, inspect the first causal step and its job log. On success, verify the XY-C1 TRX check and artifact upload before recording L3.
3. Continue the independent LAN DHCP integration review while either firmware run is pending. Do not repeat the firewall-grant or PID-file authority changes in this handoff.
4. For each logical source fix: modify source, add regression, run tests, create all blobs and one complete tree, make one atomic main commit, then update `main` with `expected_sha` and `force=false`. Never create per-file partial commits or force-push.
5. Before context exhaustion, record the exact main SHA, exact-head Actions, validation boundary, and one concrete next task here.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state and relevant exact-head Actions before ending. Record material transitions such as a relevant exact-head Action moving from PENDING to PASS or FAIL. If all checkpoint facts and the first action remain accurate, explicitly conclude the check with no file change and no commit. Do not create a no-op commit merely to synchronize this document with main.

## Continuous execution rules

- Develop on `main` only. One logical slice, one atomic main commit: create one complete Git tree and commit, then apply one expected-SHA non-forced ref update.
- PENDING does not block independent work. Diagnose FAIL from the first causal step and continue independent work.
- Preserve the frozen backup and historical archives byte-for-byte.
- Never claim local tests, commits, builds, firmware artifacts or hardware results unless actually performed.
