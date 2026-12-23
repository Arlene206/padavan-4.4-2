## 2026-12-23 PCP MAP/PEER optional description buffers

- Parent main: `4265fec016e03322bcd0a4cbf4ebac64957d4f66`; this atomic PCP source/checker commit: THIS COMMIT.
- Followed the NAT-PMP uninitialized-description fix into PCP deletion. `DeletePCPPeer()` and `DeletePCPMap()` pass stack `desc[64]` buffers to the nft indexed-rule getters and then call `strcmp(desc, ...)`. The nft output-copy helper deliberately leaves its destination unchanged when a rule has no userdata/description, so these comparisons could read uninitialized stack bytes. The PCP MAP pinhole enumeration also reused an optional description buffer without resetting it.
- Initialize the description before every peer-rule lookup, redirect-rule lookup and pinhole-info lookup. Empty/no-description entries now compare deterministically rather than reading stale stack data.
- Extended `check_miniupnpd_pcp_peer_conntrack.py` with source contracts for all three initialization points. The config workflow already runs this checker; this is a regression guard for the backend's optional output contract.
- Exact current main parent `4265fec016e03322bcd0a4cbf4ebac64957d4f66` config regression #51396071435 passed. Its HTTPD and AI handoff jobs passed; XY-C1 #51395885107 and NVRAM #51395885136 were still running at last poll. The parent `020b57f` address-conversion checker failure was corrected in `4265fec`.
- Next: inspect exact-SHA config and PCP checker after this commit; then continue reviewing PCP delete result-code/rollback paths.

---

## 2026-12-23 NAT-PMP description checker range correction

- Parent main: `a2f27a8bf10139ab9f378692836259672a6e84b6`; this checker-only correction: THIS COMMIT.
- Exact `020b57fbbeccbf1300ea65e3c0195b621b7830d2` config run #51395490708 passed every C regression, including policy tests, redirect metadata allocation, lease handling and procfs parser, but failed the source checker at the new optional-description assertion. The checker had sliced `nat_delete_scan` starting at the lookup expression, then incorrectly searched that slice for the initialization statement which intentionally precedes the lookup.
- Changed the assertion to search the complete NAT-PMP source between the lifetime-zero branch and indexed lookup, so it now verifies the actual ordering rather than an impossible in-slice condition.
- Parent `a2f27a8bf10139ab9f378692836259672a6e84b6` adds the early-return on `inet_ntop()` failure, preventing use of the uninitialized client-address buffer. Exact actions for that parent are queued/running and must still be checked after this checker correction.
- Next: require exact config regression to pass the description and address-conversion source contracts, then continue independent MiniUPnP protocol review.

---

## 2026-12-23 NAT-PMP source address conversion failure

- Parent main: `020b57fbbeccbf1300ea65e3c0195b621b7830d2`; this atomic source/checker commit: THIS COMMIT.
- Found that `ProcessIncomingNATPMPPacket()` logged an `inet_ntop(AF_INET, ...)` failure but continued to log and compare `senderaddrstr`. On that failure path the stack buffer was uninitialized, so diagnostics and later mapping decisions could read indeterminate bytes.
- The address buffer is now initialized; conversion failure is normalized to errno (EIO fallback), logged safely, restored after logging, and causes the datagram to be dropped before any string use or firewall operation.
- Extended the NAT-PMP source checker to require the early return and error preservation. This exceptional system-library failure is enforced by the source-contract checker rather than a fake unit test.
- Exact Actions for parent `020b57fbbeccbf1300ea65e3c0195b621b7830d2` were still running at last poll: config #51395490708, nft callback #51395490823, HTTPD #51395490866, XY-C1 #51395490787 and NVRAM #51395490763; AI handoff and network/lease text safety passed.
- Next: inspect exact Actions for THIS COMMIT, repair any real checker/build regression, and continue independent protocol/backend review while long firmware jobs are pending.

---

## 2026-12-23 NAT-PMP optional description initialization

- Parent main: `7c8d961d92101caa23abaef722e2d88960447e41`; this atomic source/test/checker commit: THIS COMMIT.
- Found an uninitialized-read path in NAT-PMP lifetime-zero enumeration. The nft backend leaves the caller's description buffer untouched when a valid firewall rule has no userdata/description; `natpmp.c` then used fixed-length `memcmp(desc, "NAT-PMP", 7)` on the uninitialized stack buffer to classify ownership. This could make an ordinary description-less mapping appear NAT-PMP-owned and invoke undefined behavior.
- The scan now clears `desc[0]` before every indexed lookup. A new null/empty-safe policy helper uses bounded `strncmp` to classify the optional prefix; no-description rules are deterministically non-NAT-PMP and follow the Not Authorized/refusal path where appropriate.
- Added GNU89 regression cases for missing, empty, unrelated and valid NAT-PMP descriptions, and extended the source checker to require pre-lookup initialization and helper use.
- Exact Actions for THIS COMMIT remain to be checked; parent config `7c8d961d92101caa23abaef722e2d88960447e41` passed its complete MiniUPnP regression and source checker. Parent AI handoff passed; HTTPD was still running at last poll.
- Next: check exact-SHA config/HTTPD and firmware workflow states; then continue independent MiniUPnP/NAT-PMP review.

---

## 2026-12-23 NAT-PMP ownership checker whitespace correction

- Parent main: `beb01179124dcf4cb25531f0e0b06e5ac56bb5d7`; this checker-only correction: THIS COMMIT.
- Exact parent config #51394656201 passed every C regression, including NAT-PMP protocol-scope, ownership, and partial-delete executor tests, then failed only the source checker because the compacted production call removes whitespace after the comma but the assertion still expected it.
- Normalized the ownership-helper call assertion to the same whitespace-free representation as the other wrapped NAT-PMP helper calls. No production compile/test failure was reported.
- Parent AI handoff #51394656545 and HTTPD #51394656143 passed.
- Next: rerun exact config checker to completion; inspect latest NVRAM/XY-C1 states, then continue independent work.

---

## 2026-12-23 NAT-PMP scan checker whitespace normalization

- Parent main: `3b2dcb097abd6fa6cf286ad16eeeede20b78ae05`; this checker-only correction: THIS COMMIT.
- Exact parent nftables callback workflow #51394333967 PASS. MiniUPnP config #51394333901 passed the policy C tests (including wildcard protocol scope, non-owned mapping classification, full-plan failure continuation), then failed only at a source-checker assertion that expected the delete-plan append call to fit on one line; the production call was correctly wrapped across lines.
- Normalized whitespace for the append-call assertion, as already done for the mapping-scope predicate. No production C failure has been reported.
- Next: rerun exact-SHA config regression; require all new NAT-PMP policy tests and checker assertions to PASS. Other exact-parent firmware checks (XY-C1/NVRAM) were still pending at last observation.

---

## 2026-12-23 NAT-PMP refuses deletion of non-owned mappings

- Parent main: `1eae85beb461e3e2f3a7ff5393f9a864e4fe4e10`; this atomic policy/source/test/checker commit: THIS COMMIT.
- RFC 6886 §3.4 requires a Not Authorized/Refused result when a client asks NAT-PMP to delete an administrator-managed mapping. The deletion scan previously ignored every matching client/protocol/internal-port entry whose description was not marked `NAT-PMP`, then returned success when the resulting plan was empty.
- The scan now distinguishes matching mappings owned by this NAT-PMP path from matching mappings not owned by it. It stages and deletes only NAT-PMP-owned entries, leaves other protocol/admin entries intact, and returns result code 2 after still attempting the eligible deletions. Backend failures continue to take precedence with result code 3.
- Added C regression coverage for owner classification and extended the source checker to bind classification, skip behavior and Not Authorized response to the production callsite.
- Exact Actions for THIS COMMIT remain unverified. The previous exact commit's config regression #51394004850 passed; HTTPD #51394004822 was still running.
- Next: inspect exact config + nft callback and firmware statuses; then review the NAT-PMP response/result code paths for remaining RFC edge cases.

---

## 2026-12-23 NAT-PMP deletion executor checker utility

- Parent main: `dd6d486b523b2bce1a60698af190f55d7ff234d7`; this checker-only correction: THIS COMMIT.
- Exact parent MiniUPnP config run #51393735661 passed the prior C regression suite but failed the new source checker with `NameError: function_body is not defined`. The redirect-query checker had no C-function extraction helper; the newly added executor/callback assertions referenced one.
- Added a small brace-balanced C function extractor and retained the checks for the production NAT-PMP delete callback, full-plan iteration, first-error preservation and the injected three-entry regression. No production C failure was reported.
- The immediately preceding checker correction `e6df6552ba3c64bdc107cff09ec2961abdf34031` was being rerun; its config workflow state at handoff: #51393487861 completed/success.
- Next: require exact-SHA MiniUPnP config to PASS; then inspect full repo Actions and continue RFC 6886 deletion-scope hardening.

