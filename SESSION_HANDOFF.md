# SESSION HANDOFF — 2026-12-25

## Latest checkpoint — Refresh absent process inventories before reporting a missing PID file stopped

- DHCP production fix `3a9b067943cfad7616dcc9e6613302b723dd6fb6`: `udhcpc_renew()` now publishes BusyBox's 3600-second default when option 51 is omitted, instead of preserving stale `wanN_lease`; malformed present values fail closed. The first exact WAN run `51711627853` failed only because a whitespace-compacted static assertion retained spaces; checker was corrected in `162d0ebe...`.
- Exact WAN DHCP callback run `51711917882` on main `162d0ebe21ace291572ea51479509b64dcdc912e`: PASS. Exact AI handoff contract run `51711917838` on that same SHA: PASS.
- New source/test/workflow slice in THIS COMMIT addresses a process lifecycle race: if the daemon enters procfs after the first ABSENT inventory but before publishing its PID file, the old path recheck still returned ABSENT from the stale snapshot. Single identity lookup now refreshes its inventory once in that narrow condition; batch lookup does one shared refresh for all missing PID-file authorities. The deterministic fake-proc regression requires UNKNOWN/EAGAIN when the process becomes visible before PID-file publication.
- The existing test for PID-file publication after the first snapshot remains. New process workflow static checks cover single-reader ordering, one conditional shared batch refresh, and both race tests. Exact Actions for THIS COMMIT are pending at handoff creation.
- XY-C1 run `51711628050` targets production source `3a9b067...`, not main `162d0e...`; at last poll its Build step remained IN_PROGRESS while TRX and artifact were PENDING. Do not call it L3 until every gate passes on that exact production SHA. No local compiler, firmware L3 on THIS COMMIT, or physical-router L4 result is claimed.

# Cross-session execution mandate

Continue autonomous work across ChatGPT conversations. Preserve main's live advancement, use Git data APIs to create complete blobs, one tree, one commit, and update main using non-forced compare-and-swap. Never modify the frozen backup branch. Make one atomic main commit for each logical code or validation fix. Before context exhaustion, finish a safe slice, validate it, and leave an accurate next action.

## Current repository state

- The frozen backup branch `backup/pre-plugin-overhaul-2026-11-14` remains read-only and was last confirmed at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Do not update or force-push it.
- Main before this process-lifecycle fix was `162d0ebe21ace291572ea51479509b64dcdc912e`; THIS COMMIT is its direct source/test/workflow child. The DHCP fix is preserved in ancestor `3a9b067...`, and its checker correction is `162d0ebe...`. Re-fetch live main before any further write.
- Startup protocol has already been restored once during this continuous workflow. Re-fetch main and backup at session start; do not repeat completed audits.
- All Git writes must use complete blobs, one full tree and one commit, then `update_ref(force=false, expected_sha=<live main>)`.

## Active task

1. Fetch all push-event Actions for THIS COMMIT. Inspect `Process lifecycle regression` and verify the new fake-proc test plus static source contract pass on the exact SHA; diagnose any failed step from its job log.
2. Poll XY-C1 `51711628050` for production source SHA `3a9b067943cfad7616dcc9e6613302b723dd6fb6`; Build, TRX verification and artifact upload must all pass on that same SHA before L3. Continue independent work while pending.
3. Confirm exact parent-SHA checks remain recorded correctly: WAN DHCP callback `51711917882` PASS and AI handoff contract `51711917838` PASS on `162d0ebe...`.
4. Continue with another caller-backed P1 process/service or router-state issue only after the new process regression is reconciled. Do not repeat closed L2TP and wireless rollback audits.

## Verification boundary

- Source SHA `1c109457ee20c0348849998d82e3e110679104bc`: VPN lifecycle `51710420680` PASS; Process lifecycle inventory `51710420720` PASS; Process inventory/fail-closed `51710420695` PASS; NVRAM boundary `51710420775` PASS; WAN route `51710420736` PASS; HTTPD security `51710420837` PASS; 802.1x event-loop `51710420706` PASS; checked consumers `51710421011` PASS; MiniUPnP parser/datagram/select/NFQUEUE/SSDP suites passed.
- AI handoff validator run `51710420874` failed on the abbreviated parent handoff; its contract was repaired in `8fc3e0e...` and exact validator run `51710803460` passed.
- The older XY-C1 run `51710420697` on source SHA `1c109457...` subsequently completed SUCCESS; its artifact/build result applies only to that exact source SHA.
- DHCP fix `3a9b067...` exact WAN callback `51711627853` failed on the checker whitespace mismatch; exact checker correction on main `162d0ebe...` passed WAN run `51711917882`, and AI handoff run `51711917838` also passed.
- XY-C1 run `51711628050` on production source `3a9b067...` remained IN_PROGRESS at last poll: Build active, TRX and upload pending. Do not claim L3 until all three final gates pass on that exact SHA.
- THIS COMMIT's process lifecycle regression result is pending until exact-SHA Actions are fetched. No local compiler invocation, firmware L3 on THIS COMMIT, or physical-router L4 test is claimed.

## Exact first action for the next GPT

1. Re-fetch live `main` and frozen `backup/pre-plugin-overhaul-2026-11-14`; confirm backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807` and do not modify it.
2. Resolve THIS COMMIT and inspect its exact push-event `Process lifecycle regression` run, especially the compile/run of `process_pidfile.c` tests and the embedded source contract.
3. Poll XY-C1 `51711628050` on `3a9b067...`; require Build, TRX verification and artifact upload all pass on that same source SHA before L3.
4. Preserve rotator advancement; use a complete tree/commit and non-forced `expected_sha` update for each logical follow-up. Continue independent work while unrelated runs are PENDING.

## Mandatory handoff checkpoint

Mandatory handoff checkpoint: Every session MUST inspect the live repository state, main and frozen backup refs, relevant exact-head Actions, and the accuracy of this handoff before ending. The checkpoint is mandatory; a document edit is conditional. When a relevant exact-head Action changes from PENDING to PASS or FAIL, update the active task and verification boundary if that change affects the next action. If all checkpoint facts and the first action remain accurate, explicitly conclude the check with no file change and no commit.
