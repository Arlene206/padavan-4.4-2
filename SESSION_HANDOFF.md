## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; development branch: `main`. Parent for the pending atomic checkpoint: `13fe29e451cab7847a923e7dc65deb28bff0a326`; always fetch live main at takeover.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not switch to or modify it.
- PR #1 is closed and unmerged. Its CA trust-store bootstrap work is already integrated; do not resume legacy PR development.
- Since the prior stale handoff, main also added strict QMI WDS handle parsing and WMS message-index parsing (current parent includes both). Do not repeat those tasks.

## Active engineering task

- Earlier DHCP raw-receiver and DHCP server option hardening is complete; do not repeat those source changes.
- Samba recently fixed a real parser boundary issue: `fgets()` could split one overlong physical config line into chunks and treat a later chunk beginning with `[share]` as a new section.
- This milestone extracts the already bounded full-line scanner into `trunk/user/rc/src/samba_share_policy.h` as `samba_share_config_stream_has_section()`, routes `check_existed_share()` through that exact helper, and adds executable regression coverage in `trunk/user/rc/src/tests/samba_share_policy.c`.
- Regression covers an overlong line with a fake section in its continuation, scanning a valid next line after a long line, embedded NUL rejection, normal CRLF matching, and an EOF-final header without newline.
- `.github/workflows/samba-share-stability.yml` already compiles and runs the GNU89/Werror policy test; its source contract now checks the actual production helper wiring and scanner limits.

## Exact-head Actions checkpoint

- Prior parent `48bf6b484a9809f2a8db1901d3353f82f6ba0f6a`: AI handoff #46159436325 PASS; WAN ARP #46159436397 PASS.
- Current parent `13fe29e451cab7847a923e7dc65deb28bff0a326`: exact AI handoff run #46160317397 PASS and Process source inventory #46160317362 PASS. XY-C1 Firmware Validation #46160317419 and NVRAM transaction audit #46160317389 were IN_PROGRESS at last check. USB modem identity #46160317376 PASS.
- New atomic commit requires exact-head Samba, AI handoff and XY-C1 push validation. Confirm Build XY-C1, TRX verification and artifact upload before stating L3 success.

## Verification boundary

- L1: production scanner and call path reviewed.
- L2: new dynamic host test NOT RUN locally in this API-only session; exact-head Samba Actions must compile and execute it.
- L3: parent XY-C1 workflow #46160317419 was pending; no L3 success claimed for this commit until exact-source Build/TRX/artifact checks pass.
- L4: physical router runtime NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live main and inspect exact-head Actions for this commit. Confirm Samba dynamic test, AI handoff validator, and XY-C1 Build/TRX/artifact outcomes; inspect logs for any failure.
2. If a relevant action is pending, continue another independent P1 stability/security task without waiting. Do not repeat the completed DHCP raw-length/server-option, QMI WDS/WMS argument parsing or Samba scanner tests.
3. Use only main and atomic complete-tree commits with non-forced expected-SHA updates. Preserve the archive branch.

## Mandatory end-of-session handoff checkpoint

Compare live refs, exact-head Actions, validation limits and this first action before ending. Update only if one of those material facts changes; do not commit for SHA synchronization or a no-op.

# Cross-session execution mandate

- One complete tree and one commit per logical multi-file change; then non-forced main update with exact expected parent.
- PASS continues to another bounded task; FAIL requires causal repair; PENDING permits independent work.
- Never claim a test, MIPS firmware artifact or hardware result that was not actually observed.