---

## 2026-12-23 NAT-PMP partial delete completion

- Parent main: `e6df6552ba3c64bdc107cff09ec2961abdf34031`; this atomic policy/source/test/checker update: THIS COMMIT.
- RFC 6886 §3.4 also requires the gateway to delete as many mappings as possible when an all-mappings request encounters one or more undeletable entries, and then return a nonzero result. The old staged delete apply loop stopped at the first failed `_upnp_delete_redir()`, leaving later mappings untouched.
- Added `miniupnpd_natpmp_delete_plan_apply()`: invokes the delete callback for every staged entry, counts failures, and preserves the first callback errno. NAT-PMP now logs each mapping result, attempts the entire planned set, and sends Network Failure if any delete failed.
- Added injected GNU89 policy regression with failures on first and third entries; verifies all three callbacks execute, both failures are counted, and first errno is retained. Extended redirect-query checker to ensure the production callback/executor is wired and the loop has no early break.
- Exact Actions for THIS COMMIT remain unverified; preceding `e6df6552ba3c64bdc107cff09ec2961abdf34031` config checker was corrected after a whitespace-only assertion mismatch, and that exact checker rerun is also pending.
- Next: inspect exact config regression and all other CI statuses for THIS COMMIT, fix any checker/compile regressions, then continue a scoped NAT-PMP protocol audit.

---

## 2026-12-23 NAT-PMP deletion checker whitespace correction

- Parent main: `485d86ab77b5ad0723b595be224d9c68c660942c`; this checker-only correction: THIS COMMIT.
- Exact parent MiniUPnP config run #51393226039 passed the new GNU89 policy regression but failed in `check_miniupnpd_redirect_query.py`: the assertion expected no whitespace between the helper's opening parenthesis and first argument, while the valid production call was line-wrapped. Changed the source assertion to compare whitespace-stripped code. No C regression or compile failure was reported.
- Parent `939439ec89de6a9b70e87b641ff7aa946e35b081` NVRAM audit completed PASS; XY-C1 workflow #51392446616 is IN_PROGRESS (conclusion: pending).
- The code fix remains: protocol equality is enforced for both exact and wildcard NAT-PMP lifetime-zero deletes; the zero internal port only wildcards internal port within the request opcode's protocol.
- Next: require exact-SHA config regression to PASS, then continue reviewing NAT-PMP §3.4's requirement to attempt all deletions even if some mapping deletes fail.

---

## 2026-12-23 NAT-PMP wildcard deletion protocol isolation

- Parent main: `939439ec89de6a9b70e87b641ff7aa946e35b081`; this atomic source/test/checker commit: THIS COMMIT.
- Found a protocol-scope defect in lifetime-zero NAT-PMP deletion. The selection predicate used `iport == 0 || (iport == iport2 && proto == proto2)`; with the RFC-defined all-mappings request (internal port zero), it matched both TCP and UDP records, even though opcode 1/2 identifies exactly one protocol. A client resetting its UDP mappings could therefore delete its TCP mappings too (and vice versa).
- RFC 6886 §3.4 defines wildcard deletion as all mappings for that client of the opcode's protocol; a nonzero internal port narrows deletion to that exact mapping. Added a shared pure policy helper enforcing protocol equality unconditionally and internal-port wildcard only when requested port is zero.
- NAT-PMP staged delete scanning now uses that helper. Added regression cases for UDP/TCP wildcard scope, exact-port deletion, wrong protocol and wrong internal port. Extended the existing redirect-query source checker; its existing config workflow already runs the C test/checker and path-filters all changed source/test/policy files.
- Exact Actions for THIS COMMIT remain to be checked. Parent `939439ec89de6a9b70e87b641ff7aa946e35b081` had MiniUPnP config, nft callback, HTTPD, AI handoff, process inventory and NVRAM PASS; XY-C1 was still running at last poll.
- Next: inspect exact-SHA config workflow and XY-C1 final state. Continue independent maintenance after the scoped deletion regression passes.

---

## 2026-12-23 nft request socket errno isolation

- Parent main: `c007fc4faf2a53b25e9bc7abbb5389ba6af5082c`; this atomic backend/checker commit: THIS COMMIT.
- Follow-up source audit found that `nft_send_request_flags()` reused errno from earlier lookups when libmnl open/bind/batch/send/receive/callback operations failed without setting errno. This could misreport an allocation/socket failure as an unrelated prior lookup error. It also kept a socket after a send/receive transport failure, risking a delayed ACK being consumed by a later mapping request.
- The request path now clears errno immediately before each fallible libmnl operation, normalizes unset errors (ENOMEM for batch allocation, EIO for transport/ACK boundaries), restores errno after diagnostic logging, and discards the netlink socket after send/receive transport failure. Kernel negative ACKs keep the healthy socket but preserve their errno.
- Added source-contract checks for the reset/capture/cleanup ordering; existing workflow already runs `check_miniupnpd_nft_rule_callback.py` and native nft build.
- Exact Actions for THIS COMMIT are pending; previous parent `c007fc4` workflows are being checked independently. No hardware test is claimed.
- Next: inspect exact config and nft callback results for THIS COMMIT; then continue only after full native nft compile and all related checks pass.

---

## 2026-12-23 nft cache errno checker source selector fix

- Parent main: `4bbd460f34fcd17f2b9c4d2bf37fd9c06a6e5a4e`; this checker-only repair: THIS COMMIT.
- Exact parent config #51391797138 and nft callback #51391796652 both reached the new cache checker and failed at the newly added follow-up assertions, not in C compilation or runtime policy tests. The checker attempted to extract `update_portmapping_desc_timestamp()`, `update_portmapping()`, and `delete_redirect_and_filter_rules_ex()` from `nftnlrdr_misc.c`, but these functions are in `nftnlrdr.c` (the script's `CONSUMERS` source). Updated all three selectors to use the correct source.
- The preceding stale NLMSG_DONE log expectation is also corrected in parent `4bbd460f34fcd17f2b9c4d2bf37fd9c06a6e5a4e`. That parent’s GNU89/ASan/UBSan cache-policy test, builder OOM tests, full native nft target, and all earlier nft source-contract checks passed; only these checker assertions blocked the two workflows.
- Next: check exact-SHA config + nft callback again; then require the new cache errno assertions to pass before further code changes.

---

## 2026-12-23 nft cache errno propagation + checker correction

- Parent main: `a014a267eab590e9d8fc989d491859247b702c72`; this atomic caller/checker follow-up: THIS COMMIT.
- Exact parent #51391267051 config regression and #51391267056 nft callback both failed only in `scripts/check_miniupnpd_nft_cache.py`: the script still required the removed inline message `nft rule dump ended without NLMSG_DONE`. The new common failure handler instead records operation `missing NLMSG_DONE`. All cache-policy GNU89/ASan/UBSan tests, builder OOM harness, compatibility checker, output checker and callback ownership checker passed; the full native nftables miniupnpd target also built successfully before that static assertion.
- Updated the checker to expect the new operation-based log and fallback-only EIO guards. More importantly, every `nftnlrdr.c` cache consumer now preserves the specific errno set by `nft_cache_refresh_failed()`, using EIO only when errno is unset. The two timestamp update functions save/restore errno around freeing their pending timestamp entry; delete rollback paths retain the original refresh error.
- Exact Actions for THIS COMMIT must rerun both config and nft callback workflows. No hardware/runtime test is claimed.
- Next: require both exact-SHA workflows to PASS, then continue with the next independent MiniUPnP correctness slice.

---

## 2026-12-23 nft cache refresh failures now fail closed

