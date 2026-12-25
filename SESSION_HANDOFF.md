# SESSION HANDOFF — 2026-12-24

## Latest checkpoint — Failed-start rollback coverage and current CI

This checkpoint supersedes older repository-state and first-task sections below. The repository startup protocol and frozen backup verification were completed in this session; do not repeat the full audit.

## Live refs

- `main`: `69da9e4ff6cc71981c888c8f1450dc4f82341f50` (test(services): align SSHD and HTTPD firewall rollback contracts).
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807` (read-only).
- Latest tested rollback/checker slice: `b98b0a0a335747232b1395c7f57c4a2b31cc757d`. The subsequent commits in this session contain only the VPN workflow filter cleanup and the PPTP rollback checker expectation correction, plus the roadmap size reduction already recorded below.

## Implementation completed in this session

- `28c2ccbcff695d5b4022d714c815ae7444bd5034`: bound failed-start rollback for IPTV/XUPnPD/UDPXY/IGMPproxy; re-scan during a bounded grace interval, stop late children, preserve primary errno, and keep UNKNOWN fail-closed. Added four sanitizer-backed policy regression cases.
- `0e546dbebffc626eb1d181e507f92888b27a2916`: extended the same rollback guarantee to PPPoE relay.
- `5a4e35710c9bcbe63b452c794c9776cbb45da9e5`: permit an explicit radio OFF request to persist safely when the prior NVRAM flag cannot be read; ON/toggle remain fail-closed.
- `33e3fb8c14c42d3cc71a0de91651f677eaee7756`: optional detached daemon startup rollback grace.
- `1fe567584bffbd4c15259471269c399cee4170b9`: USB printer detached daemon rollback grace.
- `c6f72b7aa2871012dacc73e78c34e30c374c390e`: watchdog detached daemon rollback grace.
- `9892c801ca18f3f2d3a0dc6554cf879c3eef65b9`: GPIO button failed-start cleanup, including the late-child window.
- `a8238d6fd54ad1e7c51771a86f741ec7cff81b2f`: SSHD failed-start cleanup.
- `ee8d7ccdf52eb5fdd2a2785a482771762d647216`: detect_link and detect_internet rollback grace.
- `bd9f36a2105be0409c6ed9989fcff34d61c823e9`: DHCPv6 client and PPTP server rollback grace.
- `43e68be2b3d4f987727eec5b5886a7d6822b8cb9`: remove the duplicate service-wait header path filter from the VPN workflow, retaining one entry in each trigger.
- `b98b0a0a335747232b1395c7f57c4a2b31cc757d`: correct PPTP rollback checker ordering for the shared grace helper (the new helper receives stop/scan/wait callbacks once, not the obsolete duplicated stop/scan sequence).
- `24e983be2247904d3c71cde519c429f345f88353`: trimmed the oversized P1 roadmap queue so the handoff validator can pass the hard 131072-byte roadmap guard. This is a docs-only size correction.

## Verification notes and boundaries

- The generic detached-daemon grace policy has four deterministic C regressions: delayed child, stable absence, child resisting a retry, and UNKNOWN/interrupted waits. The exact feature branch compiled/runs under GNU89, Werror, ASan and UBSan.
- Exact SHA `ee8d7ccdf52eb5fdd2a2785a482771762d647216`: detect_link and detect_internet signal-stability workflows passed (14/14 and 9/9 steps respectively).
- Exact SHA `bd9f36a2105be0409c6ed9989fcff34d61c823e9`: VPN workflow initially exposed a stale checker assertion and the AI handoff workflow exposed the roadmap byte-limit issue. The VPN workflow duplicate path was removed in `43e68be2...`; stale PPTP callback-order assertion was corrected in `b98b0a0a...`; roadmap was trimmed in `24e983...`. Check the exact descendant runs below before describing those workflows as PASS.
- No physical-router L4 test is claimed. Do not claim firmware L3 for the latest production SHA unless its exact XY-C1 build, TRX verification and artifact-upload steps all pass.

## Latest exact-head failure and repair

- Main descendant `9f432d2de53e955248754d5ae407ad8bc5d9226a` updates only this handoff and `dev_log.md`; its parent source-checker commit is `69da9e4ff6cc71981c888c8f1450dc4f82341f50`.
- On `69da9e4...`, Firewall Startup Stability `51736890827`, USB modem WDM/NDIS `51736890862`, and AI handoff `51736890815` completed SUCCESS. Process lifecycle `51736890906` failed at the new SSHD checker ordering assertion after the shared detached-daemon rollback C test and SSHD policy binary passed. The checker incorrectly ordered the firewall errno restore before the primary start-status return; the actual source returns the startup error first, then UNKNOWN, then firewall error. The follow-up checker now models that exact order.
- XY-C1 `51736890921` was IN_PROGRESS at last poll. Do not claim L3 until its Build, TRX verification and artifact upload all complete on the same production SHA. Exact-head Actions for the follow-up commit are pending.
- The WDS/APCLI/DBDC review is complete with no additional reproducible defect; the next independent queue item remains a distinct caller-backed process/service lifecycle or network/router-state defect.

## Exact current-head Actions

- Process inventory and lifecycle fail-closed regression (#51736890906): in_progress
- XY-C1 Firmware Validation (#51736890921): in_progress
- MiniUPnP NFQUEUE SSDP packet framing regression (#51736890848): completed / success
- Firewall Startup Stability Regression (#51736890827): completed / success
- WAN DHCP callback state stability regression (#51736890884): completed / success
- USB modem WDM/NDIS physical identity stability (#51736890862): completed / success
- MiniUPnP options parser whitespace and pointer safety (#51736890896): completed / success
- MiniUPnP network and lease text input safety (#51736890821): completed / success
- MiniUPnP UDP datagram receive framing regression (#51736890838): completed / success
- MiniUPnP select descriptor bounds regression (#51736890930): completed / success
- AI handoff documentation contract (#51736890815): completed / success
- MiniUPnP SSDP M-SEARCH header bounds regression (#51736890912): completed / success
- HTTPD Authentication and Security Regression (#51736890947): completed / success
- WAN route operation status regression (#51736890894): completed / success
- 802.1x event-loop, descriptor and RADIUS safety (#51736890934): completed / success

## Exact checker-fix SHA Actions

- VPN server lifecycle stability regression (#51736717656): completed / success
- HTTPD Authentication and Security Regression (#51736717637): completed / success

## Exact first action for the next GPT

1. Poll the exact live `main` SHA `69da9e4ff6cc71981c888c8f1450dc4f82341f50` above. Prioritize the Process-lifecycle, VPN-server, AI-handoff/roadmap-size, and XY-C1 firmware workflows. Inspect failed-step logs rather than rerunning whole workflows blindly.
2. If the VPN checker still fails, inspect the new log against `scripts/check_vpn_server_lifecycle.py`; the duplicate path and duplicated callback-order expectations have already been corrected in commits `43e68be2...` and `b98b0a0a...`.
3. Resolve any remaining exact-head failures, then continue with a separate caller-backed P1 defect. Do not reopen the completed rollback callsites without new evidence.
4. At the next session boundary, update the live checkpoint and append the development log. Keep backup frozen and all main updates non-forced with expected SHA.

## Latest checkpoint — Optional-daemon checker follow-up and exact-head validation

- The prior session committed `c16a2c26d7d55efe535492536968b0a3cc75fcda`, updating `scripts/check_optional_app_start_status.py` to validate the shared three-interval `detached_daemon_start_rollback_with_grace_ops()` path and its stop/scan/wait adapters. That change was based on `f06401ca657d79f3324c4a002b0671129c73ade9`.
- Main has since advanced beyond `c16a2c26...` to the parent of this handoff checkpoint, `a9dfddd1614a70ae2ff2fd20256970735f3e1364`. The intervening commit(s) were not treated as validated merely because main moved; check the current main SHA's exact push Actions before making L2/L3 claims.
- Exact c16 Actions were not conclusively inspected in the previous handoff. In particular, re-query the Process inventory/lifecycle run for c16 and determine whether any additional checker assertion failed after the optional-daemon helper contract was updated. Do not rely on a guessed run id.
- The old XY-C1 run `51736890921` belongs to an ancestor SHA; retrieve its final conclusion only for historical accounting. It is not evidence for the current main head.
- The immediate next action is to fetch the live main SHA and enumerate its push Actions. Inspect Process lifecycle first, then AI handoff, Firewall/USB modem, SSHD, HTTPD, VPN, GPIO, NVRAM and XY-C1. Read the first causal job log for every failure. Pending runs do not block independent source work.
- No local MIPS build, TRX validation, artifact upload or physical-router test was performed in the previous slice. Treat L2/L3/L4 as unverified until same-SHA evidence exists.

## Mandatory handoff checkpoint

Every session MUST inspect live `main`, the frozen backup ref, the relevant exact-SHA Actions and this checkpoint's accuracy before ending. Do not create a no-op commit when the facts and first action remain accurate.

---

# SESSION HANDOFF — 2026-12-25

## Cross-session execution mandate

Continue development across sessions. Recover once, then fix clear source/test defects. Use one complete Git tree and one atomic main commit per logical slice. Advance main only via non-forced expected-SHA update. Pending Actions do not block independent work. Before context exhaustion, commit a safe slice and leave the next action accurate.

## Current repository state

- Checker synchronization slice is based on main parent `b98b0a0a335747232b1395c7f57c4a2b31cc757d`; fetch current main after publication.
- Frozen `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only. Only `main` is authorized for writes.
- Main includes bounded three-interval detached-child rollback for SSHD launcher/readiness, firewall and restart final-postcondition failures; HTTPD launcher/readiness/timeout/state-publication/firewall failures; GPIO button and selected optional daemons; detect_link/detect_internet. Recent rotator work also touches DHCPv6 IA publication and VPN server lifecycle.

