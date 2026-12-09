# 2026-12-08 — Session handoff: 64-bit procfs process generations

# Cross-session execution mandate

Recover once, then continue the same authorized engineering task across conversations. Use one atomic main commit per logical slice: create all blobs, one complete tree and one commit, then update main with a non-forced expected-SHA compare-and-swap. Inspect exact-head Actions, continue independent tasks while checks are pending, and finish a safe slice before context exhaustion. Before context exhaustion, leave an accurate first action and verification record. Do not ask the user what to do next.

## Current repository state

- Production source milestone: `8f33cc55a5206c6b38f6f3374f8bc2640e9bdef1` (`fix(busybox): preserve 64-bit procfs process start times`), based on `936bdbc12401f96d15fc4a628cac2a1f07279fa4`. This follow-up corrects two CI contract mismatches without changing production code.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. It is immutable: never modify, delete, rename, merge, or use as a workspace.
- Main only. Historical `work/*-20261208` refs and closed PR #1 were inspected read-only; their unique code was superseded by later main development.
- The lifecycle inventory artifact from run #48229193834 corresponds to the source base `936bdbc12401f96d15fc4a628cac2a1f07279fa4`; the previous full inventory artifact from #48228184427 remains available as artifact `16248912069`. Treat lexical hits as candidates, not confirmed defects.
- Canonical docs: `SESSION_HANDOFF.md`, `REFACTOR_ROADMAP.md`, `dev_log.md`. Preserve their single-copy/live-file rules and history archives; do not churn the near-limit roadmap.

## Completed engineering and verified results

- BusyBox `pgrep -o/-n` selects by kernel process start time and revalidates PID generations. Source `bdf679a221fcb3cfba4cd28e0da0dc626b238699` plus checker corrections `75f798e6848e2c37542c7674efa7d36fa74f1107`, `2f6afbad5b57ccaf5778f561095f89d6bfb6cf9c`, and `87df3de47cd9f437fe6c690d5ac52fafce77ad92`.
- BusyBox `pidof -s` stops on the first PID actually emitted across all names. Production/policy `5fa66f6c2aa9f06f2f7508616382bd3244f71ec1`; testsuite and XY-C1 trigger `de079d140521ea321c02bcd5cf443e781517601c` and `2c5c2289f2962e81c5df99f961baeb54907ddd32`.
- wpa_supplicant daemon PID-file write retries are bounded to eight consecutive EINTR interruptions, with positive progress resetting the retry counter. Source `7165ab0f9d0ed6686f6f07d946ca18787449ee29`; exact Wpa ASan/UBSan run #48228184409 PASS.
- Transmission reload status/argv identity run #48225036610 PASS on `17289500e229db60ac534bd20853f8c13382a2e7`.
- Latest prior main commit `936bdbc12401f96d15fc4a628cac2a1f07279fa4` fixes PPPD PID-file removal order. On that exact SHA, lifecycle inventory #48229193834 PASS, process inventory/fail-closed regression #48229193864 PASS, NVRAM boundary #48229193908 PASS, workflow-size guard #48229194025 PASS, AI handoff docs #48229193926 PASS, VPN lifecycle #48229194108 PASS and HTTPD security #48229193986 PASS.
- XY-C1 run #48229193924 on `936bdbc12401f96d15fc4a628cac2a1f07279fa4` had completed all guards and was still executing Build XY-C1 when last inspected; TRX verification and artifact upload were pending. This is not L3 evidence.

## Active task

### Preserve full 64-bit Linux procfs process generations

- Linux 4.4 emits `/proc/PID/stat` field 22 using its unsigned 64-bit decimal formatter. BusyBox used `unsigned long` in the parser and process snapshot APIs. On 32-bit MIPS, valid start times above `ULONG_MAX` are rejected or truncated after roughly 497 days at 100 Hz, breaking generation-aware process matching and `pgrep -o/-n` ordering.
- This source slice widens the parser accumulator/output, `procps_status_t.start_time`, shared public API signatures, procps scan, pgrep selection, process-name and candidate snapshots, start-stop-daemon, kill/bootchartd/halt, timeout NOMMU re-exec, mdev, ifplugd and `ps etime` to `unsigned long long`. FAST_TOP uses the already validated 64-bit field and skips it rather than re-parsing into 32-bit `unsigned long`.
- Tests cover exact `4294967297` parsing, ULLONG_MAX overflow rejection, 64-bit oldest/newest comparisons, and timeout parent-generation round-trip/overflow. Static contracts enforce the 64-bit types and API use. Existing `.github/workflows/busybox-procps-stat-regression.yml` already includes modified production/test paths in push and pull-request filters.
- Source/test/checker Actions are the validation gate. No local checkout/compiler run is claimed and no firmware/hardware result is implied by host tests.