- Parent main: `d5315719481aee15db8ff5ec3939f62496b9b97c`; this atomic source/test/checker commit: THIS COMMIT.
- Compatibility-checker correction `d5315719481aee15db8ff5ec3939f62496b9b97c` exact nft callback job #51390569554 PASS, including full native nftables miniupnpd build, all GNU89/ASan/UBSan policy tests, legacy API mapping check, callback ownership, and cache cleanup checker. AI handoff #51390569700 PASS; HTTPD #51390569526 was still in progress at last poll.
- Audited every `reflesh_nft_cache()` caller in `nftnlrdr.c`: each checks `nft_cache_is_valid()` before consuming the list or cache arrays and already returns a backend error on invalid state. The void refresh API can therefore report failure by leaving the cache invalid; no signature change is needed.
- Removed daemon-fatal `exit(EXIT_FAILURE)` paths from the live netlink cache refresh. Any allocation/socket/send/receive/dump-completion failure now closes and clears the netlink socket, clears both pointer views and the rule list, leaves `RULE_CACHE_INVALID`, logs, and restores the triggering errno. The two view builders' errors are captured separately so a later call cannot overwrite the first failure.
- Hardened `table_cb()` so allocation, parsing, attribute, expression and overflow errors retain a meaningful errno through syslog and cleanup; caller gets that error through `mnl_cb_run()`.
- Added a GNU89 cache policy test for specific errno preservation/fallback and extended `check_miniupnpd_nft_cache.py` to enforce the invalidation/error behavior. Workflow path filters already include these source/test/checker files.
- Exact Actions for THIS COMMIT are not yet verified; no local native compile or router test is claimed.
- Next: check exact-SHA nft callback (full native build, all tests and checkers) plus the concurrent XY-C1/NVRAM workflow final states. Repair any true regression before another source slice.

---

## 2026-12-23 nft OOM compatibility checker correction

- Parent main: `7e69aa7268b076324bf002d9c21649a5946fc155`; this checker-only atomic commit: THIS COMMIT.
- The nft builder OOM work from `6bebc692de66ccde4a2936d686bd635d4b08f189` passed its complete native `Makefile.linux_nft` build and all GNU89/ASan/UBSan regressions, including the new allocation-fault harness. Exact callback job #51389600791 failed only in `scripts/check_miniupnpd_nft_compat.py`, which classified internal helpers `nft_rule_allocation_failed()` and `nft_rule_free_error()` as unmapped legacy libnftnl symbols.
- Added an explicit allowlist for those two internal helper names. All actual `NFT_*` and legacy `nft_rule_*` API tokens remain subject to the original compatibility-alias checks. The existing nft callback workflow already path-filters and runs this checker.
- On parent `99b016b477f538a03aa1a4e774e2ca24022bc7a6`, MiniUPnP config #51389765331, network/lease text #51389765337, HTTPD #51389765289, AI handoff #51389765329, and process inventory #51389765699 passed. NFT callback #51389765359 failed (same compatibility checker); XY-C1 #51389765489 and NVRAM #51389765706 were still running when checked.
- Next: inspect exact-SHA nft callback and config workflows for THIS COMMIT. If the compatibility check passes, continue the `reflesh_nft_cache()` netlink error-path audit from the concurrent handoff.

---

## nft builder OOM exact SHA 6bebc692de66ccde4a2936d686bd635d4b08f189

- CI: PASS. #51389600578 miniupnpd atomic configuration publication regression: miniupnpd-config-regression completed/success
- Parent: 4d966c9550f77ad644c88986a319411884c8e94c; main at this check: d07d782a92e198e394194d0cf19e22682987b448.

## 2026-12-23 Lease replay errno isolation

- Parent main: `6bebc692de66ccde4a2936d686bd635d4b08f189` (includes concurrent nft builder OOM commit); this atomic source/checker update: 6bebc692de66ccde4a2936d686bd635d4b08f189.
- Exact parent `4d966c9` config run #51389261482 passed the lease-file serialization C test, lease persistence checker and corrected lease replay checker. HTTPD #51389261609 and AI handoff #51389261315 passed; XY-C1 #51389261396 was still in progress at last poll.
- Additional errno defect on the replay path: a normal absent-rule lookup leaves `errno=ENOENT`; if a subsequent backend `add_redirect_rule2()` failure does not set errno, replay could misreport that stale ENOENT. The filter-add failure path also ran compensating deletion without saving/restoring the original error.
- `upnp_redirect_internal()` now clears errno before each backend add, normalizes missing backend errno to EIO with the already-tested `miniupnpd_record_first_failure_errno()`, and restores the first filter-add errno after rollback. The existing GNU89/ASan/UBSan cleanup-policy regression already tests the normalizer; the lease persistence source checker guards call ordering and error restoration.
- Next: inspect exact Actions for 6bebc692de66ccde4a2936d686bd635d4b08f189, require the config regression to pass its existing C cleanup-policy test plus extended source checker; continue while unrelated firmware workflows are pending.

---

## 2026-12-24 接力更新（nft builder OOM 错误传播）

- 父提交：4d966c9550f77ad644c88986a319411884c8e94c；本次原子提交：6bebc692de66ccde4a2936d686bd635d4b08f189。
- 明确缺陷：nftables `expr_add_payload/cmp/meta`、immediate register、`expr_add_nat` 和 SNAT/DNAT/filter/delete rule 构造器，在 libnftnl allocator 返回 NULL 时调用 `exit(EXIT_FAILURE)`，会因单次映射操作的短暂内存不足杀死整个 miniupnpd。
- 现改为状态返回：表达式 helper 在分配前清除 stale errno，失败时按 ENOMEM 兜底并保留日志错误；`expr_add_nat` 任一寄存器表达式失败即停止。rule builder 检查每次 helper 返回值，释放 partial rule、保留 errno 后返回 NULL；保留父版本 `miniupnpd_nft_null_rule_errno()` 的错误映射。
- 新增 `scripts/test_miniupnpd_nft_builder_oom.py`：提取生产 helper，按 allocation 序号注入 ENOMEM，在 GNU89 -Werror + ASan/UBSan 验证全部表达式分配失败、成功顺序、partial cleanup 和 errno 被日志/free 改写时的恢复；新增 source contract，config workflow 同步添加路径与步骤。本次 exact SHA Actions 待复核。
- 下一项：检查当前提交 exact config-stability。通过后复核 `reflesh_nft_cache()` 中剩余的 netlink cache refresh 失败行为；如果要变更，先检查调用方和 cache valid/incomplete 约束再实施。不要重复 IPTC errno、NAT-PMP 正向 renew 和 PCP peer address buffer 已完成工作。
- 备份分支 `backup/pre-plugin-overhaul-2026-11-14` 保持 `72f4f157a084f8184b9597ca5bf334b8080e5807`，未触碰。

---
## 2026-12-23 Lease replay checker follow-up

- Parent main: `2bcf744a37257472b2b2fd05274a226bd0c077b8`; this atomic checker correction: 6bebc692de66ccde4a2936d686bd635d4b08f189.
- Exact parent MiniUPnP config run `#51389012556` ran all C policy regressions and the lease persistence checker successfully, then failed in `scripts/check_miniupnpd_lease_reload.py`: the new ordering assertion looked for the misspelled symbol `lease_file_replay_stage_publish` instead of production `miniupnpd_lease_replay_stage_publish`. This was a checker-only failure; no production compile/test failure was reported.
- Corrected the assertion to match the actual helper name. The lease replay C policy test on parent SHA passed under GNU89 with ASan/UBSan; exact config workflow must rerun on 6bebc692de66ccde4a2936d686bd635d4b08f189 before claiming the source checker PASS.
- Other exact parent actions at last poll: process inventory and text-policy PASS; nft callback and native nft build still IN_PROGRESS; XY-C1 and NVRAM still IN_PROGRESS.
- Next: poll exact Actions for 6bebc692de66ccde4a2936d686bd635d4b08f189 and repair any real failure. Preserve the lease replay source fix from `2bcf744a37257472b2b2fd05274a226bd0c077b8`.

---

## 2026-12-23 Lease replay: retain the last complete snapshot on backend failure

- Parent main: `4fd67086f8d36c1b0bed0bd0e6a72f5b8a52a8d4`; this atomic commit: 6bebc692de66ccde4a2936d686bd635d4b08f189.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged.
- Confirmed exact-head nft callback run `#51388354462` PASS, including the full native `make -f Makefile.linux_nft miniupnpd` build, GNU89 builder regression and callback source checker. MiniUPnP atomic config run `#51388354745`, HTTPD `#51388355289`, process inventory `#51388354565`, and AI handoff `#51388354911` also completed PASS on parent SHA. NVRAM `#51388354710` and XY-C1 firmware `#51388354608` were still running at last poll.
- Found a lease-replay data-loss defect: `reload_from_lease_file()` logged `upnp_redirect() == -1` (backend/restore failure) but continued and published the newly staged lease file. Because the stage starts empty, the failed entry and any later records were dropped from the persistent snapshot. A transient firewall/netlink failure could therefore permanently lose a valid lease.
- Replay now treats only result `-1` as a backend failure: capture errno (fallback EIO), abort/discard staging, and keep the original complete lease file. Known return codes `-2` (already redirected), `-3` (permission rejected), and `-4` (port occupied) retain their established pruning/handling behavior.
- Added a GNU89 policy regression for all five result classes and source-checker assertions for the error capture + abort-before-publish contract. Existing config-stability workflow already includes both test and checker paths/steps.
- Native policy test and exact Actions for 6bebc692de66ccde4a2936d686bd635d4b08f189 remain to be checked; no claims about firmware runtime are made.
- Next: inspect exact-SHA MiniUPnP config regression and run exact-SHA XY-C1/NVRAM final states; repair genuine failures. Continue lease/firewall cross-table review only where new evidence exists.