## Active task

Repair source-check contracts made stale by the new rollback call graph:
- `scripts/check_modem_wan_start_status.py` searches for the post-recovery HTTPD errno restoration, not the pre-recovery errno capture.
- `scripts/check_sshd_firewall_status.py` validates SSH restart final-postcondition and firewall failures both use the shared grace helper; it checks the returned final state/error and all adapter bodies, and updates ordinary startup callsite signatures.
- PPTP VPN source-check contract was already corrected by concurrent main commit `b98b0a0a335747232b1395c7f57c4a2b31cc757d`; its exact VPN workflow run `51736717656` passed.

No product C source changed in this checker-only commit.

## Verification boundary

## Latest exact-head CI diagnosis

- Main source/checker parent: `f06401ca657d79f3324c4a002b0671129c73ade9`. Process inventory run `51737230429` / job `159939599048` failed only at `scripts/check_optional_app_start_status.py:495`, after every preceding C regression passed. The stale checker expected `detached_daemon_start_rollback_with_ops()`; production uses `detached_daemon_start_rollback_with_grace_ops()` with dedicated stop/scan/wait adapters and three bounded intervals. This follow-up updates the checker to validate the actual contract.
- On the same `f06401c...` exact SHA, HTTPD Authentication/Security `51737230442`, AI handoff `51737230417`, and the other listed security/network policy runs completed SUCCESS. Recheck XY-C1 `51736890921` final conclusion; do not infer firmware L3 from the Process host workflow.
- Exact-head Actions for the checker repair are pending; no local compile or target MIPS build was run in this session.


