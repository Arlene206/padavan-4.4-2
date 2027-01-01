# Cross-session execution mandate

## Current repository state

- Production/test baseline: `c34c4f099213572e6cc0e534af429b6118840fc4`. Live `main` before this documentation checkpoint: `5eb85a7b1e02917917986a89560138f15f5a068c`; this revision is documentation-only.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; preserved, immutable and read-only.
- The work session followed the repository startup and handoff protocol, checked the branch refs once, and used exact-SHA Actions for verification. Additional concurrent work may move `main`; always fetch the live ref before any new edit.
- No local checkout, cross-toolchain or physical router was available. No local build/test or hardware L4 result is claimed.

## Completed source slices

### Firewall authorization and result propagation

- `e2d432a` introduced independent RWFS and USB-storage Optware firewall-revoke probes, with error-collecting aggregation and GNU89 regression tests. Follow-up checker commits `03b60bf` and `7c9a551`, and errno boundary tests in `5708aab`, aligned the verification contract.
- `39afa78` preserves the original `doSystem()` errno in the core firewall restore callback across diagnostic logging. Exact Firewall Startup run `#53198393451` passed the focused callback and policy tests.
- `1c57774553ac94ffb86b52c891cae6eb5d3a02df` normalized protected-listener stop callback results (positive errno-style status, negative errno return, `-1` + errno, and `INT_MIN`). Its first exact Firewall Startup run `#53198979734` failed due to a stale source-checker expectation, not a demonstrated C failure.
- Checker follow-ups `e7e95a754a3895c029b08c9838fbca5dfd3f11be` and `a12203ebfe8b09b59549b188e7a7d32ff52a659e` exposed two independent stale assertions: whitespace-compaction in the primary checker and the old error-normalization expression in the autostart checker. Both were diagnosed from the failed job logs.
- `1af85d9c54b7360d8fd10d52114089390d48b656` corrected the secondary autostart checker contract. Exact Firewall Startup `#53199414896` PASS and HTTPD `#53199414904` PASS on that SHA.
- Current production fix `c34c4f099213572e6cc0e534af429b6118840fc4` makes protected-listener authorization fail closed for noncanonical integer grants: only exact `1` means allowed. Previously `if (start_allowed)` and `start_allowed ? 0 : EACCES` treated malformed values such as `2` or `-1` as a grant. The policy now requires `start_allowed == 1` at both start-status and revoke/containment boundaries. GNU89 regression coverage asserts malformed grants return `EACCES` and still invoke every stop callback. Both firewall source-checker contracts were updated.

### Other completed slices with exact validation

- Service lifecycle snapshot-release errno preservation: source `5969e5091d2c419d19e36e08cce3fd20f85250a4`, injected-release regression and integration contract `18ce03a4b04db049e9c1b64bb5519baac742dd8d`. Exact Service lifecycle ESRCH `#53198143190` PASS with GNU89, ASan/UBSan and source-contract checks; Process inventory `#53198143157` and lifecycle inventory `#53198143171` PASS on the test head.
- PID 1 `setsid()` startup logic was checked: non-`EPERM` failure is fatal; `EPERM` is tolerated only after verifying PID 1 owns its process group and session. Its policy tests are present in `init_router_result_policy.c`.
- The repository roadmap records other completed network/service slices; do not repeat completed WAN/DHCP/WINS identity snapshots, Networkmap ARP snapshot, GPIO/RC LED, MiniUPnP SSDP framing, or the fixes listed above unless new reproducible evidence appears.

## Verification boundary

## Exact-head CI for current production/test SHA `c34c4f0`

PASS:
- Firewall Startup Stability `#53199644089` — includes the GNU89 firewall policy regression, remote listener authorization checker, and persistent/optional autostart checker. The full job passed.
- HTTPD Authentication/Security `#53199644198`.
- MiniUPnP daemon lifecycle signal `#53199644232`.
- AP/router mode checked-consumer `#53199644242`.
- Process lifecycle inventory `#53199644091`.

PENDING / IN PROGRESS at checkpoint (all exact `head_sha=c34c4f099213572e6cc0e534af429b6118840fc4`):
- XY-C1 Firmware Validation `#53199644109`.
- Wireless DBDC production cross-build `#53199644187`.
- Process inventory and lifecycle fail-closed `#53199644139`.
- NVRAM transaction boundary audit `#53199644123`.

Do not claim L3 yet. For L3, one exact production-source SHA must complete Build XY-C1, TRX verification and artifact upload. The earlier XY-C1 success `#53197862647` was on older source `5708aab`, and host-only XY-C1 runs do not qualify. Physical-router L4 remains NOT VERIFIED.

## Active task

### Finish exact-head validation, then continue a distinct P1

The noncanonical firewall listener grant fail-open case is fixed at `c34c4f0`; focused Firewall Startup Actions PASS. The next session's first action is to fetch live `main` and the frozen backup ref, then poll `#53199644109` and `#53199644187` (XY-C1 and DBDC). Process inventory `#53199644139` and NVRAM audit `#53199644123` have since completed PASS. Confirm each run's `head_sha`; on FAIL, inspect its first causal job step and logs. PENDING must not block independent work.

After that, continue a caller-backed P1 from `REFACTOR_ROADMAP.md`, with emphasis on distinct PID 1/RC startup-result propagation or network/router-state consistency. Trace callers, callee, state transitions, cleanup and existing test/workflow coverage before modifying source. Do not reopen the listener gate, snapshot-release errno, firewall restore errno, or stale checker assertions just fixed without new evidence.

## Exact first action for the next GPT

1. Fetch live `main` and the frozen backup ref; do not assume this commit remains current.
2. Poll XY-C1 `#53199644109` and DBDC `#53199644187`; Process inventory `#53199644139` and NVRAM audit `#53199644123` already completed PASS on `c34c4f0`. Confirm exact head SHA and inspect logs if either firmware run fails.
3. Continue other independent P1 review while these jobs are pending.
4. Make one atomic logical change at a time: complete all blobs and one complete tree from the exact current parent, commit, then non-forced `update_ref` with `expected_sha`. Never force-push or create per-file partial commits.
5. Before context exhaustion, leave the actual main SHA, exact test/CI statuses, and one concrete next task here.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state and relevant exact-head Actions before ending. Record material transitions such as a relevant exact-head Action moving from PENDING to PASS or FAIL. If all checkpoint facts and the first action remain accurate, explicitly conclude the check with no file change and no commit. Do not create a no-op commit merely to synchronize this document with main.

## Continuous execution rules

- Develop on `main` only. One logical slice, one atomic main commit: create one complete Git tree and commit, then apply one expected-SHA non-forced ref update.
- PENDING does not block independent work. Diagnose FAIL from the first causal step and continue independent work.
- Preserve the frozen backup and historical archives byte-for-byte.
- Never claim local tests, cross-builds, firmware artifacts or hardware results unless actually performed.
