## 2026-12-25 05:54 CST (UTC+8) — Enforce a private Aria2 config directory

- Base SHA: `e3f740beac0e11889f13ff9277fe525aa143b6b8`; one atomic source/test/log change.
- The file-level 0600 checks protect current Aria2 config and session files, but a pre-existing permissive config directory could still let its owner replace them. The launcher now enforces mode 0700 on the real config directory before touching either file, and still rejects symlinked directories.
- Extended the Optware lifecycle regression to harden an existing 0755 directory and refuse a directory symlink without changing its real target or launching the daemon.
- Validation: exact-head process lifecycle test at `0e366a3` reached the new file/symlink checks but failed only because the test had not restored its readiness-call log after the extra successful security start. That fixture was corrected in `e3f740b`; this directory hardening is a further follow-up and requires a fresh exact-head run.
- Next: inspect exact-head process lifecycle and XY-C1 Actions for this change; fix only causal failures.

## 2026-12-25 05:52 CST (UTC+8) — Preserve Optware readiness-call fixture counts

- Base SHA: `3dbfd86eacf13aebfdae91e9d6db676da7192ae8`; test-only correction for the Aria2 and Transmission config privacy regressions.
- Exact-head process lifecycle run `51668755967` reached the end of the Aria2 permission/symlink cases, then failed an existing assertion that counts readiness-helper calls. The new hardening test correctly invokes one extra successful start; the fixture preserved the launch-call log but initially forgot the matching readiness-call log. It now snapshots and restores both records for both daemon tests, keeping the original "three readiness checks" assertion independent of the added security exercise.
- No production code changed. The next exact-head process lifecycle run must validate both private-file and private-directory changes together.
- Next: inspect process lifecycle and XY-C1 Actions for this repair SHA; triage any remaining test failure before continuing the service audit.

## 2026-12-25 05:49 CST (UTC+8) — Restrict Transmission config metadata

- Base SHA: `0e366a363b85d442f35ea4824b22c648b083aff2`; one atomic change updates the Transmission Optware launcher, combined Optware start regression and this log.
- The bundled Transmission 3.00 source sets the daemon umask from its config and defaults it to 022. Its config directory stores `settings.json` (including RPC auth settings), resume metadata and other state. A default 0755 directory makes mode-0644 files readable to every local account even when the daemon itself uses the configured umask.
- The launcher now rejects a symlink/non-directory config path and enforces mode 0700 before launching. This also hardens pre-existing installations without changing Transmission's own file-creation umask or storage directory permissions.
- Added regressions for fresh and pre-existing directory permissions and a symlinked config directory; the daemon must not launch or modify the real target through the symlink.
- Validation: exact-head Actions for the preceding Aria2 privacy commit `0e366a3` are still running; this combined Transmission/Aria2 head will receive a fresh process-lifecycle and XY-C1 run.
- Next: inspect exact-head combined Optware lifecycle and firmware Actions; if they pass, audit the next service configuration boundary.

## 2026-12-25 05:45 CST (UTC+8) — Isolate Aria2 permission regression fixtures

- Base SHA: `4ce80ad66b9211d6e1888c7ff51e80b9ca045488`; test-only fixture repair for the previous Aria2 privacy change.
- The new symlink tests now restore a regular 0600 session file before the existing launch-status assertion and restore the original launcher-call log after their isolated extra start. This keeps permission tests independent and preserves the pre-existing assertion that exactly three successful readiness launches plus one failed launch are counted.
- Production code is unchanged. Exact-head Process inventory/lifecycle and XY-C1 runs will validate the combined source and fixture changes.
- Next: inspect the exact-head Actions results; follow up if the optware wrapper tests or firmware build identify a regression.

## 2026-12-25 05:43 CST (UTC+8) — Protect Aria2 credentials and session state

- Base SHA: `a5e78de676538e9fa694f9f066a846ab31c64627`; one atomic change updates the Optware launcher, startup regression and this log.
- The Aria2 config contains RPC credentials, while the incomplete session list can contain credential-bearing URLs. Both were previously created/touched under the caller's default umask and could be world-readable. The launcher now rejects symlink/non-regular config and session paths, creates new files with umask 077, and forces existing and new files to mode 0600 before daemon launch.
- Added host regression coverage for private modes on fresh and pre-existing files, plus symlinked config/session targets; targets must remain untouched and the daemon must not launch.
- Validation: not run locally in this connector-only session. Exact-head Process inventory/lifecycle and XY-C1 firmware Actions are required after publication; the a5 process umbrella passed and its XY-C1 build was still in progress when this change was prepared.
- Next: inspect exact-head process lifecycle and XY-C1 results, then audit peer Optware daemon config/session files for the same permission boundary.

## 2026-12-25 05:34 CST (UTC+8) — Include Aria2 and Transmission in XY-C1 build triggers

- Base SHA: `a2e29e699b2bbb7b3e5c7748f835eed86b08f9e8`; CI path-filter correction plus this evidence log.
- The process-identity work changed firmware-packaged service launchers, but the XY-C1 firmware workflow's push path filter did not include either package directory. As a result, the Transmission host Actions passed on this SHA, but no XY-C1 build was scheduled for the Transmission change; the previous Aria2 firmware build belonged to an ancestor SHA.
- Added `trunk/user/aria2/**` and `trunk/user/transmission/**` to the XY-C1 firmware-validation path filter so future source, package and regression changes in these directories run the actual firmware build.
- Verified evidence as of this edit: Aria2 identity workflow on `57ef479` PASS; Aria2 path-confinement firmware/package test on `c7cc3fb` PASS; Transmission identity + reload workflow on `a2e29e6` PASS; previous XY-C1 source build on `a7a4483` PASS. The a2 process-lifecycle umbrella/inventory workflows are still running and must be polled to completion.
- Next: verify the XY-C1 firmware job and the process-lifecycle workflows on this exact path-filter commit; do not infer a target build from the ancestor Aria2 run.

## 2026-12-25 05:29 CST (UTC+8) — Correct Transmission override fixture byte quoting

- Base SHA: `4df7ec4049b26c6dd02bef09a0963e9f682408d5`; test-fixture-only follow-up.
- Corrected the newly added argv-injection loop to emit actual NUL separators with shell `printf '%s\\000'`. The earlier generated fixture contained doubled backslashes, which would have written literal text instead of NUL bytes; the current fixture has no fragile shell line continuations.
- The source validator and runtime behavior are unchanged. Exact-head Transmission Actions will verify shell syntax, static contract and lifecycle cases.
- Next: inspect the exact-head Transmission Actions, then resolve remaining pending Aria2 build and XY-C1 runs.

## 2026-12-25 05:26 CST (UTC+8) — Reject Transmission argv path escapes

- Base SHA: `57ef4791aa6da1500d209f3dc012a812e9855d18`; one atomic main commit covers the controller, lifecycle regression, source checker and this log.
- Source review of the repository's bundled Transmission 3.00 confirms `getConfigDir()` stops at the first `-g/--config-dir`, while `parse_args()` applies `-w/--download-dir`, `--incomplete-dir`, `-c/--watch-dir`, `-e/--logfile` and `-x/--pid-file` values to the running daemon. The process identity gate previously accepted any argv containing the expected pinned `-g`, logfile and pidfile fragments, and did not reject download/incomplete/watch path overrides. A same-binary process could therefore carry fd 5 but select an earlier external config directory or redirect storage via `-w`.
- The identity gate now counts NUL-bounded option prefixes, requires exactly one config-dir/logfile/pid-file option across short and long aliases, and rejects command-line download-dir, watch-dir and incomplete-dir overrides. Existing exact expected argument/value tokens remain mandatory.
- Added injected cases for earlier/duplicate/long-form config-dir, log/pid options and download/watch/incomplete directory escapes; every case must be ABSENT and must never be signalled.
- Validation: no local firmware checkout in this connector-only session; exact-head Transmission Actions are the required check after publication.
- Next: inspect the exact-head Transmission lifecycle run and finish the Aria2 path-confinement + firmware Actions that were already queued.

## 2026-12-25 05:16 CST (UTC+8) — Repair Aria2 source-contract wording

- Base SHA: `c7cc3fbd4399950ee4a69bc0fec8c92bb3c5d7f5`; this is a checker-only repair following the exact-head Aria2 identity workflow failure.
- The shell syntax step passed. The source-contract step failed before executing the lifecycle regression because it asserted an older explanatory comment about `hexdump`/ `od`, while the production validator's current comment documents the NUL-delimited argv contract. Updated the assertion to bind to that current, relevant contract instead of stale prose.
- The Aria2 lifecycle test was skipped by Actions after the source-contract failure; it must be exercised on this repair SHA before declaring the Aria2 change verified.
- No local checkout was available in this connector-only session. Exact-head Actions are the validation source.
- Next: inspect this commit's Aria2 identity job first; then finish exact-head path-confinement, process-lifecycle, USB-storage and XY-C1 runs.

## 2026-12-25 05:10 CST (UTC+8) — Reject duplicate Aria2 confinement overrides

- Base SHA: `1a72c106880ef5d364580fe06ff93c92a217e891`; one atomic change across the launcher, process-identity regression, source checker and this log.
- The Aria2 identity probe previously accepted a cmdline merely containing the pinned `--dir=/proc/self/fd/9/.` and config tokens. aria2 applies the last repeated command-line value, so an instance with an appended `--dir=/tmp/...` (or short `-d`) could still be mistaken for the storage-confined daemon. The validator now counts NUL-bounded option-name tokens, requires a single directory and input-file option across long/short aliases, rejects duplicate config/session/RPC/daemon options and `--no-conf`, and checks exact NUL-bounded required tokens.
- Added injected regressions for duplicate long `--dir`, short `-d`, and `--conf-path`; these processes must be classified as definite non-matches and never signalled.
- Validation: no local firmware checkout in this connector session. Exact-head Aria2 Actions will run after publication; no result is claimed yet.
- Next: inspect exact-head Aria2 identity and path-confinement Actions; if PASS, continue the P1 service lifecycle audit with concrete source-backed findings.

## 2026-12-25 04:58 CST (UTC+8) — Align PID identity errno checker with shared snapshot helper

- Base SHA: `a7a44833450350298cf7e9ae3e25eddc843498b2`; checker-only correction in `scripts/check_process_lifecycle_integration.py`.
- The process inventory/lifecycle umbrella failed at its static checker after the PID identity failure branch was factored into `process_pidfile_read_identity_from_snapshot()`. The checker still required the local errno capture in the public wrapper. It now verifies the helper's saved-errno normalization and separately asserts that the public wrapper preserves errno across `process_snapshot_release()`; no runtime checks were weakened.
- Focused checker execution is delegated to the exact-head Process inventory/lifecycle Actions run. No local checkout or tests are claimed.
- Next: inspect exact-head MiniUPnP daemon/configuration and XY-C1 Actions; triage any first causal failure.

## 2026-12-25 04:57 CST (UTC+8) — Gate MiniUPnP startup on live LAN identity

- Base SHA: `15aa0dbf5f2f339f43f68294c99491009340d715`; this commit contains the complete source/test/workflow slice.
- Corrected the LAN readiness probe placement: snapshot `lan_ifname` together with the LAN IPv4 identity, verify the live interface is present, administratively UP, and owns the configured IPv4 address, then gate MiniUPnP config publication/startup. A failed probe now returns a fail-closed errno; failed config-stage cleanup is restored to its original cleanup-only behavior.
- Repaired the strict GNU89 regression test declaration and the workflow path-filter list for the new policy header. Added a source contract requiring live interface and address checks to precede configuration publication.
- Validation: not run locally in this connector-only session. Exact-head Actions on THIS COMMIT are the required validation; target firmware and hardware results are not assumed.
- Next: inspect exact-head MiniUPnP, process-lifecycle, and XY-C1 Actions; triage the independent process-lifecycle checker mismatch.

## 2026-12-24 — Handoff contract literal and checkpoint-head correction

- The AI handoff documentation contract run 51654931859 on f63fe284 failed on one literal requirement: the handoff must include the phrase `one atomic main commit`. The cross-session mandate expressed the rule but omitted the exact required wording.
- Corrected the handoff with the required literal phrase and synchronized the checkpoint pointer: f63fe284 is the docs checkpoint commit; 64d4be5 is its production/source-test/checker parent. The frozen backup remains 72f4f157.
- The corrected handoff must be revalidated on the new exact SHA. Do not mark run 51654931859 PASS; it remains a historical FAIL for this missing phrase.
- Current production CI facts remain: VPN lifecycle 51654504174 and HTTPD security 51654504277 PASS on 64d4be5; the XY-C1 build run 51654275174 on ccb0c47 is still the pending L3 gate at the last poll.

---

## 2026-12-24 — Fence WAN PPP callbacks before readiness rollback

- Review of the direct single-WAN detached-pppd readiness path found that rollback attempted to advance the shared PPP callback generation, logged an error if that fence failed, but still killed pppd. ip-up/ip-down callbacks hold the generation-state lock while applying interface and route state; if the fence times out or the state file cannot be updated, killing the child anyway permits an in-flight callback to finish after startup has been classified as failed.
- Refactored rollback into a fence stage and a scoped link-PID stop stage. The stop stage is invoked only after the callback-generation fence succeeds. On fence failure, pppd stop is skipped, the cleanup error is retained, and the original readiness error remains the primary startup failure. This avoids terminating a child while callback state is still mutable.
- Added policy-level regression coverage for negative errno and positive errno fence failures (stop callback not invoked), successful fence-before-stop ordering, stop failure and errno preservation. The exact VPN lifecycle run 51654504174 on current main 64d4be5 passed; its log includes “VPN client detached pppd identity/readiness rollback regression: PASS” and “direct WAN PPP detached-child readiness and scoped rollback contract: PASS”.
- Two intervening failures were source-checker mismatches and were repaired in atomic checker-only commits: function-signature newline escaping, then the stale stop-call assertion moving to the extracted stop callback. Current exact-main VPN lifecycle and HTTPD security runs 51654504174 and 51654504277 both PASS.
- On production parent  ccb0c47: process lifecycle umbrella 51654275126, process inventory 51654275139, AP/router mode 51654275136, WAN DHCP 51654275145, WAN route status 51654275162, NVRAM boundary audit 51654275118, IPv6 service-type 51654275083 and PPP options stability 51654275241 PASS.
- XY-C1 firmware run 51654275174 on ccb0c47 remained IN_PROGRESS (Build active; TRX/artifact pending); do not claim L3 until it finishes with a verified artifact. No local full build or router/L4 test.
- Commits: source/test fix ccb0c47f209b3b7e5ebfc3e69d6f2fa841f45ca4; checker signature fix 77130b9cb3ce6147e10dd4e2f772b161eb8e2d0c; checker target fix 64d4be5eef687cffe324196a49d85ae0ce2abcc3.
- Next: poll XY-C1 51654275174, then inspect remaining multi-WAN/L2TP PPP runtime startup integration. Main at checkpoint: 64d4be5eef687cffe324196a49d85ae0ce2abcc3; backup remains frozen at 72f4f157a084f8184b9597ca5bf334b8080e5807.

---

## 2026-12-24 — Empty argv0 fixture correction and firmware CI closure

- Corrected the shared process lifecycle regression fixture to write two actual NUL bytes, so it exercises empty argv0 rather than a missing terminator. Commit: 3bef1772b5df6b1b3ec23c73c8681a5d66427b8f.
- Exact-head process inventory/lifecycle umbrella 51649234488 passed all 152 steps on 3bef177; log explicitly reports “all-NUL argv0 remains UNKNOWN and cannot be signalled: PASS”. Process lifecycle inventory 51649234547 also passed; artifact 17793369822.
- AI handoff contract and workflow-size guard passed on 1cb96bd (runs 51648832662 and 51648832558).
- XY-C1 run 51647740632 passed Build, TRX verification and artifact upload on production SHA 324b65f. Artifact 17794226370, 13,013,968 bytes. Descendants to 3bef177 changed only workflow/docs/test files; production inputs are identical. L3 host validation is satisfied; no physical-router test or L4 claim.
- Inventory covered 10,853 tracked blobs and 7,585 scanned text files, zero missing candidates and zero read errors.
- PopTop and xl2tpd Debian init files are packaging-only; Padavan ROMFS targets install daemon binaries but do not ship those init scripts. No code change was made.
- Next: review active PPP/daemon runtime wrappers and fix only a concrete source-backed defect.

