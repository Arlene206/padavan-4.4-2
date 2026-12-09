# 2026-12-08 — Session handoff: bounded wpa_supplicant PID-file writes

# Cross-session execution mandate

Recover once, then continue the same authorized engineering task across conversations. Use one atomic main commit per logical slice: create all blobs, one complete tree and one commit, then update main with a non-forced expected-SHA compare-and-swap. Inspect exact-head Actions, continue independent tasks while checks are pending, and finish a safe slice before context exhaustion. Before context exhaustion, leave an accurate first action and verification record. Do not ask the user what to do next.

## Current repository state

- Live main at checkpoint: `7165ab0f9d0ed6686f6f07d946ca18787449ee29` (`fix(wpa_supplicant): bound PID-file write interruptions`).
- Immediate parent: `3decd390624e6eaec4bd7ecfa03c5a0c0770cccc`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. It is immutable: never modify, delete, rename, merge, or use as a workspace.
- Use main only. Historical `work/*-20261208` refs and closed unmerged PR #1 were inspected read-only; their unique code was superseded by later main development.
- The process-lifecycle inventory artifact from run #48227073335 (artifact `16247203885`) was generated at `5fa66f6c2aa9f06f2f7508616382bd3244f71ec1`: 10,646 tracked blobs, 7,392 scanned text files and 11,191 lexical lifecycle hits. This is a candidate index, not evidence that an occurrence is defective.
- Canonical documentation remains `SESSION_HANDOFF.md`, `REFACTOR_ROADMAP.md`, and `dev_log.md`; preserve their single-copy/live-file rules and existing history archives.

## Active task

### Completed source change on current main

- `trunk/user/wpa_supplicant/src/src/utils/os_daemonize_pidfile.h` previously retried `write(2)` on `EINTR` without a limit. Because `os_daemonize()` publishes its PID file after daemonization, a persistent stream of caught-signal interruptions could leave the detached daemon waiting indefinitely before PID-file publication.
- Added an injectable write callback and an eight-consecutive-`EINTR` cap. Positive partial-write progress resets the retry budget. The ninth consecutive interruption fails with `EINTR`; zero/oversized write results and errno-less errors fail with `EIO`; invalid descriptors/arguments fail with `EINVAL`; genuine syscall errors are preserved.
- Added GNU89 regression cases for interleaved partial writes and EINTR, retry exhaustion, zero progress, oversized results, errno-less failure and invalid descriptors. Extended `scripts/check_wpa_supplicant_daemon_pidfile.py` to assert the retry cap, progress reset and regression presence.
- One atomic source commit `7165ab0f9d0ed6686f6f07d946ca18787449ee29` changed the policy header, unit test, source checker, `dev_log.md` and this handoff. The existing `.github/workflows/wpa-supplicant-daemon-pidfile.yml` already watches all relevant paths.
- No local checkout/compiler was available; local tests are NOT CLAIMED. The exact-head GitHub Actions result below is the test evidence.

### Previously completed work (do not repeat)

- BusyBox `pgrep -o/-n` selection now compares kernel process start times and revalidates selected PID generations against a complete inventory. Source commit `bdf679a221fcb3cfba4cd28e0da0dc626b238699`, with checker follow-ups `75f798e6848e2c37542c7674efa7d36fa74f1107`, `2f6afbad5b57ccaf5778f561095f89d6bfb6cf9c`, and `87df3de47cd9f437fe6c690d5ac52fafce77ad92`.
- BusyBox `pidof -s` now stops after the first PID actually emitted across all names. Production/policy commit `5fa66f6c2aa9f06f2f7508616382bd3244f71ec1`; testsuite regression `de079d140521ea321c02bcd5cf443e781517601c`; XY-C1 trigger coverage `2c5c2289f2962e81c5df99f961baeb54907ddd32`.
- Transmission argv identity and reload-status work is closed. Exact Transmission run #48225036610 on `17289500e229db60ac534bd20853f8c13382a2e7` passed, including the reload-status step.
- UDPXY PID-file writer was checked against its existing bounded I/O retry policy and GNU89 test workflow; it already has partial-write/failure rollback coverage, so no duplicate fix was made. LLTD's legacy `ctosl-linux.c` path was also ruled out because its build selects `osl-linux.c`.

