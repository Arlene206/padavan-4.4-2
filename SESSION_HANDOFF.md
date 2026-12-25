# SESSION HANDOFF — 2026-12-25 (latest checkpoint)

## Cross-session execution mandate

Continue the same repository engineering task across chats. Recover live refs and the startup protocol once per session, then implement concrete defects. Use complete blobs and one tree per atomic commit; advance only `main` with non-forced `expected_sha`. Pending CI does not block independent work. Never alter the frozen backup or create branches/PRs.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; authorized write branch: `main`.
- Current main before this handoff-only commit: `68cebd4e39f71ec6038f726524d1506ca61dbe6f`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`; it remains unchanged and read-only.
- Confirmed PPPoE-MWAN policy cleanup defect: `mwan_policy_rule_index()` stripped the trailing zero from generated table names, then accepted a leading-zero index. A foreign `fwmark 201 lookup 2010` rule was therefore mistaken for Padavan's generated index-1 `fwmark 21 lookup 210` pair and its unrelated table/rule could be flushed/deleted.
- Production fix `c45e6ca7b320b3ef4d2ec29368e8ccbf789862f7` requires canonical peer-index syntax `^[1-9][0-9]{0,2}$` before treating a table as owned. The regression seeds a foreign leading-zero table/rule and verifies both survive cleanup.
- The first regression insertion in `c45e6ca...` contained a malformed shell block; exact WAN callback #51758561909 and WAN route #51758561903 failed at `detect_status.sh` syntax validation. The failure was isolated to the new test fixture, not production C/source behavior. Descendant `68cebd4e39f71ec6038f726524d1506ca61dbe6f` repairs the fixture cleanly; both exact-head workflows now pass.
- Exact `68cebd4...` push Actions: WAN route operation status #51758652695 PASS; WAN DHCP callback stability #51758652643 PASS; Process lifecycle inventory #51758652767 PASS. The two WAN logs explicitly report `PPPoE-MWAN preserves foreign leading-zero policy tables: PASS`.
- Exact `68cebd4...` XY-C1 validation #51758652727 completed SUCCESS for host validation, but `Build XY-C1`, TRX verification, and artifact upload were SKIPPED because this descendant only changed the regression fixture. The production fix's ancestor run #51758562000 failed earlier at the malformed regression before firmware input detection/build. Therefore firmware L3 is NOT VERIFIED for the production fix.
- Latest AI handoff documentation and workflow-size guard validations previously passed on `435805fb529be4b531ef3f805d3ced9a323dde92`: AI docs #51757788475 PASS and size guard #51757788435 PASS. Recheck the AI documentation workflow on this handoff commit if it is triggered.

## Exact first action for the next GPT

1. Read live `main` and frozen backup refs once; verify the AI handoff documentation workflow for this checkpoint commit. Do not repeat the already completed leading-zero parser investigation or the exact-head WAN/Process checks unless new evidence appears.
2. Continue with a distinct, caller-backed P1 networking/service defect. Prior quick inspection of L2TP config publishing, xl2tpd control/response policy and PPPoE-MWAN did not establish another safe actionable defect; deepen a different uncovered path rather than making speculative edits.
3. Firmware L3 remains unverified. Claim it only after Build + TRX verification + artifact upload all PASS on one identical production-source SHA. The XY-C1 run on `68cebd4...` is host-only evidence, not L3.

## Mandatory handoff checkpoint

Before ending, verify live main, the frozen backup ref, exact-head Actions and this file's first action. Preserve the backup and record PENDING/SKIPPED accurately.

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

1. Start from the current live `main` HEAD. The source fixes below are complete; do not repeat the static-route teardown, PPPoE-MWAN UI duplicate-IP, or static peer-index investigations.
2. Continue P1 network/router-state work on a new independent slice. Prioritize caller-backed DHCP/WAN route ownership and multi-WAN route-table cleanup; inspect actual `ip rule show` / route lifecycle inputs before changing code, then add a regression for any confirmed mismatch.
3. Preserve one complete tree/commit per logical change. Move `main` only via `force=false` with the expected current SHA, then inspect Actions for that exact SHA. Treat host-only CI separately from target firmware/TRX validation.

## Latest continuation checkpoint — 2026-12-25

- Source-code baseline for this checkpoint: `3e9cc2e2b5508e6b9576c8b7cf28a95c48936cf6`. The live `main` HEAD immediately before this documentation-only update was exactly that SHA.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains unchanged at `72f4f157a084f8184b9597ca5bf334b8080e5807`; no backup ref was written.
- Static IPv4 route teardown fix: `trunk/user/rc/src/net.c` now normalizes `route_del()` through `route_status_idempotent_delete()`. An already-absent route (`ESRCH`) is treated as successful cleanup, while real errors remain visible. Integration checker: `scripts/check_static_route_delete_idempotence.py`. Exact-SHA WAN route workflow run `51759994262` PASS; HTTPD regression run `51759994277` PASS.
- PPPoE-MWAN WebUI duplicate-IP validation: fixed `Advanced_WAN_Content.asp` from `pppoemwan_ip_x_0.value.value` to `pppoemwan_ip_x_0.value`. Extended `scripts/check_static_route_ui.py` to inspect the actual WAN page and updated `.github/workflows/static-route-ui.yml` push/PR filters so WAN page changes trigger the regression. Exact-SHA runs on `e0654336073f534f8c92e5821d2c0a9593ce827b`: WebUI regression `51760912990` PASS, handoff contract `51760912981` PASS, workflow-size guard `51760912976` PASS.
- PPPoE-MWAN static peer-index fix: in `trunk/user/pppoe/detect.sh`, canonicalize the configured peer index before using it in fwmark generation and require it to be within `1..PPP_COUNT`. This prevents `02` from producing fwmark `202` instead of the generated peer mark `22`, and rejects index `0` or an unconfigured peer instead of silently creating an unmatched policy mark. Regression coverage in `trunk/user/pppoe/tests/detect_status.sh` checks normalized `02`, zero rejection, and out-of-range rejection while preserving the old policy; `scripts/check_pppoe_mwan_status.py` enforces the caller contract.
- Latest exact-SHA Actions for `3e9cc2e2b5508e6b9576c8b7cf28a95c48936cf6`: WAN route regression run `51761612935` PASS; WAN DHCP callback regression run `51761613027` PASS; process lifecycle inventory run `51761613031` PASS. XY-C1 firmware validation run `51761612937` completed SUCCESS with all 62 steps successful/skipped as designed, but its production-input detector reported no firmware production inputs changed; `Build XY-C1`, `Verify TRX output`, and artifact upload were SKIPPED, and no workflow artifact was produced. Therefore this is host-only validation, not a target firmware build.
- Earlier first attempt at the static peer-index regression (`cf4358002824ff7042d0b2b3a1ccd78e501c55af`) exposed a malformed test grep command; the corrected full test file is in `3e9cc2e2b5508e6b9576c8b7cf28a95c48936cf6`. The current exact-SHA WAN route and WAN DHCP workflows both pass. Do not reuse the intermediate broken test state.
- Physical-router L4 validation remains NOT VERIFIED. No claims of an on-device router test.

## Mandatory handoff checkpoint

Before ending, inspect live `main`, exact-head Actions, and the frozen backup. Update this file only when resumable facts or the next action change; do not create no-op documentation commits.
