# SESSION HANDOFF

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; continue on `main` only. Current main before the AdGuardHome lock-fixture correction: `9dc01a1492840da9d458a20029585d7d39e1ad4b`.
- Completed storage/startup work: `567a1f84` and `828290d9` factory seeding; `a22c14fc` autostart publication; `24adf614` AP script migration race; `d55777f2` executable migration helper; `5677e04e` AdGuardHome default-config no-replace publication; `5f989580` AdGuardHome DNS resolver leaf-only publication/rollback. Do not repeat those audits.
- Direct production `storage_file` callers are Aria2 and Transmission; their path/durability audits are complete.
- Backup branch `backup/pre-plugin-overhaul-2026-11-14` remains frozen at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify it. PR #1 is historical, closed and unmerged.
- Multi-file commits require one complete Git tree and one parented commit, then an expected-SHA update of `main` with `force:false`. Never create partial commits or force-push.
- L3 full MIPS/uClibc firmware/TRX and L4 router/mounted-filesystem validation remain NOT VERIFIED.

## Active task

### AdGuardHome lifecycle lock regression fixture

- `trunk/user/adguardhome/tests/adguardhome_process_identity.sh` over-escaped its mocked `adg_lifecycle_lock_path()` formatter with two literal backslashes before `n`. Command substitution therefore supplied a pathname ending in literal `\\n`, not the intended `ADG_TEST_LOCK`; the lifecycle-lock smoke test opened an unintended pathname.
- The fixture now prints one newline and asserts the captured helper output equals `$ADG_TEST_LOCK`, preventing the test from silently exercising a different lock path.
- Exact workflow: `.github/workflows/adguardhome-process-identity.yml`; it is path-triggered by this test file and runs `sh -n` plus the process-identity regression. Verify the exact new-SHA run.
- Parent `9dc01a1` repaired the WAN6 SIT checker import and C function-body scanner (including scanner self-tests); no exact-head Actions run was returned when checked. Continue to verify its sixrd/SIT workflow independently, and do not interpret a missing run as PASS.
- L3 full MIPS/uClibc firmware/TRX and L4 physical-router/mounted-filesystem remain NOT VERIFIED.

## Exact verification ## Exact verification history

- Exact parent `9dc01a1492840da9d458a20029585d7d39e1ad4b`: the exact-head Actions query returned no runs when inspected. The WAN6 SIT checker repair adds its missing Python `re` import, fixes newline/single-backslash parsing in the C function-body scanner and adds scanner self-tests; the declared sixrd/SIT workflow still needs an exact-SHA result.
- Exact parent `e2355cbda73644039a1bc932dd746da6d0158699`: MiniUPnP select #47900299081 concluded `startup_failure` with an empty job list; no WAN6 sixrd/SIT run was returned. Neither is a test PASS.
- Exact parent `dbabc53de604ae8a3f6e7f66af9eeb300d995a7e`: NVRAM transaction boundary audit #47900226930 completed SUCCESS with all 25 steps PASS, including the raw ioctl and kernel NVRAM caller audit. WAN route operation status #47900323955 remained QUEUED at last check; WAN DHCP callback #47900326468 and AI handoff #47900226989 ended `startup_failure` with empty job lists.
- This commit changes only the AdGuardHome process-test fixture and handoff/log. Exact process-identity Action validation is required; no full firmware/TRX or hardware validation is claimed.

## Verification boundary

- L1/L2 CI validates upstream Linux Aria2 1.37.0 patch application, compilation and the listed host regressions; the cross-link smoke checks that the published MIPS/uClibc toolchain can compile and link the pinned helper API.
- L3 full MIPS/uClibc firmware image/TRX build: NOT VERIFIED. L4 physical router and mounted-filesystem behavior: NOT VERIFIED.
- This implementation is a path-confinement layer, not a complete filesystem sandbox. Pre-existing multiply-linked regular-file leaves are rejected by managed fd7/fd9 read/write opens, metadata queries, and timestamp opens. Timestamp mutation is applied to the validated open inode, not a re-resolved pathname. Concurrent hardlink creation after descriptor validation, privileged mount changes and privileged filesystem replacement races remain outside this slice.

## Exact first action for the next GPT

1. Inspect live `main` and exact-head Actions for this AdGuardHome test-fixture commit. Confirm `.github/workflows/adguardhome-process-identity.yml` runs shell syntax and the process-identity regression, including the exact returned lock-path assertion.
2. Check the WAN6 sixrd/SIT workflow for parent `9dc01a1`. If no run exists, inspect enabled state and path-filter behavior; do not treat a missing run as PASS.
3. Continue a separate caller-backed source issue while unrelated Actions are queued. Do not repeat completed Aria2/Transmission, AdGuardHome publication, factory seeding, autostart or AP migration audits.
4. L3 full MIPS/uClibc firmware/TRX and L4 physical-router/mounted-filesystem remain NOT VERIFIED.

# Cross-session execution mandate

Recover once, then execute. Do not repeat completed audits, do not ask what to do next, and do not stop at planning. On PASS continue; on FAIL investigate and repair; on PENDING continue independent work. Never claim local MIPS/uClibc or physical-router validation without corresponding evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion, inspect live main and the exact-head Actions for the latest commit, then verify that this handoff still names the correct first action and CI state. If those facts remain accurate, make no documentation edit and no no-op commit; otherwise update the checkpoint in the same atomic commit as useful work where possible. Complete this check before context exhaustion.

This work uses one atomic main commit per logical source/test slice. Before context exhaustion, the next GPT must check the new exact-SHA CI and continue independent fixes while unrelated checks are pending.
