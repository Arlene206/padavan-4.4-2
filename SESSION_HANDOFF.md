# SESSION HANDOFF — 2026-12-25 (latest checkpoint)

## Cross-session execution mandate

Continue the same repository engineering task. Recover protocol and live refs once per conversation, then implement concrete defects. Use full Git blobs, one complete tree and one atomic commit per logical task; advance only `main` with a non-forced expected-SHA update. Pending Actions do not block independent work. No branches/PRs; preserve the frozen backup.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; authorized write branch: `main`.
- Main before this slice: `cc8d65eb15e5b772b1b1a717e8d3324836b8081e` (tree `274ed5854d1d243b2d82e14fc9e2819ff02388cd`). Fetch live main before any next write.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only; legacy PR #1 closed.
- Recent fail-closed protected-listener boot gates cover HTTPD/telnetd/SSHD, DNS Forwarder, AdGuardHome, Shadowsocks, ttyd, AliyunDrive WebDAV, vlmcsd and iperf3.
- Other current-main work includes PPPoE-MWAN route reconciliation, DDNS hostname validation, MTK switch port guards, WireGuard firewall/WAN prerequisite gating, and the VPNC/daemon lifecycle checker repairs.

## Active production fix

VPN DNS teardown had an error-reporting gap:
- `restore_dns_from_vpnc()` cleared `vpnc_dns_t` before rebuilding resolver state, then ignored the status from `refresh_resolvconf_nonfatal()`.
- The resolver updater intentionally keeps WAN online and retains the previous resolver file when publication fails. That previous file can still contain the just-removed VPN DNS server. Because the wrapper returned `void`, VPN stop/ip-down falsely reported successful cleanup.
- `refresh_resolvconf_nonfatal()` and its no-notify sibling now return the underlying `update_resolvconf()` status without changing their nonfatal WAN semantics. Existing statement-style callers may continue to ignore the result.
- `restore_dns_from_vpnc()` accumulates the refresh status with the DNS snapshot-clear and domain-snapshot statuses while still attempting independent domain cleanup.
- `scripts/check_vpn_server_lifecycle.py` now checks the wrapper return contract and VPN teardown propagation order.

## Verification boundary on base SHA cc8d65eb15e5b772b1b1a717e8d3324836b8081e

- PASS: Process lifecycle integration `51752576943` and AI handoff docs `51752577032`.
- Additional targeted exact-head passes observed on this SHA: 802.1x `51752576948`, LLTD `51752576883`, MiniUPnP M-SEARCH `51752577004`, MiniUPnP select-fd `51752576867`, service-lifecycle ESRCH `51752576924`, MiniUPnP text input `51752576938`, config whitespace `51752577040`, NFQUEUE `51752576976`, HTTPD security `51752576995`, and UDP framing `51752577076`.
- This resolver/VPN fix is not yet validated; exact-head VPN lifecycle and WAN-route Actions are the next verification boundary.
- Older XY-C1 workflow `51751813779` belonged to SHA `dfe2733`, not this base. It did not establish same-source Build+TRX+artifact L3. No local MIPS/uClibc build, current-SHA TRX/artifact verification, or physical router L4 was performed.

## Exact first action for the next GPT

1. Fetch live main and enumerate push-triggered Actions for the exact new SHA. Confirm VPN server lifecycle and WAN route regressions pass; inspect first causal logs for any failure and repair on main.
2. Check that the changed `rc.h`, `net_wan.c`, `vpn_client.c`, and source checker all trigger the intended VPN workflow. Confirm no other caller expects a void function type (statement-style callers may ignore the int result).
3. Continue the next concrete P1 service/network defect in `REFACTOR_ROADMAP.md`; avoid repeating passed checker loops absent new evidence and keep independent work moving while Actions queue.

## Mandatory handoff checkpoint

Before ending, verify live main, active task, exact-head CI and next action. Update only when facts materially change; never modify the frozen backup.

---


# Previous checkpoint records (historical)

## Archived checkpoint — 2026-12-24

## Cross-session execution mandate

