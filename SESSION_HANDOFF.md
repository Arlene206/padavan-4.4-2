## 2026-11-29 — DHCP lease deadline and persistence checkpoint

- DHCP source commit: `2ee0451c3d5332250199d44602daf4c82a730955` (parent `19af02d19dc5df08704ad486047ff18f5e36811f`). Current main also receives a small handoff/roadmap size correction; always resolve the live main tip rather than assuming this historical source SHA is the tip.
- Fixed unchecked 32-bit deadline creation in `add_lease()`, DHCPDECLINE and DHCPRELEASE. One validated wall-clock snapshot precedes table mutation; invalid clock/overflow no longer erases an existing lease. Dynamic DHCPACK renewals are sent only after their record is stored; static mappings remain authoritative if optional tracking cannot be written.
- Fixed lease-file serialization to preserve the previous durable file on an invalid clock and cap persisted remaining durations to the signed on-disk format.
- Exact source-SHA host gates on `2ee0451c...`: DHCP lease deadline #46254264399 PASS; lease-file clock #46254264456 PASS; DHCP DECLINE/RELEASE #46254264586 PASS; lease-file framing #46254264459 PASS; lease-file atomic write #46254264551 PASS; MiniUPnP #46254264532 PASS; Process inventory #46254264461 PASS.
- AI handoff docs #46254264444 FAILED because `REFACTOR_ROADMAP.md` was 131,286 bytes, 214 bytes over the 131,072-byte hard limit. This documentation checkpoint shortens the LAN DHCP dashboard row; its exact-head AI docs run must be checked.
- At last poll, USB storage #46254264448, NVRAM #46254264419 and XY-C1 firmware #46254264487 were still in progress on the DHCP source SHA. Inspect each by exact `head_sha`; the XY-C1 run had not reached production-input detection/Build/TRX/artifact yet.
- No MIPS runtime, physical router or live leasefail interoperability result is claimed.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; development commits land directly on `main`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains at last confirmed SHA `72f4f157a084f8184b9597ca5bf334b8080e5807`; never update or delete it.
- Legacy PR #1 is closed/unmerged; CA trust-store/AliDDNS HMAC work was already ported. Do not resume it or repeat that audit.
- Bootstrap recovery and handoff reads were completed once in this conversation. Do not repeat them without a concrete state discrepancy.

## Active task

### DHCP lease clock integrity and exact-head validation

- The DHCP source implementation and host regression suites are committed at `2ee0451c3d5332250199d44602daf4c82a730955`. Source-specific deadline, message-field, lease-file clock and lease-file framing/atomic gates passed on that SHA.
- The current follow-up is the AI documentation byte-limit repair; its Action must pass on the latest docs checkpoint SHA.
- XY-C1 remains the production gate: same-source SHA must pass production-input detection, Build XY-C1, TRX verification and artifact upload. The in-progress run #46254264487 is on the DHCP source SHA.
- LAN DHCP leasefail/live transition behavior remains open after the deadline/persistence slice.

## Verification boundary

- L1: unchecked uint32 lease deadline mutation and lease-file clock serialization hazards were source-confirmed.
- L2: DHCP lease deadline, server message, lease-file clock, framing and atomic-write host Actions PASS on source SHA `2ee0451c3d5332250199d44602daf4c82a730955`.
- L2 docs: prior AI handoff Action failed solely on the roadmap hard byte limit; this checkpoint reduces the row, exact-head rerun pending.
- L3: NOT VERIFIED until same-source XY-C1 production-input detection, Build, TRX and artifact upload all pass.
- L4: NOT VERIFIED; no physical router, MIPS/uClibc runtime, live DHCP interoperability or lease-failover test is claimed.

## Exact first action for the next GPT

1. Resolve live `main` and check the AI handoff documentation Action for its exact SHA. Fix only its first causal failure if it is not PASS.
2. Poll USB storage #46254264448, NVRAM #46254264419 and XY-C1 #46254264487; match `head_sha` exactly and inspect Build, TRX and artifact upload separately.
3. Continue remaining LAN DHCP leasefail/live transition investigation or another independent P1 cross-userland reliability/security defect. Do not repeat bootstrap or completed deadline audits.

## Mandatory handoff checkpoint

Every session MUST inspect live main and update this checkpoint when the active task, exact SHA, validation state or first next action materially changes. The checkpoint is mandatory; a document edit is conditional. If all checkpoint facts and the first action remain accurate, explicitly conclude with no file change and no commit; do not create a no-op commit.

# Cross-session execution mandate

Continue the same authorized development work without asking the user what to do next or requesting repeated authorization. For each logical fix, inspect relevant callers and error paths, add regression tests, run tests and publish one atomic main commit. Before context exhaustion, finish a safe slice, create one atomic main commit, verify its exact-SHA Actions and leave the first next action. For multi-file work, create all blobs and one complete tree before creating the commit, then update main via non-forced compare-and-swap against the exact fetched parent. Never force-push, create development branches/PRs or modify the frozen backup. Pending Actions do not block independent tasks; never claim unrun tests, builds, firmware artifacts or hardware validation.
