# Session Handoff

## 2026-11-28 — HTTPD trusted-interface and netmask safety

- Repository: `Arlene206/padavan-4.4-2`; continue on `main` only. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify it.
- Parent source SHA: `b0d3df48c2de425b0fc716a1450d7d084d011787`. This atomic HTTPD slice replaces permissive PPP-name parsing and guards nullable getifaddrs netmasks; fetch the resulting main SHA before later writes.
- Exact-SHA Networkmap peer-binding validation on b0d3: Networkmap #46200600913 PASS; AI handoff #46200600938 PASS; Process inventory #46200600928 PASS. NVRAM transaction boundary #46200600933 PASS. XY-C1 #46200600929 remained IN_PROGRESS in setup/build preparation at last observation; no Build/TRX/artifact completion was recorded.
- Earlier networkmap snapshot-symlink follow-up `ca99caf48c5594545c8ad4889fccfa57756fb8a1`: Networkmap #46200412079 and AI #46200412040 PASS. The underlying 00cb9 C/ASan/UBSan regressions passed; its source check found a missing PR path filter, fixed by ca99.
- The prior RAETH RX ownership fix `3b07b2f56e4b648b6f81468e129b16b94c262813` had exact-SHA Switch CLI and AI handoff PASS; do not transfer its pending XY status to newer commits.
- The only proven same-SHA L3 checkpoint remains `9a89a0dd330593e611fe0a6086195bfd04d608bc` (Build + TRX + artifact `15283731502`). Do not transfer L3 to later SHAs.

## Current repository state

- HTTPD's `is_safe_ifname()` previously treated `ppp10guest`, `ppp+10` and other strings with an `atoi()`-parseable prefix as trusted VPN interfaces. Since `is_safe_ipaddr()` uses this allowlist to classify a remote login as LAN/VPN-safe, loose interface-name parsing broadened the trust boundary.
- New `httpd_interface_trust_policy.h` permits only exact bridge and configured OpenVPN tunnel names or canonical decimal `pppN` names where N >= 10, with non-digits, leading-zero aliases and integer overflow rejected. A GNU89 host regression covers valid and malformed names.
- The `getifaddrs()` loop previously dereferenced `ifa_netmask` whenever `ifa_addr` existed. It now skips entries lacking either pointer before the IPv4/IPv6 mask casts.
- `scripts/check_httpd_trusted_interface.py` checks policy integration and guard ordering; the HTTPD security workflow adds both push/PR filters and compiles/runs the ASan/UBSan regression.
- Root `dev_log.md` now has 80 newest-first records, below the 120-record rotation threshold. The HTTPD security roadmap row is updated.

## Active task

- Validate this exact source SHA through HTTPD security, AI handoff, Process inventory/lifecycle, NVRAM boundary and XY-C1 firmware. Inspect only exact `head_sha` matches.
- If the HTTPD test or source contract fails, diagnose its exact assertion/log and fix the code or checker without weakening strict PPP-name and netmask requirements.
- If XY-C1 is pending, continue an independent subsystem; do not claim L3 until Build, TRX verification and artifact upload all pass on this exact SHA.
- Next work must be a new stability/security issue outside the recently completed Networkmap peer/output, RAETH RX/QDMA, LAN DHCP, SmartDNS, AdGuardHome and process-identity slices.

## Verification boundary

- L1: source, strict interface policy, regression, checker and workflow are committed here; exact-SHA tests must be fetched.
- L2: b0d3 exact-SHA Networkmap, AI, Process and NVRAM passed. XY-C1 remained in progress at last observation.
- L3: only `9a89a0dd330593e611fe0a6086195bfd04d608bc` has full same-SHA Build + TRX + artifact PASS.
- L4: no physical router ACL, OpenVPN/PPP operational routing, malformed getifaddrs fixture or MIPS firmware validation is claimed.

## Exact first action for the next GPT

1. Fetch live `main` and exact-SHA Actions for this HTTPD trusted-interface commit; inspect HTTPD, AI, Process, NVRAM and XY-C1.
2. Diagnose any actual FAIL from logs; PENDING firmware does not block independent source work.
3. Continue the next distinct stability/security defect, then update the handoff with exact SHA and observed statuses.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state and compare it with this handoff. Verify source baseline, active task, exact-head Actions, validation boundary, blockers and exact first action. If those facts are already accurate, do not make a documentation-only commit.

## Cross-session execution mandate

The execution rule is one atomic main commit per logical task: create all changed blobs, one complete Git tree and one commit, then update main with force:false and the expected parent SHA. Never publish partial per-file commits. Preserve the frozen backup and executable file modes.

Before context exhaustion, finish a safe bounded source slice, publish the atomic commit, inspect Actions for that exact SHA and leave the next GPT an accurate first action. PASS continues; FAIL requires causal diagnosis and repair; PENDING permits independent work without waiting. Never fabricate tests, commits, Actions results, firmware artifacts, target builds or physical-device checks.
