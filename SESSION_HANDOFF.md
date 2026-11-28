# Session Handoff

## 2026-11-28 — OpenVPN cryptographic strength and legacy-key validation

- Repository: `Arlene206/padavan-4.4-2`; continue on `main` only. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify it.
- Parent source SHA: `7fb2debe1c946e2673113646c1a6a51b7f4f001f`. This atomic slice raises OpenVPN RSA/DH defaults, makes SHA-256 mandatory and verifies reused RSA/DH strength before use; fetch the resulting main SHA before later writes.
- Exact-SHA checks on parent 7fb2debe: HTTPD #46200951139 PASS; AI handoff #46200951135 PASS; Process inventory #46200951143 PASS; NVRAM transaction audit #46200951174 PASS. XY-C1 #46200951149 remained at Build XY-C1; no same-SHA TRX/artifact completion was recorded.
- The preceding HTTPD change strictly parses trusted PPP interface names and skips getifaddrs entries with missing netmasks. Do not reopen without new evidence.
- The only fully proven same-SHA L3 checkpoint remains `9a89a0dd330593e611fe0a6086195bfd04d608bc` (Build + Verify TRX + artifact `15283731502`). Do not transfer L3 to later SHAs.

## Current repository state

- OpenVPN certificate generation previously used 1024-bit RSA and DH defaults and silently fell back to SHA-1 when the installed OpenSSL did not list SHA-256.
- Existing non-empty RSA keys were not parsed before reuse, so weak legacy CA/server keys could remain in service.
- Numeric RSA override values now require canonical 2048..8192 decimal values; named EC/Ed algorithms remain supported. Existing RSA keys are rejected if their size cannot be read or is below 2048 bits.
- DH generation defaults to 2048 bits. Existing DH parameters are parsed before reuse; weak legacy material is regenerated into a same-directory temporary file and atomically replaced only after size verification. The legacy filename `dh1024.pem` is retained for existing OpenVPN configs.
- SHA-256 is required up front; SHA-1 fallback is removed.
- The fake-OpenSSL regression covers key-size defaults, no SHA-1, invalid `-b` values, weak/unparseable RSA keys, legacy weak-DH upgrade and failure preservation. The existing workflow watches both changed files and runs shell syntax plus the isolated regression.

## Active task

- Validate this exact SHA through OpenVPN certificate key-permissions, VPN server stability, AI handoff, Process inventory/lifecycle, NVRAM audit and XY-C1 firmware; inspect only exact `head_sha` matches.
- If OpenVPN tests fail, inspect job logs and fix the source/test contract without weakening the 2048-bit floor or SHA-256 requirement.
- If XY-C1 is pending, continue an independent stability/security task; do not claim L3 until Build, Verify TRX and artifact upload pass on this same SHA.
- Next source slice should be independent of recent HTTPD trust, Networkmap peer/output, RAETH RX/QDMA, LAN DHCP, SmartDNS, AdGuardHome and process-identity work.

## Verification boundary

- L1: crypto policy, legacy-key checks, atomic DH upgrade and regression test are committed here; exact-SHA Actions must be fetched.
- L2: parent HTTPD/AI/Process/NVRAM checks passed on 7fb2debe; XY-C1 remained in Build at last observation.
- L3: only `9a89a0dd330593e611fe0a6086195bfd04d608bc` has full same-SHA Build + TRX + artifact PASS.
- L4: no physical router crypto test, MIPS/uClibc OpenSSL compatibility test, key-generation timing benchmark or live VPN handshake is claimed.

## Exact first action for the next GPT

1. Fetch live `main` and exact-SHA Actions for this OpenVPN crypto slice; inspect OpenVPN cert permissions, VPN stability, AI, Process, NVRAM and XY-C1.
2. Diagnose any actual FAIL from logs; PENDING firmware does not block independent work.
3. Continue the next distinct stability/security defect and refresh this handoff with exact SHA and observed statuses.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state and compare it with this handoff. Verify source baseline, active task, exact-head Actions, validation boundary, blockers and exact first action. If those facts are already accurate, do not make a documentation-only commit.

## Cross-session execution mandate

The execution rule is one atomic main commit per logical task: create all changed blobs, one complete Git tree and one commit, then update main with force:false and the expected parent SHA. Never publish partial per-file commits. Preserve the frozen backup and executable file modes.

Before context exhaustion, finish a safe bounded source slice, publish the atomic commit, inspect Actions for that exact SHA and leave the next GPT an accurate first action. PASS continues; FAIL requires causal diagnosis and repair; PENDING permits independent work without waiting. Never fabricate tests, commits, Actions results, firmware artifacts, target builds or physical-device checks.
