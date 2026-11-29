# Current continuation checkpoint — 2026-11-29

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; authorized branch: `main`.
- Parent main SHA for this p910nd read-error quiescence correction: `f872b3a25911b9ee86dcc4af44f5fbeb01a64fe6`; this source/test/handoff update is THIS COMMIT.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Preserve; do not modify.
- One-time startup/protocol recovery is complete. Continue directly from live main.

# Cross-session execution mandate

Continue one implementation stream across GPT conversations. Prefer source fixes and focused regression tests over planning. Use one complete Git tree and one atomic main commit per logical task; update main with `force:false` and `expected_sha`. Never force-push, create working branches or open PRs. Check each landed SHA's Actions. PASS continues, FAIL is diagnosed and repaired, PENDING permits independent work. Before context exhaustion, leave a precise first action and verification boundary.

## Active task

### Stop p910nd from repeatedly polling a failed bidirectional source

- In bidirectional mode, `prepBuffer()` continued adding an input fd to `readfds` even after `readBuffer()` had marked that direction `err=1`. A printer-side hard read error could therefore leave the daemon selecting and retrying the failed fd (often logging the same error repeatedly) while the network-to-printer stream stayed alive.
- Added `p910nd_buffer_wants_read()`; a source is selected only when its fd is valid, buffer has no hard error, EOF is not latched, and the ring buffer has free capacity. EAGAIN/EWOULDBLOCK remains transient because it does not set `err`; network-output failure still deliberately clears `err` and switches to discard mode.
- Added GNU89/Werror ASan/UBSan policy cases covering valid read interest, invalid fd, hard error, EOF, full/overfull buffer, and zero capacity. Extended the p910nd source checker to assert that `prepBuffer()` uses the policy before `FD_SET`. Existing p910nd workflow path filters cover all changed source, policy, test and checker files.
- No local checkout is mounted; no local compile is claimed. Exact-head p910nd test/source-checker and XY-C1 Build/TRX/artifact validation are pending on THIS COMMIT.
- Prior RAETH NAPI commit `4353b184cc2075d3ee3fd747d74e2ef56e4f0ec0`: all three GNU89/Werror ASan/UBSan executables (RX target, mapped length, NAPI budget) passed. The exact-head source checker failed on its backend-specific prefetch-comment anchor. Checker-only correction `f872b3a25911b9ee86dcc4af44f5fbeb01a64fe6` now anchors on common `raeth_alloc_skb_data()`; its RAETH workflow rerun is queued (check `141517246446`).
- Parent d7 `d7e77f9cc6db41af16a00d26586e2eb4f99640cf`: DHCP select, AI handoff, Process inventory, DHCP lease/DECLINE/RELEASE/ARP, MiniUPnP, udhcpc, USB storage and NVRAM runs all PASS. Its XY-C1 run `#46316682052` remained in progress at Build XY-C1; TRX/artifact were pending when inspected. Current f872 XY-C1 check `141517246471` was queued. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not touch it.

## Verification boundary

- p910nd read-interest regression and source checker: pending exact-head Actions after THIS COMMIT. The older p910nd test result on `a171845` is not evidence for this new fix.
- RAETH NAPI fixture passed on `4353b184`; source-contract CI failed on a brittle checker anchor, corrected on `f872b3a`. Exact-head RAETH rerun on f872 is queued and remains unverified.
- XY-C1 Build, TRX verification and artifact upload remain unverified for f872 and THIS production-source SHA. Physical printer disconnect, RAETH MIPS DMA behavior and hardware routing/L4 remain NOT VERIFIED.

## Exact first action for the next GPT

1. Inspect exact-head p910nd regression/source-checker result for THIS COMMIT; fix any genuine compile, sanitizer or contract failure.
2. Inspect f872 RAETH workflow rerun and XY-C1 Build/TRX/artifact steps separately; do not reuse older-SHA evidence.
3. Continue another independent userland stability/security fix while unrelated Actions are pending; preserve frozen backup and the one-tree/one-commit expected-SHA workflow.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Every session MUST compare live repository state with this checkpoint before ending: source/test/build baseline, active task, relevant exact-head Actions, validation boundary, blockers and exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. Update the handoff when those facts materially change; if still accurate, state that explicitly and do not create a no-op commit. This is a required accuracy check, not a requirement to edit documentation every session.

