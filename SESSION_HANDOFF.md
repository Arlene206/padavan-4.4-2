# Current continuation checkpoint — 2026-11-30

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; authorized branch: `main`.
- Parent main SHA for this MiniUPnP UDP receive fix: `faddc31b4614145db9cc12a55b3e8621078d2d4d`; this source/test/workflow/handoff update is THIS COMMIT.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Preserve; do not modify.
- One-time startup/protocol recovery is complete. Continue directly from live main.

# Cross-session execution mandate

Continue one implementation stream across GPT conversations. Prefer source fixes and focused regression tests over planning. Use one complete Git tree and one atomic main commit per logical task; update main with `force:false` and `expected_sha`. Never force-push, create working branches or open PRs. Check each landed SHA's Actions. PASS continues, FAIL is diagnosed and repaired, PENDING permits independent work. Before context exhaustion, leave a precise first action and verification boundary.

## Active task

### Reject truncated MiniUPnP UDP requests before protocol parsing

- `ReceiveNATPMPOrPCPPacket()` accepted a positive-length `recvmsg()` result even when `MSG_TRUNC` or `MSG_CTRUNC` was set; it only logged a warning before parsing control data and returning the clipped payload to NAT-PMP/PCP. The non-`IPV6_PKTINFO` build used `recvfrom()`, which exposed no truncation flag. `ProcessSSDPRequest()` had the same fixed-buffer `recvfrom()` problem with its 1,500-byte M-SEARCH buffer.
- Both receive paths now use `recvmsg()` and a shared complete-datagram policy. Over-capacity, `MSG_TRUNC`, and `MSG_CTRUNC` payloads are dropped before dispatch/parser calls. The IPv6 NAT-PMP/PCP path also validates the `IPV6_PKTINFO` control-header length before reading the structure.
- Added a GNU89/Werror ASan/UBSan regression covering exact-capacity delivery, an actual oversized AF_UNIX datagram with `MSG_TRUNC`, an actual SCM_RIGHTS control-truncation case with `MSG_CTRUNC`, negative syscall results, and synthetic length/flag boundaries. The fixture passed locally. A dedicated push/PR workflow and source/caller/path-filter contract are part of THIS COMMIT.
- Parent exact-head `faddc31`: vsftpd #46319038151 PASS; MiniUPnP select-boundary #46319038152 PASS (that is the pre-existing select test, not this new UDP regression); AI handoff #46319038179 PASS; Process inventory #46319038213 PASS. NVRAM transaction audit #46319038156 remained IN_PROGRESS in the raw-ioctl/kernel-caller audit step.
- Prior XY-C1 run #46318017092 is SUCCESS but is pinned to older source SHA `1d15c3c97845f1d228d21760a14a6dfd6bd80cd9`; it is not validation of the current MiniUPnP change. Do not claim L3 for this slice until a matching-source Build, TRX verification and artifact upload pass.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not touch.

## Verification boundary

- Local focused UDP receive fixture: GNU89, `-Wall -Wextra -Werror`, ASan/UBSan — PASS.
- Exact-head MiniUPnP UDP receive and source-contract Actions after THIS COMMIT: pending.
- XY-C1 matching-source Build/TRX/artifact: not yet verified for THIS source change. The older successful run above does not apply.
- Router SSDP/NAT-PMP/PCP interoperability and physical hardware L4 remain NOT VERIFIED. Full MIPS/uClibc source build is not claimed from the host fixture.

## Exact first action for the next GPT

1. Inspect the exact-head `MiniUPnP UDP datagram receive framing regression` workflow and fix any compile, sanitizer, or source-contract failure.
2. Inspect the matching-source XY-C1 run's Build, Verify TRX output, and artifact-upload steps; do not reuse the older #46318017092 result.
3. Check whether NVRAM audit #46319038156 has closed, triage a FAILED result, then continue the next independent P1 stability item. Preserve the frozen backup and use expected-SHA fast-forward commits.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Every session MUST compare live repository state with this checkpoint before ending: source/test/build baseline, active task, relevant exact-head Actions, validation boundary, unresolved blockers and exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. Update the handoff when those facts materially change; if still accurate, state that explicitly and do not create a no-op commit. This is a required accuracy check, not a requirement to edit documentation every session.