- Ancestor `f16159dad2f4c65bdb4da3dd326ae930843175e2`: Firewall Startup Stability `51736282422` / job `159936569396` and USB modem WDM/NDIS `51736282470` / job `159936569888` failed at the same stale errno-order assertion after C policy checks.
- The same ancestor Process lifecycle `51736282481` / job `159936570141` passed the generic detached-daemon policy C regression but failed at stale SSHD one-shot final-stop assertions in `check_sshd_firewall_status.py:47`.
- VPN checker repair on `b98b0a0a335747232b1395c7f57c4a2b31cc757d` is verified by VPN server lifecycle run `51736717656` SUCCESS.
- The prior XY-C1 exact run `51736282403` must be rechecked on current-head fan-out; do not infer firmware-build PASS from a partial policy log.
- Current exact-head Actions for this repair have not yet been inspected. Prioritize Firewall Startup Stability, USB modem WDM/NDIS, Process lifecycle and AI handoff; also inspect VPN, SSHD, HTTPD, GPIO, NVRAM and XY-C1 fan-out.
- No local host compile or target MIPS build/TRX/artifact upload was performed here. L2 requires exact-head host PASS; L3 requires same-SHA firmware build, TRX verification and artifact upload. Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live main and inspect Actions for the exact SHA. Confirm the corrected HTTPD errno-order and SSHD final-postcondition contracts pass; inspect first causal logs for any new failure.
2. Recheck XY-C1 and NVRAM results; continue independent P1 networking/router-state work while queued workflows progress.
3. Keep one complete tree/commit per logical change and update main with a non-forced expected-SHA lease.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before ending, inspect live main, exact-head Actions and the frozen backup. Leave this file unchanged when its first action and resumable facts remain accurate; do not create no-op documentation commits.