---
## 2026-12-24 — Exact argv0 identity and CI contract repair

- Shared process identity now rejects an empty first NUL-delimited argv[0] as UNKNOWN. The regression confirms direct process identity, aggregate process state and stop all fail closed, with no signal sent. Commit: `324b65ff2b871b955d9085f72a9ff3e496ebf78a`.
- Updated stale source contracts for the hexdump argv[0] parser and the K95 exact `/proc/mounts` field check; those production paths already had the intended behavior. Commits: `7dff919773a920f4be01d314f14f47fcf96cc01f`, `6104a5abd73c9a413b9b72ec7103d105af8c0b16`.
- Exact SHA `324b65f`: Process lifecycle inventory, DDNSTO, FRP, DNS Forwarder and iperf3 workflows PASS. The process umbrella's shared shell lifecycle regression, Optware lifecycle lock/startup/teardown and Adbyby stop/start postcondition steps PASS. It then failed only because the firmware-update printer snapshot Python checker double-escaped newline delimiters and raised IndexError after the C regression passed.
- Workflow-only correction `9ddaf2bfdb7e130b8182181e9057ba2eb1eb8e57` fixes that delimiter. Exact-SHA HTTPD security and workflow-size guard PASS; process umbrella `51648346831` was IN_PROGRESS at the last poll. AI handoff contract `51648346758` exposed the missing literal rule “one atomic main commit”; the live handoff has now been updated with the full cross-session mandate.
- XY-C1 run `51647740632` remained IN_PROGRESS on `324b65f`, Build active and TRX/artifact steps pending at the last check. No L3 or L4 claim. No local full firmware build or physical-router test was performed.
- Follow-up: validate the handoff documentation commit with AI handoff/workflow-size Actions, poll the `9ddaf2b` process umbrella, and inspect the final XY-C1 Build/TRX/artifact result separately.

---

## 2026-12-24 — USB printer lifecycle transaction and firmware snapshot lock

- Added a stable USB printer lifecycle lock and held it across the complete public stop/start/restart/hotplug transaction. This addresses the check-then-start race and prevents a late stop from terminating a daemon started by another concurrent caller.
- Lock safety checks include no-follow open, regular-file/owner/link-count/permission validation, bounded contention wait and bounded EINTR retry. The lock inode is deliberately not unlinked.
- Added a fork-based host regression for lock contention, release/reacquire, invalid paths/descriptors, symlink/hardlink rejection, unsafe permissions and interrupted lock retries; USB workflow compiles it with warnings-as-errors and ASan/UBSan.
- Added p910nd executable-bound process preflight with bounded retry for transient UNKNOWN/EAGAIN; existing process suppresses duplicate launch, confirmed ABSENT permits launch, permanent errors fail closed.
- Firmware-update printer snapshot/restore now uses one exported group-presence helper holding the same lifecycle lock over the full group scan, preventing a mixed snapshot during concurrent hotplug.
- Updated USB, process-lifecycle, storage-hotplug and firmware-update source checkers/workflows as caller structure changed. Historical checker failures were fixed in follow-up atomic commits; never treat old-SHA PASS as current-SHA PASS.
- Main implementation commits include `50e913e8110ba307c96381ae575f8c92df0e7821`, `2da42709dc85c287de7262df099d528442c43e5d`, `f4d9ffa69956e6bb8ea914dd40427f99458fee97`, `58f2e635fca11114380c0b914dbae426cc2cebad`, `9d667ca67ca8c92c23c697b6415206773cbbf84d`, `fcaf7108f4cda05078294f5f69f1948337e270c6`, `3cabc1d79c2983ac9f8cc0c919aebcbcfed42694`.
- Next source slice: audit `K95aria2` and `K95transmission` for a single service lock that spans process checks and start/stop operations, using the actual shared helper contract.

## 2026-12-24 — Additional process-inventory readiness and storage daemon startup confirmation

- Extended the EAGAIN-only, bounded post-launch identity retry behavior to PPTP, PPPD, xl2tpd and udhcpc. Added caller-level source assertions and deterministic EAGAIN-to-RUNNING / bounded-exhaustion regressions where the component policy exposes a fake callback seam.
- Samba's shared stable-presence wait was adjusted to retry only UNKNOWN/EAGAIN during either initial or stability samples. The repeated-EAGAIN test verifies timeout remains bounded and accounts for the sleep interval performed by the loop.
- Fixed two workflow/source integration regressions found from Actions: restored Crond's `status` local required by timezone preflight; aligned the process lifecycle workflow's push and pull-request filters for `udhcpc_start_readiness.h`.
- Added stable bounded startup confirmation to Transmission and Aria2 wrappers after successful launch, reusing the shared storage daemon wait policy rather than accepting a single immediate identity sample. Non-timeout inventory errors remain UNKNOWN; exhausted wait remains ABSENT/timeout.
- Exact tested SHAs and current run states are recorded in `SESSION_HANDOFF.md`. Some earlier workflow failures were from intermediate commits and must not be represented as current PASS without polling their corrected SHAs.
- No local firmware build, hardware/router validation, or L4 test was performed.

---

## 2026-12-24 — Route USB printer startup actions through shared status policy

- The storage-hotplug source contract requires `start_usb_printer_daemon()` to use both shared helpers: `process_presence_start_action_for_state()` and `process_presence_start_status_for_action()`. The function selected NEW/NOTIFY/ABORT correctly but mapped ABORT to a hard-coded EIO and returned literal zero for NOTIFY, leaving the shared status policy unused.
- Now derive `start_status` through the shared helper using the action, inventory errno, and pre-launch status 0. Nonzero ABORT/invalid-action results retain the helper's inventory errno (or EIO fallback) in both `errno` and the returned status; NOTIFY returns the helper's zero status and still skips duplicate launch. NEW proceeds with the existing stale-PID cleanup and exec handshake.
- The helper's GNU89 regression already covers NEW launch-status passthrough, NOTIFY success even with an unrelated inventory error, ABORT errno preservation, zero/negative errno EIO fallback, and invalid action. The storage-hotplug static regression checks the helper is integrated in the actual daemon function. Exact-head Actions must be checked on this commit.
- This does not change the bounded EAGAIN preflight or the later fork/exec/postcondition rollback paths.

---

## 2026-12-24 — Revalidate process generation after PID-file I/O before signaling

- Review of `process_pidfile_signal_identity_target()` found a PID-reuse TOCTOU window: it validated PID/starttime, then reopened and reread the PID-file authority path, then immediately signalled the numeric PID. The file read is additional I/O during which the original process can exit and its PID can be reused; a still-old PID-file record alone does not prove that the new process has the original starttime.
- Kept the initial process identity validation and PID-file generation re-read, then added a second `process_identity_validate()` after the PID-file read/match and immediately before signal dispatch. UNKNOWN still fails closed with the procfs errno or EIO; ABSENT/stale generation returns ESRCH. The non-PID-file identity API keeps its single final validation.
- Strengthened `check_process_lifecycle_integration.py` to require the exact ordering: first identity check → PID-file read → authority match → second identity check → signal dispatch. Existing C regressions continue to cover PID reuse, file replacement and read errors; the shared lifecycle workflow compiles the changed source with those tests.
- Exact-head Process lifecycle regression and inventory audit must be inspected on the resulting SHA. No firmware build/L3 or router/hardware L4 claim.

---

## 2026-12-24 — Align Samba stable-sample timeout with inter-attempt delays

- The first exact-head validation of the final-probe sleep fix (`51632455550`, commit `34748c68bf15c33244ad4a240a6ae09387e75c02`) passed all Samba policy tests until the existing RUNNING→ABSENT timeout case. That case expected 700 ms, but the corrected bounded loop correctly performs one 500 ms stability sample plus one 100 ms delay before its second and final attempt, then exits without a third delay.
- Updated that test's expected sleep budget from 700 ms to 600 ms. The EAGAIN exhaustion case remains at 200 ms for exactly two delays across three attempts. These expectations now assert that no sleep occurs after the last attempt.
- The current policy source is unchanged from `34748c6`; this is a focused test correction based on the exact failing assertion in Samba run `51632455550`. Check Samba Actions on the new SHA.

---

## 2026-12-24 — Avoid a redundant final Samba retry delay

- Samba share stability run `51632072881` on `0d9a021ec51c9d0e81836c6fe5646be99c11134e` failed its new EAGAIN exhaustion regression: three bounded probes slept for 300 ms although only two transitions to another probe existed.
- Fixed `samba_daemon_wait_for_stable_presence()` to sleep 100 ms only when `attempt + 1 < attempts`. The regression expectation is restored to 200 ms, asserting that three EAGAIN probes incur exactly two inter-probe delays and then return ETIMEDOUT. No extra wait occurs after the budget is exhausted.
- The permanent-error tests still require EACCES/EPERM to return immediately without retry; the two recovery tests still validate bounded EAGAIN recovery before a RUNNING stability sample.
- Exact-head Samba Actions for the follow-up SHA must be checked. d945's shared process-inventory regression steps (including the new NULL-snapshot EINVAL test) passed in run `51631834875`; that umbrella workflow continued through other daemon suites. XY-C1 remained in progress; no L3/L4 claim.

---

## 2026-12-24 — Report EINVAL for null process-inventory snapshots

- `process_inventory_scan_with_ops()` returned `PROCESS_PRESENCE_UNKNOWN` immediately when passed a NULL snapshot, but it left `errno` untouched. Because there is no snapshot object to carry the failure, callers could observe stale errno and misclassify this invalid-argument path.
- The NULL-snapshot path now sets `errno = EINVAL` before returning UNKNOWN; the public header documents that contract. Added regression coverage for both `process_inventory_scan_with_ops()` and the default `process_inventory_scan()` wrapper, deliberately seeding errno with unrelated values before each call.
- The shared process-inventory C regression is compiled with GNU89, `-Wall -Wextra -Werror`, AddressSanitizer and UBSan by `.github/workflows/process-lifecycle-regression.yml`; exact-head Actions are pending for the new source SHA. No firmware Build/TRX/L3 or physical-router L4 claim.

---

## 2026-12-24 — Bounded UNKNOWN/EAGAIN startup retries across RC daemons

- Root cause: process-inventory snapshots can temporarily return UNKNOWN/EAGAIN while a daemon is crossing fork/exec or publishing its process identity. Several startup callers already had bounded readiness probes but incorrectly treated every UNKNOWN as permanent and immediately rolled back or returned.
- Added bounded retries without weakening the trust boundary. Only `process_presence_start_retryable_unknown(state, errno)` (UNKNOWN plus EAGAIN) is retried; permanent UNKNOWN, EACCES, EIO, zero errno and invalid states remain fail-closed. Pre-launch SSH inventory checks remain strict.
- Production commits:
  - `e51e7be8eb46e0dbc3ef630901c0fce43a1b8c2c` — networkmap policy, startup loop, tests and checker.
  - `93ee0f35683960e463c310db9d0a7515335c5aff` — infosvr and Crond policy/tests/source/checkers.
  - `a78ff5ff895d028b7bfe781dc22d2a4dc5106e4f` and `ae179af0684f0bccf52250c06e3575e31455f40b` — logger, telnetd, SSH and SkipDBv2 callers; SSH errno local follow-up.
  - `da045318157ab483c9218bf2d807972e7b40d176` and `71f23b9272fb21ae74103f3bc62b2ce4905080a2` — DNSMasq, Inadyn and MiniUPnP probes; MiniUPnP keeps the final inventory errno after retries.
  - `6d0575aba0589694107868aab9c2736232cfe3fc` — remove the Crond local made unused by the retry-policy refactor and guard it with the source checker.
- Regression coverage: added explicit decision-policy tests for networkmap, infosvr and Crond; the shared process-presence policy test already distinguishes UNKNOWN/EAGAIN from permanent errors. Extended DNSMasq, Inadyn, MiniUPnP, SSH, telnetd, Crond and process-integration source contracts. All modified source/checker paths are covered by existing Actions workflows.
- Exact-head Actions for `fcd07be4d603aa08f77453077a2e6cb7b0e18832` were queried. Relevant run states are recorded in the new `SESSION_HANDOFF.md`; at checkpoint, most focused workflows were QUEUED/PENDING and some broader jobs were IN_PROGRESS. No PASS is claimed until exact-head jobs finish.
- Compile follow-ups were made proactively: SSH's `start_errno` declaration was added after reviewing the new call site; Crond's obsolete `status` local was removed once its postcondition use was replaced. CI must still confirm the full production translation unit and static checkers.
- No local full checkout/build, physical router run or hardware L4 validation was available. No such validation is claimed.

---

## 2026-12-24 — Correct SSH policy checker newline escape

- Commit `43fa1a0e722619261341042ea819611cbc41c090` added merged SSH backend inventory error precedence and GNU89 regression coverage. Its source-check assertion accidentally encoded two literal backslashes before `n`, searching for the characters `\n` rather than the actual newline between the C return type and function name.
- Corrected the checker to use a single Python newline escape. This is checker-only; no C code or policy behavior changes.
- The first exact-head SSH workflow for `43fa1a0` is `51630729160`; poll it for the old assertion result and then verify the new head's SSH run. The concurrent follow-up `6d0575a` only removes an unused Crond startup local.

---

## 2026-12-24 — Preserve non-retryable errors when merging SSH backend inventories

- Review of `sshd_process_states_read()` found it selected `dropbear_error` whenever positive, even when Dropbear had only transient `EAGAIN` and the OpenSSH scan had a permanent `EACCES` or other error. The aggregate then looked retryable because SSH startup correctly retries only when its returned error is EAGAIN, masking the second backend's failure.
- Added `sshd_process_inventory_error()`: every UNKNOWN backend must report EAGAIN before the merged result is retryable. A non-EAGAIN errno is preserved regardless of backend ordering; missing errno or invalid enum states yield EIO. The process-state reader now uses this policy.
- Added GNU89 policy cases for both error orderings, EAGAIN-only, ABSENT+EAGAIN, zero errno, invalid enum and a fully-known state; strengthened the SSH source checker. The SSH workflow already compiles this policy regression and checks `services.c` on push/PR.
- Exact-head SSH regression and XY-C1 validation must be checked on the resulting commit. Parent `71f23b9272fb21ae74103f3bc62b2ce4905080a2` had Process, Telnetd, Networkmap and Crond checks passing on its earlier ancestor; current broad Actions wave had newly triggered DNSMasq, MiniUPnP, Inadyn and XY-C1 validations. Hardware L4 remains unverified.

---

## 2026-12-25 — Keep infosvr probe decision local to its startup function

- Reviewed the concurrent startup-race follow-up `93ee0f35683960e463c310db9d0a7515335c5aff`. The new `infosvr_start_probe_decide()` use was added to `start_infosvr_enabled_unlocked()`, but its local enum variable declaration was accidentally inserted into `start_syslogd_unlocked()`. This leaves infosvr's identifier undeclared and creates an unused syslogd local; the production translation unit cannot compile correctly.
- Moved `enum infosvr_start_probe_decision probe_decision` into `start_infosvr_enabled_unlocked()`, removed it from syslogd, and strengthened `check_infosvr_lifecycle.py` to assert both sides of that declaration boundary.
- This is a compile-correctness follow-up to the transient UNKNOWN/EAGAIN retry change; no lifecycle policy was altered. Parent SHA `93ee0f3` XY-C1 run `51629411587` was in progress and process-inventory run `51629411602` queued; inspect exact-head CI on the correction commit as well. No L4 claim.

---

## 2026-12-25 — Match networkmap RETRY branch with bounded-attempt condition