Continue development across GPT conversations. Recover the repository protocol once per session, then implement concrete defects rather than repeating completed audits. One logical slice uses complete Git blobs, one tree, and one atomic commit. Advance `main` only with a non-forced expected-SHA update. Pending Actions do not block independent work. Before context exhaustion, leave a tested safe slice and accurate next action. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; default branch: `main`.
- Main at the time this checkpoint was prepared: `4e80db3ef14004f563490a5b3abf68cf40d349be`. This handoff/rolling-log maintenance commit advances main without changing firmware source; the next session must re-read the live ref rather than assume this parent is still HEAD.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807` (read-only, unchanged).
- Startup protocol and main/backup state were recovered once in this development session. Do not repeat the completed full audit or revisit already closed lifecycle reviews without new evidence.
- Production changes in this session:
  - `e8c27868201ac81fc0abf73e5e37ef71b2246acb`: MTK switch CLI port IDs are whitelisted before status/speed/MIB ioctls; ASan/UBSan policy cases cover valid IDs, invalid/UINT_MAX, NULL and empty allow-lists.
  - `0877c661708505e166e07ac74c64e5ba313a4cb2` and `7a52d3632bbc72b453bbdfd5f7ab2452f39fe3dd`: reject unsafe ASUS DDNS hostname candidates and guard the final OpenVPN `remote` endpoint before config export; fixed C test escape literals in the descendant.
  - `a611d27a08b990b04ce5d01260959e610364f8c7`: corrected VPN server lifecycle source contract to validate checked IPv4 fallback only after a clean IPv6 miss.
  - `fd57bd9dfb555a63dde7c84d4a5f2f535ec868da` and `056ceca1d23dbe8a49107a3eea2b5402137a37e1`: accept maximum-length DNS names with a terminal root dot; corrected the OpenVPN checker source binding.
  - `8b045d4b7c7d384cad2fddd34a64b784605661b4` and `e599bbaa71d38193dd82387d204f9abe0d39d9d2`: extend MTK port validation to the four public per-port APIs, then repair the source integration assertion to allow its intentional early NULL-output rejection.
  - `6e3ee55b809210279966fb62c08f82a84602e43d`: enforce DNS presentation limits of 253 octets without a root dot and 254 only with the terminal root dot.
  - `636f86e7168bce56098b9969841b45799f7f73ac`: correct the unrooted 254-octet regression fixture by adding the missing label separator.
  - `4e80db3ef14004f563490a5b3abf68cf40d349be`: compare the ASUS managed DNS suffix case-insensitively using bounded ASCII folding; added uppercase/mixed-case regressions.
- Earlier intermediate failures were fixed in their descendants: DDNS newline/NUL fixture escaping (`0877...` → `7a52...`); stale VPN server checked-WAN source contract (`0877...` → `a611...`); root-dot source-checker binding (`fd57...` → `056...`); MTK per-port checker ordering (`8b045...` → `e599...`); and an incorrect 254-octet fixture arithmetic assertion (`6e3...` → `636f...`). Do not label those intermediate SHAs as passing.

## Active task

- The latest source task is DDNS/OpenVPN hostname validation and MTK switch per-port validation. The latest production-source SHA is `4e80db3ef14004f563490a5b3abf68cf40d349be`; the new rolling-log/handoff commit contains documentation only.
- Focus future work on an independent, caller-backed defect. The prior session's repeated audit closed PID 1/SIGCHLD, process PID-file identity, service-start rollback, WAN route/callback, DHCPv6 generation, LAN bridge readiness, wireless WDS/APCLI/DBDC, and prior OpenVPN/MTK paths. Do not restart those audits without new evidence. The prior roadmap queue suggested a distinct PPP multi-WAN/L2TP runtime integration or another non-overlapping service/network state path.

## Verification boundary

- Exact main SHA `4e80db3ef14004f563490a5b3abf68cf40d349be`: OpenVPN client credential staging #51745319881 PASS; Process lifecycle inventory #51745319958 PASS; HTTPD authentication/security #51745320030 PASS; AP/router checked-consumer #51745320179 PASS; MiniUPnP regressions #51745319878, #51745319934, #51745320072, #51745320079, #51745319890, #51745319900 PASS; 802.1x #51745319924 PASS.
- Exact main SHA `4e80db3...`: XY-C1 firmware validation #51745319896 was IN_PROGRESS with `Build XY-C1` active; TRX verification and artifact upload had not yet run. NVRAM transaction boundary audit #51745320090 was IN_PROGRESS. AI handoff docs #51745320056 FAILED only because `dev_log.md` had reached 120 dated records and required rolling-window rotation; this checkpoint archives the oldest 100 complete records and retains the newest 20. Recheck the follow-up docs run; do not describe the old AI workflow as PASS.
- Exact SHA `636f86e...`: OpenVPN #51745099075 PASS; AI handoff docs #51745099142 PASS; process inventory #51745099393 PASS; HTTPD #51745099087 PASS; AP/router #51745099257 PASS; 802.1x #51745099186 PASS; MiniUPnP exact-head runs PASS. XY-C1 #51745099114 completed success with Build/TRX/artifact all SKIPPED because that SHA only changed regression fixture/log material; it is not L3 evidence. NVRAM audit #51745099211 was cancelled.
- Exact SHA `6e3ee55...`: the first OpenVPN run #51744960697 failed because the new unrooted hostname test omitted one label separator and created 251 rather than 254 octets; the fixture was corrected in `636f86e...`. XY-C1 #51744960725 was in progress at the last poll, superseded by the newer production-source SHA's run above.
- Exact switch CLI workflow #51744568386 PASS on `e599bbaa...`, including MTK pre-ioctl source integration and sanitizer-backed switch policy tests. The earlier #51744521405 failure on `8b045...` was only an overly strict source-check assertion; corrected in `e599...`.
- VPN server lifecycle #51744132798 PASS on `a611d27...`. OpenVPN client #51744667614 PASS on `056ceca...`. The initial DDNS/OpenVPN C policy, source contract and stale VPN fallback checks have passing descendant runs noted above.
- Firmware L3 is NOT YET VERIFIED for latest production SHA `4e80db3...`: only claim it after that exact source SHA's XY-C1 Build, TRX verification, and artifact upload all succeed. The older XY-C1 success on `7a52...` predates later production changes. Physical-router L4 was not performed and remains unverified.

## Exact first action for the next GPT

1. Read the live `main` ref and run list once. Poll exact source-parent XY-C1 #51745319896 (Build/TRX/artifact) and NVRAM #51745320090; inspect failure logs if either fails. Verify the new AI handoff docs run triggered by this checkpoint commit and confirm the archive index/blob-SHA checks pass.
2. If the exact `4e80db3...` XY-C1 Build, TRX and artifact upload all PASS, record L3 only for that production SHA; otherwise diagnose the first failed step and continue independent tasks while PENDING.
3. Continue with a concrete PPP multi-WAN/L2TP runtime state review or another uncovered service/network module; add a focused regression and exact source integration check for any reproducible defect. Keep the backup frozen and never force-update main.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. At session end inspect live main, the frozen backup ref, relevant exact-head Actions and this text. A PENDING run is not a gate on independent work. If all checkpoint facts and the first action remain accurate, conclude the check without a no-op commit.

---

# Historical handoff material (older checkpoints; retain for evidence only)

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
