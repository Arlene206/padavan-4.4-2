# SESSION HANDOFF — 2026-12-25 (latest checkpoint: xl2tpd input hardening)

<!-- SESSION CURRENT STATUS START -->
## 当前接力状态（2026-12-25）

- 仓库：`Arlene206/padavan-4.4-2`；当前 main 源码检查点：`457e52300107bf5806c82c4c31f183b51c7228a6`。
- 最近 main 提交：`docs: hand off xl2tpd parser hardening and CI status`。
- 备份分支 `backup/pre-plugin-overhaul-2026-11-14`：`72f4f157a084f8184b9597ca5bf334b8080e5807`（未修改）。
- 本阶段已完成：xl2tpd 默认 LNS 热重载采用候选配置解析、ACK/拒绝、旧 LNS 对象延迟回收和相同配置短路；VPN Server 与 VPN Client 的共享 xl2tpd 恢复均区分 clients-only 与恢复 VPN server listener，并将最终 listener 恢复绑定到 firewall/start 成功状态。
- Dial-number 路径加固：当前 main 未检出新 dial-policy 文件；不要假定此前构造未确认的变更已提交。下一项应重新从当前 main 核实并实施 local control dial-number 越界与 options 路径拼接修复。
- 当前 main 的 Actions：
  - MiniUPnP network and lease text input safety: in_progress (run 51785112348, 457e52300107)
  - AI handoff documentation contract: in_progress (run 51785112290, 457e52300107)
  - MiniUPnP select descriptor bounds regression: in_progress (run 51785112340, 457e52300107)
  - 802.1x event-loop, descriptor and RADIUS safety: in_progress (run 51785112320, 457e52300107)
  - MiniUPnP NFQUEUE SSDP packet framing regression: completed/success (run 51785112272, 457e52300107)
  - MiniUPnP SSDP M-SEARCH header bounds regression: completed/success (run 51785112287, 457e52300107)
  - MiniUPnP UDP datagram receive framing regression: completed/success (run 51785112278, 457e52300107)
  - MiniUPnP options parser whitespace and pointer safety: completed/success (run 51785112312, 457e52300107)
- 早前 IPv4 abbreviated-range 回归用例已在 `034237298b1b2c2304c2bade054c78432552d291` 修正为确实无效的前缀；VPN lifecycle 在该 SHA 的 run `51783696577` 为 success。旧 SHA `8540ea4fa7964ae78ebee5ebce038d11b3472ca0` 的对应失败属于测试输入预期错误，不要重复回滚正确的 abbreviated-range 兼容行为。
- 尚未完成硬件/路由器实机 L3/L4 验证；不得把 CI PASS 表述为实机通过。XY-C1 firmware/TRX/artifact 必须检查实际 build、TRX 校验和上传步骤，而不是只看 workflow 顶层结论。
- 下一 GPT 第一项：检查当前 `main` SHA 对应的 XY-C1 Build / Verify TRX / artifact 三个步骤；若仍 pending，推进其他独立源码任务，不等待。随后完成 dial-number 边界/路径安全修复，并补单元测试、CI path filter 与 source-contract checker。
<!-- SESSION CURRENT STATUS END -->

> This checkpoint supersedes older status notes below. The startup protocol and backup-branch inspection have already been completed once in this work session; do not repeat the full recovery/audit unless a concrete inconsistency appears.

## Current Git state

- Repository: `Arlene206/padavan-4.4-2`
- Latest production-source commit before the handoff-only documentation commit(s): `5963852ed2b9776f6466a726ec1972cfacf3cf30`. The current `main` tip may be a documentation-only child; always resolve the live ref before source edits.
- The protected backup branch `backup/pre-plugin-overhaul-2026-11-14` remains untouched. Do not write to it, reset it, or use force-push.
- All commits in this session were created as complete Git trees and moved to `main` with `force:false` and `expected_sha`; no force update was used.

## Implemented work in this segment

- `13ef1671d86bc116abee930128d30d12dc47873f`: corrected the xl2tpd LNS source-checker's compact `fopen()` token.
- `353ec7b322e0ed365b8bbac9b0ce15eb560f418f` and `6c5ffc9753195838516b97fc259f42c6506fa347`: bounded fixed-size xl2tpd string copies, then corrected two diagnostic newline escapes.
- `b42df7e971743fa8e2d57bfd4a3854b06c4fb564`, `f39c96449a7a60478499e5442dac8de51c8e4bba`, and `84a10267e7f21448bc9b9549e9b164cbfb9631c9`: aligned VPN/PPP source contracts with the shared L2TP restore policy and ensured its checker triggers WAN route CI.
- `8540ea4fa7964ae78ebee5ebce038d11b3472ca0` plus `034237298b1b2c2304c2bade054c78432552d291`: hardened xl2tpd auth/LNS/LAC fixed fields; removed the stack overflow and one-past-end read in abbreviated IPv4 range expansion; added sanitizer tests; then corrected the negative test fixture (`10` has no separator, unlike valid `10.2-9`).
- `a21144832f6e739bf3389d31f3de987490f16ef4` plus `b049525407d5268ce8dc212191964c5a5abc1022`: added a bounded physical config-line reader for `parse_config()`, rejecting embedded NUL bytes and oversized option lines while still allowing long trailing comments. The second commit corrected the leading-NUL regression assertion to check the terminator at index 1.
- `5963852ed2b9776f6466a726ec1972cfacf3cf30`: routed `read_default_lns_config()` through the same bounded reader so live LNS reload cannot bypass the input contract.

The shared line reader consumes a whole malformed physical line before returning an error, preventing the tail from being parsed as another option. Both config parsing paths reject NUL and oversized option text. Long comments remain accepted only when the semicolon is within the stored prefix; a later semicolon cannot disguise an oversized option.