---

## 2026-12-23 Live checkpoint — nft rule-builder NULL errno

- Parent main: `bdc20720bb4fafa80e03022273ff0d13f5396cd5`; this atomic commit: 6bebc692de66ccde4a2936d686bd635d4b08f189.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged.
- Startup recovery confirmed live `main` and the frozen backup. Exact-head MiniUPnP atomic configuration run `#51387830146` on parent `bdc20720bb4fafa80e03022273ff0d13f5396cd5` completed successfully; process inventory `#51387830241` passed. At last observation, NVRAM `#51387830544`, XY-C1 firmware `#51387830103`, and HTTPD `#51387830327` were still in progress.
- Audited all nft rule-builder paths. `rule_set_snat()`, `rule_set_dnat()`, and `rule_set_filter()` can return NULL for rejected family/protocol/interface inputs. The common `nft_send_request_flags()` already rejected NULL before dereferencing it, so no NULL dereference was established; however, it overwrote the builder's specific `EAFNOSUPPORT`, `EPROTONOSUPPORT`, or `ENODEV` with `EINVAL`. The guard now preserves the builder errno and uses `EINVAL` only when errno is unset.
- Extended `nftnlrdr_builder_policy_test.c` with errno-preservation cases and `check_miniupnpd_nft_rule_callback.py` with source-contract checks. The workflow already compiles this test with GNU89, `-Werror`, ASan and UBSan, and already runs the checker; its path filters already include these files.
- Local host test: GNU89 `-Wall -Wextra -Werror` with ASan/UBSan passed. The native nftables Makefile build and exact-head Actions for 6bebc692de66ccde4a2936d686bd635d4b08f189 are not yet verified; do not infer them from earlier SHA results.
- Next first action: inspect exact-head `miniupnpd-nft-callback-stability` and require the complete `Makefile.linux_nft` build, builder policy regression, and callback source checker to pass. If any step fails, inspect the job log and repair that failure; meanwhile continue independent MiniUPnP/NAT-PMP source work.

---

## 2026-12-24 接力更新（修正 IPTC errno 测试 mock 分支）

- 父提交：9b180b6d9557360cdc7977982e3c056259f9a562；本次 harness 修正提交：6bebc692de66ccde4a2936d686bd635d4b08f189。
- exact config run #51386779126 在 `scripts/test_miniupnpd_iptc_errno.py` 连接阶段失败：legacy IPTC handle 变体缺 `iptc_replace_entry` 定义，链接报 undefined reference。原因是新增的 pointer-to-handle mock 被错误插入 `#ifdef IPTABLES_143`，而不是 `#else`。
- 已将 pointer-to-handle 版本移到 legacy `#else` 区域；value-handle 版本留在 `IPTABLES_143`。生产代码 errno 修复与 source checker 未导致本次失败。需要在新 SHA 验证两种变体实际编译运行。
- 9b180 exact push 的其它 workflows 当时仍 queued/in_progress，尤其 XY-C1 与 process inventory；本提交完成后回查精确 SHA。
- 下一任务：检查新 SHA MiniUPnP config-stability，若失败看真实 job log继续修复；通过后继续检查 nft `rule_set_*` builder 是否可能返回 NULL 并被无条件传给 netlink helper。
- 冻结备份 `backup/pre-plugin-overhaul-2026-11-14` 保持 `72f4f157a084f8184b9597ca5bf334b8080e5807`，不触碰。

---
## 2026-12-24 接力更新（IPTC 正向 update errno 保留）

- 父提交：1612a21c01697c1c4a884437b548fa81dea2d387；本次原子提交：6bebc692de66ccde4a2936d686bd635d4b08f189。
- 新缺陷：`update_rule_and_commit()` 在 iptc_init/replace/commit 失败时先调用 `iptc_strerror()` 与 `syslog()`，随后 `iptc_free()`；这些调用可能改写 errno。与已保护的 delete/insert/append helper 不同，该 update helper 没有捕获并还原错误，可能使 NAT-PMP 获得无关错误码。
- 现在分别在 init、replace、commit 失败分支即时保存 errno（无 errno 失败规范化为 EIO），诊断结束后在 return 前还原。`scripts/test_miniupnpd_iptc_errno.py` 增加 production helper 注入测试，覆盖 init/replace/commit、errno=0 和 success，并在 legacy 与 IPTABLES_143 两种签名下 GNU89 `-Werror` + ASan/UBSan 运行。checker 约束 save/log/free/restore 顺序。
- 下一项：检查本提交精确 SHA 的 MiniUPnP config-stability 和 IPTC errno 测试 Actions；FAIL 读取真实 logs。HTTPD run #51386180593 上次查询仍 in_progress，1612 SHA 的其它 workflows 多数 PASS，text-policy #51386180659 PASS。
- 后续继续审查 NFT replacement helper 的返回值/失败边界以及 lease-file rollback；不重复 NAT-PMP delete-first 审计。
- 冻结备份 `backup/pre-plugin-overhaul-2026-11-14` 保持 `72f4f157a084f8184b9597ca5bf334b8080e5807`，未触碰。

---
## 2026-12-24 接力更新（稳定 NAT-PMP 正向续租测试切片）

- 父提交：e33d60a7e135f931eccbfd0d6b973550a6b859be；本次 checker 修正提交：6bebc692de66ccde4a2936d686bd635d4b08f189。
- 正向续租测试现仅禁用 positive-lifetime 分支中的 delete-first；lifetime-zero RFC 显式删除仍然允许 `_upnp_delete_redir()`。本次把 renewal 切片锚点从过度转义的 `case 1:\\t` 改为稳定 `case 1:`，再定位该分支内的 `while(resp[3] == 0)`。
- e33d60a7... 已移除 NATPMP checker 中过期的 `miniupnpd_redirect_query_is_backend_error(r, errno)` assertion；真实生命周期零查询已另行断言 `lookup_result` fail-closed。
- e33d60a7... exact config #51386024997 和 HTTPD #51386025146 当时 in_progress。下一步检查本提交的 exact config/text-policy/XY-C1 Actions，失败按实际日志修复。
- 下一项源码审查仍为 IPTC 与 nft 正向 renew update / lease-file replacement 的双表一致性；不恢复 delete-first 逻辑。
- 冻结备份 `backup/pre-plugin-overhaul-2026-11-14` 保持 `72f4f157a084f8184b9597ca5bf334b8080e5807`，未触碰。

---
## 2026-12-24 接力更新（修正 IPTC helper 编译阻断）

- 父提交：6eb2e32c9e4aedab7150c2cc6d30447146d498de；本次修正提交：6bebc692de66ccde4a2936d686bd635d4b08f189。
- 发现父提交在 iptc_init_verify_and_append() 前生成了连续两个 static int，属于生产 C 文件语法错误。之前的 Python/ASan harness 只抽取 helper 函数体单独编译，因此漏掉声明前缀问题；父 SHA config-stability 虽 PASS，不能据此证明整个 IPTC 后端可编译。
- 已移除重复 static int，并把“不允许重复声明”加入 scripts/check_miniupnpd_iptables_errno.py。该 checker 已在 config-stability workflow 中运行。
- 父 SHA 6eb2e32c... exact Actions：miniupnpd config #51383059311 PASS；process inventory #51383059279 PASS；HTTPD #51383059328 PASS；XY-C1 #51383059359 与 NVRAM #51383059295 当时仍运行中，需回查最终状态。
- 下一项第一任务：立即检查本次修正 SHA 的 exact push Actions，尤其 XY-C1 firmware 是否捕获/通过生产 netfilter 编译；FAIL 按 job log 修复。随后可回到 NAT-PMP renewal add-failure old-mapping restore 的独立实现与失败回归。
- 冻结备份 backup/pre-plugin-overhaul-2026-11-14：72f4f157a084f8184b9597ca5bf334b8080e5807，保持未写入。

---
## 2026-12-24 接力更新（NAT-PMP 租约续期）

