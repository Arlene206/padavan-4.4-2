# Cross-session developer handoff

## Current repository state

- Main at checkpoint: `3fed725b65d8053eaf9b22632ba10171d8d9d9af`; latest commit message: `docs: refresh WAN bridge handoff checkpoint`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; PR #1: state=`closed`, merged=`false`.
- Selector-consistency source commit: not found in the latest 20 commits; check current main before repeating the patch.
- Exact-head push Actions for main:
- #53013577998 MiniUPnP network and lease text input safety: queued
- #53013577991 MiniUPnP select descriptor bounds regression: queued
- #53013578095 MiniUPnP NFQUEUE SSDP packet framing regression: queued
- #53013578024 802.1x event-loop, descriptor and RADIUS safety: queued
- #53013578021 MiniUPnP SSDP M-SEARCH header bounds regression: queued
- #53013578000 MiniUPnP UDP datagram receive framing regression: queued
- #53013577967 MiniUPnP options parser whitespace and pointer safety: queued
- #53013578053 AI handoff documentation contract: queued
- Combined statuses: - No combined status contexts returned.
- Actions for the selector-consistency commit:
- No push-triggered Actions were returned for this SHA at checkpoint.

## Active task

1. Refresh live main and the exact-head WAN route / NVRAM / firmware workflows. Diagnose any FAIL from its job log; do not infer success from queued or in-progress jobs.
2. Check whether `net_lan.c` exports `switch_config_vlan_with_result()` and whether `net_wan.c` passes that switch-applied selector into `config_soft_bridge_lan()`. If the commit is present, review the diff and validate it; otherwise reapply the selector-generation mismatch fix against the live tree.
3. Continue auditing WAN bridge/VLAN teardown paths for selectors read in separate NVRAM generations.

## Verification boundary

- No local checkout is mounted; no local compile, unit test or Python checker run is claimed.
- Only the GitHub Actions states listed above are confirmed. A PENDING or IN_PROGRESS job is not PASS.
- No router hardware validation or firmware artifact is claimed unless a corresponding successful run/artifact is confirmed.

## Completed work to avoid repeating

- LAN startup WAN bridge selector, switch VLAN configuration and later LAN multicast setup share a checked one-shot mode snapshot.
- WAN bridge selector and isolation are included in checked NVRAM snapshots used for WAN and IPTV VLAN topology setup.
- WAN VLAN integer and filter callback buffers are bounded before parsing/comparison; malformed and unterminated callback responses have C regressions.
- Source contracts cover selector snapshot ordering, bridge-isolation handoff and required transaction boundaries.
- Older lifecycle, AP-mode, DBDC and WAN transaction work is documented in the prior relay history and `dev_log.md`.

## Exact first action for the next GPT

1. Fetch live `main` and the most recent 20 commits. Confirm the selector-consistency commit and inspect its complete changed-file diff.
2. Poll exact-head Actions for the source commit and current main; inspect the WAN route checker and C unit-test logs if not PASS.
3. Then audit bridge teardown/restart for split-generation selector reads and make the next source correction as one atomic commit.

## Mandatory handoff checkpoint

Before context exhaustion, every session MUST perform this checkpoint. The checkpoint is mandatory; a document edit is conditional. Inspect live main, exact-head Actions and the frozen backup marker. Record material status changes and the next concrete source task. If the facts and first action remain accurate, explicitly conclude with no file change and no commit; do not create a no-op commit.

# Cross-session execution mandate

Continue implementation across conversations. Pending Actions do not block independent work. Every logical task lands as one atomic main commit. For multi-file tasks, create one complete Git tree and one commit; update main non-forced with `expected_sha`. Never force-push or mutate the frozen backup.