- The exact-head run on `c36c8808d06cec86bbb8090f2cb774383a2fdd43` reached the source checker after all host regression steps passed, then rejected the literal RETRY-branch string because production correctly combines `NETWORKMAP_START_PROBE_RETRY` with the remaining-attempt bound in the same condition.
- Changed the checker to recognize the decision token with a whitespace-tolerant regex and word boundary; it still requires exactly one RETRY branch and exactly one retry-delay call, with the branch preceding the call. The regex was locally exercised against the production-shaped multi-line condition.
- No production C or runtime behavior changed. Exact-head Networkmap Actions for this checker commit must be inspected; the previous failures were checker assertion mismatches, not compiled policy/test failures. No XY-C1 or hardware L4 claim.

---

## 2026-12-25 — Correct networkmap retry-wait match cardinality

- The retry-wait regex is intentionally scoped to `NETWORKMAP_START_RETRY_WAIT_SECONDS`; the initial wait uses a different constant and must not match. Corrected the checker to require exactly one retry-delay call and to require that single match after the explicit RETRY branch.
- This is a static-checker follow-up to `c36c8808d06cec86bbb8090f2cb774383a2fdd43`. Its exact-head Networkmap job `51629038426` was still in progress at the time of this commit; inspect the log because the earlier `b8a9211` run uses the prior matcher and is not a validation of this change.
- GNU89/ASan/UBSan regressions already passed on the earlier production-source runs; this checker-only correction does not change production behavior. No XY-C1 L3 or physical-router L4 claim.

---

## 2026-12-25 — Accept line breaks inside networkmap retry-wait call

- Exact Networkmap run `51628780290` on `cc93aa3e32ee583c0d0cd21ec27524c8c7284e3f` passed all compiled regressions but the static checker still failed: whitespace collapsing retained one space after `service_start_probe_wait(`, while its expected string assumed none.
- Replaced that fragile normalized-string comparison with a targeted regular expression allowing whitespace/newlines between the call's opening parenthesis and arguments. The checker requires exactly the initial wait plus one retry wait, then verifies the second match occurs after the explicit RETRY branch.
- The separate errno assertion now checks the production helper's actual UNKNOWN-only errno preservation / EIO fallback conditional. All changes remain checker-only; no production behavior is altered.
- Current follow-up SHA from this commit must be checked for networkmap Actions; parent XY-C1 source build remains pending on `e51e7be8` and must be polled through TRX/artifact. No L4 claim.

---

## 2026-12-25 — Match networkmap UNKNOWN errno fallback contract

- The exact Networkmap run on parent `c392c03a6795fd3e8a00e6f45d1172ef93d9376d` completed all compiled GNU89/ASan/UBSan regressions successfully and then exposed a second stale source-check assertion: the checker expected an unconditional `scan_error > 0` ternary, while the production helper correctly preserves the scan errno only for UNKNOWN and uses EIO for invalid/non-UNKNOWN states.
- Updated the static contract to normalize whitespace and assert the exact production conditional: `PROCESS_PRESENCE_UNKNOWN && scan_error > 0 ? scan_error : EIO`. The existing policy regression already verifies UNKNOWN/EACCES preserves EACCES, UNKNOWN/zero becomes EIO, and invalid enum becomes EIO.
- This follows the retry-call normalization and RETRY-branch ordering assertion in `cc93aa3e32ee583c0d0cd21ec27524c8c7284e3f`. No production behavior was changed or weakened.
- The current exact-head Networkmap run `51628780290` for `cc93aa3` was in progress when this correction was made; inspect its final result and the rerun triggered by this commit. XY-C1 on parent production source `e51e7be8` remains at Build; verify TRX/artifact separately. No L4 claim.

---

## 2026-12-25 — Tie networkmap retry wait to its RETRY decision

- Exact production SHA `e51e7be8eb46e0dbc3ef630901c0fce43a1b8c2c` passed all GNU89/ASan/UBSan policy/runtime test steps in networkmap Actions `51628195116`; its final source-contract checker failed on a one-line match against a deliberately wrapped call.
- Follow-up `c392c03a6795fd3e8a00e6f45d1172ef93d9376d` replaced that brittle assertion with two broad substring checks. Tightened the checker further: collapse C whitespace, require the complete retry-wait expression, and verify it appears after the explicit `NETWORKMAP_START_PROBE_RETRY` branch. This protects the intended bounded retry behavior rather than merely checking that both tokens exist somewhere in the function.
- No production source changed in this checker-only slice. Parent exact-head Networkmap run `51628606419` and HTTPD regression `51628606441` were in progress at this checkpoint; inspect both, especially the Networkmap source-contract result, for the resulting commit SHA.
- Parent Process inventory `51628195084` passed. XY-C1 `51628195003` was still building when last inspected; verify Build, TRX and artifact before making any L3 claim. No physical-router L4 claim.

---

## 2026-12-25 — Adbyby checker follows full procfs candidate ownership

- Parent SHA `c8166179778521ffe6783934a1365a29608cb5eb` exact Adbyby run `51622605105` completed all shell runtime regressions successfully, including successful/empty pidof omission, complete process inventory, process-generation reuse, malformed stat, decoy, stop postcondition and cleanup. The checker then failed because it still expected `adbyby_candidate_records` to be built inside `adbyby_process_snapshot()`.
- The production ownership model intentionally moved to full procfs: `adbyby_procfs_process_snapshot()` stages `adbyby_scan_records` from every validated numeric task, then calls `adbyby_validate_process_candidates()`; that helper alone publishes the complete verified PID and start_time arrays. Updated the static contract to assert this actual boundary while retaining executable/start_time checks and per-signal revalidation. No behavior check was weakened.
- Concurrent source follow-up `452ea79cb37e4dac00cb9543935ca0d5617abe51` additionally hardens the optional memory-helper inventory: every visible numeric procfs task must have valid stat metadata, and absence requires two complete scans. New regressions cover malformed non-helper metadata and empty procfs roots; its source checker assertions for the memory-helper path were already updated in that commit.
- Atomic checker/handoff/dashboard commit: THIS COMMIT. Beijing time: 2026-12-25 00:17:24 (UTC+8).
- Exact-head parent workflows Process inventory `51622605094`, HTTPD `51622605189`, AI handoff `51622605130`, all triggered MiniUPnP suites and 802.1x `51622605109` passed. Process umbrella `51622605055` remained pending at the last poll. Exact Adbyby/Process/XY-C1 results for THIS COMMIT must be checked.
- Prior XY-C1 artifact `17783360487` (13,012,488 bytes, digest `a28635357e1111169cefebf9436eb4def54270c411ee2082e4e3d31136a02e47`) covers only older production SHA `53b46c9`; no current-source L3 or physical-router L4 claim is made.

---

## 2026-12-25 — Align Adbyby procfs fixtures with explicit ABSENT/RUNNING states

- The complete procfs process inventory correctly refused to accept the shell test's fake `pidof=ABSENT` state while an earlier PID-reuse fixture still existed under the synthetic procfs root. The failing exact-head Adbyby run `51622291529` on `0483f18` stopped at “confirmed-absent daemon did not stop idempotently”; the preceding PID-reuse, decoy, malformed-metadata and both pidof-omission regressions had passed.
- Corrected only fixture lifecycle: remove stale synthetic PIDs before asserting ABSENT, then recreate a valid Adbyby PID before each later RUNNING / stop-failure / stubborn-daemon case. This keeps the fake pidof output and full procfs inventory consistent and preserves the production fail-closed behavior.
- The prior exact-head PID-reuse failure on `542f205` (“reused PID received TERM”) was addressed in `0483f18` by feeding the captured stat record to the parser, leaving the executable/start-time race checks inside `adbyby_process_identity()`; the same PID-reuse regression passed on `0483f18`.
- Atomic test/handoff/dashboard commit: THIS COMMIT. Beijing time: 2026-12-25 00:14:29 (UTC+8).
- Exact-head Adbyby, Process lifecycle umbrella, Process inventory, HTTPD and XY-C1 checks for THIS COMMIT must be inspected after push. The earlier XY-C1 run `51619818876` for source `53b46c9` passed Build, TRX verification and artifact upload (artifact `17783360487`, 13,012,488 bytes, uploaded digest `a28635357e1111169cefebf9436eb4def54270c411ee2082e4e3d31136a02e47`); it does not cover later source changes in `3156ff7` / `0483f18`.
- No physical-router L4 validation is claimed.

---

## 2026-12-24 — Allow manual radio OFF when checked enable-flag read fails

- Fixed a confirmed manual-radio control gap: `manual_toggle_radio_operation()` used to read `radio_x` before sampling runtime power, so a checked NVRAM failure aborted explicit OFF and a toggle that should have turned an already-active radio OFF. This contradicted the adjacent source comment and CLI contract that disabled bands must remain switch-off capable.
- Runtime power is now sampled first and toggle direction resolved before applying the authorization gate. `wireless_radio_manual_toggle_enable_gate()` permits OFF on an unreadable flag, but still returns the original error for ON and preserves normal disabled/enabled gating after successful reads. The ignored read error clears stale errno.
- Added GNU89 C regression cases for explicit/toggle OFF, negative/positive flag-read errors on ON, normal enabled/disabled states and NULL output; wired the source contract to require power-before-enable ordering and invocation of the tested helper.
- Atomic commit: `3a8b9456c2c2b8b6656c29cc0697b71b20c141e5`. Exact focused Wireless radio state run `51617546363` PASS; job `159544957342`, step 6 compiled policy tests, test output `Wireless radio and interface lifecycle policies: PASS`.
- Exact-source XY-C1 run `51617546235` and DBDC run `51617546326` were pending at last check; no L3 artifact claim for this source. NVRAM audit `51617546304` and Process lifecycle regression `51617546336` PASS; the rest of the current Actions wave is documented in SESSION_HANDOFF.md.
- Older DHCPv6 callback source `6a752f5` still has separately verified XY-C1 L3 artifact; do not treat that as a build result for `3a8b945`.

---

## 2026-12-24 — Make AdGuardHome stop transactional when process shutdown is unconfirmed

- Fixed a DNS-policy rollback gap in `stop_adg()`: it previously removed firewall interception and the AdGuardHome DNSMasq upstream before checking whether the process inventory was UNKNOWN. If TERM/KILL later failed or procfs became unreadable, the daemon could remain alive after its traffic path had been removed.
- Stop now validates the checked redirect mode and performs a tri-state process-inventory preflight before any DNS/firewall mutation. UNKNOWN aborts without side effects. If shutdown is still unconfirmed after teardown, the launcher restores the exact captured redirect mode through the existing firewall and DNS helpers; the selector snapshot is pinned across both restoration steps.
- Expanded the shell regression for malformed/UNKNOWN initial inventories (no DNS/firewall changes) and for UNKNOWN-after-TERM, wait failure and SIGKILL-resistant daemons (restore both firewall interception and DNSMasq upstream). Updated the source contract and module roadmap.
- Exact-head AdGuardHome config-security and process-identity Actions are triggered by this source/test/checker change and remain pending at commit time. No BusyBox runtime, firmware L3 or physical-router L4 result is claimed.

---

## 2026-12-24 — Fail closed when DHCPv6 callback generation fencing cannot be confirmed

- Fixed the stale-callback window after DHCPv6 stop/start rollback. If generation publication fails, production now removes the active token with bounded EINTR handling; if that also fails, it retains the stable interprocess lock and blocks callback handling rather than releasing stale authority.
- Follow-up hardening stores and reuses the retained lock descriptor and generation across later owner retries. This avoids opening and closing a second descriptor for the same inode, which can release process-associated fcntl locks even while the original descriptor is still open.
- Factored retained-FD selection into `dhcp6c_callback_session_owner_lock_with()`; production delegates to it. Added regression coverage for reused descriptor selection, poisoned-without-owner rejection, real fork-based lock contention, failed publication, unlink fallback, and bounded EINTR retries.
- Atomic commit chain: `9e9d4770e601a1e733541dc57d88781fc1b0318c` (fail-closed token invalidation); `2041ef044f7c644624a9375087be01940af478f4` (callback poison/safe unlock); `90358b7689a6e6d9193417b02e813946910edb22` and `fe94c959bd13ae8d005a6b49616efffecc821dcf` (initial checker/workflow alignment); `ab2653d31a4567f46a09c01f224ac58d166c626f` (retained descriptor); `6a752f5097ce47520c488108ab5e421d1bad27a1` (testable owner-lock policy); `aa53ff63c0a845da1977ba10a4a596c35a655982` (lock-owner source contracts); `eb4fd4ab3462c694bad78015e0769fb441a66b44` (real test proves same-FD reuse); `57d95507a8d6675360f92bc29d98465b74595ed0` (policy-header checker correction); `3eaab47d57d227e88da467e347abc1f19c50fc61` (workflow policy/test contract).
- Exact current-main WAN callback workflow `51614562890` passed all 32 steps; step 28 compiled and ran the C callback-fencing regression and step 29 passed the production start-readiness checker. HTTPD `51614562927`, AI handoff `51614562897`, and workflow-size `51614562805` also passed. WAN route status `51614089959` passed on `aa53ff6`.
- Earlier exact-SHA static-check failures were resolved: obsolete lock-call searches were updated in `aa53ff6`, and the retained-generation checker was corrected from SOURCE to POLICY in `57d9550`. The subsequent full WAN workflow passed. No C fencing regression failure remains.
- XY-C1 run `51613863713` for latest production source/policy SHA `6a752f5` has since completed successfully; artifact `17779194819` and TRX SHA/CRCs were independently verified (details above). No physical-router L4 result is claimed.

---

## 2026-12-24 — Revalidate missing PID-file authority after a no-match procfs scan

- `process_pidfile_read_identity()` previously returned ABSENT after an initial PID-file ENOENT plus a complete no-match procfs scan, but did not re-read the path after the scan. A concurrent daemon start could publish its PID-file authority after the procfs directory cursor passed that PID.
- Added `process_pidfile_missing_snapshot_result()` and a post-scan PID-file re-read. ABSENT now requires both a no-match inventory and a second ENOENT; a newly published, malformed, replaced or unreadable PID file remains UNKNOWN. RUNNING/incomplete inventory remains UNKNOWN and preserves EAGAIN/the scan error.
- Regression coverage tests the policy state matrix and the actual reader's missing-file behavior, including unchanged output identity on UNKNOWN. The Process workflow compiles/runs the C regression with GNU89, `-Wall -Wextra -Werror`, ASan and UBSan.
- Source/test commit: `8b74da48f96a4e86c6fd1bcbeddcf6f396a74da1`, child of `0ce06cc3c49dfe8c47726b783398cd336426766f`. Exact source SHA Process inventory subworkflow `51609319423` passed; the broader Process umbrella had a checker-only failure (recorded below). XY-C1 run `51609319435` remained in Build XY-C1 at the last check; TRX/artifact/L3 pending.
- No physical-router L4 result is claimed.

## 2026-12-24 — Correct process-lifecycle PID-file source-order checker

- Exact source SHA `8b74da4` Process umbrella run `51609319419` exposed an over-escaped Python string assertion: it searched for the literal backslash-n sequence rather than the multiline production source. The C PID-file regression and earlier compile step had passed; failure occurred in the source-order checker.
- Updated the checker to anchor `recheck_result = process_pidfile_read(` and require the later `state = process_pidfile_missing_snapshot_result(` decision, preserving scan → recheck → decision ordering without brittle indentation/newline matching.
- Workflow-only commit `bbf43d602b83b63b62050eee69cba69cbafa6db9`; no firmware C inputs changed. Exact follow-up Process umbrella `51609612845`, HTTPD `51609612835`, AI handoff `51609612865`, and workflow-file size guard `51609612870` all PASS.

## 2026-12-24 — Re-quiesce WAN after partial switch PHY power-up

