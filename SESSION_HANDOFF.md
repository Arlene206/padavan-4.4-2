# Cross-session execution mandate

## Current repository state

- Current `main` base for this follow-up: `983bf081f095af67c493ee7d5feb1c082a0c9b8b`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`; preserve byte-for-byte and read-only.
- Prior commit `983bf081f095af67c493ee7d5feb1c082a0c9b8b` made the runtime protected-listener authorization gate require AP selector exactly `1`; its exact-head Firewall Startup, XY-C1 and remaining push checks are still being observed.
- No local checkout or target cross-toolchain is available. Do not claim local execution or physical-router validation.

## Active task

### Enforce canonical AP/router selectors across boot and listener-reconciliation policy

- A follow-up audit of the same firewall policy found three related helpers still used C truthiness for AP mode:
  - boot authorization treated every nonzero selector as AP, even with a verified router firewall; value `2` could bypass firewall prerequisites;
  - pre-dispatch mode refresh could treat an invalid selector as already AP-contained, skipping listener containment while the live-start gate rejected the mode;
  - AP-boot exception reconciliation could treat an invalid selector as a stable verified AP and leave the boot exception active.
- The normal AP-mode reader is expected to produce only `0` or `1`; these are defensive policy boundary checks, not evidence that NVRAM strings currently parse to an invalid mode.
- The policy now accepts AP only for exactly `1`, router only for exactly `0`, schedules containment for invalid current selectors, and avoids repeated AP-boot containment after the AP exception has already been revoked.
- GNU89 regressions cover invalid positive and negative selectors across boot grants and both runtime reconciliation paths.

## Verification boundary

- Base SHA `983bf081f095af67c493ee7d5feb1c082a0c9b8b`; the first runtime-gate hardening was committed as `983bf081f095af67c493ee7d5feb1c082a0c9b8b`.
- At last poll on `983bf081f095af67c493ee7d5feb1c082a0c9b8b`, AI handoff `#53175426346`, AP/router checked-consumer `#53175426362`, process-inventory `#53175426308`, 802.1X `#53175426312`, and several MiniUPnP regressions had PASS. Firewall Startup `#53175426565`, XY-C1 `#53175426548`, Wireless DBDC `#53175426302`, HTTPD security `#53175426375`, NVRAM transaction audit `#53175426309`, and additional MiniUPnP M-SEARCH `#53175426282` were still pending/in progress.
- This slice changes only `firewall_startup_policy.h` and its GNU89 regression test. The workflow compiles with `-std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined`; no local checkout exists, so local test execution is NOT RUN.
- Exact-head push Actions for the resulting SHA are authoritative. L3 XY-C1 on the base SHA was pending at last poll; L4 hardware remains NOT VERIFIED.

## Exact first action for the next GPT

1. Inspect the exact-head Firewall Startup, XY-C1, AI handoff and all remaining push Actions for the resulting SHA. Diagnose any FAIL from the complete first failing job log.
2. If checks pass, continue the next unfinished P1 service-lifecycle or network-state task; do not reopen mode-policy logic without new evidence.
3. Preserve the frozen backup and handoff archives unchanged; do not claim a test/build/hardware result that was not observed.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Every GPT must inspect the live repository state and exact-head relevant Actions before ending. Record material changes such as a relevant exact-head Action changing from PENDING to PASS or FAIL. Before context exhaustion, finish the current safe slice, verify its exact commit SHA and relevant Actions, and leave the next task explicit. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

## Continuous execution rules

- Each logical task uses one atomic main commit: create all blobs, one complete tree and one commit, then update main using the expected SHA with a non-forced compare-and-swap. Never publish per-file partial commits. Preserve unchanged tree entries.
- PENDING is not a blocker for independent work. FAIL requires full-log diagnosis. Never claim unperformed tests, firmware artifacts or hardware checks.
- Recover once, then execute. Do not ask the user what to do next or request repeated authorization. Preserve the frozen backup and existing handoff archives byte-for-byte; do not create routine snapshots or no-op commits.