- 父提交：`f6334378115df856d736f33fd6ec2b7cca4d39b0`；本次原子提交：6bebc692de66ccde4a2936d686bd635d4b08f189。
- 冻结备份分支 `backup/pre-plugin-overhaul-2026-11-14` 保持不变：`72f4f157a084f8184b9597ca5bf334b8080e5807`。
- 本次修复：NAT-PMP 对同一内部地址/端口续租时，检查既有映射的 `get_redirect_rule()` 曾将旧租约截止时间写回新请求使用的 `timestamp`，导致新生命周期被旧 deadline 覆盖。查询现改传可选输出 `NULL`，保留续租前已计算的新 expiry。
- 回归保护：`scripts/check_miniupnpd_redirect_query.py` 检查 expiry 计算先于既有映射查询、查询不再传 `&timestamp`，且写入映射时仍使用新 expiry。变更路径由 `.github/workflows/miniupnpd-config-stability.yml` 覆盖；本提交 SHA 的 Actions 待确认，不能用父 SHA 结果代替。
- 父 SHA `f633437...` 的精确 push Actions：miniupnpd atomic configuration #51381095724 PASS；HTTPD #51381095688 PASS；process inventory #51381095675 PASS；NVRAM transaction #51381095785 PASS；XY-C1 firmware #51381095650 当时仍 in_progress（需要重新查询最终结果）。
- 下一项第一任务：检查本提交对应的 MiniUPnP config-stability Actions；FAIL 时按真实 job/log 修复，PENDING 时继续独立检查。随后审查 NAT-PMP 同端口替换路径在新映射创建失败时是否需要恢复被删除的旧映射，并为任何修复补充失败注入回归；不要重复已完成的 procfs、PCP PEER lookup errno 与 SOAP 714/backend-error 审计。
- 验证边界：源码修改及静态回归契约不等于编译或设备验证；L3 firmware 和 L4 router 状态需以对应 SHA 的实际 Actions/设备测试为准。

---

## 2026-12-23 接力更新（MiniUPnP 分配与 SOAP 错误处理）

- 当前 main：`589ffcdc406cfc1598bcea1d27ae66abc76708a8`；提交：`fix(natpmp): stage lifetime-zero deletions before mutation`。
- 最近功能验证目标 SHA：`589ffcdc406cfc1598bcea1d27ae66abc76708a8`。
- 最后一个提交文件：scripts/check_miniupnpd_redirect_query.py, trunk/user/miniupnpd/miniupnpd-2.x/miniupnpd_redirect_query_policy.h, trunk/user/miniupnpd/miniupnpd-2.x/natpmp.c, trunk/user/miniupnpd/miniupnpd-2.x/tests/miniupnpd_redirect_query_policy_test.c。
- 备份分支 `backup/pre-plugin-overhaul-2026-11-14`：`72f4f157a084f8184b9597ca5bf334b8080e5807`。
- 验证目标 SHA 的 Actions：
- XY-C1 Firmware Validation #51366964003: in_progress/none; Cross-build XY-C1 firmware: in_progress/none
- NVRAM transaction boundary audit #51366963992: in_progress/none; nvram-transaction-boundary: in_progress/none
- miniupnpd atomic configuration publication regression #51366963861: completed/success; miniupnpd-config-regression: completed/success
- MiniUPnP nftables rule callback ownership regression #51366963719: completed/success; nft-rule-callback: completed/success
- HTTPD Authentication and Security Regression #51366963645: completed/success; HTTPD authentication and disclosure policy: completed/success
- MiniUPnP network and lease text input safety #51366963863: completed/success; text-policy: completed/success
- MiniUPnP UDP datagram receive framing regression #51366964334: completed/success; udp-receive: completed/success
- Process lifecycle inventory - 589ffcdc406cfc1598bcea1d27ae66abc76708a8 #51366963676: completed/success; inventory: completed/success
- 本会话新增/修正：backend 规则查询将完整 miss 与 EIO 分开；NAT-PMP 遇到未知本机端口/防火墙状态 fail closed；端口占用扫描包含 PCP peer SNAT；UPnP device-description 的负 mapping count clamp 为 0；Tomato `DeletePortMapping` 将后端查询故障与 714 no-entry 区分。
- 已知历史验证仍只适用于其 SHA：`72301bc8ce7a1b9a4fe34ce1f15c69d3d59049b4` 的 NFT callback/native compile-link workflow PASS。不得外推到本次 SHA。
- 下一任务：先依据上方 exact-SHA Actions 日志修复失败项；然后审查 `portinuse.c` 本机 procfs/socket scan 的打开、读取和解析失败是否都返回 unknown；检查 PCP peer allocator 的枚举终止是否严格识别 ENOENT；最后验证 Tomato DeletePortMapping 的 count/delete 事务与回滚。对 pending workflow 继续独立任务，不等待。
- 不要把 source guard 或 helper test 的 PASS 描述为 native build、XY-C1/TRX 或路由器 L4 PASS。


<!-- SESSION-UPDATE-2026-12-23-R67 -->
# 2026-12-23 Session Handoff (R67; legacy libiptc errno classification)

# Cross-session execution mandate
- Continue the same repository engineering effort across GPT conversations; recover once, then execute the next concrete task without repeating completed audits.
- Every multi-file logical change must land as one atomic main commit: create all blobs, one complete tree and one commit, then update main with the expected parent SHA and force disabled. Never create partial per-file commits or force-push.
- Keep implementation, regression tests and exact-head Actions ahead of repeated analysis or status narration. A pending Action does not block independent work.
- Before context exhaustion, complete a safe independently testable slice, inspect the exact commit/CI state, and leave the next GPT a precise first action and honest validation boundary.

## Mandatory handoff checkpoint
- Every session MUST inspect the live repository state before ending: verify main, active source baseline, relevant exact-head Actions, validation gaps, blockers and the next concrete action.
- The checkpoint is mandatory; a document edit is conditional. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.
- A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information when it changes validation boundaries or the next action. Record its run ID, exact head SHA and concise evidence.

## Continuous execution rules
- Main-only development. Frozen backup remains immutable. No dev branches, PRs, force-pushes, archive merges or partial per-file commits.
- Each logical change: create all blobs, one complete tree, one commit, then update main with `force:false` and the expected current SHA.
- PENDING Actions do not block independent tasks. Never claim background work or overstate exact-SHA validation.

## Current repository state
- Repository: `Arlene206/padavan-4.4-2`.
- Parent: `72301bc8ce7a1b9a4fe34ce1f15c69d3d59049b4`; 6bebc692de66ccde4a2936d686bd635d4b08f189 classifies legacy libiptc lookup failures separately from valid mapping misses and adds a source-contract checker.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify.
- Main-only development.

## Active task and validation

### Legacy libiptc getter errno contract — source/checker slice committed; exact-head validation pending
- `get_nat_redirect_rule()` and `get_redirect_rule_by_index()` clear stale errno before table access, preserve libiptc failure errno (falling back to EIO), and set ENOENT only for a completed lookup with no matching rule.
- Added `scripts/check_miniupnpd_iptables_errno.py` and added the backend/checker to config-stability path filters and validation.
- The PCP mapping creation guard and non-negative description count are in the immediately preceding main commit; this commit builds on that shared ENOENT-versus-backend-error contract.
- No local native compile, firmware build or hardware test is claimed. Exact-head GitHub Actions for 6bebc692de66ccde4a2936d686bd635d4b08f189 are pending.

## Exact first action for next GPT
1. Fetch live main and inspect exact-head config-stability and nft callback workflows. Require the redirect error policy test/checker, libiptc errno checker, full native nft compile/link and all GNU89 sanitizer regressions to PASS.
2. Continue the remaining call-site audit: make `port_in_use()` conservative on procfs and firewall lookup failures; stage NAT-PMP lifetime-zero deletions before mutating; preserve Tomato delete marker on listing/index/delete backend failures; complete PCP peer error paths.
3. Add focused regression assertions and source checkers, extend config-stability paths to all changed consumers, and commit each complete logical change as one tree.
4. Keep backup frozen and do not transfer historical exact-SHA firmware results to the current head.

## Verification boundary
- 6bebc692de66ccde4a2936d686bd635d4b08f189 is not yet validated by exact-head Actions.
- No local native build or router test is claimed. No current firmware L3/L4 result.