### BusyBox runsvdir SIGCHLD wait recovery (new source slice)

- Parent main: `0e59ab67b889d3196df41336dbcfa8dfda641788`. This source slice changes `trunk/user/busybox/busybox-1.24.x/runit/runsvdir.c`, adds `include/runsvdir_sigchld_policy.h`, a GNU89 ASan/UBSan policy test, a static integration checker and a dedicated GitHub Actions workflow.
- The old `while (wait(NULL) != pid)` loop never handled terminal wait errors. If `runsvdir` inherited `SIGCHLD=SIG_IGN` across exec, the script child was auto-reaped and wait returned `ECHILD` forever. The guard now saves the inherited action, sets `SIG_DFL` before spawning the signal script, reaps any completed children, and restores the prior action after the script wait. The helper retries only `EINTR` and returns terminal errors rather than spinning.
- Regression cases cover an actually inherited ignored disposition, a real child exit/wait, restoration, competing child reap, EINTR, ECHILD and invalid inputs. The host test includes the production header via `../../include/runsvdir_sigchld_policy.h` from its `libbb/tests` directory. Dedicated workflow: `.github/workflows/busybox-runsvdir-sigchld.yml`. Local compilation was not available; exact-head Actions have not yet been observed.

## Verification boundary

- On source SHA `8f33cc55a5206c6b38f6f3374f8bc2640e9bdef1`, BusyBox parser, pgrep identity and all earlier sanitizer tests passed; its first remaining failure was the stale PID-list checker assertion wording. Corrective SHA `23d9384b48a1f901c2202f961e9eaf9c8b2521ea` passed AI handoff docs #48230924772 and the corrected PID-list checker, then stopped because `check_busybox_procps_stat.py` had a Python `SyntaxError` at line 93 in the new `%llu` assertion. No C regression failed. This commit fixes the checker syntax; recheck on its exact SHA.
- Process lifecycle inventory #48230727306 and full fail-closed process regression #48230727430 were still running at last poll. XY-C1 #48230727425 was still cross-building; TRX and artifact upload were pending. No L3 claim.
- Exact Wpa daemon PID-file host regression passed on `7165ab0f9d0ed6686f6f07d946ca18787449ee29`; subsequent PPPD change did not touch Wpa sources.
- Exact-base main validation listed above is green except XY-C1 which was still in Build XY-C1.
- This commit's BusyBox procps parser/identity Actions must be inspected on THIS exact SHA. If they fail, inspect the failing job log and repair before unrelated work.
- For any firmware-related source slice, require Build XY-C1, TRX verification and artifact upload to PASS on the same exact source SHA before claiming L3. Physical-router L4 remains NOT VERIFIED absent a real router test.

## Mandatory handoff checkpoint

Every session MUST inspect the live repository state and perform an end-of-session accuracy check before context exhaustion. The checkpoint is mandatory; a document edit is conditional. Reconcile main and the frozen backup, exact-SHA workflow state, completed tests, outstanding failures, verification boundaries and the concrete first task for the next session. Update this file only when those facts or the first action materially change; do not manufacture a documentation-only commit if the checkpoint remains accurate.

## Documentation anti-churn guard

Recovery is read-only by default. Never commit merely because a GPT has taken over. If this handoff remains accurate, leave it untouched. Keep history in Git and existing archive indexes; do not create routine handoff/roadmap snapshots or duplicate records. Preserve the root dev log 20–119 entry window and rotate at 120 records by archiving the oldest 100 complete records, retaining the newest 20. Treat 384 KiB as the earlier rotation target and 512 KiB as the hard limit. Do not change the roadmap merely to restate already completed work.

## Exact first action for the next GPT

1. Refresh live `main` and the frozen backup; confirm main is a descendant of this runsvdir SIGCHLD source slice and the backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
2. Inspect the exact-head `busybox-runsvdir-sigchld` Actions workflow for the test-include correction. The previous run #48231974810 was pending at correction time; confirm both the GNU89 sanitizer regression and production integration checker pass, and inspect its logs if it fails.
3. Reconcile XY-C1 run #48230727425 for `8f33cc55a5206c6b38f6f3374f8bc2640e9bdef1`; it was still building at the previous poll. Claim firmware L3 only if Build, TRX verification and artifact upload all pass on that same SHA. Continue with a distinct source-backed lifecycle defect after that.
4. Do not repeat completed BusyBox pgrep/pidof, wpa_supplicant, Transmission or PPPD PID-file slices. Keep L4 NOT VERIFIED until real router hardware testing is recorded.