## Verification boundary

### Current source SHA `7165ab0f9d0ed6686f6f07d946ca18787449ee29`

- Wpa daemon PID-file safety run #48228184409: **PASS**. GNU89 `-Wall -Wextra -Werror` ASan/UBSan compile and runtime regression passed; output: `wpa_supplicant daemon PID-file atomic publication/identity cleanup regression: PASS`. Production integration checker also passed: `wpa_supplicant daemon PID-file source integration: PASS`.
- Process lifecycle inventory #48228184427: **PASS**.
- HTTPD authentication/security #48228184644: **PASS** (59 steps).
- 802.1X event-loop signal/descriptor safety #48228184474: **PASS**.
- MiniUPnP NFQUEUE framing #48228184470, UDP receive framing #48228184615, and select descriptor bounds #48228184432: **PASS**.
- NVRAM transaction boundary #48228184500 was still running when last inspected; refresh before relying on it.
- AI handoff documentation #48228184450: **FAIL** solely because this handoff lacked the mandatory checkpoint phrase and required section headings. The source/Wpa regression is not implicated. The current documentation correction is the next atomic action; inspect its exact-SHA run afterward.
- No XY-C1 build/TRX/artifact run was returned for this source SHA at last check. Do not infer firmware L3 from host tests or from a different commit.
- Physical-router hardware validation L4: **NOT VERIFIED**.

### Earlier exact-SHA results

- On `de079d140521ea321c02bcd5cf443e781517601c`: BusyBox procps #48227340474 PASS (43 steps); process inventory #48227340401 PASS; storage hotplug #48227340428 PASS (63 steps); HTTPD #48227340429 PASS; AI docs #48227341254 PASS; workflow-size #48227340443 PASS.
- On `2c5c2289f2962e81c5df99f961baeb54907ddd32`: process inventory #48227707873 PASS; AI docs #48227707898 PASS; workflow-size #48227707886 PASS; HTTPD #48227707813 PASS. XY-C1 #48227707854 was still in Build XY-C1 at last inspection, with TRX/artifact pending; this is not L3 evidence.
- Handoff-only parent commit `3decd390624e6eaec4bd7ecfa03c5a0c0770cccc` passed AI docs #48227846854.

## Mandatory handoff checkpoint

Every session MUST inspect the live repository state and perform an end-of-session accuracy check before context exhaustion. The checkpoint is mandatory; a document edit is conditional. Reconcile main and the frozen backup, exact-SHA workflow state, completed tests, outstanding failures, verification boundaries and the concrete first task for the next session. Update this file only when those facts or the first action materially change; do not manufacture a documentation-only commit if the checkpoint remains accurate.

## Documentation anti-churn guard

Recovery is read-only by default. Never commit merely because a GPT has taken over. This is not a ban on useful documentation-only work. If the current handoff remains accurate, leave it untouched. Keep history in Git and the existing archive indexes; do not create routine handoff/roadmap snapshots or duplicate records. Preserve the root dev log 20–119 entry window and rotate at 120 records by archiving the oldest 100 complete records, retaining the newest 20. Treat 384 KiB as the earlier rotation target and 512 KiB as the hard limit. Do not change the roadmap merely to restate already completed work.

## Exact first action for the next GPT

1. Refresh live main and backup; confirm main is the descendant of this checkpoint and backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
2. Inspect the exact-head AI handoff documentation run triggered by this handoff correction. If it fails, read its job log, repair the specific missing contract in one atomic commit, and recheck. Also refresh NVRAM run #48228184500; treat PENDING separately from FAIL.
3. Continue with a distinct source-backed process/service lifecycle defect from the inventory. Do not repeat the completed Aria2, Transmission, watchdog, BusyBox pgrep/pidof or wpa_supplicant PID-file slices. While Actions are pending, progress independent work.
4. For any firmware-related source slice, require Build XY-C1, TRX verification and artifact upload to PASS on the same exact source SHA before claiming L3. Keep physical-router L4 NOT VERIFIED until a real router test is recorded.