## Closed exact-source xTun slice
- `378994b853edcff3849180670ea6f80ef6eb3d31` guards optional DNS route lookup/addition when `XTUN_DNS` is empty; the mandatory tunnel default route remains.
- `d464bc79f4d2d02b7914d180d3eda52bb360e4dc` detects full/partial blacklist read failures before applying any ACL entries.
- `9ac24af49f105b30208fbeb836efb154dfd01433` replaces the in-memory shell snapshot with a private PID-scoped temporary file, preserving bounded memory and cleaning the file on read/cleanup paths.
- Exact `push` Actions for source SHA `9ac24af49f105b30208fbeb836efb154dfd01433`:
  - xTun lifecycle and rollback #48786906217: SUCCESS; shell syntax and startup/rollback regression steps passed.
  - Process lifecycle inventory #48786906239: SUCCESS; exact-main inventory guard and artifact publication passed. This is an inventory workflow, not a claim that it ran the full process lifecycle regression suite.
  - XY-C1 Firmware Validation #48786906196: SUCCESS; the job's host regression steps, `Build XY-C1`, `Verify TRX output` and artifact upload all passed on this exact SHA.
- Firmware CI L3 is VERIFIED for source SHA `9ac24af...`. Physical-router L4 remains NOT VERIFIED. Do not rerun or re-audit this closed xTun slice absent new evidence.

## Previously closed slices
- DDNSTO executable identity: production `60d7d13e31eedf2a1fa4c4a308bf2f72b749b340`, test descendant `10d3833abde74925734764f267f21cff34cbe71d`; lifecycle #48260177231 and Process inventory #48260177245 passed on the test descendant; XY-C1 #48259889154 passed Build/TRX/artifact on the production SHA. L3 applies only to that production SHA; router L4 not verified.
- IPTV bridge readiness: production `1a9f74aec0aadae4cc0e21a6fa53d44b99f79515`; Process #48780261130 and AI handoff #48780442104 passed; XY-C1 #48778365064 passed Build/TRX/artifact on that production SHA. L3 applies only to that SHA; router L4 not verified.
- Ralink IAPP: product source `46500bf82774dc6c9fe1c9bcbe30f3f0727995a0`; lifecycle #47651174791, signal-safety #47651174833, Process #47651174767, AI #47651174775 and XY-C1 #47651174784 all PASS. XY-C1 Build/TRX/artifact passed on that exact SHA; current main retains identical IAPP source/checker/workflow blobs. Firmware L3 is VERIFIED for this slice; physical roaming/L4 NOT VERIFIED.
- Do not repeat the closed IPTV, DDNSTO, xTun, Ralink IAPP or previously completed wireless reviews absent new evidence.

## Bounded review completed in this session
- Traced `rc.c:init_router()` startup status aggregation: required early gates remain fatal; optional module/service and later boot-step results are accumulated with `rc_first_service_start_status()`; firewall/WAN gates block unsafe WAN startup. No new reproducible caller-backed defect was established in this bounded path.
- Checked the networkmap start/stop/restart call path in `services.c`: tri-state process inventory, bounded detached-child readiness probes, identity-bound refresh, and the networkmap lifecycle lock are present. No reproducible defect was established; do not repeat this review.
- Checked the DNSMasq consumers encountered in `net_wan.c` resolver refresh and `net_lan.c` LAN restart: both use `dnsmasq_process_status()` and distinguish UNKNOWN from ABSENT before destructive/reload follow-up.
- `services_ex.c:is_dns_dhcpd_run()` remains a legacy Boolean adapter over `pids("dnsmasq")`. Its underlying `pids_presence_legacy_boolean()` returns false only for confirmed ABSENT and true for UNKNOWN, so procfs/allocation failures cannot masquerade as a stopped daemon. No fail-open defect was established; no API change was made. GitHub code search is incomplete and is not used to claim that the helper has no callers.
- Traced Inadyn/DDNS start, rollback, regular update and manual-update flows in `services_ex.c` with `inadyn_daemon_policy.h` and its regression tests. UNKNOWN inventory aborts, signals are sent only to validated captured identities, config publication is snapshotted and rollback preserves the first error. No reproducible defect was established in this bounded path.
- Reviewed WDS/APCLI cleanup, APCLI WAN transition reconciliation and DBDC peer restore branches in net_wifi.c, plus wireless_restart_policy.h, its tests and the wireless CI workflows. No runtime defect was established in the bounded source review; added a separate DBDC production compile matrix because the earlier workflows did not compile those gated paths.
- VPN server follow-up found two concrete special-name collisions:
  - A literal `*` in `vpns_user_xN` was accepted by the uniqueness validator, but PPPD 2.4.7 treats the exact CHAP client field `*` as a wildcard for every peer. Rejected and regression-tested in `909c56b...`.
  - A literal `DEFAULT` could be used as an OpenVPN CCD filename. OpenVPN 2.5.10 loads that reserved file for authenticated clients without a matching per-client CCD. The new `openvpn_ccd_name_policy.h` rejects it before route parsing/publication; its host regression is wired into VPN server stability CI.

## Aria2 BusyBox applet mismatch
- Production file `trunk/user/aria2/aria.sh` previously captured NUL-delimited argv via `od -A n -v -t x1`. The shipped BusyBox config disables OD and enables HEXDUMP, so a live managed process returned UNKNOWN rather than a validated identity on target firmware.
- This session changes only the cmdline byte dumper to `hexdump -v -e '1/1 "%02x"'`; the parser and fail-closed status mapping are otherwise unchanged.
- `trunk/user/aria2/tests/aria2_process_identity.sh` now injects a hexdump test double which validates `-v -e '1/1 "%02x"'` and confirms it receives procfs cmdline paths. Host od is confined to the test double. `scripts/check_aria2_process_identity.py` asserts CONFIG_HEXDUMP=y, CONFIG_OD disabled, source uses hexdump and workflow filters include the board config.
- Exact-head Aria2 Actions are pending until the new push completes. Host regression is not a target firmware runtime test.

## DBDC production compile coverage added
- Board configuration inspection confirmed `JCG-836PRO/board.mk` selects `BOARD_MT7615_DBDC` and `JCG-Q10Pro/board.mk` selects `BOARD_MT7915_DBDC`; both have matching firmware templates and board headers.
- The existing full firmware build path only built `XY-C1`, whose board configuration does not enable either DBDC define. Existing wireless restart CI compiles host-side policy tests and checks source structure, but does not compile the DBDC-gated production `net_wifi.c` translation unit.
- Added `.github/workflows/wireless-dbdc-build.yml`: a push/PR/manual matrix performs full cross-firmware builds for one representative target per chipset family (`JCG-836PRO`, `JCG-Q10Pro`) using the repository's `mipsel-linux-musl` toolchain, validates that each selected board config actually contains its expected define, checks the produced RC binary/TRX, and publishes the TRX artifacts.
- This is a CI coverage improvement, not a firmware-source fix. No DBDC target build has been claimed until the new exact-SHA Actions jobs complete.
- The final R44 handoff validator run #51323765104 passed on `62f98ceb6ab3266be1849f7c995abd8608bffa2f`; this resolved both earlier documentation-contract failures.



## DBDC storage-disabled RC link fix
- DBDC JCG-Q10Pro build #51329004986 failed at RC link with `undefined reference to stop_ftpsamba`. Its product had no `USE_STORAGE`, so `services_stor.o` was not part of the link, but the CLI dispatch still referenced the storage-only function.
- This commit wraps that one `rc.c` dispatch in `#if defined (USE_STORAGE)` and extends the DBDC source checker to protect the preprocessor boundary. Exact new DBDC build required to verify RC link and downstream TRX/artifact steps.

## DBDC cross-build failure and build-system repair
- The first failure was toolchain compatibility: DBDC run #51324741958 on `b4d6d452bfe6652262b6f9df9ab87718df5fe331` stopped in Mbed TLS 2.28.8 configuration because CMake 4 removed compatibility below 3.5. Added `-DCMAKE_POLICY_VERSION_MINIMUM=3.5` in `trunk/libs/mbedtls/Makefile` in commit `a6f655e57953a3e95a062daada36afdc46e23a82`.
- Exact run #51327065160 on `a6f655e...` confirmed that repair, then both DBDC targets exposed the optional SmartDNS callback compile defect fixed in `207b19931c5e05a9045b03b02cb4a1e091626681`.
- Latest exact-source run #51329004986 on `207b199...`: both matrix legs passed the optional callback source check and remained in cross-build. At the last poll neither had reached RC/TRX verification or artifact upload. Continue to check both jobs and their logs until terminal.
- XY-C1 run #51329004730 on `207b199...` subsequently completed Build, TRX verification and artifact publication successfully.
- None of these checks proves physical hardware behavior. No local MIPS/uClibc build or physical-router L4 test is claimed.

