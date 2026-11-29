# Current continuation checkpoint — 2026-11-29

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; authorized development branch: `main`.
- Parent main SHA for this atomic NTP receive-boundary slice: `69c19bb204c4ec8094817bcd8b5f3ac7bf7f8ae8`. Re-fetch the live main ref before every subsequent write.
- Process inventory/lifecycle regression #46324959835 completed SUCCESS on exact SHA `69c19bb204c4ec8094817bcd8b5f3ac7bf7f8ae8` after the wireless restart checker was aligned with sticky aggregate return status.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. It remains a read-only archive; do not modify or delete it.

# Cross-session execution mandate

Continue one implementation stream across GPT conversations. Recover the live project once, then execute the active task and move to the next independent stability/security defect. The normal loop is source fix, focused regression, one atomic main commit, non-forced expected-SHA update, then exact-SHA Actions. PASS continues, FAIL is diagnosed and corrected, and PENDING permits independent work. Do not force-push, create working branches, open PRs, or wait idly.

Every multi-file slice must create all blobs, one complete Git tree, and one commit with the latest main SHA as parent, then update main through a non-forced expected-SHA ref update. This must remain one atomic main commit; never create per-file intermediate commits. Re-fetch main before every write. Before context exhaustion, finish a safe slice and record its actual SHA, tests, CI state, and next action.

## Verified implementation slices

- `ff64b194ad733fcdc33f3cf24fca068614fcac48`: MiniUPnP NAT-PMP/PCP/SSDP truncated UDP datagrams rejected before parser dispatch. Exact SHA UDP #46319682115 PASS.
- `781fd47760a0de67e261eaea59cd4fe65a4d62df`: optional NFQUEUE IPv4/UDP framing parser validates version/IHL/lengths/fragmentation/multicast/port before SSDP access; netlink truncation checked. Exact SHA NFQUEUE #46320510093 PASS; optional MIPS `ENABLE_NFQUEUE` runtime NOT VERIFIED.
- `cc0f0e6148e526a10b978b2819ea054b303a7b23`: 802.1x signal callbacks deferred out of async signal context; select descriptor bounds enforced. Checker correction `e4346a622d168025917fc246579e3e48c3dffc3c` validated #46321407336 SUCCESS.
- `1dac74697dea701007d0d284cfd128a1790dcd57`: vsftpd privilege-socket policy header made self-contained with a standalone include regression. Exact SHA vsftpd #46321572307 PASS and associated MiniUPnP UDP/NFQUEUE, 802.1x, select and Process checks PASS.
- `fbf1122aebef6f410387ad0cbc3c2350df812048`: lossless development-log rotation. Exact SHA AI handoff #46322437605 PASS.
- `cddcefce736bab8f39a7cabd62f7e775d9bc47f6`: manual DDNS hostname result-publication errors now propagate to PID 1 notification result; GNU89 source regression added.
- `126a33768b143be8558dedd3d941145f5a819227`: wireless restart continues AP/WDS/AP-client startup when reload-marker NVRAM publication fails after teardown, while retaining the marker error in the aggregate result.
- `69c19bb204c4ec8094817bcd8b5f3ac7bf7f8ae8`: Process inventory assertion updated to require sticky aggregate wireless restart status. Exact SHA Process inventory #46324959835 PASS.

## Active task

This atomic source slice fixes an NTP receive-boundary defect in BusyBox `ntpd.c`. Both peer/client reply receive (`recv()`) and server/client datagram receive (`recv_from_to()`) previously omitted input `MSG_TRUNC`. On datagram sockets, an oversized packet could be copied only up to the 68-byte `msg_t` buffer while the syscall returned 68, causing the existing exact 48/68-byte allowlist to accept a truncated oversized packet. Both receive paths now request `MSG_TRUNC`, so Linux returns the original datagram length and the existing exact-size guard rejects extra bytes. The regression demonstrates the old failure mode, corrected `recvmsg()` and `recv()` length behavior, and unchanged valid 48-/68-byte lengths.

## Verification boundary

- Local host regression: GNU89 + `-Wall -Wextra -Werror` + ASan/UBSan compile and runtime PASS for `ntpd_datagram_bounds.c`.
- THIS commit's exact-head NTP regression workflow, AI handoff documentation contract, and XY-C1 firmware Build/TRX/artifact are pending until Actions starts and completes.
- XY-C1 run #46321915967 completed SUCCESS on exact SHA `40606b6ad53e64a245df1ab7f53a189a6f189a31`: MIPS cross-build, Build XY-C1, TRX verification and artifact upload all PASS; artifact `XY-C1-firmware-40606b6ad53e64a245df1ab7f53a189a6f189a31` (ID `15335230135`). That result is not transferable to newer product-source changes; this NTP source change is explicitly registered in the XY-C1 production-input path filter and requires a matching-SHA build.
- AI handoff documentation #46322437605 PASS only on `fbf1122aebef6f410387ad0cbc3c2350df812048`; this handoff/log edit requires new exact-head validation.
- No physical router/device L4 validation is claimed.

## Exact first action for the next GPT

1. Inspect exact push-triggered Actions for THIS commit SHA. Require NTP datagram regression, AI handoff contract and XY-C1 MIPS Build/TRX/artifact to PASS. If any fail, inspect the first causal failure and repair without weakening the test or detector.
2. If XY-C1 remains pending, continue an independent userland stability/security defect rather than waiting. Preserve the firmware-input path gate for every changed production source.
3. Resume the next unclosed P1 task from the roadmap, including SmartDNS earlier open work (three-file DHCP rollback, strict lease validation, static-ARP reverse rollback, retryable stage/backup cleanup, atomic manual LAN resolver publication) only after selecting a concrete reproducible source failure. Do not repeat the completed NVRAM transaction audit, manual-DDNS result-publication fix, or wireless reload-marker recovery fix.
4. Keep L3 firmware evidence tied to the exact source SHA and do not claim router L4 without device validation.

## Mandatory handoff checkpoint

Mandatory end-of-session handoff checkpoint. The checkpoint is mandatory; a document edit is conditional.

Every session MUST inspect live repository state before ending: product source/test/build baseline, active task, relevant exact-head Actions, validation boundary, unresolved blockers, and exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit.
