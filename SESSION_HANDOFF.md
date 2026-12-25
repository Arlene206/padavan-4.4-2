# Cross-session execution mandate

Continue the same repository work on `main` only. Startup recovery, branch inventory and protected-backup checks were completed earlier; do not repeat them without drift evidence. Keep implementing bounded source defects with regression coverage. For each logical slice, create all blobs, one complete Git tree and one atomic commit; update `main` with `force=false` and `expected_sha` equal to the fetched parent. All completed changes land as one atomic main commit per logical slice. Never create branches or PRs, force-push, or publish partial commits. Check Actions for the exact resulting SHA. PENDING checks do not block independent work. Before context exhaustion, finish the current safe slice and leave an accurate checkpoint. Do not claim a local compile, firmware build, CI result or hardware validation that was not observed.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`. Main immediately before THIS atomic commit: `9c1bab242e27fdcf740dfca402d6b273b0c8706c`. The next session must fetch the live main ref rather than assume this SHA remains current.
- Protected archival backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Never modify it.
- Startup protocol and one-time recovery are complete. Main-only atomic commits; expected-SHA non-force ref updates.
- Meaningful production source baselines: WDS atomic startup-selector snapshot `49d1dcd7d0ec14871f089049c9a1bb98f1618c04`; transactional WAN6 startup snapshot `b05d71105a31c4e39569565a98ef02a7ca268bc8`.
- L3 production validation remains CONFIRMED on `3b277fbaab8ca63717039dbcacec90a0b6caa1da`: XY-C1 run `51831220389` passed Build, TRX verification and artifact upload. Artifact `17865658984` is 13,030,570 bytes, SHA-256 `64fbdc8931dbd5acad7394d3d2495ba49e0a65ddd5976cb0ad7e6aeda2c316d0`. The same SHA passed IPv6 service-type and GNU89/Werror/ASan/UBSan WAN6 startup-snapshot validation in run `51831220431`.
- Latest completed exact-head process inventory run on base SHA `9c1bab242e27fdcf740dfca402d6b273b0c8706c` is `51836041274`, conclusion SUCCESS. Other observed exact-head checks on that SHA passed: AI handoff `51836041336`, HTTPD security `51836041258`, LLTD lifecycle `51836041409`, 802.1x `51836041293`, service lifecycle ESRCH `51836041284`, and the triggered MiniUPnP suites `51836041230`, `51836041278`, `51836041282`, `51836041291`, `51836041300`, `51836041301`.
- Physical-router L4 remains NOT VERIFIED.

## Active task

A concrete IPTV bridge-readiness bypass was found in `trunk/user/rc/src/net.c`. The policy helper `iptv_proxy_bridge_start_status(bridge_config_status, lan_readiness_status)` explicitly rejects bridge-bound listeners unless both the live LAN interface and the multicast bridge configuration are valid. The restart path `restart_iptv_locked()` already passed the real result of `config_bridge(is_ap_mode)`, but the standalone `start_udpxy()`, `start_xupnpd()`, `start_iptv_proxies()` and `start_igmpproxy_locked()` paths passed literal zero for bridge configuration status. This let a WAN-triggered or boot-time IPTV start bypass failed/incomplete multicast bridge configuration while br0 itself was up.

This commit introduces `iptv_proxy_bridge_preflight_status()`: it first confirms live br0 readiness, then obtains AP/router mode with `get_ap_mode_status()`, runs `config_bridge()`, and returns a normalized failure unless the full preflight succeeds. All four standalone paths now use this preflight before proxy start/stop transitions. The already-correct `restart_iptv_locked()` path remains unchanged. The existing IPTV lifecycle checker now verifies helper ordering, all four call sites, igmpproxy status propagation and public lock boundaries. It also pins the existing NVRAM policy regressions that verify configuration/readiness failures do not stop existing proxies.

The existing `process-lifecycle-regression.yml` path filters cover `net.c`, `net_lan.c`, the lifecycle checker and IPTV NVRAM policy test for both push and pull_request events. The workflow compiles and runs the existing IPTV NVRAM policy test under GNU89, Werror, ASan and UBSan, then executes the lifecycle/source-contract checker.

## Verification boundary

- This commit changes IPTV production entry points, the lifecycle source-contract checker and these handoff records. Exact-head Actions are PENDING until fetched after commit publication.
- No local checkout/compiler or full firmware toolchain was available; no local compile or firmware build is claimed. GitHub Actions on this exact commit are the verification source.
- No physical router test was performed. L4 remains NOT VERIFIED.
- Preserve exported RC entry points and GNU89 compatibility. Keep checker scripts and workflow path filters synchronized. Never modify the protected backup.

## Exact first action for the next GPT

1. Fetch the live `main` ref and inspect all Actions whose `head_sha` equals this handoff's commit. Require Process inventory/lifecycle to pass its IPTV policy test and the updated bridge-preflight source contract. Investigate any failed step from its exact job log.
2. Check the XY-C1 firmware workflow for this production-source change. Record new L3 evidence only if Build, TRX verification and artifact upload all pass on the same SHA; otherwise retain the prior `3b277fbaab8ca63717039dbcacec90a0b6caa1da` baseline.
3. Continue with a distinct caller-backed P1 network/wireless/router-state defect; do not repeat completed WAN6/WDS snapshot audits without new evidence.

## Mandatory handoff checkpoint

Every session MUST inspect the live repository state and compare it with this handoff before ending or handing off. The checkpoint is mandatory; a document edit is conditional. If all checkpoint facts and the first action remain accurate, explicitly conclude the check with no file change and no commit. Update this file only when a next-session-critical fact materially changes.