## Exact first action for the next GPT
1. Poll the new exact-main Aria2 executable-identity workflow after checker-scope correction. Require shell syntax, `check_aria2_process_identity.py` and the complete Aria2 lifecycle/PID-reuse regression to pass. If it fails, inspect the failing step/log and repair the implementation or assertion; do not treat the host hexdump double as a target BusyBox runtime test.
2. Check the new exact-main DBDC run triggered by the `rc.c`/checker change. Require JCG-Q10Pro to link RC successfully past the former `stop_ftpsamba` error, and check JCG-836PRO's terminal result; investigate the legacy Automake diagnostic only if it is a terminal failure.
3. XY-C1 #51329004730 on `207b199...` is already Build/TRX/artifact PASS. Exact new-source run #51331320191 on `0ea3e091...` is in progress at Build XY-C1; require its same-SHA Build/TRX/artifact to pass before claiming firmware L3 for the Aria2 change. Physical-router L4 remains NOT VERIFIED.
4. Continue with a distinct caller-backed P1 defect after these checks. Do not repeat the bounded PID1, networkmap, DNSMasq, Inadyn, WDS/APCLI, WAN-stop, VPN reserved-name, xTun, IPTV, DDNSTO or IAPP reviews without new evidence. Before each write, refresh main/tree and target blobs, then use one complete Git tree, one atomic commit and a non-forced expected-SHA update.

## Verification boundary
- Current Aria2 source change replaces unavailable `od` with firmware-configured `hexdump` in the cmdline identity path. The host regression now checks exact option/format argv through a test double and the source checker verifies target BusyBox configuration. Exact-head Actions have not yet run; target runtime remains NOT VERIFIED.
- Product commit `207b19931c5e05a9045b03b02cb4a1e091626681`: XY-C1 #51329004730 PASS includes Build XY-C1, TRX verification and artifact upload. Process lifecycle #51329004756 and NVRAM #51329005061 PASS; AI handoff #51329004746 and workflow-size guard #51329005225 PASS.
- DBDC run #51329004986 on `207b199...`: both JCG-Q10Pro/MT7915 and JCG-836PRO/MT7615 passed the optional callback source guard, but both cross-build steps were still IN_PROGRESS; TRX verification and artifact upload were PENDING. DBDC L3 is NOT VERIFIED.
- Ralink IAPP L3 is VERIFIED only for product SHA `46500bf82774dc6c9fe1c9bcbe30f3f0727995a0`; its lifecycle, signal safety, process, AI and XY-C1 Build/TRX/artifact checks passed.
- OpenVPN reserved CCD product source `fdd154d86d7a8c7ab720e89d7f6e405c3b7a9be8` passed VPN server lifecycle, OpenVPN client staging, process inventory and AI handoff; XY-C1 and NVRAM were pending at the last observation.
- PPP wildcard product source `909c56b581cc2dda9f533d8295058b4bc0019031` passed VPN lifecycle, AI handoff and XY-C1 Build/TRX/artifact. Firmware L3 applies to that SHA only.
- No local checkout, independent local compile, MIPS/uClibc cross-compile or physical-router test was performed in this session. Firmware L3 for the new Aria2 code is NOT VERIFIED until exact-source production Build/TRX/artifact passes. Physical-router L4 remains NOT VERIFIED.

## Project records
- `REFACTOR_ROADMAP.md` remains the dashboard and priority queue; preserve its module matrix and hard size limit.
- `dev_log.md` is newest-first. Follow its complete dated-entry and archive-index rules when appending a genuine engineering milestone.


## 2026-12-23 session continuation

