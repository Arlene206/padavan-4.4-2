# Cross-session execution mandate

Recover once, then execute. An audit is a means, not the default endpoint. Each logical task uses one atomic main commit: create all changed blobs and one complete Git tree before creating the commit, then advance `main` with a non-forced compare-and-swap using the expected parent SHA. Do not create development branches, force-push, or alter the immutable backup. Before context exhaustion, finish a safe slice and leave this record accurate.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Parent main SHA for this checkpoint: `68a009c1e0594231e6af5f2caf77c1f41aa03e2e`.
- Immutable branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; never update, rename, merge, or delete it.
- PR #1 remains closed/unmerged; relevant trust/HMAC work is already in main.
- Follow `AI_BOOTSTRAP_PROMPT.md`, `AI_DEVELOPMENT_PROTOCOL.md`, and `REFACTOR_ROADMAP.md`; `dev_log.md` is newest-first and archived records are indexed by `docs/dev-log/INDEX.md`.
- No full local checkout is available in this session. Do not claim local GNU89/ASan, MIPS/uClibc, TRX, artifact, or hardware results.

## Active task

The current caller-backed finding is `stop_telnetd()`: its optional stop helper could capture stale errno because the public wrapper did not clear errno before `kill_services()`. The pending atomic fix clears errno and preserves the normalized failure across lifecycle-lock release.


The current caller-backed finding is `stop_sshd()`: it did not clear errno before the direct stop operation and used the shared start/restart lock finisher, which could retain stale errno or fail to synthesize EIO. This atomic change gives public SSH stop its own normalized finisher; restart and mode-switch stop paths already clear errno and retain failure fallback.


The logger source fix is in place; the first logger run passed both C/ASan binaries and failed only because the Python checker still routed stop wrappers through the old start/finish expectation. The pending checker-only commit separates the stop-specific finish contract from start wrappers.


The current caller-backed finding is in `stop_crond()` and the stop phase of `restart_crond_unlocked()`: they did not clear errno before `kill_services()`, allowing stale errno or an errno-less failure to escape. The pending atomic fix normalizes before lock cleanup and inventory scanning.


The current caller-backed finding is in `stop_syslogd()` and `stop_klogd()`: they did not clear stale errno before `kill_services()`, and their shared lock finisher did not normalize errno-less failures. The current atomic change adds stop-specific error normalization while preserving lock-release failure precedence.


A caller-backed review also found `stop_networkmap()` did not clear errno before `kill_services()` and copied raw errno without EIO fallback. The current atomic commit uses the shared stop-failure normalizer, tests the fallback, and verifies lock-cleanup ordering.


The latest caller-backed finding is in `stop_infosvr()`: stale errno was not cleared before `kill_services()`, and errno-less failures were not normalized before lifecycle-lock release. The pending atomic commit adds a normalizer, C regression, and exact source-order checker; verify infosvr Actions on its new SHA.


### Recent changes

- `3124122fb9c3261ff27a3b6560bbdff8f02fd885`: Storage unmount checker now anchors on the function definition; Storage exact-SHA #52130739805 passed its GNU89 policy test and source checker.
- `c74abef3546330d2748eaa1b9835c39e13fe26b4`: Firefly, Transmission, and Aria stop wrappers preserve errno through storage-lock cleanup. Storage #52131435388, Aria2 #52131435298, and Transmission #52131435373 passed.
- `8d1ad6be1d5f0c9973efa5a903697de1ec8aa840`: `restart_nmbd()` now captures operation failures before diagnostics and restores errno after process snapshot and storage-lock cleanup. Its first Samba run #52131991856 failed due malformed Python assertions, not a C compile failure.
- `ee4ac936ec9e709c72531a32f15737da674580d6`: updated the Inadyn lock-finish checker to match the real status/errno precedence. Process fail-closed #52132193561 subsequently passed.
- `8e1b3459694c350f8fdad39366e3406568d4b939`: partially corrected Samba checker syntax; a remaining quote typo was then exposed by the next run.
- `c455737e8b076291dad2dad8327c27d0b30d6c94`: expanded Samba cleanup-boundary C test. Samba #52132485672 failed because the nmbd ordering assertion had an extra trailing quote. AP/router #52132485635, MiniUPnP select #52132485637, HTTPD #52132485718, and related completed suites passed; Process inventory #52132485759 passed. NVRAM #52132485740 and XY-C1 #52132485599 were still in progress at last poll.
- `642435fe49568fbe95a0a7654f34da0261c122b4`: compacted the handoff after AI docs #52132193509 found a 67,273-byte file over the 65,536-byte limit. Exact-SHA AI docs #52132694244 PASS.
- `68a009c1e0594231e6af5f2caf77c1f41aa03e2e`: second Samba checker syntax correction and cleanup errno regression; AI docs #52132857211 PASS, Samba #52132857245 FAIL because the test incorrectly expected positive status to override nonzero errno. The helper's actual contract uses nonzero operation errno, and the assertion is corrected in the present commit.

### Older exact-SHA status

- On `92dea87adc20eb14c1744ab108025a38cfbcf5cf`, AP/router, WAN DHCP callback, WAN route, LAN bridge, watchdog, NVRAM, process inventory, XY-C1, and Wireless DBDC checks were observed PASS. Its Process fail-closed failure was a stale MiniUPnP checker assertion, later aligned with `miniupnpd_operation_errno()`.
- On c74, service lifecycle inventory and the three storage wrapper suites passed. XY-C1 #52131435305 and Wireless DBDC #52131435353 were still in progress at the last poll.
- The first Samba failure on 8d1 was syntax; c455 exposed a second syntax typo. The current commit corrects both nmbd and smbd lines and extends test coverage. New exact-SHA Samba run is expected because the policy test file is changed.
- Do not treat queued, pending, cancelled, or in-progress runs as PASS.

## Verification boundary

- Host regressions count only when Actions complete successfully on the exact commit SHA.
- No current production-tree firmware Build + TRX verification + artifact-upload chain is established; firmware L3 is NOT VERIFIED.
- No physical-device evidence for current main; L4 is NOT VERIFIED.

## Exact first action for the next GPT

1. Check the new exact-SHA Samba run triggered by the corrected policy test. Confirm Python checker syntax, C/GNU89/ASan tests, and source-contract assertions; fix the first real failing step from its log.
2. Check the AI handoff documentation action after compaction, plus any new exact-SHA Process lifecycle run. The previous c74 failure was a stale checker assertion, and ee4ac subsequently passed.
3. Poll outstanding c455 NVRAM and XY-C1 results, plus c74 XY-C1/DBDC if unfinished.
4. Continue caller-backed RC/service lifecycle review from untested direct `services.c` stop callers; trace errors through diagnostics, rollback, process snapshots, and lock cleanup. Implement only evidenced defects with regression coverage.
5. Keep the loop source → test → atomic commit → exact-SHA Actions. PENDING is not a gate on independent work.

## Verification boundary

No local complete checkout, no current-tree firmware L3, and no hardware L4 result. Do not infer either from older SHAs.

## Mandatory handoff checkpoint

Every session MUST inspect the live repository state before ending and record the current task, commit SHA, tests, CI states, and exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. The checkpoint is mandatory; a document edit is conditional. If this handoff remains accurate, leave it untouched and do not create a no-op commit.
