# Session Handoff

## 2026-11-28 — Fail closed on invalid Networkmap LAN initialization

- Repository: `Arlene206/padavan-4.4-2`; continue on `main` only. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify it.
- Parent source SHA: `ef1dbda593f386e386503b751485b52049e689ed`. The QMI WDM guard commit `ef1dbda593f386e386503b751485b52049e689ed` passed USB modem identity #46202474644, Process lifecycle #46202474662, Process inventory #46202474597, NVRAM audit #46202474602, HTTPD security #46202474619, USB storage hotplug #46202474645 and AI handoff #46202474687.
- XY-C1 run #46202474660 for `ef1dbda593f386e386503b751485b52049e689ed` was still compiling XY-C1 at last poll; TRX/artifact steps had not started. Do not claim L3 for that SHA yet. The older run #46201627592 on `74fa07c1c98a633660a453e15d4a6b40ee233606` is now fully SUCCESS: Build XY-C1, TRX verification and artifact upload all passed; artifact #15285754424, 12,853,892 bytes. This L3 applies only to that older SHA.
- Networkmap defect: `nmap_init()` jumped to a label that only configured `SO_RCVTIMEO` after `ether_atoe()` / `inet_aton()` failed; a successful timeout setup masked missing/invalid LAN MAC, address or netmask. The initial main() check therefore succeeded with zero or stale identity. The bounded fix validates all required inputs and returns EINVAL before continuing. Refresh now checks initialization before resetting the published client table and performs the large-subnet ARP cache fetch only after a successful reset.
- A GNU89 policy regression and exact source-order contracts cover invalid MAC/IP/netmask states and the refresh-before-reset gate. Exact-SHA Networkmap Actions are pending for the new commit. No physical router/L4 claim is made.

## Current repository state

- OpenVPN certificate generation defaults to RSA-2048 and DH-2048, requires SHA-256, rejects reused RSA keys whose strength cannot be verified or is below 2048 bits, and atomically upgrades weak legacy DH material. OpenVPN private-key permissions #46202106161 and VPN server lifecycle #46202106110 passed on `931cc3032b8637f0fa33077f47f13acc8f81234e`.
- QMI WDS stop uses the persisted WDS CID. WDM hotplug now checks the hardened PDH marker and only clears the CID if the PDH read returns ENOENT; active, pending/malformed and unreadable state preserves the exact stop authority. USB modem workflow #46202474644 passed on `ef1dbda593f386e386503b751485b52049e689ed`.
- The QMI owner markers remain global rather than explicitly bound to USB port/devnum. Stale-PDH reconciliation after replacement by another modem remains an open task.
- Process inventory/lifecycle, NVRAM, HTTPD security, USB storage hotplug and AI documentation checks passed on `ef1dbda593f386e386503b751485b52049e689ed`. XY-C1 Build/TRX/artifact for `ef1dbda593f386e386503b751485b52049e689ed` remained in progress at last poll.

## Active task

- First inspect the exact-SHA Networkmap signal workflow for this commit. If it fails, use the failed step log and repair the actual cause; do not weaken the config parse gate or existing peer/snapshot protections.
- Check XY-C1 #46202474660 on `ef1dbda593f386e386503b751485b52049e689ed`; if it reaches Build + TRX + artifact PASS, record L3 for that SHA only. Current Networkmap source changes need their own subsequent firmware run before any L3 claim.
- After Networkmap passes, resume the QMI physical-owner identity follow-up (`portid` + `devnum`) so an old PDH/CID pair can be reconciled safely after device replacement.

## Verification boundary

- Networkmap change: GNU89 ARP policy tests and checker assertions committed; exact-SHA GitHub result pending. Host compile/runtime details must come from the exact action.
- QMI source/host workflow: PASS on `ef1dbda593f386e386503b751485b52049e689ed`; physical multi-modem/hub and live QMI session remain untested.
- Exact-SHA XY-C1 L3: `74fa07c1c98a633660a453e15d4a6b40ee233606` only; run #46201627592 Build, TRX and artifact PASS. Current source descendants are not covered by this result.
- L4: no physical router, MIPS/uClibc runtime, LAN spoofing, live WAN or hardware modem/storage behavior is claimed.

## Exact first action for the next GPT

1. Fetch live `main`, then inspect the exact-head Networkmap workflow run triggered by the latest commit; review every failed step log if present.
2. Poll XY-C1 run #46202474660 for parent SHA `ef1dbda593f386e386503b751485b52049e689ed`; require Build, TRX verification and artifact upload all PASS before recording its L3.
3. Continue with QMI owner identity persistence (`portid` and `devnum`) only after Networkmap exact-SHA checks pass; preserve the global CID and PDH on all uncertain states.
4. Keep the frozen backup branch unchanged and use one complete tree/commit with expected-SHA non-force updates.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state and compare it with this handoff. Verify source baseline, active task, exact-head Actions, validation boundary, blockers and exact first action. If those facts are already accurate, do not make a documentation-only commit.

## Cross-session execution mandate

The execution rule is one atomic main commit per logical task: create all changed blobs, one complete Git tree and one commit, then update main with force:false and the expected parent SHA. Never publish partial per-file commits. Preserve the frozen backup and executable file modes.

Before context exhaustion, finish a safe bounded source slice, publish the atomic commit, inspect Actions for that exact SHA and leave the next GPT an accurate first action. PASS continues; FAIL requires causal diagnosis and repair; PENDING permits independent work without waiting. Never fabricate tests, commits, Actions results, firmware artifacts, target builds or physical-device checks.