- Fixed a boot-time fail-closed gap in `init_bridge()`: `phy_ports_power(1)` controls all switch PHYs in one operation and can report an error after partially enabling ports. The previous helper returned the power-up error without compensating WAN shutdown, so WAN could remain physically enabled even though service readiness was rejected.
- `rc_bridge_init_switch_phy_reconcile()` now attempts `phy_ports_wan_power(0)` after every failed all-port power-up. It preserves the primary power-up error and exposes the re-quiesce result through a separate output parameter; `init_bridge()` records/logs a cleanup failure distinctly and keeps WAN readiness blocked.
- Extended the policy regression for ordered power-up/re-quiesce calls, successful and failed compensation, initial topology failure, and missing callbacks. The source checker pins both policy behavior and production caller wiring.
- A local GNU89 `-Wall -Wextra -Werror` ASan/UBSan policy fixture passed. Exact-SHA bridge workflow `51606509977` passed the real project GNU89/ASan/UBSan policy test, service-wait regression and production source checker.
- All **20/20** push-triggered Actions workflows attached to source SHA `edd8b7fb6f4de810c4735c5dd52b61e6a404566b` completed successfully; no failed or pending runs remain. NVRAM transaction audit `51606509965` and XY-C1 firmware run `51606509956` passed.
- XY-C1 job `159507862703` completed exact-SHA build, TRX verification and artifact upload. Artifact `17775619213` ZIP digest: `e3f6976b9f5a5babf338e40bb1ad156abb6089e863d95552e4615d9ec1fad01c`. Extracted `TurBoTse-XY-C1-4.4-mipsel-linux-musl-20261224.trx` (13,059,115 bytes) SHA-256: `daad381d2beaa078268bac4b3a73e0b1d992dbc5753d107650d3767719fe7604`; independently computed uImage header/data CRC32 matched the embedded values.
- L3 cross-build/TRX/artifact validation **PASS**. No physical-router boot or hardware L4 result is claimed.
- Atomic code commit: `edd8b7fb6f4de810c4735c5dd52b61e6a404566b`. No change to the frozen backup.

## 2026-12-24 — Bound synchronous _eval child cleanup after interrupted wait

- Fixed a synchronous child-lifetime gap in shared `_eval()`: when its bounded exact-child `waitpid()` retry returned `EINTR`, the caller previously restored SIGCHLD and returned while the command could still be running. The new path terminates the private process group only when `getpgid(child_pid) == child_pid`; otherwise it targets only the exact child, then attempts exact-child reap before restoring SIGCHLD.
- Follow-up fix bounds the cleanup wait itself using the shared `PROCESS_IO_MAX_INTERRUPTS` budget. If repeated unrelated signals exhaust it after SIGKILL, cleanup returns `EINTR` so `_eval()` can restore SIGCHLD and let PID 1's central reaper finish; it does not claim that this fallback synchronously reaped the child.
- Tests cover group-vs-child signal targeting, ESRCH/ECHILD, lookup/kill errors, normal cleanup EINTR retries, retry exhaustion at the shared cap, invalid arguments, and real forked leader/non-leader children with SIGCHLD blocked. The focused workflow compiles GNU89 with `-Wall -Wextra -Werror`, ASan and UBSan.
- Atomic commit chain: `5a3fae8f78464b4af18e28c74b64c6e18cd63b84` (production cleanup and injected tests); `02b5d68c019977bb2dd70d98ba6803f9f3f5101a` (source-order checker scope); `5f351eaedbe18196ec38344efb575d537fefbe8a` (real-process tests); `f9b9d7dd849b3ae46516703b95300879256be48c` (escaped-byte test correction); `46ebc82ee0f9c4d75d8209b58b67bace2fda2b4b` (bounded cleanup retry and exhaustion regression); `019e87075f685c05f6b420f10b555e5d2166590c` (policy comment accuracy).
- Intermediate failures were diagnosed: the first checker ordering assertion compared to an earlier fork-error restore and was scoped correctly in `02b5d68`; strict GNU89 compile caught the embedded-NUL fixture in `5f351ea`, corrected in `f9b9d7d`.
- On exact SHA `019e87075f685c05f6b420f10b555e5d2166590c`, focused _eval run `51604964191`, AP/router `51604964213`, process lifecycle inventory `51604964117`, process inventory/fail-closed `51604964190`, HTTPD `51604964217`, and NVRAM audit `51604964214` all **PASS**. XY-C1 Firmware Validation `51604964199` remained **PENDING** at this checkpoint, active in `Build XY-C1`.
- No firmware artifact, physical-router execution or hardware L4 validation is claimed.

- Fixed a synchronous child-lifetime gap in shared `_eval()`: when its bounded exact-child `waitpid()` retry returned `EINTR`, the caller previously restored SIGCHLD and returned while the command could still be running.
- The new cleanup checks the child process group, sends SIGKILL to its isolated group only when the child is confirmed to be the group leader, otherwise signals only the exact child, and reaps that child before restoring SIGCHLD. Cleanup errors remain visible to the caller.
- Added injected policy coverage for group/exact-child targeting, ESRCH/ECHILD, process-group lookup and kill failures, repeated EINTR during reaping, and invalid arguments. Added real fork tests for a private session leader and a non-leader child using the production syscall adapters.
- Commit chain: `5a3fae8f78464b4af18e28c74b64c6e18cd63b84` (production fix, policy/test/workflow/checker); `02b5d68c019977bb2dd70d98ba6803f9f3f5101a` (scope source-order assertion); `5f351eaedbe18196ec38344efb575d537fefbe8a` (real-process tests); `f9b9d7dd849b3ae46516703b95300879256be48c` (strict-build escaped-byte correction).
- The first exact-SHA focused run failed only at the static checker, then passed as `51602550134` after correction. The real-process test commit exposed an embedded-NUL source literal at compile time; corrected in the next commit. Focused _eval run `51603008942`, AP/router `51603009240`, process inventory `51603009036`, HTTPD `51603008991`, process fail-closed `51603008988`, and NVRAM audit `51603008993` all passed on exact SHA `f9b9d7dd849b3ae46516703b95300879256be48c`.
- No firmware image or physical-router/hardware test is claimed.

## 2026-12-24 — Make Optware result-FD cleanup close-once

- Fixed an FD ownership hazard in RWFS Optware cleanup: the result-FD variable is now invalidated before the one Linux `close()` attempt, so `EINTR` cannot leave a stale integer that a later cleanup might close after descriptor reuse.
- Added `storage_optware_close_fd_once()` and a runtime regression with an injected `EINTR` close callback; static checks require both Optware stop and result-consumption paths to use the helper.
- The first production patch was followed by a declaration-scope correction and source-checker scoping/adapter-order corrections. The exact source SHA at handoff preparation is `b439f76d64bbec24f31af0ced4d1c9e9e1a4ab87`; see `SESSION_HANDOFF.md` for the full commit chain and exact Actions state.
- No firmware build or physical-router test is claimed.

## 2026-12-24 — Fix RWFS Optware worker zombie-group teardown