- Repository: `Arlene206/padavan-4.4-2`.
- Main at start of this handoff update: `9408303572c03c5413a1708d25c53f7ee5e9dcc8`.
- Backup branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807` (no update made in this session).
- This session added nftables-native build validation to `.github/workflows/miniupnpd-nft-callback-stability.yml` (commit `41ef9075a2ec5d638f305c3db3bc7ab762d0056a`) and subsequently hardened the nft rule parser: pointer/length checks, register-type validation, OIF classification, safe memcpy, and per-rule rejection for unsupported expressions. The latest parser/source and shared-header corrections are part of the current main history; inspect current `nftnlrdr_misc.c`, `nftnlrdr_misc.h`, and the exact current native build log before any further parser changes.
- Exact-SHA nft callback workflow: Run #51349289403: completed/failure (undefined)
- Latest native build investigation: Native build run #51349289403: completed/failure, SHA 9408303572c03c5413a1708d25c53f7ee5e9dcc8.
nft-rule-callback (job 158640428559):
2026-12-23T13:55:52.5595034Z netfilter_nft/nftnlrdr_misc.c:249:16: error: implicit declaration of function ‘nft_rule_expr_get_u32’; did you mean ‘nftnl_expr_get_u32’? [-Wimplicit-function-declaration]
2026-12-23T13:55:52.5607271Z netfilter_nft/nftnlrdr_misc.c:249:41: error: ‘NFT_EXPR_IMM_DREG’ undeclared (first use in this function); did you mean ‘NFTNL_EXPR_IMM_DREG’?
2026-12-23T13:55:52.5618596Z netfilter_nft/nftnlrdr_misc.c:252:52: error: ‘NFT_EXPR_IMM_VERDICT’ undeclared (first use in this function); did you mean ‘NFTNL_EXPR_IMM_VERDICT’?
2026-12-23T13:55:52.5628705Z netfilter_nft/nftnlrdr_misc.c:254:40: error: implicit declaration of function ‘nft_rule_expr_get’; did you mean ‘nftnl_expr_get’? [-Wimplicit-function-declaration]
2026-12-23T13:55:52.5639742Z netfilter_nft/nftnlrdr_misc.c:255:58: error: ‘NFT_EXPR_IMM_DATA’ undeclared (first use in this function); did you mean ‘NFTNL_EXPR_IMM_DATA’?
2026-12-23T13:55:52.5650573Z netfilter_nft/nftnlrdr_misc.c:266:20: error: implicit declaration of function ‘nft_rule_expr_get_u64’; did you mean ‘nftnl_expr_get_u64’? [-Wimplicit-function-declaration]
2026-12-23T13:55:52.5661455Z netfilter_nft/nftnlrdr_misc.c:266:45: error: ‘NFT_EXPR_CTR_BYTES’ undeclared (first use in this function); did you mean ‘NFTNL_EXPR_CTR_BYTES’?
2026-12-23T13:55:52.5672011Z netfilter_nft/nftnlrdr_misc.c:267:47: error: ‘NFT_EXPR_CTR_PACKETS’ undeclared (first use in this function); did you mean ‘NFTNL_EXPR_CTR_PACKETS’?
2026-12-23T13:55:52.5685123Z netfilter_nft/nftnlrdr_misc.c:275:49: error: ‘NFT_EXPR_META_KEY’ undeclared (first use in this function); did you mean ‘NFTNL_EXPR_META_KEY’?
2026-12-23T13:55:52.5696544Z netfilter_nft/nftnlrdr_misc.c:276:50: error: ‘NFT_EXPR_META_DREG’ undeclared (first use in this function); did you mean ‘NFTNL_EXPR_META_DREG’?
2026-12-23T13:55:52.5710048Z netfilter_nft/nftnlrdr_misc.c:303:48: error: ‘NFT_EXPR_NAT_TYPE’ undeclared (first use in this function); did you mean ‘NFTNL_EXPR_NAT_TYPE’?
2026-12-23T13:55:52.5720491Z netfilter_nft/nftnlrdr_misc.c:304:46: error: ‘NFT_EXPR_NAT_FAMILY’ undeclared (first use in this function); did you mean ‘NFTNL_EXPR_NAT_FAMILY’?
2026-12-23T13:55:52.5728455Z netfilter_nft/nftnlrdr_misc.c:305:49: error: ‘NFT_EXPR_NAT_REG_ADDR_MIN’ undeclared (first use in this function); did you mean ‘NFTNL_EXPR_NAT_REG_ADDR_MIN’?
2026-12-23T13:55:52.5736316Z netfilter_nft/nftnlrdr_misc.c:306:49: error: ‘NFT_EXPR_NAT_REG_ADDR_MAX’ undeclared (first use in this function); did you mean ‘NFTNL_EXPR_NAT_REG_ADDR_MAX’?
2026-12-23T13:55:52.5743545Z netfilter_nft/nftnlrdr_misc.c:307:50: error: ‘NFT_EXPR_NAT_REG_PROTO_MIN’ undeclared (first use in this function); did you mean ‘NFTNL_EXPR_NAT_REG_PROTO_MIN’?
2026-12-23T13:55:52.5751135Z netfilter_nft/nftnlrdr_misc.c:308:50: error: ‘NFT_EXPR_NAT_REG_PROTO_MAX’ undeclared (first use in this function); did you mean ‘NFTNL_EXPR_NAT_REG_PROTO_MAX’?
2026-12-23T13:55:52.5764016Z netfilter_nft/nftnlrdr_misc.c:337:41: error: ‘NFT_EXPR_PAYLOAD_DREG’ undeclared (first use in this function); did you mean ‘NFTNL_EXPR_PAYLOAD_DREG’?
2026-12-23T13:55:52.5773709Z netfilter_nft/nftnlrdr_misc.c:338:41: error: ‘NFT_EXPR_PAYLOAD_BASE’ undeclared (first use in this function); did you mean ‘NFTNL_EXPR_PAYLOAD_BASE’?
2026-12-23T13:55:52.5782533Z netfilter_nft/nftnlrdr_misc.c:339:43: error: ‘NFT_EXPR_PAYLOAD_OFFSET’ undeclared (first use in this function); did you mean ‘NFTNL_EXPR_PAYLOAD_OFFSET’?
2026-12-23T13:55:52.5792853Z netfilter_nft/nftnlrdr_misc.c:340:40: error: ‘NFT_EXPR_PAYLOAD_LEN’ undeclared (first use in this function); did you mean ‘NFTNL_EXPR_PAYLOAD_LEN’?
2026-12-23T13:55:52.5807308Z netfilter_nft/nftnlrdr_misc.c:391:49: error: ‘NFT_EXPR_CMP_DATA’ undeclared (first use in this function); did you mean ‘NFTNL_EXPR_CMP_DATA’?
2026-12-23T13:55:52.5818104Z netfilter_nft/nftnlrdr_misc.c:392:41: error: ‘NFT_EXPR_CMP_SREG’ undeclared (first use in this function); did you mean ‘NFTNL_EXPR_CMP_SREG’?
2026-12-23T13:55:52.5828883Z netfilter_nft/nftnlrdr_misc.c:393:39: error: ‘NFT_EXPR_CMP_OP’ undeclared (first use in this function); did you mean ‘NFTNL_EXPR_CMP_OP’?
2026-12-23T13:55:52.5841405Z netfilter_nft/nftnlrdr_misc.c:463:33: error: implicit declaration of function ‘nft_rule_expr_get_str’; did you mean ‘nftnl_expr_get_str’? [-Wimplicit-function-declaration]
2026-12-23T13:55:52.5860846Z netfilter_nft/nftnlrdr_misc.c:464:55: error: ‘NFT_RULE_EXPR_ATTR_NAME’ undeclared (first use in this function); did you mean ‘NFTNL_EXPR_MT_NAME’?
2026-12-23T13:55:52.5869581Z netfilter_nft/nftnlrdr_misc.c:472:32: error: passing argument 1 of ‘parse_rule_cmp’ from incompatible pointer type [-Wincompatible-pointer-types]
2026-12-23T13:55:52.5877249Z netfilter_nft/nftnlrdr_misc.c:474:32: error: passing argument 1 of ‘parse_rule_nat’ from incompatible pointer type [-Wincompatible-pointer-types]
2026-12-23T13:55:52.5882000Z netfilter_nft/nftnlrdr_misc.c:476:33: error: passing argument 1 of ‘parse_rule_meta’ from incompatible pointer type [-Wincompatible-pointer-types]
2026-12-23T13:55:52.5887037Z netfilter_nft/nftnlrdr_misc.c:478:36: error: passing argument 1 of ‘parse_rule_counter’ from incompatible pointer type [-Wincompatible-pointer-types]
2026-12-23T13:55:52.5891892Z netfilter_nft/nftnlrdr_misc.c:480:36: error: passing argument 1 of ‘parse_rule_payload’ from incompatible pointer type [-Wincompatible-pointer-types]
2026-12-23T13:55:52.5896886Z netfilter_nft/nftnlrdr_misc.c:482:38: error: passing argument 1 of ‘parse_rule_immediate’ from incompatible pointer type [-Wincompatible-pointer-types]
2026-12-23T13:55:52.5902531Z netfilter_nft/nftnlrdr_misc.c:510:13: error: implicit declaration of function ‘nft_rule_alloc’; did you mean ‘nftnl_rule_alloc’? [-Wimplicit-function-declaration]
2026-12-23T13:55:52.5905041Z netfilter_nft/nftnlrdr_misc.c:510:11: error: assignment to ‘struct nft_rule *’ from ‘int’ makes pointer from integer without a cast [-Wint-conversion]
2026-12-23T13:55:52.5907122Z netfilter_nft/nftnlrdr_misc.c:517:13: error: implicit declaration of function ‘nft_rule_nlmsg_parse’; did you mean ‘nftnl_rule_nlmsg_parse’? [-Wimplicit-function-declaration]
2026-12-23T13:55:52.5913442Z netfilter_nft/nftnlrdr_misc.c:524:31: error: implicit declaration of function ‘nft_rule_attr_get_data’; did you mean ‘nftnl_rule_get_data’? [-Wimplicit-function-declaration]
- Do not mark the nftables backend as build-verified until `make -f Makefile.linux_nft miniupnpd` passes on a current SHA. The native compile step was added specifically because standalone policy tests/source contracts do not compile production backend code.
- First task for the next session: fetch current `main`; check the newest exact-SHA `miniupnpd-nft-callback-stability` run and resolve any remaining compiler diagnostics from the native build; rerun exact-SHA Actions. Then continue the broader source audit. No force-pushes or branch rewrites.


## 2026-12-23 session continuation — redirect cleanup reliability

Base main at the start of this handoff update: `39bd239e5bc1ec61aa7bf14a21ca61b98c0ef1dc`. The backup branch remains untouched at `72f4f157a084f8184b9597ca5bf334b8080e5807`.

### Changes committed
- `9f1f26bea7dc1b72d4defa13881242014487336c`: treat negative mapping lookups with errno 0 as backend errors; update keyed/indexed query wrappers; make Tomato `DeletePortMapping` preflight existence in every mode and distinguish explicit ENOENT from backend failure.
- `9b695b00349bcbb23c4f72ea30ad28bb0f5763c9` and `74e3e1bf03efbdfe5a30affb5185b8c4ecae5f04`: synchronize the SOAP and nft-cache source checkers with the stricter lookup/delete contracts.
- `5d1f997cdb54091126eea2050190ffb75601cac4`: fail closed when a primary or PCP PEER rule snapshot lookup fails without an explicit ENOENT.
- `793a3d7fc9e2b55abb6f26f822ffa8159ac042bc`: make incomplete/failed expiry cleanup retry after 60 seconds without postponing an earlier known lease expiry; preserve expired entries in the temporary snapshot when delete fails; capture ENOMEM/EIO; and free the linked list returned by the standalone expiry sweep in `miniupnpd.c`. Added saturating retry-timestamp policy tests and checker coverage. Both IPTC and nft Makefiles now track the cleanup policy header.
- `9d5c9d9afff9bcedfe73c8971b7d311e7bf27d13`: update the snapshot-OOM checker for the new retry contract.
- `b696360440e530d842327e72f046564bf728dfd4`: update the text-policy checker for the clock validation now occurring before the first snapshot allocation.

### Verification
- Exact-SHA MiniUPnP nft callback run #51376731067 on `793a3d7`: PASS, including the full native `Makefile.linux_nft` miniupnpd build and all nft parser/cache/callback regressions.
- Exact-SHA miniupnpd atomic configuration run #51377013407 on `9d5c9d9`: PASS. The cleanup-status C regression with ASan/UBSan passed on the preceding source SHA; the first run's only failure was the stale OOM source checker, corrected in `9d5c9d9`.
- Exact-SHA network/lease text safety run #51377366382 on `b696360`: PASS. The parent run failed only because the checker still expected `free(tmp)` in the clock-failure branch after allocation had been moved below clock validation.
- Exact-SHA XY-C1 firmware run #51377013146 on `9d5c9d9`: PASS.
- Exact-SHA nft callback run #51377523526 on `b19a7eb`: PASS, including the full native nftables target build.
- Exact-SHA process lifecycle inventory run #51377523731 on `b19a7eb`: PASS.
- At the time of this update, NVRAM transaction audit #51377523479 and XY-C1 firmware validation #51377523356 for `b19a7eb` were still IN_PROGRESS. Re-check them; do not record them as PASS until completed.
- No local full firmware build was claimed outside the Actions results above.

### Next session — first action
Fetch the live `main` ref rather than assuming the SHA above (other sessions continue pushing concurrently). Check exact-head status for NVRAM run #51377523479 and XY-C1 run #51377523356; investigate any failures and continue independent source work while they are pending. Native nftables compilation is now verified on `b19a7eb`; reopen that parser only for a new reproducible defect. Keep `backup/pre-plugin-overhaul-2026-11-14` frozen.
