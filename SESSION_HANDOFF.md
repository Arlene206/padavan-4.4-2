# Padavan 4.4 — SESSION HANDOFF

## Current repository state

- Live main at the previous checkpoint: `e31b33ee9ef87e84e69761731ae2e2bcc12eca34`; the active production source fix and checker updates are committed there.
- Active source/test baseline: `e31b33ee9ef87e84e69761731ae2e2bcc12eca34` (static IPTV gateway initialization and preflight ordering).
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable.
- PR #1 is closed and unmerged. No branch or PR is an authorized development workspace.

## Active task

- Repository: `Arlene206/padavan-4.4-2`; development branch: `main` only.
- Parent main immediately before this atomic fix: `00c3958e6ff5180334e966c314ed8ff356ee76f9`.
- Active slice: static IPTV IPv4 configuration preflight in `trunk/user/rc/src/net_wan.c:launch_viptv_wan()`.
- This commit fixes an actual uninitialized-read defect: `viptv_gate_setting` was validated before the checked `viptv_gateway` NVRAM copy populated it. The gateway is now read and status-checked before strict address/netmask/gateway validation. All validated values are copied into local buffers before old-VLAN teardown or new VLAN/interface setup.
- Existing policy helpers and regression `trunk/user/rc/src/wan_viptv_static_policy.h` / `tests/wan_viptv_static_policy.c` cover canonical usable-unicast IPv4, invalid shorthand/octal/hex aliases, loopback/multicast/class-E, contiguous netmask and optional empty/`0.0.0.0` gateway semantics. The source-order regressions now require gateway read → checked status → strict tuple validation → copies → VLAN teardown.

## Parent exact-head CI evidence

All runs below are push-triggered for parent main `00c3958e6ff5180334e966c314ed8ff356ee76f9`:
- WAN route operation status #48000007271: FAILED in `scripts/check_wan_vlan_setup.py:690`; the prior source contract still searched for the removed `is_valid_ipv4(viptv_addr_setting)` predicate. The preceding GNU89 ASan/UBSan policy/regression steps passed.
- WAN DHCP callback #48000006807: FAILED in its final embedded static-IPTV source contract (`ValueError: substring not found` on the obsolete predicate); preceding DHCP and callback regression steps passed.
- XY-C1 firmware validation #48000007387: detector PASS; Build XY-C1 was IN_PROGRESS at last inspection; TRX verification and artifact upload were pending. L3 is NOT VERIFIED until Build, TRX and artifact validation succeed on one exact production SHA.
- Other completed push workflows on that parent SHA were successful at the first exact-head inventory. Re-fetch live Actions for the new main SHA; do not borrow parent results as validation of this fix.

## Verification boundary

- No local checkout/compiler was available in this session; no local C build or host test is claimed. The focused C policy test is integrated into the existing WAN route/DHCP workflows.
- L1: source review and checker contracts updated; exact-head Actions pending.
- L2: pending exact-head policy/regression and source-contract workflows.
- L3: NOT VERIFIED; confirm XY-C1 Build, TRX verification and artifact upload on the exact current production SHA.
- L4: NOT VERIFIED; no router flash/boot/hardware test has been performed.
- The archival branch `backup/pre-plugin-overhaul-2026-11-14` is frozen at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify, delete, merge, or use it for development.
- Legacy PR #1 is closed and unmerged; it was inspected read-only. Do not use PRs or non-main branches for development.

## Exact first action for the next GPT

1. Fetch the live `main` SHA and inspect push-triggered Actions attached to that exact SHA. Prioritize WAN route operation status, WAN DHCP callback stability, AI handoff documentation, and XY-C1 firmware validation.
2. If WAN route or WAN DHCP fails, inspect the first causal failing step/log. The expected repaired contract is gateway NVRAM read and checked return before strict helper validation and before local copies/VLAN teardown; fix any remaining checker mismatch without weakening the policy tests.
3. Confirm the exact-SHA XY-C1 run reaches Build, TRX verification and artifact upload. Do not call L3 passed unless all three succeed on one SHA. L4 remains NOT VERIFIED.
4. After this static-IPTV slice is green, resume the repository-wide stability/security rotation from the live roadmap. Do not repeat the completed DHCP classless-route implementation or the startup recovery audit.

## Branch and commit discipline

- All source, test, workflow and documentation changes belong on `main`.
- For multi-file work, create blobs → one tree → one commit → non-forced `main` update using the fetched parent as `expected_sha`. Re-fetch before every write; reconcile if main moved. Never force-push.
- Record real milestones in `dev_log.md`; update this file only when the active task, validation boundary or exact first action materially changes. Keep the roadmap unchanged unless a module status or repository-wide priority materially changes.
- GitHub Actions are the authoritative remote validation. Match `head_sha` and `event=push` exactly. PENDING checks do not block other independent work; never wait idly.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before ending, compare the live repository, active engineering baseline, exact-head Actions, validation boundary, blockers and first next action against this handoff. Update this file only when a next-session-critical fact is materially stale or changed. If all checkpoint facts and the first action remain accurate, leave this file untouched and do not create a no-op commit.

# Cross-session execution mandate

This repository is one continuous development effort across conversations. Recover once, then execute the unfinished task. Use one atomic main commit per logical source/test slice: create all blobs, one complete tree, one commit, then update main with a non-forced compare-and-swap and the exact expected parent. Continue independent work while CI is pending. Before context exhaustion, finish the safe current slice and leave an accurate continuation point.
