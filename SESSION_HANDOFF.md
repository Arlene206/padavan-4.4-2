# 2026-12-09 — Session handoff: wpa_supplicant PID-file write liveness

## Live repository state
- Main parent for this atomic slice: `3decd390624e6eaec4bd7ecfa03c5a0c0770cccc`; updated source, test, checker and canonical records are THIS COMMIT.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Never modify, delete, rename, merge or use as a workspace.
- Main only. The old `work/*-20261208` refs and closed PR #1 were inspected read-only; their unique content is superseded by later main changes.
- The exact-source process-lifecycle inventory generated at `5fa66f6c2aa9f06f2f7508616382bd3244f71ec1` includes 10,646 tracked blobs, 7,392 scanned text files and 11,191 lexical lifecycle hits. Treat it as a candidate index, not a finding. Artifact from run #48227073335: `16247203885`.

## Completed recent slices
- BusyBox `pgrep -o/-n` now selects by kernel process start time and revalidates the selected PID generation/current command against a complete inventory. Source commit `bdf679a221fcb3cfba4cd28e0da0dc626b238699`, with checker repairs `75f798e6848e2c37542c7674efa7d36fa74f1107`, `2f6afbad5b57ccaf5778f561095f89d6bfb6cf9c`, `87df3de47cd9f437fe6c690d5ac52fafce77ad92`.
- BusyBox `pidof -s` now stops after the first PID actually emitted across all requested names; a name that emitted nothing does not consume the result. Production/policy commit `5fa66f6c2aa9f06f2f7508616382bd3244f71ec1`; testsuite and trigger commits `de079d140521ea321c02bcd5cf443e781517601c` and `2c5c2289f2962e81c5df99f961baeb54907ddd32`.
- Transmission identity/reload slice is closed: run #48225036610 on `17289500e229db60ac534bd20853f8c13382a2e7` passed including the reload-status step.

## This source slice — WPA daemon PID-file publication
- `wpa_daemon_pidfile_write_all()` in `trunk/user/wpa_supplicant/src/src/utils/os_daemonize_pidfile.h` retried `write(2)` on `EINTR` indefinitely. Since `os_daemonize()` publishes the PID file only after daemonization, repeated caught signals could strand a background daemon before PID-file publication.
- Added a testable write callback and a maximum of eight consecutive `EINTR` retries. Positive write progress resets the consecutive retry counter. Genuine errors are preserved; zero, oversized and errno-less failures are normalized to `EIO`.
- Added regressions for interleaved partial writes/EINTR, ninth-interruption exhaustion, zero/oversized results, errno-less errors and invalid descriptors. The static integration checker now asserts the bounded retry and reset semantics.
- Atomic files in THIS COMMIT: `trunk/user/wpa_supplicant/src/src/utils/os_daemonize_pidfile.h`, `trunk/user/wpa_supplicant/src/src/utils/tests/os_daemonize_pidfile.c`, `scripts/check_wpa_supplicant_daemon_pidfile.py`, `dev_log.md`, `SESSION_HANDOFF.md`. The existing `.github/workflows/wpa-supplicant-daemon-pidfile.yml` already covers all these production/test/checker paths and runs GNU89 ASan/UBSan.
- No local checkout/compiler was available, so no local test result is claimed. Verify the exact-head Wpa Actions after this commit.

## Exact-SHA validation history
- On `de079d140521ea321c02bcd5cf443e781517601c`: BusyBox procps #48227340474 PASS (43 steps); process inventory #48227340401 PASS; storage hotplug #48227340428 PASS (63 steps); HTTPD #48227340429 PASS; AI docs #48227341254 PASS; workflow-size #48227340443 PASS.
- On `2c5c2289f2962e81c5df99f961baeb54907ddd32`: process lifecycle #48227707873 PASS; AI docs #48227707898 PASS; workflow-size #48227707886 PASS; HTTPD #48227707813 PASS. XY-C1 firmware run #48227707854 had completed all guards and reached `Build XY-C1`, which was still in progress at the last poll; TRX verification and artifact upload were pending. Do not claim L3 until all three are PASS on one exact source SHA.
- Handoff-only commit `3decd390624e6eaec4bd7ecfa03c5a0c0770cccc` passed AI handoff docs run #48227846854.
- No physical-router test is claimed. L4 remains NOT VERIFIED.

## First actions for the next session
1. Refresh live `main`; inspect the exact push run for `.github/workflows/wpa-supplicant-daemon-pidfile.yml` on THIS COMMIT. If it fails, inspect the exact failed step/log and fix on main before unrelated work.
2. Reconcile the XY-C1 run for `2c5c228` (#48227707854), including Build, TRX and artifact conclusions. If a newer XY-C1 run was triggered, evaluate only the run attached to the relevant exact source SHA. Mark firmware L3 only when Build XY-C1, TRX verification and artifact upload pass together.
3. Continue source-backed lifecycle review from the inventory, selecting a distinct unclosed module. Do not repeat the completed Aria2, Transmission, watchdog, pgrep, pidof or current PID-file slice. Preserve backup and all workflow coverage.