- Proved that after Optware hook descendants are killed, adopted zombies keep `kill(-pgid, 0)` reporting the group present until PID 1's central SIGCHLD child-drain reaps them. The direct worker's exact reap alone is insufficient.
- Updated `stop_rwfs_optware()` to re-enable and prompt PID 1's shared SIGCHLD handler only after the final group signal, perform bounded drains, then verify the exact child and group without issuing further group signals. Added a deterministic subreaper regression using the production `pid1_signal_reap_available_children()` helper.
- Commit chain: `8e4453a0f30bc56fff065372a3303c84fd653b05` (source/test/checker/workflow); `42dbe169b2c38f11d42b3fda972d8bb51fc36f79` (checker wording); `0cd9ace81395f5e76fe2b02aa8d4137c5ef72007` (glibc strict-build test adapters); `e154879c63faabfe67c7dd56247ef616b9114726` (avoid an existing static guard's comment false positive).
- Exact-SHA run `51593181371` exposed the glibc timer callback type mismatch; fixed in `0cd9ace`. Run `51593728440` then reached the full caller-graph checker and failed only because new comments contained the string pattern `waitpid(-`; all prior steps, including the new child-result C test, passed. Fixed comments in `e154879`.
- On `e154879c63faabfe67c7dd56247ef616b9114726`, storage run `51594171352` was **PENDING** at handoff preparation. AP/router checked-consumer and HTTPD security runs passed; process lifecycle inventory, NVRAM audit, and XY-C1 validation remained in progress. The frozen backup was unchanged at `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Standalone Linux subreaper reproducer passed 20 iterations. No firmware artifact or physical-router test is claimed.

## 2026-12-24 — Repair ebtables static build failure propagation

- The ebtables `static` Make recipe previously allowed Make to consume shell status variables: the compiler status assignment expanded into the prerequisite list and the final exit expression lost its leading dollar sign. The recipe now uses the escaped shell references and restores generated source files before returning the original compiler status.
- The failure-injection regression now removes a stale `static` executable copied from the preceding successful build; it then verifies the fake compiler's exit 37 propagates, no output is left, and temporary source transformations are fully rolled back.
- The source checker pins the escaped Make references. Commits: `f44c76cf944b2c7c318579e8fac11c35d36e7c7a`, `19636331d60abe548077a903f77303803028ede0`, `b3bda8b34c7a2677e582296e8ef16e03f77c7ddb`, `f3fa0d1958f64dc9cf1b4e00ee983469e3c96c57`.
- Exact-SHA ebtables regression `51586920188` and HTTPD security regression `51586920172` passed on `f3fa0d1958f64dc9cf1b4e00ee983469e3c96c57`. Process inventory and XY-C1 host validation passed on preceding SHA `b3bda8b34c7a2677e582296e8ef16e03f77c7ddb`.
- Intermediate ebtables failures on earlier exact SHAs were diagnosed and resolved by the subsequent commits above. No firmware artifact or hardware-router test is claimed.

## 2026-12-24 — Complete SkipDBv2 daemon startup rollback and child-reap hardening

- The installed SkipDBv2 `skipd` daemon now gates parent success and normal child operation on a socketpair readiness/ACK handshake. Session creation, working-directory and stdio setup, plus `ev_loop_fork()`, finish before readiness is sent; the parent validates and durably publishes the child PID file before acknowledging.
- PID-file cleanup is identity-bound. The child does not delete a PID file after an initial READY-send failure (the parent could not have published it), nor after an explicit parent rejection. It removes its own PID file only for an ambiguous EOF while waiting for the final ACK after publication may have happened.
- The child termination path now retries `kill(child, SIGKILL)` on `EINTR` before reaping. Regression coverage wraps `kill()` to inject one EINTR and verifies a second termination attempt; runtime tests also cover failed `setsid()`, failed `chdir("/")`, and PID-file publication failure. The protocol test covers full/short I/O, EINTR, malformed messages, partial EOF and rejection.
- Relevant source/test commits: `41753fe824b5b5b072dbfe2635d00982f23f7f9b` (avoid premature PID-file deletion); `8236758d7d250d301df1ef35d6f0e8bcf9d5abe7` (separate explicit rejection from EOF rollback); `0db42aff6aaa1305cbdd24b4cf59ddffa2b5a401` (end-to-end startup-failure runtime regression); `eb96b74c8531005b44c3fd37211eab6d2341a7b9` (retry interrupted kill and inject test); `8b1dc7ba9b14a51d3937b079fb515ee5c5058584` (fix exact-source checker/test boundaries and report formatting).
- Exact source SHA `8b1dc7ba9b14a51d3937b079fb515ee5c5058584`: SkipDBv2 Regression `51580319046`, process inventory `51580319003`, HTTPD security `51580318984`, NVRAM transaction audit `51580319076`, and XY-C1 host-validation workflow `51580318975` all **PASS**. The SkipDBv2 workflow built all targets, passed CTest and the focused daemon readiness test, and passed the source-order checker.
- XY-C1 firmware-input detection found no production firmware input changes, so firmware Build/TRX/artifact steps were skipped. This is host-only validation; no current-source firmware artifact or physical-router L4 result is claimed.
- Earlier exact SHA `0db42aff6aaa1305cbdd24b4cf59ddffa2b5a401`: SkipDBv2 Build/Scheduler Restore `51579952033`, PID cleanup `51579951991`, SkipDBv2 Regression `51579951968`, Process Inventory `51579951921`, HTTPD `51579951964`, and NVRAM `51579951881` all **PASS**.
- Next work: stop repeating the completed daemonization slice; pursue the P1 RC/PID 1 startup-result propagation path or another distinct process-control defect only with concrete evidence and a deterministic regression.
---

## 2026-12-24 — Bind XUPnPD restart PID files to process generation

- XUPnPD restart helper previously relied on numeric PID identity, allowing a stale PID file to become ambiguous after PID reuse. Commit `2e70cb8f92bd50f23e3083d969b8bd9b31b046fe` changes PID files to contain PID plus `/proc/<pid>/stat` start time, publishes them with O_EXCL, and requires an exact generation match before stale cleanup/restart. The focused GNU++98 ASan/UBSan regression `51574361953` PASS.
- Exact SHA `2e70cb8`: process lifecycle inventory `51574361889`, workflow size guard `51574361886`, and HTTPD security `51574361994` PASS. Process lifecycle regression `51574361918`, NVRAM `51574361812`, and XY-C1 `51574361841` remained pending; XY-C1 was building at the last check.
- AI handoff contract run `51574361853` failed because the prior handoff document rewrite removed mandatory checkpoint wording and section headings. Restored the exact validator contract in this follow-up. Verify its own exact-head workflow before claiming it green.
- Verification boundary: no latest-SHA firmware build or physical-router validation is claimed. Main parent before this documentation correction: `2e70cb8f92bd50f23e3083d969b8bd9b31b046fe`.

---

## 2026-12-24 — Retry transient process identity races during daemon readiness checks

- detect_link and detect_internet could see a live child before its PID file was published. Their shared readiness poll previously failed immediately on UNKNOWN/EAGAIN rather than retrying inside its bounded wait. The helper now retries only EAGAIN; other UNKNOWN states remain fail-closed. Source commit: `aec822646c1c9a2972a9b983a5f07d87c6affbd4`.
- The first focused Actions attempts exposed a test-fixture daemon-name mismatch, not a production failure. Corrected the fixture in `0f15f0831047ec93b84b3afd9e3b32d1a28dd025`; exact detect_link run `51572939681` and detect_internet run `51572939809` both PASS.
- A second, related race existed in the shared detached-daemon startup postcondition: process_inventory_scan deliberately returns UNKNOWN/EAGAIN when argv/stat identity changes during its bracketed procfs snapshot. The read-only startup postcondition now retries only this transient code within its existing bounded attempts; other errors still fail closed. Added recovery and timeout regression cases. Source commit: `74a2ce138549bb957b44ee9caacc960408515c4d`.
- Exact SHA `74a2ce1`: process inventory `51573522962`, watchdog `51573522944`, AP/router checked-consumer `51573522968`, HTTPD security `51573522864`, VPN server lifecycle `51573522967`, WAN route `51573522927`, and WAN DHCP callback `51573522972` PASS. Process lifecycle regression `51573522979`, NVRAM audit `51573522898`, and XY-C1 `51573522952` remained in progress at checkpoint. The detached-daemon policy compile/run step had not yet executed; do not claim it passed.
- Verification boundary: no current-source firmware build or physical-router test is claimed. Main source parent before this documentation checkpoint: `74a2ce138549bb957b44ee9caacc960408515c4d`.

---

## 2026-12-24 — Harden PPPD, rp-l2tp and ebtables child ownership

- PPPD UUCP stale-device lock removal/publication is now serialized by a validated persistent sidecar flock guard. This closes the race where a second process could unlink a replacement lock after acting on an earlier stale-PID read. LOCKLIB remains unchanged. Source commit: `c4881a8bb2de1041cea8fbc8addc25fe4b302b42`.
- rp-l2tp now terminates and synchronously reaps the exact pppd child if event-loop exit registration fails, before PTY/session cleanup. Source commit: `e3196cf38ff9da20dd903f67f3b643b9012c1d0b`; a checker-only follow-up corrected the ESRCH assertion at `33ccfa88a9a43ac0d0808d26acd21be36ce69f95`. Focused Actions run `51567355521` passed; XY-C1 run `51567189518` passed for the earlier rp-l2tp source SHA.
- ebtables no longer uses process-wide `wait(NULL)` for modprobe. It captures the exact child PID, retries EINTR, checks successful exit, and uses `_exit(127)` for exec failure. GNU89 Werror ASan/UBSan regression added. Source commit: `9144a3ce37f7da074193dd1412d13835dd3b968b`.
- Added CI coverage that builds and executes the packaged static ebtables binary. Its first run `51569874490` exposed the existing commented-out `<netinet/ether.h>` include in `useful_functions.c`; this was corrected in `ae0db079d67282e9855968df23be513cbdcd25c6`. The exact-SHA ebtables workflow `51570109552` now passes the policy test, static package build, binary `--version`, and production source checker.
- Exact current-source companion Actions: process inventory `51570109493`, HTTPD security `51570109564`, workflow-size guard `51570109555`, AI handoff contract `51570109540`, and NVRAM transaction audit `51570109480` all PASS.
- Focused review of LPRng wait/reap order, vsftpd ptrace/wait cleanup, Lua nixio, and 802.1x startup handling found no additional actionable source defect. Do not repeat these audits absent new evidence.
- Verification boundary: the ebtables static executable built and ran on the Actions host. XY-C1 passed for the earlier rp-l2tp input only; no current-SHA firmware build or physical-router validation is claimed. Main parent before this documentation update: `ae0db079d67282e9855968df23be513cbdcd25c6`.

---

## 2026-12-24 — Serialize PPPD stale device lock removal

- The Linux PPPD UUCP lock path read a stale PID and later unlinked the pathname without inter-process serialization. Two PPPD instances could both observe the same dead owner; after one recreated the lock for a live session, the second could unlink that replacement based on its old read and create another. Both PPPD instances could then believe they owned the same serial device.
- Add a persistent sidecar advisory flock guard around the complete stale-read / stale-unlink / O_EXCL-create / PID-write critical section. Validate the guard as an owned regular single-link non-group/world-writable inode, reject symlink/hardlink substitution, and recheck its pathname inode after acquiring the lock. Keep LOCKLIB builds unchanged.
- Add a real fork-based regression proving a competing process cannot enter until the guard is released, plus symlink and hardlink rejection cases. Extend the existing PPPD regression workflow and source contract.
- Local host validation: GNU89 `-Wall -Wextra -Werror` plus ASan/UBSan regression passed on the development container. Exact-main Actions remains the CI gate. No target firmware build or physical-router validation is claimed.
- Parent main: `432ed1c7ecdb31a9aa82e5a6c487ea2dea28c984`.

---

## 2026-12-24 — Clear reaped BCrelay PID before pptpd shutdown

- `pptpmanager.c` centrally reaps every child with `waitpid(-1, ..., WNOHANG)`, but BCrelay is not a connection slot. Once that child was reaped, `pptpd.c` retained its old `bcrelayfork` value and unconditionally sent SIGTERM to it after the manager returned. The PID could already have been reused by an unrelated process.
- Notify the daemon immediately after each successful waitpid. A narrow policy helper clears the tracked companion PID only when the reaped PID matches exactly; invalid or unrelated child IDs leave it untouched. Add unit coverage and static checks for callback declaration, ordering and ownership.
- Exact-SHA PoPToP PID-file/startup stability workflow is required. No target firmware build or router hardware validation is claimed.
- Parent main: `b1ab984292654f72ae7fdbe9ab76f83b2cfab59a`.

---

## 2026-12-24 — Recheck Firefly pidfile authority after final generation read

- Review of `os_signal_server()` found the final process-generation read occurred after its only pidfile-inode check. If the pidfile path were replaced while that final `/proc/<pid>/stat` read was running, a still-live old process generation could be signalled even though the old pidfile inode no longer owned service authority.
- Move the inode/path revalidation after the final generation read and immediately before `kill()`. Preserve both process-generation checks, executable identity validation, bounded PID-file parsing, and legacy PID-only record compatibility.
- Add a deterministic C regression that simulates a successful final generation observation followed by pidfile replacement; the old inode must fail the final authority check. Strengthen the Python integration contract to require final generation read/match → pidfile inode revalidation → signal.
- The existing `.github/workflows/firefly-config-stability.yml` already covers the touched production source, regression, and checker paths and compiles the C test with ASan/UBSan. Exact-head Actions is the validation gate. No local full checkout or physical-router validation is claimed.
- Parent main: `512b71db294d6a4405f86847886a1273d5a088a3`.

---

## 2026-12-24 — Correct AliyunDrive WebDAV checker fixture boundary

- Exact-head AliyunDrive WebDAV lifecycle run `51560306230` failed on main SHA `e01faadd5742927019b8c01701b0aeb42067d18d` only in `scripts/check_aliyundrive_webdav_lifecycle.py`. Shell syntax, bundled MIPSel QEMU CLI, the complete lifecycle shell regression (including the zero-generation fixture), and early `dev_init` integration all passed.
- The checker incorrectly folded the dedicated `zero-starttime` parser fixture into the generic `inaccessible malformed` procfs-state loop. The test intentionally handles zero separately: it selects `zero-starttime`, calls `ald_read_pid_starttime`, requires an empty output token, and prints its dedicated PASS marker. Restore the generic two-mode loop and make the separate zero fixture's full behavior an explicit contract.
- This is a test-contract correction; firmware source and workflow path filters are unchanged. No local full checkout was available, so no local execution is claimed. The new exact-main Actions result is required; no target/router validation is claimed.
- Parent main: `0c2681f8118e897ab71fbf0bb771d5163a41a266`.

---

## 2026-12-24 — Keep pkill zero-generation assertions isolated

- The first exact-SHA BusyBox run compiled both policy tests cleanly and passed the generic procps test, but the pkill unit test failed because its new zero-record rejection assertion overwrote the shared `start_time` output before the existing valid-record assertion checked 98765.
- Move the zero-record case after all assertions for the valid sample. Production guards are unchanged; rerun the exact-SHA BusyBox procps regression before accepting the fix.
- Parent main: `184696d867e50b8e619e486ccded69350dcb05b0`.

---

## 2026-12-24 — Reject zero generations in BusyBox signal identity readers

- BusyBox's generic field-22 parser accepted zero and its strict `procps_read_pid_start_time()` API forwarded that value to start-stop-daemon and PID-generation signal revalidation. The custom pkill stat identity parser also accepted zero before its multi-sample command/PID checks.
- Preserve zero in generic `procps_stat_pid_start_time()` so process enumeration and display semantics do not change. Add a separate nonzero-generation predicate to the strict reader and reject zero in the pkill-specific identity parser. Regression tests explicitly prove both behaviors.
- Exact-SHA BusyBox procps stat regression workflow required; this is host policy coverage, not a router firmware build.
- Parent main: `e01faadd5742927019b8c01701b0aeb42067d18d`.

---

## 2026-12-24 — Keep AliyunDrive source checker aligned with zero-start-time matrix

- The lifecycle test now includes the zero-only procfs generation case alongside inaccessible and malformed stat records. Align the Python source-contract checker with the expanded matrix so a strict test-list assertion cannot regress the new case.
- Parent main `63b4a1b3efc6ee52c160035eaf25b2d5af7e8089`.

---

## 2026-12-24 — Reject zero-generation AliyunDrive WebDAV process identities

- `ald_read_pid_starttime()` accepted field 22 after decimal validation alone, so a zero-only value could be stored as a PID/starttime identity for the daemon inventory used before TERM/KILL.
- Require at least one nonzero digit in the parser. Add a deterministic synthetic procfs mode returning field 22 = 0; the parser must fail and emit no token. Pin the source guard and test marker in the existing lifecycle checker.
- Exact-SHA AliyunDrive WebDAV lifecycle workflow required; no hardware/router validation claim.
- Parent main: `3c3c0e945990dbf6d85a47eb7a26d1a8eb63985a`.

---

## 2026-12-24 — Reject zero-generation rstats identities before storage restore

- `func_rstats_identity()` accepted decimal field 22 equal to zero and could export it into the PID snapshot used before TERM and destructive storage restore.
- Require a nonzero start_time digit. The transaction regression now relies on the real restore path (rather than calling an un-sourced shell function): a matching comm/executable PID 997 with start_time=0 must make the complete procfs inventory UNKNOWN, abort restore, leave the old storage tree/archive/lock intact, and produce no signal or rename.
- The first exact-SHA MTD workflow run caught only a test-harness mistake (`func_rstats_identity` is defined in the generated production-script copy, not the regression shell). The new test verifies the observable fail-closed caller contract directly.
- Exact-SHA MTD storage save/restore transaction workflow required; no device-level behavior claimed.
- Parent main: `e3721a96c83c13876cf92a957e79a0acc888c9a6`.
---

## 2026-12-24 — Reject zero start_time in NFS daemon process identity

- `func_process_start_time()` accepted any decimal field 22, including zero, and passed it into NFS daemon presence and signal snapshots. A zero-only token is not a valid process generation.
- Require at least one nonzero digit after decimal validation. Add an integration case with otherwise valid rpc.mountd/rpc.nfsd state and field 22 set to zero; the parser must return UNKNOWN with no output, and `stop` must fail without invoking kill or exportfs. Extend the NFS workflow's inline source contract.
- Required CI: NFS daemon start/reload lifecycle regression and process lifecycle inventory.
- Parent main `d9774d1e0bc906297258357f038a79a4befd5fe6`.

---

## 2026-12-24 — Reapply unique ChinaDNS mock staging paths

- The Shadowsocks lifecycle test restoration reintroduced the original literal trailing `$` in its three ChinaDNS mock staging paths and updated the static assertions to match those non-unique values. Those child processes could still share a procfs directory and two state-marker temp files while readiness and cleanup overlap.
- Reapply child-PID suffixes (`$$`) consistently to the proc directory, PID marker temp, and state marker temp; keep the source assertions pinned to those unique values. Full lifecycle coverage remains intact.
- Exact-SHA Shadowsocks lifecycle and process-lifecycle regression workflows required. No router-hardware validation claim.
- Parent main: `c68e5de29a8a62da20404bd7b04e29d2e6e90a94`.

---

## 2026-12-24 — Reject zero process generations in ZeroTier daemon identity

- `zerotier_read_process_start_time()` checked field 22 only for decimal syntax, so a zero-only start_time was exported as a stable PID generation. This private reader feeds the complete daemon inventory and TERM/KILL gates.
- Require a nonzero digit in both the awk stat parser and the shell token boundary. Add a fake exact-executable/argv daemon with start_time=0 and assert the direct matcher and stop inventory return UNKNOWN, with no signal or stop wait. Extend the ZeroTier source-contract checker.
- Required CI: ZeroTier lifecycle stability regression; no router-hardware validation claimed.
- Parent main `053bef3b329c14fa6c6a7c95e223561678bf9087`.

---

## 2026-12-24 — Reject zero start_time in xupnpd restart identity parser

- `xupnpd_parse_proc_stat_start_time()` accepted numeric field 22 equal to zero, then exported it as a valid PID generation. The restart path uses this token to revalidate the daemon before signaling, removing the pidfile, and launching a replacement.
- Treat a zero generation as malformed (`EINVAL`), preserve the previous output value on failure, and add a C++ regression using an otherwise valid /proc/PID/stat record with field 22 set to zero. Extend the source-contract checker.
- Required CI: `XUPnPD restart PID generation regression`; no device-level behavior claimed.
- Parent main `92b7b32a2982b643387e34c5d73a708478a8c461`.

---

## 2026-12-24 — Restore complete Shadowsocks lifecycle test and isolate ChinaDNS staging

- The follow-up commit `873fad16e2e4f0ee304012eacdbb0a14379b5ac1` did not actually restore the complete test: it removed the `expect_status()` declaration and hundreds of following lifecycle assertions. The source was therefore not safe to retain.
- Rebuild the file from its known clean version at `df8277b3e0b6ca84e854c98264348c9df291d577`, then make only the three intended staging-path changes from literal `$` to child PID `$$`. Add in-test assertions for all three paths; retain the full original lifecycle cases.
- Exact-SHA CI must run the complete `sh -n`, bounded process lifecycle, and Shadowsocks contract checks. Production service code is unchanged.
- Parent main `873fad16e2e4f0ee304012eacdbb0a14379b5ac1`.

---

## 2026-12-24 — Escape function parentheses in DNS Forwarder test extractor

- The exact-SHA DNS Forwarder workflow on `c82d517c2348cc0457c9aef24ea2456fd469405a` reached the new lifecycle regression and failed because the test's AWK ERE used unescaped parentheses in the function header pattern, so it extracted an empty file. The production nonzero start_time guard passed source-contract checks; the failure was in test scaffolding.
- Escape literal parentheses and the opening brace in the AWK range expression so the exact production reader is extracted and executed.
- Parent main `468dbc22f5e2c9142bb15ab5dd95002f5f43beaa`; rerun the dedicated DNS Forwarder launch-path workflow and broad process lifecycle regression.
 
---

## 2026-12-24 — Repair Shadowsocks lifecycle test and isolate ChinaDNS staging

- The exact-SHA run `51556653175` for `468dbc22f5e2c9142bb15ab5dd95002f5f43beaa` failed at `sh -n`: the follow-up had duplicated the remainder of the lifecycle test and dropped the `expect_status()` declaration. Its intended per-process staging change was also absent; the original three paths still ended in a literal `$`.
- Restore the single complete test file from its clean parent, change the ChinaDNS proc directory and both marker staging paths to use the child shell PID (`$$`), and assert all three exact path forms before the success marker.
- The exact-SHA Shadowsocks proxy process lifecycle workflow must pass; production service logic is unchanged. No router hardware validation claim.
- Parent main: `66ed1c31a94f8f61d6dbe0255e9a09e044703891`.
---

## 2026-12-24 — Refresh cross-session handoff checkpoint

- Captured the live main parent as `0d73d707e0369bb48bd6c4cf217b0f381908204f` and frozen backup as `72f4f157a084f8184b9597ca5bf334b8080e5807`; recorded the recent commit titles and exact-SHA workflow states in the new top-level continuation block of `SESSION_HANDOFF.md`.
- The checkpoint explicitly separates verified repository state from follow-up work. CI is not called PASS unless an exact-head run reports success; no router hardware validation is claimed.
- Parent main `0d73d707e0369bb48bd6c4cf217b0f381908204f`.

---

## 2026-12-24 — Reject zero-generation Dropbear process identities

- `dropbear_process_stat_identity_read()` accepted decimal-only `/proc/PID/stat` field 22, including zero, then published it as the PID/start-time generation used by executable snapshots and TERM/KILL authorization.
- Require a nonzero digit after the existing decimal validation. Add a same-comm/same-executable zero-generation fixture that requires process state UNKNOWN, stop failure, and an empty signal log.
- Exact-SHA Dropbear executable identity lifecycle workflow is required. This is host regression coverage, not router-hardware validation.
- Parent main: `c82d517c2348cc0457c9aef24ea2456fd469405a`.

---
## 2026-12-24 — Reject zero process generations in AliDDNS keeper identity

- `aliddns_keeper_read_start_time()` treated a zero-only field 22 as a valid decimal generation. The keeper PID matcher and group shutdown path depend on this reader before signalling, so the private parser bypassed the shared process inventory's zero-generation rule.
- Require at least one nonzero digit in the procfs start_time token. Add a fake procfs keeper record proving the reader returns UNKNOWN (status 2) for an otherwise well-formed zero-generation stat line.
- Exact-SHA broad process-lifecycle regression includes the AliDDNS keeper lifecycle test.
- Parent main `2b86b0f5b09a4f861a04492b0084131821487b14`.

---

## 2026-12-24 — Reject zero process generations in AdGuardHome procfs snapshots

- `adg_read_process_snapshot()` accepted a decimal-only field 22, including zero. Its PID/start-time snapshot is the foundation for AdGuardHome's exact executable/argv validation and TERM/KILL gates, so a zero-generation task could be represented as a reusable identity token.
- Require at least one nonzero digit in field 22. Add an isolated procfs fixture proving that an otherwise valid stat record with start_time=0 returns UNKNOWN (status 2) instead of an identity.
- Exact-SHA AdGuardHome process identity workflow is required; this is host regression coverage, not router-hardware validation.
- Parent main `b2d54fc9ea4c3b740b53b55883226e14bf52e4b2`.

---

## 2026-12-24 — Reject malformed Redsocks procfs generation tokens

- The Redsocks `/proc/PID/stat` parser's case pattern accidentally accepted its non-decimal alternative: `*[!0-9]*` shared the success arm with valid nonzero values. A malformed field 22 such as `4000x` could therefore enter the PID/start-time snapshot used before TERM/KILL.
- Reject empty and non-decimal tokens explicitly, then require at least one nonzero digit. Add a matching-comm/executable malformed-generation fixture and prove stop fails without issuing any signal; retain the existing zero-generation regression.
- The exact-SHA Redsocks lifecycle stability workflow must pass. This is source-level fail-closed hardening, not a router hardware validation claim.
- Parent main: `9b4feb9253d168bef35a06757a3d2bcf87ca3716`.
---

## 2026-12-24 — Reject zero process generations in iperf3 private procfs reader

- `iperf3_read_stat_summary()` accepted an all-zero field 22 after a decimal-only check. The wrapper uses this parser to identify its managed server and to revalidate identity before TERM/KILL, so shared process inventory checks alone were insufficient.
- Require a nonzero digit in the parsed start_time token. Add a server-shaped fixture with the correct executable and `-s` argv but a zero generation; stop must return UNKNOWN and leave the prior signal count unchanged.
- Exact-SHA iperf3 process lifecycle and broad process-lifecycle workflows must pass. Linux 4.4 check-then-signal limitations remain unchanged.
- Parent main `80b4378f1bf9045d4546a6a55f0faddae3da1162`.

---

## 2026-12-24 — Reject zero process generations in Adbyby private procfs identity

- `adbyby_read_process_start_time()` accepted an all-zero field 22 after checking only decimal syntax. Both the main daemon snapshot/TERM path and the optional memory-helper snapshot/SIGKILL path rely on this private reader, so the shared process inventory guard did not protect them.
- Reject a zero-only start_time token in the AWK parser. Add isolated daemon and memory-helper regressions that require UNKNOWN/no signal; the daemon test also checks that DNS/firewall cleanup remains blocked.
- Exact-source Adbyby stop-postcondition and process-lifecycle workflows must pass on the resulting SHA. Linux 4.4 check-then-signal limitations remain unchanged.
- Parent main `25fe994c51adea22b446ca99afab9f8037da7c84`.

---

## 2026-12-24 — Reject zero start-time tokens in Transmission private procfs reader

- `transmission_proc_stat()` accepted an all-zero `/proc/PID/stat` start-time after checking only decimal syntax. Transmission's identity snapshots and stop/reload paths use this private parser, so the shared inventory zero-generation hardening did not cover this private authority source.
- Reject a start-time token without a nonzero digit as UNKNOWN. Add parser, full inventory, status, and stop regressions, with an empty signal log required for the zero-generation process.
- Extend `scripts/check_transmission_process_identity.py` to enforce the parser condition and the new test marker. The dedicated Transmission identity workflow watches all modified paths.
- Parent main `24f8f57653bd4b463995333251fcddf7e2a979ef`; source-level lifecycle hardening only, no hardware-router validation claim.

---

## 2026-12-24 — Correct Aria2 checker function boundary extraction

- Post-commit diff inspection caught a quoting error in the new static checker: its `proc_stat_end` lookup searched for literal backslash-n characters rather than the source file's newline sequence. The production parser and test changes are intact, but the checker would raise `ValueError` before evaluating the new contract.
- Bound the extracted `aria_proc_stat()` source region to the next stable comment marker instead of embedding newline escapes. This keeps the source assertion independent of line-ending representation.
- Parent main `${base}`; exact-SHA Aria2 workflow remains queued on the parent commit and will be rerun for this checker correction.

---

## 2026-12-24 — Reject zero start-time tokens in Aria2 private procfs reader

- `aria_proc_stat()` validated `/proc/PID/stat` field 22 as decimal but accepted an all-zero value. Aria2's PID-scoped identity and stop snapshot use this private parser, so the shared process inventory hardening did not protect this caller.
- Reject start-time strings without a nonzero digit as UNKNOWN. Add parser, full inventory, status, and stop regressions; the stop call must return UNKNOWN and leave the mock signal log empty.
- Extend `scripts/check_aria2_process_identity.py` to enforce both the parser guard and regression marker. The dedicated Aria2 workflow watches the source, test, and checker.
- Parent main `842468b569fae1b93174b63c293cb4083e8b7c05`; source-level identity hardening only, no router-hardware validation claim.

---

## 2026-12-24 — Keep mock PID 1 stat fixtures valid after zero-generation checks

- The exact-SHA shared process lifecycle run for `f3438936235b18e7c2c871e49f99e958aab2711f` passed the new SmartDNS zero-generation regression but failed the shared shell process test at its first confirmed-ABSENT assertion.
- Root cause was test data, not the new process parser: all three fake PID 1 stat records had extra numeric fields, placing `0` in the Linux `/proc/PID/stat` start_time position and `100` one field later. The stricter parser correctly classified that invalid baseline record as UNKNOWN, so absence could not be proven.
- Rewrite all three PID 1 fixtures to the canonical field count, with field 22 set to a nonzero generation. Keep production fail-closed logic unchanged.
- Parent main `f3438936235b18e7c2c871e49f99e958aab2711f`; rerun exact-SHA process lifecycle regression.

---

## 2026-12-24 — Reject zero SmartDNS process-generation tokens

- The SmartDNS-specific `smartdns_read_process_start_time()` parser still accepted `/proc/PID/stat` field 22 when it was all zero. Unlike the shared shell/C inventory parsers and Ralink IAPPD parser, this private reader only checked that the field was decimal, allowing an unusable generation sentinel to enter SmartDNS PID-scoped signal snapshots.
- Reject start-time strings with no nonzero digit. Add a SmartDNS lifecycle regression that checks the reader directly, expects process state and stop preflight to return UNKNOWN, and verifies no TERM/KILL signal is issued for the zero-generation record.
- Extend `scripts/check_smartdns_lifecycle.py` to enforce the parser guard and regression marker. The existing process-lifecycle workflow path-filters `trunk/user/smartdns/**` and runs the shell syntax check, lifecycle fixture, and static integration checker.
- Parent main `cf6839b3e6af95b27e2f40066ea8beaa0dc92274`; no hardware-router validation claim.

---

## 2026-12-24 — Reject zero start-time tokens in every shared shell inventory path

- The exact-source process lifecycle regression exposed a second shell stat parser that the first zero-generation hardening missed: `pl_process_state()`'s direct procfs fallback checked only decimal syntax, and `pl_pattern_read_task_identity()` did the same for pgrep's procfs fallback. A zero token therefore still returned RUNNING in the shared process-state path, while the command-line fallback could treat it as an identity generation.
- Require at least one nonzero digit in both parsers. Keep the existing direct fallback zero fixture and add a matching-command-line zero-generation regression for the pgrep fallback.
- The first exact-source regression on `3b79c3dd9292eb9e9063524b5d0a1ed9afc99c43` failed at the direct fallback assertion; this commit fixes the production parser paths, not just the fixture.
- Parent main `3b79c3dd9292eb9e9063524b5d0a1ed9afc99c43`; process lifecycle regression must be rerun on the resulting SHA.

---

## 2026-12-24 — Correct zero-start-time shell regression fixture

- The new shared procfs zero-generation guard was correct, but its shell fixture used a double-escaped `printf` newline. That wrote a literal backslash-`n` after the final stat token, so the test exercised malformed syntax rather than the zero-valued field.
- Use the same single-escaped newline format as adjacent procfs fixtures. This keeps the regression targeted at the zero start-time token and avoids a false-positive UNKNOWN result.
- Parent main `e533da2952313292c188fde73e716cd50b270d01`; exact-source process lifecycle workflow must pass after this fixture-only correction.

---

## 2026-12-24 — Reject zero process start-time generations in shared inventories

- Cross-component review found that the shared shell `pl_process_start_time()` parser and C `proc_parse_stat()` accepted an all-zero decimal `/proc/PID/stat` start-time token. The PID-file record parser already rejects zero, and the IAPPD identity reader was hardened earlier for the same reason: zero is not a usable PID-generation token for identity-bound stop/reload decisions.
- Reject all-zero values in both shared process inventory implementations. Add shell and GNU89 C regressions for `0` and `0000`, keeping malformed identity classification UNKNOWN instead of allowing it into a process snapshot.
- The existing process-lifecycle regression workflow watches the helper, both test files, and the C scanner; it runs the shell fixture and compiles/runs the C scanner under ASan/UBSan. FRP and many other service lifecycle workflows also consume the shared shell helper.
- Parent main `6f0176dcaa7f36524842203d0dd7582ab80444ba`; cross-cutting process identity hardening only, no router hardware test claim.

---

## 2026-12-24 — Retire LPRng process-registry entries in every waitpid path

- Correction to the earlier LPRng review: checking only the printer-owner `lptstatus.pid` detach was incomplete. The generic `Process_list` also stores PID plus procfs start-time records, and the clock-tick granularity of `start_time` means an immediately reused PID can have the same observed generation token. The new `plp_waitpid()` retirement from `758396b5393988431e4597ca5bf334b8080e5807` handles the common path, but `lpd_waitpid_system()` is a second raw `waitpid()` path used by the SIGCHLD process-context drain.
- Export a single `lpd_child_registry_retire_reaped(pid)` wrapper from `child.c` and use it in both waitpid paths before a positive PID is returned to any callback. The SIGCHLD path keeps SIGUSR2 blocked through callback dispatch as before; errno is preserved around registry retirement and diagnostics. Extend the source integration checker to require both wrappers to retire before returning.
- The existing ASan/UBSan policy regression covers same-tick PID reuse and duplicate registry entries. `.github/workflows/lprng-sigchld-regression.yml` already watches the affected LPRng tree and checker.
- Parent main `ce920432254107fa8f35204abd1dccacaea409cb`; source-level correction, not a hardware test claim.

---

## 2026-12-24 — Correct newline escaping in IAPP procfs regression fixtures

- Five new mock-proc stat writes used a double-escaped `printf` newline format. That appended the literal characters `\\n` to the final stat token, causing the tests to classify the records as malformed for an unintended reason.
- Normalize all five writes to a single shell escape so the invalid-state and mismatched-PID cases model valid procfs records apart from the targeted defect, and the zero-start-time case exercises the all-zero generation guard itself.
- Parent main `5379bb7621b2d6664b6761e153809102a8f982ef`; rerun exact-SHA IAPP lifecycle and process-lifecycle checks.

---

## 2026-12-24 — Reject zero Ralink IAPP start-time tokens

- Align IAPP's generation token with the shared process PID-file and LPRng identity policies: an all-zero `/proc/<pid>/stat` start-time value is not a usable process-generation token. The parser previously accepted it as numeric, leaving a sentinel value that cannot safely distinguish PID reuse.
- Reject all-zero start-time strings on both the initial and post-executable stat reads. Add a start/stop regression requiring UNKNOWN and zero launches/signals for a process record whose field 22 is zero.
- Parent main `9c08d7076dbb26ce4af672d6c79a6697fa5aee65`; rerun exact-SHA IAPP lifecycle and process-lifecycle checks.

---

## 2026-12-24 — Cover IAPP stop-side malformed identity rechecks

- Extend the Ralink IAPP regression beyond startup classification: mutate the stat state token or PID prefix from the readlink hook during a stop operation, then require UNKNOWN and verify that no signal command is emitted. This exercises the fail-closed stop path directly rather than relying only on its shared identity helper's startup caller.
- Parent main `98fd44280c1b5a3ea3330cd55ce3e54d85c0ec05`; rerun the dedicated IAPP lifecycle workflow and full process-lifecycle regression on the exact commit.

---

## 2026-12-24 — Reject malformed Ralink IAPP procfs identities

- The focused LPRng child-reap review found no equivalent PID-keyed registry defect: reaped worker ownership is detached from `lptstatus` and its start-time token is cleared before SIGUSR2 is restored or post-reap status work begins. The separate LPRng child list stores PID plus `/proc` start-time generations, and its count/termination paths revalidate each generation before acting; PID reuse does not make an old record authorize a replacement process. No LPRng source patch was justified.
- A separate review of `iappd_process_identity()` found a concrete parser gap. It validated the executable and start-time generation but did not require the PID in `/proc/<pid>/stat` to match the inspected directory, and treated any non-zombie one-character task state as valid. Corrupt or mismatched procfs data could therefore become signal authority.
- Both stat reads now require the expected PID prefix and whitelist Linux task-state tokens. Z/X/x remain confirmed non-live; malformed or unknown state is UNKNOWN. Regressions cover an invalid state token, mismatched PID, and both defects injected between executable lookup and the second stat read; every UNKNOWN case must block both launch and signalling.
- The dedicated `.github/workflows/iappd-lifecycle.yml` watches the production script and lifecycle test. Parent main `be1244ccd7d3ae6458ce0a9b5afec381aee164ef`; source-level hardening only, with no router-hardware L4 claim.

---

## 2026-12-23 — lifecycle ownership and PID-reuse follow-up

- Main before handoff update: `e925e0d4d1450c380c498463c8e56630a73bc4f8`; backup reference: `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- CI queried against `e925e0d4d1450c380c498463c8e56630a73bc4f8`:
- MiniUPnP options parser whitespace and pointer safety: completed / success (run 51549091191)
- MiniUPnP NFQUEUE SSDP packet framing regression: completed / success (run 51549091255)
- AI handoff documentation contract: completed / success (run 51549091303)
- 802.1x event-loop, descriptor and RADIUS safety: completed / success (run 51549091279)
- MiniUPnP UDP datagram receive framing regression: completed / success (run 51549091227)
- MiniUPnP network and lease text input safety: completed / success (run 51549091094)
- MiniUPnP select descriptor bounds regression: completed / success (run 51549091153)
- MiniUPnP SSDP M-SEARCH header bounds regression: completed / success (run 51549091189)
- Firefly stop and presence now use executable identity plus PID-file-authorized graceful termination.
- aria2 and Transmission reload use generation-bound HUP delivery and propagate unconfirmed outcomes.
- XUPnP removes the reaped-child mapping before callback dispatch to avoid a PID-reuse registry race.
- Shadowsocks ChinaDNS test fixtures are atomically published and all daemon markers are reset before the final ABSENT assertion.
- Next review target: LPRng child registry cleanup versus callback dispatch ordering in `src/common/child.c`; only patch if verified.

## 2026-12-24 — Publish ChinaDNS fixture state before process readiness

- The process-lifecycle diagnostic on `368581ba3e3ef64d17ba573c86656917c56647ea` identified the exact residual state: `chinadns-ng`, `chinadns-ng.pids`, and its launch counter. A concurrent cleanup follow-up `35240b0e4b0528b8225a961b8c7bc5b4c7beaf47` clears the ChinaDNS markers at the aggregate absence check, but the underlying race is in the mock command ordering.
- The Chinadns mock publishes the complete `/proc/4247` directory first. That directory is the identity-startup readiness signal; the test can then run duplicate checks and remove the state markers while the mock is still writing the PID list and state file, allowing the late writes to recreate them. Stage and atomically rename both state markers first, then publish the proc directory as the final readiness signal. No state writes occur after the process becomes observable.
- Keep the aggregate absence regression and failure-only diagnostics unchanged. Parent main `35240b0e4b0528b8225a961b8c7bc5b4c7beaf47`; rerun exact-SHA process lifecycle and Shadowsocks process tests.

---

## 2026-12-24 — Diagnose Shadowsocks aggregate-presence regression fixture

- Exact-SHA process-lifecycle jobs for `d10a7b3c7e728efeb835ae4411bdd007d03d6178` and `907ae147ae2f1a8738547ec5e6e6e940e0f4b7e0` both fail in `trunk/user/shadowsocks/tests/process_lifecycle.sh` at the aggregate absence check: `ss_service_presence` returns PRESENT although the test just reset its proc fixture and removed the DNS proxy state markers. This is isolated from the RStats/LLTD source edits; the LLTD workflow contract itself passes on 907ae.
- Replace the opaque single assertion with a failure-only diagnostic that lists residual mock state files and proc entries, then reports the tri-state result for each daemon plus the monitor. The original expected semantics remain unchanged: PRESENT fails, ABSENT passes, UNKNOWN fails.
- Next action: use the exact-SHA Actions log to identify the leaking fixture, then correct its cleanup or process-state contract rather than weakening the aggregate assertion. Parent main `907ae147ae2f1a8738547ec5e6e6e940e0f4b7e0`.

---

## 2026-12-24 — Bind LLTD shutdown to the bridge PID-file identity

- LLTD startup already constructs `/var/run/lld2d-{IFNAME_BR}.pid`, waits for the daemon's PID/start-time authority, and the daemon validates its PID-file descriptor. However, `stop_lltd_unlocked()` still used name-wide `kill_services("lld2d")`, allowing a stop/restart to target unrelated same-name instances instead of the single LLTD daemon owned by this bridge.
- Stop now builds the same per-bridge PID-file path, validates its bounded formatting, and calls the PID-file-only `kill_services_with_pidfiles(NULL, pidfiles, "lld2d", 0, 2, 1)` transaction. The existing LLTD lifecycle lock, 2-second graceful period, and bounded force policy remain intact.
- Update both LLTD integration assertions to require the matching bridge PID-file path and prohibit name-wide stop. The process-lifecycle regression workflow watches `services.c` and `check_process_lifecycle_integration.py`.
- Parent main `397ba3eea04b507460e1d6b25ddfb5ca10e8313d`; source-level process-identity hardening only. No router-hardware L4 validation is implied.

---

## 2026-12-24 — Bind RStats shutdown to its published PID generation

- `start_rstats_enabled_unlocked()` and RStats notifications already required the daemon-published `RSTATS_PID_FILE` record (PID plus procfs start time), but `stop_rstats_unlocked()` still used the generic name-wide `kill_services("rstats")` path. That bypassed the authority already established for the service and could signal an unrelated or replacement process that merely matched the process name.
- Change stop to the PID-file-only transaction `kill_services_with_pidfiles(NULL, { RSTATS_PID_FILE }, "rstats", 0, 3, 1)`. The lifecycle helper revalidates the selected PID-file generation before TERM and any force escalation; a missing PID-file plus live same-name process remains UNKNOWN/fail-closed rather than authorizing a name-wide kill. Keep the existing RStats lifecycle lock and timeout/escalation policy.
- Add an integration source contract requiring the PID-file-only stop and forbidding fallback to `kill_services()`. The shared process PID-file unit tests and full process lifecycle regression are already part of `.github/workflows/process-lifecycle-regression.yml`, which watches both changed files.
- Parent main `1b45036984e6dddb07e6b500164146b3d6dbe819`; source-level safety hardening only. No router-hardware L4 validation is implied.

---

## 2026-12-24 — Align storage hotplug contract with Firefly PID-file shutdown

- The USB storage hotplug run on parent main `e2f922a3e0d11ab50c9f44836a03681fcbd6b0b7` reached the complete storage caller-graph checks, then failed only because `check_storage_safe_remove.py` still required `kill_services(svcs, ...)` for Firefly. The production stop path now uses `/usr/bin/mt-daapd -k`, which validates its PID-file owner executable/start time, followed by a bounded executable-identity absence wait.
- Keep the shared Firefly stop preconditions (tri-state process check; no executable-support check in the stop path), and assert the dedicated PID-file-authorized graceful stop plus bounded wait. Preserve the generic name-wide stop contract for MiniDLNA; Transmission remains on its stricter shell adapter.
- Exact-SHA USB hotplug regression: THIS COMMIT. Parent SHA `e2f922a3e0d11ab50c9f44836a03681fcbd6b0b7`: Process inventory #51544561859 PASS; HTTPD security #51544561907 PASS; USB hotplug #51544561832 failed at the stale checker assertion described above.

---

## 2026-12-23 — Harden Optware process identity and reload delivery

- Optware teardown always invokes the service shutdown helper; missing `/opt/etc/init.d` now fails closed before swapoff/unmount (`c7326e671dc0e367f864bd34cf4813d5b8345ba9`).
- Aria2 and Transmission stop use the shared identity-bound helper instead of `killall` and a quoted multi-PID `kill -9`; long executable names whose Linux `comm` is truncated are verified using `/proc/PID/cmdline` argv[0] (`b5d750ac98f65dba923ed09750d13f8720a651b5`).
- Identity-bound HUP reload source commit: `not located`; hook-test fixture commit: `not located`. The helper counts accepted delivery and reports absent if all captured generations vanished; Aria2/Transmission return absent/UNKNOWN instead of false success.
- Exact-SHA main Actions: AI handoff documentation contract #51542537645: SUCCESS; MiniUPnP UDP datagram receive framing regression #51542537454: SUCCESS; MiniUPnP select descriptor bounds regression #51542537707: SUCCESS; MiniUPnP NFQUEUE SSDP packet framing regression #51542537635: SUCCESS; MiniUPnP SSDP M-SEARCH header bounds regression #51542537779: SUCCESS; 802.1x event-loop, descriptor and RADIUS safety #51542537520: SUCCESS; MiniUPnP network and lease text input safety #51542537619: SUCCESS; MiniUPnP options parser whitespace and pointer safety #51542537678: SUCCESS.
- Exact-SHA HUP source Actions: no push runs returned.
- Exact-SHA stop/reload hook Actions: no push runs returned.
- No physical-router L4 validation is claimed.

---
---

## 2026-12-24 — Make OpenVPN PID-file absence role-aware across client/server instances

- `openvpn_read_process_identity()` previously treated `ENOENT` as proof that the selected OpenVPN role was stopped. Its stop callers could then proceed with TUN/TAP cleanup and staged-config deletion while the daemon was still running. A plain process-name inventory check would be too broad because OpenVPN client and server share the same executable and may run concurrently.
- On a missing role PID file, the reader now scans the complete `openvpn` inventory. It reports ABSENT only when no OpenVPN process exists, or when the sole inventory entry exactly matches the opposite role's PID-file identity (PID, start time, argv hashes, and comm). Unclassified or multiple process generations remain UNKNOWN/EAGAIN. The opposite-role probe disables recursive missing-file recovery.
- Regression coverage checks exact other-role identity, PID generation mismatch, multiple inventory entries, null/empty inputs, and ABSENT/RUNNING/UNKNOWN error semantics. The focused GNU89 `-Wall -Wextra -Werror` ASan/UBSan test passes.
- Source changes: `5f5924e` added the missing-file scan; `8a43b5f` made exclusion role-aware; `f57f1ee` guarded the empty snapshot before indexing. The pre-existing VPN lifecycle source checker was updated in `345e861` after exposing an obsolete assertion. The focused workflow's guard assertion was corrected in `2b1347f`.
- Exact-SHA VPN lifecycle `51537754000`, process inventory `51537753957`, OpenVPN credential staging `51537753968`, NVRAM `51537753966`, HTTPD `51537753971`, AP/router `51537754003`, and IPv6 service-type `51537754035` passed on `f57f1ee`. Latest OpenVPN focused run `51537947677`, HTTPD `51537947644`, workflow-size `51537947635`, and AI contract `51537947763` passed on `2b1347f`. XY-C1 firmware validation `51537754026` was still IN_PROGRESS at handoff.

---
## 2026-12-24 — Reject daemon reload success when no captured process accepts the signal

- MiniUPnP commit `5b097371745b7640ca83ee35d7bd43b4903ad72a` and Inadyn commit `6e1d2265c5528c25c8e9010d49c53f0e7aadafe7` close the same lifecycle false-success pattern: a complete PID/start-time preflight was followed by a race where every captured generation disappeared, but `ESRCH` was treated as success and the caller reported a reload that no daemon accepted.
- Both snapshot helpers now count successful targeted signals and return `ESRCH` if no captured target accepted the notification. A stale target remains harmless when another captured process accepts it. Tests cover all-target disappearance before signal, all `kill()` calls returning `ESRCH`, and mixed stale/live delivery.
- MiniUPnP exact-SHA GNU89/ASan/UBSan and caller integration workflow `51535677328`: PASS; miniupnpd config `51535677394`, inventory `51535677314`, workflow-size `51535677297`, AI handoff `51535677408`: PASS. Inadyn exact-SHA lifecycle workflow `51535856508`: PASS; inventory `51535856548`, DNSMasq `51535856606`, HTTPD `51535856539`, AP/router `51535856615`, WAN route `51535856514`: PASS.
- Current-SHA XY-C1 run `51535856572` was IN_PROGRESS and NVRAM transaction audit `51535856590` PENDING at handoff. Earlier XY-C1 run `51533654241` completed PASS but validates only its older production input. No physical-router L4 result is claimed.

---

## 2026-12-24 — Use stable function boundaries in ESRCH source contract

- The first ESRCH workflow integration commit encoded newline delimiters twice inside the inline Python source, so its callback extractor would search for a literal backslash sequence rather than a C function boundary.
- Replace those delimiters with unique following-function names. This retains bounded extraction for all three callbacks without embedding escaped newlines in YAML/Python string literals.

## 2026-12-24 — Trigger ESRCH race regression for production signal callbacks

- The service-lifecycle ESRCH policy test already covered confirmed absence, persistent process, replacement PID generation, UNKNOWN recheck, and pidfile-backed targets. Its focused workflow path filter omitted the three production callbacks that must preserve `kill(2)`'s `ESRCH` result, so callback-only regressions could bypass the focused test.
- Extend both push and pull-request filters to the common RC, Inadyn and USB printer callbacks plus their integration checker. The focused workflow now verifies each callback returns raw `kill()` status and does not swallow `ESRCH`, in addition to the GNU89/ASan/UBSan policy tests.

## 2026-12-24 — Correct self-executable procfs reference in SCUT check

- The first exact-SHA SCUT run failed at the existing-live-watchdog fixture: the just-added comparison path had been serialized as `/proc/$/exe`, so the self executable link could not be resolved. The regression exposed this before any process signal or service action.
- Use the stable `/proc/self/exe` procfs alias instead of interpolating a script PID. It resolves to the shell performing the builtin inode comparison and also works when the watchdog file is sourced by the no-command regression.
- Re-run the full SCUT watchdog safety suite and firmware validation on the new exact SHA.

## 2026-12-24 — Bind SCUT watchdog identity to its interpreter executable

- `watchcat_pid_status()` previously accepted a PID when kernel start time, `comm`, and the first two argv fields matched the watchdog script. A crafted `execve` can preserve argv and set `comm` back to `ash`/ `sh` while running another executable, causing the stale-PID check to mistake a foreign process for the watchdog and suppress a needed watchdog start.
- Compare `/proc/PID/exe` with this watchdog's own `/proc/$$/exe` using the existing BusyBox/POSIX `test -ef` facility. A definite different inode is stale; missing/unreadable executable identity remains UNKNOWN and fails closed.
- Added a regression where a foreign executable has the exact expected comm and argv plus a source-contract assertion. Exact-SHA SCUT watchdog and process lifecycle Actions pending.

## 2026-12-24 — Pin aggregate watchcat presence fixtures to procfs identity

- The first exact-SHA run of the new script-identity gate correctly made the aggregate firmware-update presence check reject its old state-file-only ss-monitor fixture. The separate watchcat startup tests already published full process identity; the aggregate fixture and UNKNOWN case still modeled only pgrep state.
- Updated aggregate service-presence fixtures to publish a verified shell/script PID generation for RUNNING and a same-argv shell with unavailable executable identity for UNKNOWN. This keeps the test aligned with the new fail-closed runtime contract.

## 2026-12-24 — Verify ss-monitor script identity before idempotent start

- `start_watchcat()` used `pgrep -f /usr/bin/ss-monitor` counts to skip duplicate launch and declare readiness. A shell whose later argument merely mentioned that path could therefore be counted as the monitor, although the existing stop path correctly required the path as the shell's actual script argument.
- Added an exact script identity counter using the existing procfs snapshot (shell executable, exact script argv[1], and PID/start-time revalidation). Route monitor presence, duplicate prevention and readiness through it while preserving generic pgrep helpers for other patterns.
- Added valid-script, argv[2] impostor, unreadable-executable and duplicate-start regressions plus a source-contract assertion. Exact-SHA Shadowsocks Actions pending.

## 2026-12-24 — Align Shadowsocks source contract with identity-bound ChinaDNS gate

- The exact-SHA Shadowsocks process-lifecycle run passed shell syntax, startup, DNS proxy, shutdown, procfs generation, aggregate presence and the new same-comm foreign-executable regression. Its later Python source-contract check still required the former PID-name count call and failed on that stale expectation.
- Updated the source-contract assertion to require the executable-identity count selected by the implementation. The behavioral shell regression itself passed before this checker-only fix.

## 2026-12-24 — Bind ChinaDNS idempotency to executable identity

- `ss_start_chinadns_daemon()` treated a nonzero PID-name count as proof that ChinaDNS-ng was already running. The PIDOF/procfs name fallback can see a process with matching `comm`/argv0 but a different executable, so startup could incorrectly return success while the actual daemon was absent.
- Replaced this idempotency gate with the existing fail-closed executable-identity inventory. Added a same-comm/foreign-executable regression fixture and a source-contract assertion; the launch/readiness delta path remains unchanged.
- Exact-SHA process-lifecycle regression pending.

## 2026-12-24 — Normalize startup readiness source assertions

- The exact-SHA Process lifecycle run reached the RC startup integration block after all preceding integration checks passed, then failed because two new assertions searched whitespace-compacted C source using a string that still contained a space after the comma. Production code, GNU89 policy regression and RStats/LLTD dedicated workflows were unaffected.
- Normalize both RStats and LLTD token assertions consistently with the checker's existing compact-source convention. Exact-head Process workflow rerun required.

## 2026-12-24 — Retry transient PID-file publication races

- `process_pidfile_read_identity()` correctly reports UNKNOWN/EAGAIN when a same-name daemon is executing before its PID-file authority is published. The RStats and LLTD startup loops previously treated every UNKNOWN result as fatal, rolling back or failing before their bounded readiness probes could complete.
- Retry only UNKNOWN/EAGAIN during those bounded identity probes; all other UNKNOWN results remain fail-closed. Added a GNU89 policy regression, source-contract checks for both consumers, and exact-head workflow path coverage.
- Local GNU89/ASan/UBSan retry-classifier regression: PASS. Exact-SHA process, RStats, LLTD and companion Actions: pending.

## 2026-12-24 — Fail closed on PID 1 deferred-reap failures

- flush_pending_reaped_children() now fails closed if signal-set construction, SIGTSTP block/restore or the deferred-reap queue state is invalid; the production source contract verifies all four fatal exits.
- PID 1 all-signal handling checks sigfillset(), parent block/unblock, child reset, and shutdown/restart unmask operations. Exact SHA 650f906e4d865e980a96c0d1243032c7b9387221: BusyBox PID1 run 51526572844 PASS (six GNU89/ASan/UBSan C tests plus source contract).
- XY-C1 run 51525920587 for production SHA 3d7d83d95fc2ba1c5f502354ab43db8171e7bcb9 completed successfully: Build XY-C1, TRX verification and artifact upload all PASS. Descendants 650f906 and a3068da changed only checker/docs files, not firmware production inputs. Host firmware L3 is established for that production source SHA; no physical-router L4 test is claimed.
- The AI handoff validator on a3068dad4d313ae3d8a1c72536fd5b20e8c51bad failed because SESSION_HANDOFF.md omitted the required literal one atomic main commit; this code commit adds it.
- Process-lifecycle review found process_pidfile_read_identity() treated PID-file ENOENT as conclusive ABSENT without checking procfs. A still-running daemon could therefore appear stopped after its authority file disappeared. The fix scans procfs: only a complete no-match scan returns ABSENT; a surviving same-name process returns UNKNOWN/EAGAIN. Regression covers both a live self-process and a true no-match. Exact-SHA tests and Actions are pending.

---

## 2026-12-24 — Use typed libnftnl string setters

- Replace the deprecated generic `nftnl_rule_set()` compatibility path for nft rule table/chain strings with `nftnl_rule_set_str()`. All eight string writes now use the typed API; numeric, userdata and handle setters retain their existing typed functions.
- Add a source contract that scopes the typed API to the four table/chain builder/deleter pairs and rejects accidental reintroduction of the generic setter. The checker uses explicit argument parsing so its assertions are independent of Python regular-expression escaping. Wire it into the MiniUPnP config workflow for both push and pull-request path filters.
- API compatibility was checked against libnftnl 1.0.6-era source and current distro headers. Exact SHA `3ba69f608cd84a675b31065a0b16c9c2eda96f59`: MiniUPnP config workflow `51524167824` PASS (65 steps), both complete iptables/nftables daemon builds PASS, and compiler logs contain no deprecated generic setter warnings. The RemoteHost DNAT harness mock was updated to cover the typed setter; all ten other workflows triggered on this exact SHA also PASS.

---

## 2026-12-24 — Place iptables ifname suppression in the intended function

- Exact SHA `5299d4f74ad70df71405f96e3e97b9c56afb10a0`: complete PCP PEER iptables and nftables daemon builds PASS, but config regression failed at `scripts/check_miniupnpd_iptcrdr_update.py` because `(void)ifname;` was accidentally inserted in the preceding `add_redirect_rule2()` body, which already has `UNUSED(ifname)`, rather than in `update_portmapping()`.
- The source contract correctly detected this misplacement. Remove the redundant cast from `add_redirect_rule2()` and put it at the start of the iptables `update_portmapping()` function. The function has no other use of its legacy interface argument; this is warning-only and does not alter firewall rule selection.
- Keep the checker assertion against the actual extracted `update_portmapping()` body; exact-SHA config and both backend builds must confirm this correction.
- Other 5299 checks (event callback, select, event subscription, options, SSDP, UDP, NFQUEUE, HTTPD, AI handoff, network/lease, process and 802.1x) were green; XY-C1 and NVRAM were still running at last inspection.

---

## 2026-12-24 — Clarify MiniUPnP fallthrough and iptables bounds warnings

- Parent main: `f359dec170eb5c3817ed3b36e9709025e14619a1`. Exact SHA `5ea74ded4912271899541eb71f8180a2ba9d73e4` passed both the strict async-send enum regression and the complete iptables/nftables PCP PEER daemon builds. The follow-up PCP MAP non-match cases were committed on `f359dec170eb5c3817ed3b36e9709025e14619a1`; its config run `51522509298` was still running through MAP IPv6 integration and backend setup.
- The last successful backend build isolated three additional straightforward diagnostics: intentional ECreated→EConnecting switch fallthrough; signed/unsigned target-length comparison after target-offset ordering guards; and the iptables backend's intentionally unused interface parameter.
- Add the GCC-recognized `/* fall through */` annotation, cast the already-validated nonnegative u16 target-offset differences to `size_t`, and explicitly consume `ifname` with `(void)ifname;`.
- Extend the existing event-callback, peer-deletion and update-rollback source checkers so these choices remain locked. Full exact-SHA builds must confirm warning removal and no backend regression.

---

## 2026-12-24 — Cover PCP MAP non-match against PEER address and protocol

- Parent main: `5ea74ded4912271899541eb71f8180a2ba9d73e4`. On exact SHA `5ea74ded4912271899541eb71f8180a2ba9d73e4`, the new strict async-send enum C regression passed in config job `159228262543`; the job then continued into later MAP integration checks. Full backend build, nft callback and XY-C1 Actions were pending at last inspection.
- Extend the production-function MAP deletion harness beyond its existing different-internal-port test: same local port but a different PEER internal IPv4 address, and same address/port but UDP instead of the requested TCP.
- Both mismatch cases must return idempotent MAP SUCCESS, perform no redirect deletion and complete PEER enumeration. Add source assertions that retain exact matching on internal address, protocol and internal port.
- This is regression coverage for the existing tuple-isolation rule; it does not broaden MAP deletion authority over PEER mappings.

---

## 2026-12-24 — Unify async-send queued retry state values

- Parent main: `ae12039844adee3c9fbf0c6bdd5cb1f4ac017e46`. The last full iptables/nftables build on `ad9f19d9c04c22b00fe3053f611b3e3c327fa53c` reported an enum-conversion warning at `elt->state = state` in `sendto_schedule2()`.
- The warning exposed a functional mismatch: the queued struct's anonymous enum values were 1/2/3, while the producer's separate enum restarted at 0/1/2. EAGAIN/EWOULDBLOCK and EINTR states could therefore be interpreted differently by the select loop and retry path.
- Use one named enum for both state fields, preserve values 1/2/3, add a C `-Wenum-conversion -Werror` regression and source contract, wire both into the MiniUPnP config workflow/path filters, and declare the header dependency in both Linux backend Makefiles.
- Exact-SHA config, nft callback and both daemon backend builds must confirm this correction; the previous ad9 build PASS is not a result for the new SHA.

---

## 2026-12-23 — Native backend full-build checkpoint

- Confirmed workflow run `51520914151` PASS on exact main SHA `ad9f19d9c04c22b00fe3053f611b3e3c327fa53c` for the native iptables/nftables daemon build job.
- The PCP PEER conntrack `sockaddr_storage` to `sockaddr *` call-site mismatch is fixed; no incompatible-pointer suppression is needed in the endpoint harness.
- Follow-up work was initiated for deterministic `saved_errno` initialization and PCP MAP mismatch coverage (different PEER internal address/protocol), but the resulting publication SHA was not confirmed here. Next session must inspect live main/files/Actions before claiming those changes landed.
- First action is recorded in the current handoff checkpoint; continue by verifying and completing those follow-ups, then address remaining compiler warnings with regression coverage.

---

## 2026-12-24 — Move NAT-PMP response declarations before statements

- Parent main: `4e0b5e6cf7a0ff3593d82d7cd9e84fd891939e65`. The full-daemon build on `ad9f19d9c04c22b00fe3053f611b3e3c327fa53c` passed both iptables and nftables builds but reported a C90 mixed-declaration warning in `FillPublicAddressResponse()`.
- Move the single-address and `MULTIPLE_EXTERNAL_IP` local declarations to the start of the function, before resetting `resp[3]`. This preserves the response reset/payload behavior while compiling both preprocessor branches cleanly.
- Extend `check_miniupnpd_natpmp_public_address.py` to enforce declaration order in both configurations. The exact SHA config workflow and daemon backends must rerun before marking this warning cleared.
- Prior snapshot errno fallback commit `4e0b5e6` did not show a config workflow in the visible exact-SHA run list; the handoff now records this trigger discrepancy for verification instead of claiming the checker passed.

---

## 2026-12-24 — Initialize redirect snapshot errno fallback

- The full-daemon compile on `ad9f19d9c04c22b00fe3053f611b3e3c327fa53c` completed successfully for both iptables and nftables, but GCC still reported `saved_errno` may be used uninitialized in `get_upnp_rules_state_list()`.
- Existing branches assign errno before setting their failure flags, so no failing test established an active uninitialized read. However, the compiler cannot infer the flag-to-capture invariant across build variants. Initialize the fallback to `EIO` so incomplete snapshots always return a deterministic error even if that invariant is changed later.
- Extend `check_miniupnpd_rule_state_oom.py` (already run by the config workflow) to retain the explicit fallback. This is defensive error-path hardening, not a claim that the previous runtime path was proven faulty.
- The exact `a0a97168` SOAP/config and backend build jobs were queued/running at the last read; check their results separately.

---

## 2026-12-24 — Fix SOAP action const handling and state text truncation

- Exact SHA `ad9f19d9c04c22b00fe3053f611b3e3c327fa53c`: MiniUPnP atomic config regression PASS; full-daemon backend job PASS. Both `Makefile.linux` and `Makefile.linux_nft` installed dependencies, built with PCP PEER enabled, and produced the daemon executable. AI handoff, HTTPD, NVRAM transaction, 802.1x and process-inventory workflows also passed.
- The successful full build exposed three actionable SOAP warnings: mutable cursors were assigned from a `const char *` SOAP action, the ten-byte `PortMappingNumberOfEntries` buffer could truncate a ten-digit signed integer plus its NUL, and `is_numeric()` was dead after numeric validation moved into the shared policy helper.
- Make both SOAP action cursors `const char *`, size the number buffer conservatively from `sizeof(int)`, remove the unreferenced helper, and extend the already-invoked SOAP contract checker to guard all three decisions.
- The full backend build is currently green on the parent SHA; exact-SHA Actions after this cleanup must keep it green. XY-C1 run `51520914278` on parent SHA ad9 remained in progress at last inspection; no firmware result is claimed.

---

## 2026-12-24 — Restore legacy iptables cache-hint compatibility

- Base main: `b4a3419b93823f633f2036d85022cee87edc82c6`. Exact-SHA build run `51520438124` on `b4a3419b93823f633f2036d85022cee87edc82c6`: MiniUPnP configuration regressions PASS; the full-daemon iptables build compiled the common objects and PCP endpoint path, then failed in `netfilter/iptcrdr.c` because modern Ubuntu userspace headers no longer define the legacy `NFC_IP_DST_PT`, `NFC_IP_SRC_PT` and `NFC_UNKNOWN` cache hints. The nft build was skipped.
- Padavan 4.4's own UAPI preserves the historical ABI values (`0x0400`, `0x0200`, `0x4000`). Include the IPv4 netfilter UAPI and add per-macro fallbacks guarded by `#ifndef`, so older headers keep their definitions while current host headers still build this legacy iptables backend.
- Extend the already-invoked PEER teardown checker to assert the include, fallback guards and exact legacy values. The full-daemon workflow then acts as the compile-time regression for both iptables and nftables backends.
- This is a compatibility-only repair; exact-SHA CI must prove both complete daemon builds before they are reported as passing.

---

## 2026-12-24 — Fix PCP PEER conntrack socket-address API mismatch

- Exact SHA `54fd778eee458f2f724a2a929855685df1d997a6`: MiniUPnP configuration regression, AI handoff validation and workflow file-size guard all passed. The new full-backend build job successfully installed its Ubuntu dependencies but failed the iptables build at `pcpserver.c:848`.
- GCC rejected passing `struct sockaddr_storage *` as argument 4 to `get_nat_ext_addr()`, whose iptables and nft headers correctly declare `struct sockaddr *`. The storage object is retained for family/size safety; cast its address to the API's declared generic socket-address pointer.
- The production-function PCP PEER endpoint harness had masked the same mismatch with `-Wno-incompatible-pointer-types`. Remove the suppression and make the source contract assert the explicit cast and absence of the suppression, so the regression test no longer hides this class of compile defect.
- The iptables build exposed the mismatch before linking; the nft build was skipped because the workflow is sequential. Exact-SHA config and full-backend Actions must rerun to validate the fix and reach the nft backend.

---

## 2026-12-24 — Add full MiniUPnP iptables and nftables daemon builds

- Parent main: `a8a54a84ab6606ac6e1081187e367a4653745a4c`. The MiniUPnP config and nft callback runs on `825f8f65c85df9798d49b5da160faec645511401` exposed a source-checker substring collision; `a8a54a84ab6606ac6e1081187e367a4653745a4c` corrects the check to select the real SNAT call. The exact `a8a54a84` config and nft runs were pending at the last read.
- AI handoff run `51519830522` failed because the previous concise handoff omitted the mandatory checkpoint marker and required canonical sections. Restore the validator contract with explicit current state, active task, verification boundary and exact first action.
- Add `miniupnpd-full-backend-builds` to the MiniUPnP regression workflow. It installs Ubuntu development dependencies for xtables/libiptc, nftnl/mnl, conntrack and OpenSSL, then builds the complete `miniupnpd` daemon through `Makefile.linux` and `Makefile.linux_nft` with `--pcp-peer`. It cleans the common and backend-specific object sets and generated config between builds.
- The new exact-SHA Actions must establish package and compiler success. No local full build, target firmware image, or router runtime result is claimed.

---

## 2026-12-24 — Correct PCP PEER FlowP ordering checker call selection

- Base main: `825f8f65c85df9798d49b5da160faec645511401`. The nft callback run `51519619611` on parent `825f8f65c85df9798d49b5da160faec645511401` failed in `scripts/check_miniupnpd_pcp_peer_conntrack.py` line 155.
- The production guard and the newly added non-unicast external-address regression were reached after the previous checker assertions. The failure was a substring collision: `peer.index("add_peer_redirect_rule2(")` matched the explanatory comment before the actual FlowP block. Require the call expression `r = add_peer_redirect_rule2(` instead.
- No production source change is made in this checker correction. Exact-SHA config and nft callback runs must be rechecked for the resulting commit.

---

## 2026-12-24 — Validate PCP PEER external endpoint before FlowP mutation

- Base main: `2b6e49b596da3261f8f6622e0d6234e777b33d60`. The exact-parent MiniUPnP config run `51519436474` was still running at the last status check; the older config run on `a8a452581b414a13d06e94cbe87b6b83676c8494` exposed and then repaired stale workflow assertions. A later source checker count failure was fixed at `2b6e49b596da3261f8f6622e0d6234e777b33d60`.
- `CreatePCPPeer_NAT()` validated the internal and remote IPv4 addresses before mutation, but validated the selected external IPv4 address only inside the backend `add_peer_redirect_rule2()`. With PCP FlowP enabled, both DSCP directions were installed before that final backend check. If the invalid external address caused SNAT rejection and the compensating FlowP rollback also failed, stale FlowP rules could remain.
- Add the shared IPv4 unicast preflight immediately after external endpoint selection and before formatting/FlowP setup. Add production-function integration coverage for 0/8, loopback, multicast, reserved and limited-broadcast conntrack endpoints; require no FlowP, SNAT or rollback calls. Extend the source checker to enforce this ordering.
- This is a bounded PCP PEER hardening slice; exact-SHA Actions must validate the code and sanitizer harness. No firmware build or router runtime is claimed.

---

## 2026-12-23 — Update redirect-description checker for PEER metadata separation

- Exact-SHA MiniUPnP config run `51507367753` confirmed the old redirect-description source contract still required PCP PEER additions to call the MAP `prepare_redirect_desc()`/ `publish_redirect_desc()` list. That assumption is now intentionally false: PEER adds allocate and publish a separate full-tuple metadata record before SNAT mutation.
- Preserve the MAP allocation/order checks unchanged. Replace only the PEER expectations with prepare-before-firewall, publish-on-success, failure cleanup, and no use of the MAP description list.
- The nft callback on the same SHA completed successfully after its checker correction. Exact-SHA config must now reach and pass the IPTC metadata fixture, metadata policy test and both source contracts.

---

## 2026-12-23 — Release seeded PEER sidecar in extracted IPTC harness

- The found-PEER fixture in the preceding test correction now allocates a full-tuple metadata sidecar. The standalone harness enables AddressSanitizer leak detection, so explicitly clear that list after the tuple/description/timestamp assertions and assert the list is empty before exit.
- The reset hook also clears the list between all error and success cases. This closes the final test-owned allocation path; exact-SHA Actions confirm both handle API variants.

---

## 2026-12-23 — Seed per-flow sidecar in IPTC PEER getter regression

- Exact-SHA MiniUPnP run `51507020748` compiled the production IPTC errno harness for both handle APIs, but the found-PEER assertion still expected the old endpoint-keyed `rdr_desc` lookup to supply description and timestamp. The new implementation correctly reads the full-tuple PEER sidecar, so seed the matching translated-flow record in the successful fixture.
- Clear peer metadata on every mock reset; iterator/error cases still run with no record.
- Exact-SHA nft callback run `51507020753` failed because the timestamp checker omitted the address-of operator in its compatibility-delete assertion. Production uses `&peer_key`; correct the checker to match.
- Re-run both workflows on the new exact SHA.

---

## 2026-12-23 — Synchronize PEER metadata source harnesses

- Exact-SHA run `51506742067` failed in the extracted iptables indexed-lookup harness because it now needs the peer metadata policy, the harness-owned metadata-list symbol, and the bounded description-copy policy. Add those declarations to the standalone preamble.
- A concurrent checker-only commit updated the nft timestamp source contract for the old endpoint-keyed PEER timestamp design. Keep the MAP timestamp policy checks, but assert the new full-tuple PEER metadata prepare/find/remove hooks instead; PEER metadata intentionally no longer lives in `redirect_timestamps`.
- These are regression harness/source-contract synchronization fixes. Re-run on a new exact SHA.

---

