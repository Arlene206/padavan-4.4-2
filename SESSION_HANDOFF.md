# SESSION HANDOFF — 2026-12-25 (latest checkpoint)

## Cross-session execution mandate

Continue the same repository engineering task across chats. Recover live refs and the startup protocol once per session, then implement concrete defects. Use complete blobs and one tree per logical commit; advance only `main` with a non-forced `expected_sha`. A PENDING run is not a gate on independent work. Never alter the frozen backup or create branches/PRs. Before context exhaustion, leave a tested safe slice and an accurate first action for the next GPT.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; authorized write branch: `main`.
- Main before this documentation checkpoint: `8121fcdaf3a15c93ea4fc27fb49a50db911ef0cf`. This commit updates only this handoff and the rolling development log; re-read live `main` before any further write.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`, re-verified unchanged. It is read-only.
- The earlier PPPoE leading-zero ownership bug is already closed on `68cebd4e39f71ec6038f726524d1506ca61dbe6f`; do not repeat that audit.
- The prior WAN initial-down NVRAM publication issue is fixed on `e177ffef4216f01d70ba8658cdc39a1feb355523`; the stale RC LED source contract is fixed in `cc9ca6f596069487376b2546871c2a9640597839`.

## Active task

Continue source-first maintenance on uncovered WAN/service paths. Two exact-head validations on source SHA `e177ffef4216f01d70ba8658cdc39a1feb355523` were still PENDING at the last check: XY-C1 firmware run `51768923158` and NVRAM transaction audit `51768923239`. Continue other independent work rather than waiting for either.

## Completed engineering in this session

- PPPoE-MWAN no-peer defect: when every PPP peer is down or has no usable local address, `detect.sh` previously could still attempt an empty multipath default and publish firewall selectors for nonexistent peer tables. Commit `04cc0e12dc0920f94d94a74ef348bc128346daeb` counts usable peers, cleans up only Padavan-owned policy state, leaves the independent main default untouched when none are active, and skips static-client marks targeting an unavailable peer. The regression fixture escape correction is `5ce126d70f6ed6fd0150279fa00002f79a15212e`; exact WAN route operation status run `51768851578` PASS on that SHA.
- DNSMasq config publishing: `c0095a2bc570aba60145c16763b170477e51db72` bounds EINTR retries for staged-file/directory fsync and unlink; `43e7ad92ba628d2b27c0dee77a384745b7f5b772` also bounds the directory open. Persistent and transient EINTR tests cover the retry budget and preservation of the old config. Follow-up checker repair `8fbc60ad157f614aeb99c47e37fd9d3574d39f97` restored the exact workflow contract; DNSMasq lifecycle run `51765472894` PASS.
- Firewall private snapshots: `57e2e3ab2640bcf46271fcdd50671119ced4c1d9`, `8543c43b0f1e97122b2e3e2dab882ba0d0582c4d`, and `66b6287d67932cd417b2ba4880179520a44d129d` add bounded EINTR handling for mkstemp, descriptor-flag fcntl, fchmod and unlink. Transient, persistent and non-EINTR fault-injection tests were added; Firewall Startup Stability run `51767836182` PASS.
- WAN link NVRAM mirror: `e177ffef4216f01d70ba8658cdc39a1feb355523` forces publication when the last successfully published NVRAM state differs from the PHY state, including initial-down, and retries a failed publication. Sanitizer-backed policy cases cover initial down/up, duplicate suppression, transitions and failed writes. Exact detect_link signal lifecycle `51768923264`, WAN IPv4 `51768923433`, AP/router consumer `51768923225`, singleton launch `51768923276`, and Process inventory/lifecycle `51768923335` PASS.
- CI checker hygiene: exact HTTPD heredoc indentation errors were corrected in descendant `f0bd4a5fdd619a5d5c5f7cbd70e2c4ea3bf08458`; HTTPD workflow file-size pressure was reduced in `c5ff95964cbbff440d23bf2ad1a42b9956c1f636`; firewall snapshot source contracts were updated in `c142b97ba1bf713081f281e1c8da2f7132ee48bf` and `24d8d207ebf57b561e68145ad27cf2652e650c2c`. RC LED's source contract was aligned with the WAN refresh-policy helper in `cc9ca6f596069487376b2546871c2a9640597839`.
- Exact descendant CI: HTTPD Authentication/Security `51769083017` PASS; RC LED NVRAM `51769083178` PASS; workflow-size guard `51769082995` PASS; AI handoff docs `51769082990` PASS on `cc9ca6f...`. Current main `8121fcdaf3a15c93ea4fc27fb49a50db911ef0cf` AI handoff docs `51769327254`, 802.1x event-loop `51769327307`, and the six MiniUPnP parser/network/SSDP/NFQUEUE regression workflows `51769327248`, `51769327263`, `51769327274`, `51769327275`, `51769327289`, `51769327294` all PASS.
- Intermediate checker failures were test-contract defects, not evidence of a firmware/runtime failure. Do not describe a failed intermediate SHA as a passing validation.

## Verification boundary

- Firmware L3 is NOT VERIFIED: XY-C1 `51768923158` remained PENDING at its last poll; only claim L3 after Build XY-C1, TRX verification and artifact upload all PASS on one identical production-source SHA.
- NVRAM audit `51768923239` remained PENDING at its last poll; inspect its first causal log if it fails.
- Physical-router L4 remains NOT VERIFIED; no on-device router test was performed.
- No local firmware build or local router validation was run in this session; test evidence above is from exact GitHub Actions runs only.

## Exact first action for the next GPT

1. Re-read live `main` and the frozen backup once; the backup must remain `72f4f157a084f8184b9597ca5bf334b8080e5807`.
2. Recheck XY-C1 `51768923158` and NVRAM audit `51768923239` on source SHA `e177ffef4216f01d70ba8658cdc39a1feb355523`. For XY-C1, verify Build + TRX + artifact all PASS before stating L3; for NVRAM, inspect the first causal failure if any.
3. Continue a distinct, caller-backed source defect with focused regression coverage and exact-SHA Actions. Do not repeat the PPPoE no-peer, DNSMasq EINTR, firewall snapshot retry, WAN initial-down, or leading-zero ownership fixes.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before ending, inspect live main, the frozen backup, exact-head Actions and this file's first action. Preserve the backup and record PENDING/SKIPPED accurately. If all checkpoint facts and the first action are already accurate, do not create a no-op commit.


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

1. Start from the current live `main` HEAD recorded below. First poll XY-C1 run `51765405909` (head `43e7ad92ba628d2b27c0dee77a384745b7f5b772`) and, if still active, the prior exact-source run `51765194380` (head `4054b5ba1311b7c5f38dd3521a560d3cdaf27a2c`). Confirm Build XY-C1, TRX verification and artifact upload; do not describe the transactional PPPoE-MWAN changes as firmware-verified until the matching build finishes.
2. Continue the next independent P1 router-networking task only after checking the outstanding NVRAM boundary audit `51765405750`. Prioritize route-table recognition / DHCP-WAN route ownership using live `ip rule show` and route lifecycle semantics; make no speculative parser changes.
3. Preserve one complete Git tree and commit per logical task. Advance `main` only with `force=false` and its freshly read expected SHA. Inspect Actions for the exact new SHA and continue separate work while jobs remain pending.

## Latest continuation checkpoint — 2026-12-25

- Current live `main`: `8fbc60ad157f614aeb99c47e37fd9d3574d39f97`. The current source-code baseline for the PPPoE-MWAN transaction fix is `4054b5ba1311b7c5f38dd3521a560d3cdaf27a2c`; subsequent `43e7ad92ba628d2b27c0dee77a384745b7f5b772` and `8fbc60ad157f614aeb99c47e37fd9d3574d39f97` commits touched the DNSMasq lifecycle workflow contract, not the PPPoE production source.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains unchanged at `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Static IPv4 route teardown: `trunk/user/rc/src/net.c` normalizes `route_del()` via `route_status_idempotent_delete()`; already-absent routes (`ESRCH`) are successful cleanup, real errors remain visible. Integration checker: `scripts/check_static_route_delete_idempotence.py`. Exact-source WAN route run `51759994262` PASS; HTTPD run `51759994277` PASS.
- PPPoE-MWAN WebUI validation: fixed `pppoemwan_ip_x_0.value.value` to `pppoemwan_ip_x_0.value` in `Advanced_WAN_Content.asp`; updated `scripts/check_static_route_ui.py` and workflow path filters. Exact-source runs `51760912990`, `51760912981`, `51760912976` PASS.
- PPPoE-MWAN peer index: `detect.sh` canonicalizes decimal index before fwmark construction and restricts it to `1..PPP_COUNT`. Regressions cover `02 -> fwmark 22/table 220`, zero, and unconfigured indices.
- PPPoE-MWAN address validation: only usable unicast LAN/static-peer/PPP local addresses can form policy routes; zero bridge netmask is rejected. Regression coverage includes unspecified LAN address, multicast static client, unusable PPP address and zero mask.
- PPPoE-MWAN address snapshot: `detect.sh` reads each PPP peer address once, caches it in `PPP_IPS[]`, and uses the same value in both the main multipath route and peer table. A changing-address fixture asserts one read and identical route gateways.
- Major fail-closed partial-policy fix: before any firewall mark can publish, `detect.sh` installs each candidate peer route and fwmark selector using `mwan_run_checked()`. Any route/rule/firewall/cache/main-default failure triggers `mwan_rollback_new_policy()`, which removes tagged mangle/NAT rules, flushes all candidate private tables (including a table whose selector creation failed), removes matching generated selectors, and returns the original failure. The main-table multipath default is installed last. Regression tests inject failure in peer-route creation, fwmark-rule creation, and firewall mark setup and assert no partial main default/marks/tables survive.
- The transaction source was introduced in `02464071bc78530da52669607d7add6cead09ba7`; its early test-file generation was malformed and must not be reused. The complete test file was rebuilt from the clean `adceb2813a75c1bf0d69c00b933fe5a59399ed85` baseline and transaction-failure cases were appended in `f9e87a5ab55df063edbcb127390dd72cfc741055`. The DNSMasq lifecycle source-contract parser was then corrected in `01ee1d6eaa58a0eb2d05d23dc9e1c08b2eb42f99` and a later order-boundary assertion was corrected by `4054b5ba1311b7c5f38dd3521a560d3cdaf27a2c`. Do not revert those fixes.
- Exact-source host tests for transaction source SHA `4054b5ba1311b7c5f38dd3521a560d3cdaf27a2c`: WAN route regression `51765194211` PASS (72/72), HTTPD security regression `51765194212` PASS (59/59), and XY-C1 run's `Verify PPPoE-MWAN cleanup fail-closed and partial launch rollback` step PASS. XY-C1 run `51765194380` was still in progress at last poll: Build XY-C1 active after 54/61 steps; TRX verification and artifact upload pending.
- Newer main SHA `43e7ad92ba628d2b27c0dee77a384745b7f5b772` has the same PPPoE source and workflow-only follow-up. XY-C1 run `51765405909` was also in progress at 54/61 steps, Build XY-C1 active, TRX and artifact steps pending. The exact-SHA process lifecycle inventory run `51765405756` PASS (151/151). NVRAM transaction audit `51765405750` remained in progress (22/24 steps) at the last poll.
- DNSMasq lifecycle regression on `43e7ad9` initially failed because the inline workflow checker referenced undefined `ROOT`. The concurrent follow-up commit `8fbc60ad157f614aeb99c47e37fd9d3574d39f97` fixed it by reading the file directly; exact-head DNSMasq run `51765472894` PASS (25/25), HTTPD `51765472892` PASS (59/59), handoff contract `51765472957` PASS (7/7), and workflow-size guard `51765472933` PASS (5/5). The initial failure was a test harness NameError, not a runtime DNSMasq failure.
- Earlier XY-C1 build `51763875096` on source SHA `adceb2813a75c1bf0d69c00b933fe5a59399ed85` completed SUCCESS with Build XY-C1, TRX verification and artifact upload. This predates the later transactional PPPoE-MWAN fix and is not evidence that that fix has a completed firmware build.
- Physical-router L4 validation remains NOT VERIFIED. No on-device router test was performed.

## Mandatory handoff checkpoint

Before ending, inspect live `main`, exact-head Actions and the frozen backup. Update this file only when resumable facts, CI status, or the next action change; do not create no-op documentation commits.
