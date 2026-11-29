# Current continuation checkpoint — 2026-11-30

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; authorized branch: `main`.
- Parent main SHA for this NFQUEUE IPv4/UDP framing hardening: `ae823124344f565377c7edab8fd9a72211a5ad01`; source/test/workflow/handoff/log update is THIS COMMIT.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Preserve; do not modify.
- One-time startup/protocol recovery is complete. Continue directly from live main.

# Cross-session execution mandate

Continue one implementation stream across GPT conversations. Prefer source fixes and focused regression tests over planning. Use one complete Git tree and one atomic main commit per logical task; update main with `force:false` and `expected_sha`. Never force-push, create working branches or open PRs. Check each landed SHA's Actions. PASS continues, FAIL is diagnosed and repaired, PENDING permits independent work. Before context exhaustion, leave a precise first action and verification boundary.

## Active task

### Bound optional MiniUPnP NFQUEUE packet parsing before SSDP dispatch

- The experimental `ENABLE_NFQUEUE` callback read IPv4 byte 9 and fixed-offset UDP header fields before checking the returned payload size. It assumed an IPv4 header without options, ignored IP total length and UDP length, and passed `size - 28` to SSDP parsing without ensuring the packet contained those bytes. Short or malformed queue payloads could therefore cause out-of-bounds reads or invalid lengths.
- Added a byte-oriented IPv4/UDP parser which validates version, IHL, captured and IP total lengths, exact UDP/IP payload-length agreement, protocol, target multicast address/port and fragmentation state before exporting any offsets. IPv4 options are supported; fragmented datagrams, reserved flag bits, malformed and truncated packets are ignored. The callback copies source address/port only after successful validation and issues the NF_ACCEPT verdict for packets with a valid queue packet header.
- The NFQUEUE netlink receive path now uses `recvmsg()`, rejects `MSG_TRUNC`/`MSG_CTRUNC` before `nfq_handle_packet()`, and checks the library result instead of forwarding unchecked negative/truncated lengths.
- Added a standalone GNU89/Werror ASan/UBSan fixture for short-header sweeps, valid IPv4 options, boundaries, malformed totals/UDP lengths, wrong protocols/destinations/ports, fragmentation and invalid helper arguments. Local fixture passed; exact-head Actions remain pending.
- Exact-head parent `ae823124344f565377c7edab8fd9a72211a5ad01`: networkmap ARP lifecycle regression #46319861914 PASS; AI handoff #46319861888 PASS; Process inventory #46319861857 PASS; NVRAM transaction audit #46319861851 PASS (including raw ioctl/kernel-caller audit). XY-C1 #46319862080 had reached the Build XY-C1 step; TRX and artifact upload had not started at last inspection.
- MiniUPnP UDP framing regression #46319682115 PASS on older exact SHA ff64. Its NVRAM run #46319682149 was cancelled after a later push, but the successor NVRAM audit on `ae823124344f565377c7edab8fd9a72211a5ad01` completed PASS. Do not conflate the old canceled run with a test failure.
- This is optional `ENABLE_NFQUEUE` integration. The policy parser/production source contract host tests do not claim a full NFQUEUE-enabled MIPS/uClibc firmware build or hardware router interoperability. Preserve that validation boundary.

## Verification boundary

- Standalone policy regression: GNU89, `-Wall -Wextra -Werror`, ASan/UBSan — PASS locally.
- Exact-head NFQUEUE parser/source-contract Actions after THIS COMMIT: pending.
- XY-C1 run #46319862080 is only a parent-source build; it was still in Build XY-C1 when inspected. After this source update, require a new matching-source firmware Build/TRX/artifact run before making any L3 claim.
- Latest parent NVRAM audit #46319861851 PASS. Physical NFQUEUE/SSDP interoperability and router hardware L4 remain NOT VERIFIED. No full optional `ENABLE_NFQUEUE` target compile is claimed.

## Exact first action for the next GPT

1. Inspect exact-head `MiniUPnP NFQUEUE SSDP packet framing regression`; repair any compile, sanitizer or production source-contract failure.
2. Inspect the matching-source XY-C1 Build, Verify TRX and artifact-upload steps. The #46319862080 result on the parent SHA cannot verify this commit.
3. Continue the next independent P1 userland safety item; preserve the frozen backup and use one-tree/one-commit expected-SHA fast-forward.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Every session MUST compare live repository state with this checkpoint: source/test/build baseline, active task, relevant exact-head Actions, validation boundary, unresolved blockers and exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. Update the handoff when those facts materially change; if still accurate, state that explicitly and do not create a no-op commit. This is a required accuracy check, not a requirement to edit documentation every session.