## Verification at last check

- Local GNU89 `-Wall -Wextra -Werror` ASan/UBSan host regression for config-line framing: PASS (normal and final unterminated lines, capacity boundary, leading/middle NUL, overlong-line drain, long comment, late-comment overflow, invalid arguments).
- The bounded string-copy and IPv4 range helper regressions also passed local GNU89/ASan/UBSan checks; the IPv4 invalid-prefix fixture was corrected before the final PASS.
- Exact-head VPN server lifecycle run `51784817871` for `5963852...`: PASS; its `Compile and run xl2tpd config-line framing regression` step passed.
- Exact-head process-lifecycle and AI handoff documentation checks for `5963852...`: PASS.
- Exact-head XY-C1 firmware validation run `51784817992`: IN_PROGRESS at last poll. The `Build XY-C1`, TRX verification and artifact upload steps had not completed; do not claim a firmware build or TRX PASS until those steps finish.
- Exact-head NVRAM transaction-boundary run `51784817813`: IN_PROGRESS at last poll.
- Physical-router runtime/L4 validation has not been performed; do not infer it from host tests or GitHub Actions.

## First task for the next developer

Poll the exact `5963852ed2b9776f6466a726ec1972cfacf3cf30` Actions runs, prioritizing XY-C1 run `51784817992` and NVRAM run `51784817813`. For XY-C1, verify the actual build, TRX output and artifact-upload steps; inspect failed job logs if any step fails. Continue other independent source work while long-running jobs remain pending. After the latest handoff-only commit, inspect its exact-SHA AI handoff/docs workflow as well.

Do not redo the completed startup audit or ask the user what to do next. After CI is resolved, continue focused xl2tpd/VPN caller review and make only evidence-backed, atomic source/test commits.

---

## Archived checkpoint notes
# SESSION HANDOFF — 2026-12-25 (latest checkpoint)

## Execution rules

Continue directly on `main`. Startup and protected-branch recovery are complete; do not repeat. Each logical slice uses one complete Git tree and one atomic commit, then updates `main` with `force=false` and freshly fetched `expected_sha`. Do not create branches/PRs, force-push, or modify the frozen backup. Pending CI does not block independent work.

## Live repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Main before this firmware-input contract update: `1b3755265cf67216c787a18d3c48c572118829b0`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable.
- Active production source fix is in `trunk/user/pppoe/detect.sh` from ancestor `f2a19842555bc730212252836dae5f997f60a450`: sparse active PPP peers now receive dense firewall nth classifier buckets. The follow-up `1b3755265cf67216c787a18d3c48c572118829b0` repairs the sparse-peer regression quoting.

## Exact-head results on parent 1b375526

- PPPoE-MWAN lifecycle run `51778132319`: PASS. Both `Check PPPoE-MWAN route detector Bash syntax` and `Exercise PPPoE-MWAN firewall and policy-route reconciliation` passed; the full sparse-peer scenario executed.
- Process inventory run `51778132357`: PASS.
- HTTPD, WAN DHCP, WAN route, AI handoff, 802.1x and all six MiniUPnP runs: PASS.
- XY-C1 run `51778132566`: all host regressions and the PPPoE source-contract check PASS. Firmware production input detector ran; Build XY-C1, TRX verification and artifact upload were SKIPPED because this parent changed only test/docs relative to its source parent. Therefore L3 is NOT VERIFIED for the sparse-peer production script SHA yet. Physical-router L4 is NOT VERIFIED.
- Parent production source `a5bb534a6c22983ab7e907f46bf38f778a8533eb` had a prior XY-C1 build+TRX+artifact PASS, but do not transfer that L3 status to the later PPPoE `detect.sh` modification.

## Active slice — protect PPPoE detector firmware build coverage

The PPPoE package `trunk/user/pppoe/Makefile` installs `detect.sh` into the firmware rootfs at `/usr/bin/detect.sh`. The XY-C1 workflow already has a path filter for `trunk/user/pppoe/detect.sh`, and the input detector classifies this runtime path as a firmware input. The unit test `scripts/tests/test_xy_c1_firmware_inputs.py` previously checked only `mwan.sh` and the package Makefile, not `detect.sh`. The current atomic repair extends that contract to require the exact workflow path, assert the path is not host-only, and verify the package's install rule. This test file is explicitly in `FIRMWARE_VALIDATION_CHECKERS`, so its change should make the exact-head input detector set `changed=true` and run Build/TRX/artifact on this source tree.

## Exact first action for the next GPT

1. Fetch live `main`; inspect exact-head Actions for the firmware-input contract commit. Confirm the new PPPoE detector test passes and that `Detect firmware production input changes` selects the full build. Require `Build XY-C1`, `Verify TRX output` and artifact upload to PASS before declaring L3 for the sparse-peer fix.
2. Verify the latest PPPoE lifecycle exact SHA still executes the sparse-peer regression; no result may be borrowed from parent `1b37552`.
3. After same-SHA firmware validation, continue a distinct caller-backed P1 network/service defect. Physical-router L4 remains NOT VERIFIED.

## Verification boundary

- No local shell/host regression was run in the container because no local checkout was available. Exact GitHub Actions are the source of test status.
- The sparse-peer production patch is present on `main` through `f2a1984` and the regression passed on `1b3755`; this update strengthens firmware-image build gating.
- Keep L3 NOT VERIFIED until current exact-source Build/TRX/artifact PASS; keep L4 NOT VERIFIED.

## Mandatory checkpoint

Before ending, verify current `main`, immutable backup and exact-head Actions. Preserve PASS/FAIL/PENDING against exact SHAs. No no-op handoff commits.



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
