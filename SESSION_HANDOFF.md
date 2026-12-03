# Current session handoff — 2026-12-03

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`.
- Parent before the current IFB rollback slice: `c9daf45d4389ab594f606396c44d3c0bdedf2c02` (SQM state-marker unlink failure propagation).
- Prior main commit `d3ed2b5b6e4933bfbcc641b0017240bd9d2b4940` updated the storage source checker to accept the guarded optional Shadowsocks tunnel stop. Production-source baseline in that commit is `2a74207ed3ca93adde015eb96142251348ab6224`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; untouched.
- Use main-only atomic Git Data writes: all blobs → one tree → one commit with observed parent → non-forced expected-SHA update. No force-push, branches or PRs.

## Active task

Verify SQM failure rollback fixes on the exact latest source SHA. The latest slice ensures shared SQM cleanup receives the IFB device it must delete.

### Completed SQM and service slices

- SQM startup status: `27b6610efddb914bae5bcd4eb0deb765bf8d333e` fixed unconditional zero exit after shaper or state-file publication failure; it preserves primary status, cleans partial setup and removes partial state.
- SQM stop status: `c9daf45d4389ab594f606396c44d3c0bdedf2c02` makes leaf `stop-sqm` propagate state-marker unlink errors while preserving best-effort/idempotent qdisc/iptables deletion. Its injected-`rm` regression returns 29 and verifies marker retention.
- SQM failed-start IFB cleanup: commit `cad9262acafb745596260deedd4acb5362583bc5` addresses that shipped profiles set `DEV` when selecting an IFB, but shared `sqm_stop()` expects `CUR_IFB`. Cleanup now uses `DEV`, otherwise discovers an association, otherwise uses the conventional IFB name. The initially generated test splice failed syntax in Process; commit `b330e544249a4f976984a7a549a181579a5105bc` replaced the complete test fixture and is awaiting exact-head validation. The XY-C1 source checker ordering assertion also required a second correction after a newline literal was double-escaped; the latest checker uses an explicit newline delimiter and is awaiting its exact-SHA run.
- Shadowsocks helper guard: `2a74207ed3ca93adde015eb96142251348ab6224` treats absent removed optional `ss-tunnel.sh` as inactive (ENOENT only), preserves other inspection errors and still calls the helper when installed.
- Storage checker correction: `d3ed2b5b6e4933bfbcc641b0017240bd9d2b4940` updated the storage static contract for the intentional tunnel guard. USB storage hotplug #47082259888 PASS and XY-C1 #47082259984 PASS on this source-tree descendant (checker/docs only).

## Exact-SHA CI state before current IFB slice

For `c9daf45d4389ab594f606396c44d3c0bdedf2c02`:
- Process lifecycle #47082633671: IN_PROGRESS at last inspection; three SQM shell steps pending.
- AI handoff #47082633778: IN_PROGRESS.
- Workflow size #47082633799: IN_PROGRESS.
- Process inventory #47082633790: IN_PROGRESS.
- XY-C1 #47082633678: IN_PROGRESS.
- Other MiniUPnP UDP/NFQUEUE/descriptor and 802.1x runs were IN_PROGRESS.
- Current IFB-resolution source change requires its own exact-SHA Process and XY-C1 results.

Earlier `27b6610...` passed XY-C1 Build/TRX/artifact #47079256254. The checker-only descendant `d3ed2b5...` passed XY-C1 #47082259984; neither result proves later `stop-sqm` or current `start-sqm` source changes.

## Verification boundary

- L1: source review plus local mocked shell regressions for SQM start and stop; IFB rollback prototype passed DEV/associated/fallback branches.
- L2: new IFB and stop-marker tests await exact-SHA Actions.
- L3: Build + TRX + artifact success on a SHA containing the current `start-sqm` changes is pending.
- L4: physical router flash/boot and hardware validation NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live `main` and frozen backup refs, then inspect exact-SHA Actions for this ordering-checker repair and the prior clean test-fixture correction: Process lifecycle, inventory, AI handoff, workflow-size guard and XY-C1.
2. Inspect Process job logs and confirm the SQM tests run, including stop-marker status and all three IFB resolution branches. Fix any actual failure.
3. Confirm XY-C1 Build, TRX verification and artifact upload on the exact current production source SHA. Do not attribute the `d3ed...` result to later SQM changes.
4. Continue P1 RC/service lifecycle work only on a distinct reproducible defect. Keep commits atomic and the backup untouched.

# Cross-session execution mandate

Before context exhaustion, finish each safe source/test slice in one atomic main commit per logical task, inspect exact-SHA Actions, and perform the mandatory end-of-session accuracy checkpoint. Do not ask the user what to do next or claim tests, firmware verification or hardware validation without evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before handing work to another GPT:
1. Re-read live `main` and frozen backup refs and record exact SHAs.
2. Inspect Actions for the exact current commit; mark PASS, FAIL and PENDING separately. A host-only run is not a firmware build.
3. Finish a safe source/test slice, inspect failures and fix root causes before claiming completion.
4. Keep the active task, first action, CI evidence and verification boundary accurate. Update `dev_log.md` for meaningful source/test work.
5. Do not make no-op documentation commits when checkpoint facts and first action are already accurate.
6. Never claim L3 or physical-router L4 without exact evidence.
7. Use one atomic Git tree and commit per logical slice, followed by a non-forced compare-and-swap update of `main`.
