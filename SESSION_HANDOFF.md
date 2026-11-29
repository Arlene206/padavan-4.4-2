## 2026-11-29 — DHCP lease deadline and persistence checkpoint

- The active source slice is based on main parent `19af02d19dc5df08704ad486047ff18f5e36811f`. Resolve the live main SHA before inspecting Actions; results from the parent do not validate the new source.
- Fixed unchecked 32-bit deadline creation in `add_lease()`, DHCPDECLINE and DHCPRELEASE. One validated wall-clock snapshot precedes table mutation; an invalid clock or overflow no longer erases an existing lease. Dynamic DHCPACK renewals are published only after their record is stored; static mappings remain authoritative if optional tracking cannot be written.
- Fixed lease-file serialization to preserve the previous durable file when the clock is invalid and to retain long positive remaining durations within the signed on-disk format.
- GNU89/Werror/ASan/UBSan tests cover normal/zero/max deadlines, overflow, invalid timestamps, file clock representability, remaining-duration boundaries and untouched outputs. Source contracts cover lease allocation, DECLINE/RELEASE, ACK ordering, writer behavior and XY-C1 filters. Standalone policy snippets were compiled and passed locally; exact repository integration is gated by Actions.
- On parent SHA `19af02d19dc5df08704ad486047ff18f5e36811f`, LPRng #46252683972, Process inventory #46252683967, MiniUPnP #46252683968, NVRAM #46252683947 and AI docs #46252683957 passed; parent XY-C1 #46252684014 was still building and is not transferable.
- No MIPS runtime or physical-router L4 result is claimed.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; development commits only on `main`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` is immutable (last confirmed SHA `72f4f157a084f8184b9597ca5bf334b8080e5807`). Never update or delete it.
- Legacy PR #1 is closed/unmerged; CA trust-store/AliDDNS HMAC work has already been ported. Do not resume the branch or repeat that audit.
- Bootstrap recovery and handoff reads were completed once in this conversation. Do not repeat them unless a concrete state discrepancy requires it.

## Active task

### DHCP server deadline and lease-file clock integrity

- The current bounded source slice updates IPv4 DHCP lease creation, ACK publication, DECLINE/RELEASE transitions and the on-disk lease writer. The exact-head gates are DHCP lease deadline, DHCP server message field, DHCP lease-file clock and AI handoff documentation.
- Exact-head XY-C1 validation requires production-input detection, Build XY-C1, TRX verification and artifact upload on the same SHA.
- Remaining LAN DHCP leasefail/live transition behavior is still open; the current deadline/persistence slice does not claim it complete.

## Verification boundary

- L1: source-demonstrated invalid-clock/overflow deadline mutation and lease-file serialization hazards identified.
- L2: GNU89/Werror/ASan/UBSan boundary cases and source-contract integration are included; exact-head Actions determine PASS.
- L3: NOT VERIFIED until same-SHA XY-C1 Build, TRX and artifact upload all pass.
- L4: NOT VERIFIED; no physical router, live DHCP-client interoperability or lease-failover test is claimed.

## Exact first action for the next GPT

1. Resolve live `main` and its exact commit SHA. Inspect the DHCP lease deadline, DHCP server message, lease-file clock, AI docs and XY-C1 Build/TRX/artifact runs for that exact `head_sha`.
2. Fix the first causal failing assertion/source path only; do not transfer results from a different SHA.
3. Continue the remaining LAN DHCP leasefail/live transition review or a distinct P1 cross-userland reliability/security defect. Do not repeat bootstrap or completed audits.

## Mandatory handoff checkpoint

Every session MUST inspect live main and update this checkpoint when the active task, exact SHA, validation state or first next action materially changes. The checkpoint is mandatory; a document edit is conditional. If all checkpoint facts and the first action remain accurate, explicitly conclude with no file change and no commit; do not create a no-op commit.

# Cross-session execution mandate

Continue the same authorized development work without asking the user what to do next or requesting repeated authorization. For each logical fix, inspect relevant callers and error paths, add regression tests, run tests and publish one atomic main commit. Before context exhaustion, finish a safe slice, create one atomic main commit, verify its exact-SHA Actions and leave the first next action. For multi-file changes, create all blobs and one complete tree before creating the commit, then update main via non-forced compare-and-swap against the exact fetched parent. Never force-push, create a development branch/PR or modify the frozen backup. Pending Actions do not block independent tasks; never claim unrun tests, builds, firmware artifacts or hardware validation.
