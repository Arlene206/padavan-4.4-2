# Cross-session execution mandate

Continue the same repository work on `main` only. Startup recovery, branch inventory and protected-backup checks were completed earlier; do not repeat them without drift evidence. Implement bounded source defects with regression coverage. For each logical slice, create all blobs, one complete Git tree and one atomic commit; update `main` with `force=false` and `expected_sha` equal to the fetched parent. All completed changes land as one atomic main commit per logical slice. Never create branches or PRs, force-push, or publish partial commits. Check Actions for the exact resulting SHA. PENDING checks do not block independent work. Before context exhaustion, finish the safe slice and preserve an accurate checkpoint. Do not claim a local compile, firmware build, CI result or hardware validation that was not observed.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`. Main immediately before THIS atomic commit: `509dc8dbb086e069056d703dfb8cf8b12aa530e2`. The next session must fetch the live main ref.
- Protected archival backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Never modify it.
- Startup protocol and one-time recovery are complete. Main-only atomic commits; expected-SHA non-force ref updates.
- Meaningful production source baselines: WDS atomic startup-selector snapshot `49d1dcd7d0ec14871f089049c9a1bb98f1618c04`; transactional WAN6 startup snapshot `b05d71105a31c4e39569565a98ef02a7ca268bc8`.
- L3 production validation remains CONFIRMED on `3b277fbaab8ca63717039dbcacec90a0b6caa1da`: XY-C1 run `51831220389` passed Build, TRX verification and artifact upload. Artifact `17865658984` is 13,030,570 bytes, SHA-256 `64fbdc8931dbd5acad7394d3d2495ba49e0a65ddd5976cb0ad7e6aeda2c316d0`. The same SHA passed IPv6 service-type and GNU89/Werror/ASan/UBSan WAN6 startup-snapshot validation in run `51831220431`.
- Production IPTV bridge-preflight fix: `d957446ed3c2304c0b473d81758d887ab48386e7`. Its standalone UDPXY, XUPnPD, proxy-set and IGMPproxy starts now require confirmed LAN interface readiness, checked AP/router mode and successful `config_bridge()`.
- On checker follow-up SHA `509dc8dbb086e069056d703dfb8cf8b12aa530e2`, WAN DHCP callback run `51837687485` and WAN route status run `51837687481` passed. AI handoff run `51837687480` passed. These prove the updated `check_iptv_nvram_status.py` and `check_udpxy_startup.py` contracts passed in their respective workflows.
- Firewall Startup run `51837687491` failed in `scripts/check_iptv_proxy_lifecycle_lock.py`, after the IPTV NVRAM status and ZeroConf contracts had passed. Its helper contract incorrectly required a nonexistent `return iptv_proxy_bridge_start_status(...)`; the implementation correctly normalizes the config result into `status` and returns `status`. This commit fixes that checker expectation without changing production C.
- Process lifecycle run `51837687533` was still IN_PROGRESS at the last poll. Check its exact job result on `509dc8dbb086e069056d703dfb8cf8b12aa530e2`; it may exercise the same checker.
- XY-C1 validation run `51837250359` for production SHA `d957446ed3c2304c0b473d81758d887ab48386e7` remained IN_PROGRESS at the last poll; Build, TRX verify and artifact upload conclusions were not yet observed. Do not assume a result.
- Physical-router L4 remains NOT VERIFIED.

## Active task

The previous checker-only commit `509dc8dbb086e069056d703dfb8cf8b12aa530e2` correctly retargeted:
- `scripts/check_iptv_nvram_status.py` to require checked settings → bridge preflight → status propagation into the internal IGMP start path.
- `scripts/check_udpxy_startup.py` to require the same checked startup snapshot and preflight order.

WAN DHCP and WAN route Actions now PASS on that SHA. Firewall Startup then exposed one final mistaken source-contract marker in `scripts/check_iptv_proxy_lifecycle_lock.py`. The actual helper sequence is:
1. check current br0 readiness;
2. obtain AP/router mode and normalize its status;
3. apply `config_bridge(is_ap_mode)`;
4. normalize the `config_bridge()` result with `status = iptv_proxy_bridge_start_status(status, 0)`;
5. return `status`.

The checker now asserts the second bridge-status normalization occurs after `config_bridge()` and the final `return status;` occurs after it. This is a test-contract correction only; production behavior is unchanged.

## Verification boundary

- This commit changes one Python source-contract checker and the handoff/dev-log records only. Exact-head Actions are PENDING until inspected after commit publication.
- On base SHA `509dc8dbb086e069056d703dfb8cf8b12aa530e2`, WAN DHCP and WAN route passed. Firewall Startup failed only at the just-corrected lifecycle helper assertion; its IPTV NVRAM status and ZeroConf source contracts passed before that point.
- No local checkout/compiler or full firmware toolchain was available; no local compile or firmware build is claimed. No physical router test was performed; L4 remains NOT VERIFIED.
- Preserve public RC entry points and GNU89 compatibility. Keep checker scripts and workflow path filters synchronized. Never modify the protected backup.

## Exact first action for the next GPT

1. Fetch live `main`, then inspect exact-head Firewall Startup and Process lifecycle Actions for this checker correction. Require `check_iptv_proxy_lifecycle_lock.py` and the associated IPTV GNU89/Werror/ASan/UBSan policy test to pass. Inspect any remaining failure from the exact job log.
2. Recheck XY-C1 run `51837250359` on exact production SHA `d957446ed3c2304c0b473d81758d887ab48386e7` independently. Record L3 only if Build, TRX verification and artifact upload all pass on that same SHA; otherwise retain the prior confirmed baseline.
3. Continue with a distinct caller-backed P1 network/wireless/router-state defect, without repeating completed WAN6/WDS snapshot work.

## Mandatory handoff checkpoint

Every session MUST inspect the live repository state and compare it with this handoff before ending or handing off. The checkpoint is mandatory; a document edit is conditional. If all checkpoint facts and the first action remain accurate, explicitly conclude the check with no file change and no commit. Update this file only when a next-session-critical fact materially changes.
