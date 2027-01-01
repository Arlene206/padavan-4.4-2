# Cross-session execution mandate

## Current engineering baseline

- Source baseline: 18ce03a4b04db049e9c1b64bb5519baac742dd8d. This documentation checkpoint is a child commit and changes no production source. Frozen backup backup/pre-plugin-overhaul-2026-11-14 remains 72f4f157a084f8184b9597ca5bf334b8080e5807; immutable and read-only.
- Firewall Startup work: e2d432a added independent RWFS/USB-storage Optware firewall-revoke probes and GNU89 policy tests. 03b60bf and 7c9a551 aligned the Python source contract; 5708aab added positive/extreme-status and empty-list errno cases. Exact Firewall Startup run #53197862869 on 5708aab PASS; HTTPD #53197862760, MiniUPnP #53197862666, AP/router #53197862767, and Process lifecycle inventory #53197862746 also PASS on that exact SHA. Earlier stale-contract failures #53197066085 (e2d432a) and #53197302276 (03b60bf) were corrected; Firewall Startup #53197399442 and HTTPD #53197399395 PASS on 7c9a551.
- Service lifecycle errno correction: 5969e5091d2c419d19e36e08cce3fd20f85250a4 changes service_lifecycle_probe_targets() to preserve the primary errno across release of its temporary snapshot when exact-identity validation returns UNKNOWN or the second absence confirmation returns CHANGED/FAILED. The old release callback could overwrite EACCES/EAGAIN with its own errno. Test follow-up 18ce03a4b04db049e9c1b64bb5519baac742dd8d makes this deterministic: the injected release callback sets EBUSY while the probe must still report EACCES or EAGAIN. The test workflow uses GNU89, ASan and UBSan.
- Service lifecycle exact-head validation: #53198028884 on 5969e509 PASS (compile, sanitizer runtime, and inline source contract). On latest source/test head 18ce03a, exact Service lifecycle ESRCH run #53198143190 was IN_PROGRESS at checkpoint. Process inventory/fail-closed #53198143157 was QUEUED; process lifecycle inventory #53198143171 IN_PROGRESS; XY-C1 #53198143183 IN_PROGRESS; AP/router #53198143239, LLTD #53198143159, HTTPD #53198143199, AI docs #53198143200 and workflow-size guard #53198143210 IN_PROGRESS. NVRAM boundary audit #53198143297 was PENDING. Verify exact head_sha when polling.
- Other firmware checks: XY-C1 #53197862647 completed SUCCESS on 5708aab; its Build XY-C1, TRX verification and artifact steps were part of that run, but later production source changed in 5969e509, so it does not validate current main. Wireless DBDC #53198028794 and XY-C1 #53198028804 were IN_PROGRESS on 5969e509 at last poll; the later test-only 18ce03a correction does not change production source, but check the current exact run set.
- GPIO and RC LED regressions passed on older recorded SHAs: GPIO scanner #53195805655 on aef17c8 and #53195897475 on 3b936f5; RC LED boot #53195805621 on aef17c8. These are not current-source build evidence.
- No local checkout/cross-toolchain or physical router is available. No current-main TRX/artifact L3 or hardware L4 result is claimed.

## Active task

### Verify service lifecycle snapshot-release errno fix

The first code change is committed at 5969e509; test-contract tightening is committed at 18ce03a. In service_lifecycle_probe_targets(), the current inventory can be ABSENT, then exact-generation validation can return UNKNOWN/EACCES or the second absence confirmation can return CHANGED/EAGAIN. Releasing the temporary snapshot invokes the configured release callback, which may mutate errno. The return enum stayed correct but the errno contract was lost. Both error paths now capture and restore the primary errno around release.

Do not report the 18ce exact-head test as PASS until #53198143190 completes. The earlier #53198028884 PASS on 5969e509 covered the initial implementation and first injected test, but not the strengthened release-callback test added on 18ce03a.

## Verification boundary

- 5969e509: Service lifecycle ESRCH regression #53198028884 PASS, including GNU89 compilation, ASan/UBSan execution and workflow source-contract checks.
- 18ce03a: Service lifecycle ESRCH #53198143190 IN_PROGRESS at checkpoint; Process inventory/fail-closed #53198143157 QUEUED; inventory audit #53198143171 IN_PROGRESS. Poll exact runs and check head_sha.
- XY-C1 #53197862647 PASS on 5708aab but superseded by production-source changes in 5969e509. XY-C1 #53198028804 and DBDC #53198028794 were IN_PROGRESS on 5969e509. Do not claim current-main L3 until Build XY-C1, TRX verification and artifact upload all succeed on one exact production-source SHA; L4 remains unverified.
- No local C/Python tests or firmware build are claimed. Completed tests above ran in GitHub Actions.

## Exact first action for the next session

1. Fetch live main and the frozen backup refs; use the live main SHA rather than assuming this note is still the tip.
2. Poll #53198143190 first; if FAIL, inspect its first failing step and job logs. Then poll #53198143157, #53198143171, #53198143183 and current exact-head DBDC/XY runs. Continue independent work while jobs remain pending.
3. Once the errno regression is green, continue an evidence-backed caller-specific P1 from REFACTOR_ROADMAP.md, preferably a distinct RC/PID1/service-lifecycle or network result-propagation gap. Do not repeat completed WAN/DHCP/WINS identity reviews, GPIO/RC LED work, or the snapshot-release errno paths just fixed.
4. Keep one logical source/test/checker/workflow change per atomic tree/commit. Build every blob and one complete tree from the exact live main parent; update main non-forced with expected_sha. Never force-push or publish per-file partial commits.
5. Before the next handoff, record the actual current main SHA, relevant exact-head run IDs/statuses, tested code paths and L3/L4 gaps.

## Continuous execution rules

- Develop on main only. One logical slice, one atomic Git tree and commit, one expected-SHA non-forced ref update.
- PENDING does not block independent work; diagnose FAIL from the first causal step.
- Preserve the frozen backup and historical archives byte-for-byte.
- No local test, cross-build, firmware artifact or hardware result may be claimed unless actually performed.
