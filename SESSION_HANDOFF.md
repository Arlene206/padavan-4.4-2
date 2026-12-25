# SESSION HANDOFF — 2026-12-25

## Latest checkpoint — Reject xl2tpd comment truncation; repair VPN lifecycle CI

- Source/test commit: THIS COMMIT, a single atomic commit whose parent is live main 54148f2f25fd133454480d46569267c499e97471. Resolve the placeholder to the resulting full SHA on the next recovery.
- trunk/user/rc/src/ppp_option_value_policy.h rejects semicolon in L2TP scalar values because xl2tpd file.c::parse_config() strips everything from the first semicolon through end-of-line. Previously, such a peer/account value could be silently truncated. The PPP value-policy test now expects EINVAL and an empty output.
- scripts/check_vpn_server_lifecycle.py now expects L2TP config mode 0600, matching the preceding security fix in dbd490b25c35adb324ab45173d3436e339b4b923.
- Parent-SHA Actions: dedicated L2TP config durability run 51707672341 completed/success on dbd490b25c35adb324ab45173d3436e339b4b923. VPN server lifecycle run 51707672198 completed/failure on that same SHA only because the checker still expected 0644 at line 223; preceding compile/runtime checks passed. This commit's exact-head Actions are not yet verified.
- No physical-router L4 test is claimed.

## Current repository state

- Source/test checkpoint: THIS COMMIT (parent 54148f2f25fd133454480d46569267c499e97471).
- Frozen backup branch backup/pre-plugin-overhaul-2026-11-14 remains 72f4f157a084f8184b9597ca5bf334b8080e5807; do not update or force-push it.
- Startup protocol was restored once in this continuing workflow. Re-fetch live main each session because the rotator may advance it; do not repeat completed audits.
- All engineering writes use complete blobs, one full Git tree, one commit, and update_ref(force=false, expected_sha=...). Never publish partial file commits.

## Active task

1. Resolve THIS COMMIT to its full SHA and fetch all push-event Actions for that exact SHA. Inspect the VPN lifecycle checker and PPP value-policy steps, plus any L2TP dedicated run. PENDING is not PASS.
2. If any exact-SHA run fails, inspect its job log and fix only the reproduced issue in a new atomic commit. Do not infer a regression from a parent SHA.
3. After exact CI reconciliation, continue with a distinct caller-backed P1 network/wireless/router-state issue from the live roadmap. Do not repeat the closed L2TP parser or PPP options permission audits.

## Source and audit notes

- The L2TP writer validates hostname, WAN peer/user, and VPN-client peer/user before atomic publication. CR/LF and other control bytes were already rejected; this checkpoint additionally rejects the xl2tpd semicolon comment delimiter.
- The L2TP publisher stages with mkstemp, refuses symlink/foreign-owner directories, fsyncs the file, renames atomically, fsyncs the parent, and publishes mode 0600.
- PPP credentials live in /tmp/ppp/options.wanN. The directory is owner-owned and protected from group/other writes (0700); option files must be regular, single-link, owner-owned, use O_NOFOLLOW|O_NONBLOCK, and are forced to 0600 before truncation/writing. RC starts xl2tpd as root; xl2tpd forks/execs pppd; pppd rejects execution unless effective UID is root. Do not relax these permissions.
- xl2tpd's config parser has no value-escaping syntax for semicolons; rejection is intentional rather than attempting to serialize a literal semicolon.
- Earlier L2TP exact-SHA evidence: dbd490b25c35adb324ab45173d3436e339b4b923 — L2TP config durability 51707672341 success; VPN server lifecycle 51707672198 failed only on the now-corrected stale 0644 assertion.
- No local build, firmware L3, or physical-router L4 test is claimed.

## Exact first action for the next GPT

1. Re-fetch live main and the frozen backup; confirm the backup remains 72f4f157a084f8184b9597ca5bf334b8080e5807.
2. Resolve THIS COMMIT and inspect every push-event workflow on that exact SHA. Fetch logs for failures and fix any reproduced defect.
3. Continue an independent P1 network/wireless/router-state review based on the live roadmap and dev log; preserve all rotator changes.
4. Keep using atomic trees/commits and non-forced expected-SHA updates. Never touch the backup branch.