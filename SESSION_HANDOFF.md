# Current continuation checkpoint — 2026-11-29

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; authorized branch: `main`.
- Parent main SHA for this WSD datagram receive hardening slice: `445d7233446951bf5d6b95cbda05b37f5b6bf2fa`; resulting commit is THIS COMMIT.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Preserve unchanged.
- One-time startup/protocol recovery is complete. Continue from live main; do not repeat completed source audits.

## Current source task: reject truncated WSD discovery datagrams

- `trunk/user/wsdd2/src/wsd.c:wsd_recv()` previously read UDP WSD discovery messages using `recvfrom()` into a 9,999-byte payload buffer without inspecting truncation flags. Oversized datagrams could be silently clipped and their prefix passed to XML/action parsing.
- Only the datagram path changes to `recvmsg()`; TCP/HTTP receive behavior remains unchanged. The code checks `MSG_TRUNC` (plus reported length above capacity) before NUL termination/parser dispatch. Oversized peer packets are dropped with `EMSGSIZE` without restarting the WSD listener.
- Added policy `wsd_datagram_receive_policy.h` and regression `tests/wsd_datagram_receive_policy_test.c`: exact-capacity acceptance, over-capacity rejection, truncation-flag rejection, preservation of receive errors, and an actual oversized AF_UNIX datagram observed through `recvmsg()`.
- Local GNU99 `-Wall -Wextra -Werror` ASan/UBSan compile and execution PASS. Exact-head WSD regression and XY-C1 firmware validation are pending for THIS COMMIT; no firmware Build/TRX or hardware result is claimed.

## Previous source slice: front LED publication ordering

- Main SHA `59002f4de4d8a409fe5e4120ba38a1201c49d656` added a fail-closed gate to `show_hide_front_leds()`: NVRAM publication failure skips stale `detect_link` SIGHUP and returns the write error.
- Exact-head detect_link signal lifecycle #46314259911 PASS, networkmap signal lifecycle #46314259894 PASS and process lifecycle inventory #46314259623 PASS on that SHA. AI handoff #46314259958 and XY-C1 #46314259826 were in progress at last poll; no firmware L3/L4 claim for this source.
- Frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.

## Previous completed source slices — preserve, do not re-audit

- Networkmap PID publication gate: `0bc55045d2aee93f309b24ff1881bd3a2091775c`; networkmap signal lifecycle #46313510372 PASS; AI handoff #46313510343 PASS; MiniUPnP #46313510336 PASS; Process inventory #46313510350 PASS; NVRAM transaction audit #46313510382 PASS.
- SmartDNS coredump argv correction source `f5a1a24c91ce636e93a547880c2c13abe054d375`; exact argv test passed in DNSMasq #46312438186. Checker changes `b6a16fc66dd4c10ffc9ff1d7afc7e767500bbd9e`, `80249bd189bcc1889575eaa54f4a2f03bb79b73b`, `8714bceb9dcb90f15a12abfcf801220ff7e2fd34`; DNSMasq #46313145368 and MiniUPnP #46313145383 PASS on 8714; AI handoff #46313353323 and MiniUPnP #46313353333 PASS on 5490.
- XY-C1 run #46312438205 on source SHA `f5a1a24c91ce636e93a547880c2c13abe054d375` completed Build, TRX verification and artifact upload. L3 applies only to that older source SHA.
- TRGMII explicit retry ceiling: `5831010b551db91095dcfeace685385eaba08a26`; RAETH regression #46310931104 PASS. RXC values already advanced by fixed steps (4 MT7623, 8 MT7530); this is defense-in-depth, not a fix for a demonstrated infinite loop.
- U2EC FIFO notification: production `b8b4447eae27cc04c82f1cff434b690a7103fb0c`; checker correction `c450b1ce03a42568af1bd54e84163a2d4148892a`; exact U2EC #46309875512 PASS.
- iNIC startup sequencing: `27cf3ea6341f0891577da31a3cbaf06b63614fb7`; wireless #46305591133 and iNIC signal lifecycle #46305591314 PASS on `4a2eed7e8b4a08ea4b1ce9aa4d60a479a22e1a6c`.
- RC timezone cache refresh: `4a2eed7e8b4a08ea4b1ce9aa4d60a479a22e1a6c`; timezone regression #46305723861 PASS. U2EC FIFO path validation #46307907678 PASS; U2EC PID-file and p910nd lock/PID validations are complete.

## Exact first action for the next GPT

1. Fetch live `main`; inspect WSD XML/reflection regression and XY-C1 Actions by exact `head_sha`.
2. If WSD regression fails, inspect the failing job log and fix the narrowest source or contract mismatch; if pending, continue an independent stability/security source task.
3. Inspect XY-C1 Build, TRX verification and artifact upload for the exact source SHA. Do not claim L3 unless all three pass on one SHA.
4. Continue across another distinct kernel/userland defect; do not re-audit front LED, networkmap, SmartDNS, iNIC, timezone, U2EC FIFO, p910nd or TRGMII.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Every session MUST compare live Git state with this checkpoint, including source/test baseline, relevant exact-head Actions, validation boundary, blockers and the precise first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. Update this file only when facts materially change; otherwise explicitly conclude that the checkpoint remains accurate and do not create a no-op commit. This is a required end-of-session accuracy check, not a requirement to create a documentation commit every session. The product-source baseline may predate live main when subsequent commits change only tests/docs.

