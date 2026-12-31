# Cross-session developer handoff

## Current repository state

- Checkpoint main SHA: `f2285e40fa189cdfab7b9acd71e46f94c2e3b392`; latest commit: `fix(wan): retain primary bridge ownership through startup`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. PR #1: `closed`, merged=`false`.
- The selector-consistency task commit, if present in the latest commit window: not found in the latest ten commits; inspect live main history before repeating the patch.
- Push-triggered Actions for this exact checkpoint SHA:
- #53013527309 RC LED NVRAM status regression: queued (time n/a)
- #53013527281 WAN DHCP callback state stability regression: queued (time n/a)
- #53013527488 DNSMasq lifecycle stability regression: queued (time n/a)
- #53013527221 LAN authentication NVRAM credential snapshot regression: queued (time n/a)
- #53013527419 Wireless radio state regression: queued (time n/a)
- #53013527318 AP/router mode checked-consumer regression: queued (time n/a)
- #53013527338 watchdog signal lifecycle stability regression: queued (time n/a)
- #53013527269 WAN interface teardown stability regression: queued (time n/a)
- #53013527403 AP-client association status regression: queued (time n/a)
- #53013527286 VPN server lifecycle stability regression: queued (time n/a)
- #53013527317 Wireless DBDC production cross-build: queued (time n/a)
- #53013527235 WAN sysfs byte-counter status regression: queued (time n/a)
- #53013527243 NVRAM transaction boundary audit: queued (time n/a)
- #53013526977 ZeroTier lifecycle stability regression: queued (time n/a)
- #53013527075 XY-C1 Firmware Validation: queued (time n/a)
- #53013527035 miniupnpd atomic configuration publication regression: queued (time n/a)
- #53013527084 Network daemon startup wait EINTR regression: queued (time n/a)
- #53013527026 WAN IPv4 connectivity status regression: queued (time n/a)
- #53013527017 WAN gateway ARP probe socket stability regression: queued (time n/a)
- #53013527099 detect_link signal lifecycle stability regression: queued (time n/a)
- #53013527136 WAN route operation status regression: queued (time n/a)
- #53013527079 IPv6 service-type checked-read regression: queued (time n/a)
- #53013527029 Firewall Startup Stability Regression: queued (time n/a)
- #53013527023 USB modem WDM/NDIS physical identity stability: queued (time n/a)
- #53013527122 detect_internet signal lifecycle stability regression: queued (time n/a)
- #53013527052 Process inventory and lifecycle fail-closed regression: queued (time n/a)
- #53013527055 Process lifecycle inventory - f2285e40fa189cdfab7b9acd71e46f94c2e3b392: queued (time n/a)
- #53013527001 HTTPD Authentication and Security Regression: queued (time n/a)
- #53013527044 Router mode NVRAM update failure regression: queued (time n/a)
- #53013527189 DNSMasq split-DNS reload regression: queued (time n/a)
- Combined status checks:
- No combined status checks were returned.

## Active task

1. Refresh exact-head Actions for `f2285e40fa189cdfab7b9acd71e46f94c2e3b392`. Investigate any failing job log; pending checks do not prevent independent source work.
2. Inspect the latest selector-consistency implementation and continue auditing WAN bridge/VLAN teardown and restart paths for configuration-generation mismatch.
3. Prefer a focused production correction with a C regression and a source contract in one atomic commit.

## Verification boundary

- No local checkout is mounted in this session; no local compile or C/Python test is claimed.
- CI state above is the only reported executable verification. Do not treat queued or in-progress runs as PASS.
- Router/hardware validation and firmware-artifact validation are not claimed unless a corresponding exact run/artifact is confirmed.

## Completed work to avoid repeating

- LAN startup WAN bridge selection, switch VLAN application and multicast bridge configuration reuse the validated startup selector snapshot.
- WAN bridge selector/isolation and VLAN settings are captured through checked NVRAM transactions for the WAN and IPTV setup paths.
- Integer and text callback buffers in the WAN VLAN snapshot reader are bounded before parsing/comparison; unterminated integer and filter inputs have regression coverage.
- Earlier completed lifecycle, DBDC/AP-mode and WAN transaction changes are recorded in `dev_log.md` and the prior relay history.

## Exact first action for the next GPT

1. Fetch live `main` and rerun `actions/runs?head_sha=<main SHA>`.
2. Confirm the selector-consistency source commit and inspect its WAN route job; fix any failure before starting a new source slice.
3. Continue with independent WAN VLAN/bridge teardown snapshot consistency work.

## Mandatory handoff checkpoint

Before context exhaustion, every session MUST perform this checkpoint. The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main, relevant exact-head Actions, and the backup marker; record material status changes and the next concrete source task. If facts and first action remain accurate, explicitly conclude with no file change and no commit; do not create a no-op commit.

# Cross-session execution mandate

Continue implementation across conversations. Pending Actions do not block independent work. Every logical task lands as one atomic main commit. For multi-file tasks, create one complete Git tree and one commit; update main non-forced with `expected_sha`. Never force-push or mutate the frozen backup.
