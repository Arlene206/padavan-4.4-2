# Cross-session execution mandate

## Current repository state

- Current `main` baseline before this atomic policy/test change: `bd4697a6caee14ca2a16f044b26f12ad957eae0c`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`; preserve byte-for-byte and read-only.
- Exact-head push Actions for `bd4697a6caee14ca2a16f044b26f12ad957eae0c`: all 12 triggered workflows PASS, including WAN route `#53174900283`, AI handoff `#53174900353`, workflow-size guard `#53174900302`, HTTPD security `#53174900413`, MiniUPnP regressions, 802.1X `#53174900335`, and XY-C1 firmware validation `#53174900296`.
- Continue only on `main`; no feature branch, PR or force-push.
- No local checkout or target cross-toolchain is available in this session. The XY-C1 Actions result is a CI result for this SHA; physical-router L4 validation remains separate and NOT VERIFIED.

## Active task

### Fail closed on noncanonical AP mode values in protected-listener runtime refresh

- `firewall_startup_policy_protected_listener_runtime_refresh_allowed()` treated every nonzero `current_is_ap_mode` value as verified AP and returned allow.
- The adjacent runtime-state promotion helper accepts only `0` or `1`; for value `2` it leaves state UNVERIFIED. The service refresh then could skip protected-listener stop callbacks because the allow result was true, leaving previously bound wildcard listeners alive while the state was unverified.
- Normal `get_ap_mode_status()` results are expected to be normalized to 0/1, so this is a defensive boundary invariant for malformed/internal callers, not evidence of an NVRAM mode string currently producing 2.
- The policy now grants the AP exception only for exactly `1`; other nonzero values fail closed. GNU89 policy regressions cover both `2` and `-1`.

## Verification boundary

- Base main SHA: `bd4697a6caee14ca2a16f044b26f12ad957eae0c`; its 12 push-triggered Actions all PASS. In particular, the exact-head WAN route, AI handoff and XY-C1 runs above passed.
- This atomic slice changes `firewall_startup_policy.h` and its GNU89 policy test. The existing firewall startup workflow compiles the test with `-std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined`; its push run on the new SHA is the host regression gate.
- Local host tests are NOT RUN because this environment has no repository checkout. Exact-head push Actions for the resulting SHA are pending.
- L3 XY-C1 workflow passed on base `bd4697a6caee14ca2a16f044b26f12ad957eae0c`; the new SHA must be checked independently. L4 physical-router validation remains NOT VERIFIED.

## Exact first action for the next GPT

1. Inspect the exact-head Firewall Startup Stability Regression, XY-C1 Firmware Validation and AI handoff documentation Actions for the resulting SHA. Diagnose any FAIL from the first causal step and complete job log.
2. If those checks pass, continue the next unfinished P1 service-lifecycle or network-state task from `REFACTOR_ROADMAP.md`; do not reopen this policy slice without new evidence.
3. Preserve `backup/pre-plugin-overhaul-2026-11-14` unchanged; do not claim an unrun local test or hardware validation.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Every GPT must inspect the live repository state and exact-head relevant Actions before ending. Record material changes such as a relevant exact-head Action changing from PENDING to PASS or FAIL. Before context exhaustion, finish the current safe slice, verify its exact commit SHA and relevant Actions, and leave the next task explicit. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

## Continuous execution rules

- Each logical task uses one atomic main commit: create all blobs, one complete tree and one commit, then update main using the expected SHA with a non-forced compare-and-swap. Never publish per-file partial commits. Preserve unchanged tree entries.
- PENDING is not a blocker for independent work. FAIL requires full-log diagnosis. Never claim unperformed tests, firmware artifacts or hardware checks.
- Recover once, then execute. Do not ask the user what to do next or request repeated authorization. Preserve the frozen backup and existing handoff archives byte-for-byte; do not create routine snapshots or no-op commits.
