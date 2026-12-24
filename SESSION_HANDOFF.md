# Padavan 4.4 — Session Handoff

## Startup protocol

At session start, read this file and inspect `main` plus the frozen backup branch once. Do not repeat completed audits. Preserve newer concurrent commits and always use the current remote head as the parent for new work.

## Continuous development protocol

Continue as the same autonomous developer across sessions. Prefer source fixes and executable regression tests over plans or documentation-only work. Do not ask the user to select the next task. Complete a safe logical slice before stopping.

## Atomic commit protocol

For each logical task, create all changed blobs, one complete Git tree, and one commit. Update `main` only with `force=false` and `expected_sha=<observed main SHA>`. Never force-push. Never update the frozen backup branch.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Parent main SHA for this checkpoint: `a80671ba2b94ddeff172737c553451af3b367e22` — `test(miniupnpd): fix TCP match regression assertion`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807` (read-only; never update).
- WAN ARP unicast gateway hardening `e6b41852b6d25ec5fa457bdd3295b3097644fade` passed exact-SHA ARP regression `51492560523`, workflow-size guard `51492560429`, and AI handoff `51492560458`.
- WAN 6rd relay checker correction `1ce80daf535dd0bd6ec386ece7bee00db7f038a7` passed exact-SHA relay run `51493350500`, including all C regressions, atomic SIT identity rollback integration and production parser source contract.
- Callback 6rd renewal regression passed on `4527fb44e8e2a13ec0589dcb762fd3d7c97ce7b9`: run `51493512458` completed successfully across all 32 steps; AI handoff `51493512374` and workflow-size guard `51493512554` passed.
- MiniUPnP TCP match code was updated in `94f4afa15d0e0830493164e8b5cda1f8b470fa3d` to use real `xt_tcp` fields. `e4d0cbf84858219db5631478b9179accef7095ff` updated stale PEER SNAT/DSCP source assertions; on that exact head the peer source-check step passed, but the config workflow later failed at the embedded path contract due a duplicate `Makefile.linux` push path.
- `a80671ba2b94ddeff172737c553451af3b367e22` fixes the new TCP match policy test's four-argument helper call. Its exact-SHA MiniUPnP config run `51494361471` still fails at the same workflow path contract (`<stdin>:804`); all preceding C regressions and the peer SNAT/DSCP checker passed.
- HTTPD auth run `51494361524` and process lifecycle inventory `51494361468` passed on `a80671...`; XY-C1 firmware run `51494361485` and NVRAM transaction audit run `51494361521` were in progress at the last exact-SHA check.
- The WAN callback workflow was corrected separately at `b03eb20545a2f3fa68be812f7d7871a0b5580ed3`: it no longer watches the 6rd relay parser, while retaining `check_wan_dhcp_6rd_renew.py` in both push/PR filters. The 6rd relay checker is owned by `wan6-sixrd-relay-stability.yml`.
- This checkpoint repairs MiniUPnP workflow path parity: deduplicate `Makefile.linux` in push paths, add the new TCP helper/header/test checker to PR paths, and enforce them in the embedded path list. No MIPS firmware/TRX or physical-router validation is claimed.

## Active task

Inspect the exact-SHA `miniupnpd atomic configuration publication regression` run for this workflow correction. Confirm the embedded push/PR path contract passes, then continue from any remaining exact-head CI failure. Do not revisit already-passing WAN ARP or WAN 6rd tests without new evidence.

## Regression and verification entry points

- `.github/workflows/miniupnpd-config-stability.yml` — now watches `ipt_tcp_match_policy.h`, `miniupnpd_tcp_match_policy_test.c`, and `check_miniupnpd_tcp_match_policy.py` in both push and pull-request filters; the embedded exact-once path contract covers all three.
- `scripts/check_miniupnpd_iptcrdr_peer_delete.py` — tracks the `miniupnpd_tcp_match_has_flag_constraints()` helper and `xt_tcp` fields `flg_mask`, `flg_cmp`, and `invflags`.
- `scripts/check_miniupnpd_tcp_match_policy.py` / `tests/miniupnpd_tcp_match_policy_test.c` — ensures TCP flag masks, compares and inversions make a rule constrained.
- `scripts/check_wan6_sixrd_relay.py` — dedicated workflow `wan6-sixrd-relay-stability.yml` already watches it on push and PR.
- `scripts/check_wan_dhcp_6rd_renew.py` — callback workflow owns this checker and watches it on push and PR.

## Verification boundary

- `51494114562` and `51494361471` are FAIL, but not because the new TCP rule policy or PEER SNAT/DSCP behavior failed; both reached the final inline workflow-path contract after their C regression steps and peer SNAT/DSCP checker passed.
- The current fix is not verified until the new exact-SHA MiniUPnP configuration run passes all steps, including the embedded path list.
- WAN 6rd relay run `51493350500` and DHCP callback run `51493512458` are PASS on their respective exact SHAs; they do not imply this new MiniUPnP workflow is passing.
- No MIPS firmware/TRX or physical-router result is claimed unless an exact-head workflow proves it.

## Exact first action for the next GPT

Fetch live `main`, inspect its exact-head MiniUPnP configuration run and the XY-C1 firmware/NVRAM audit runs. If the path contract passes, continue with any failing test surfaced on that SHA; if it fails, use the exact failed assertion or log rather than broad re-auditing.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before stopping, finish the current safe slice, make an atomic commit, record its SHA, actual test results and exact-SHA Actions status, and leave the next GPT a concrete first action. Never report a commit, test, CI result or hardware result that was not verified.

---

## 2026-12-23 — Current PCP maintenance handoff

- Source HEAD: `7f362acfa0e12ad6ac89b00b8fc925440c091e3f` (fix(miniupnpd): allow zero-port MAP allocation with PREFER_FAILURE).
- Historical backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807` (read-only; do not move).

### Current implementation state

- PCP option parsing enforces semantic payload lengths separately from four-byte padding, validates zero pad bytes, and stops after malformed or unsupported options.
- PCP ANNOUNCE parses trailing options, validates the client address against the UDP source, ignores received lifetime, rejects THIRD_PARTY outside MAP/PEER, and omits ignored optional options from successful responses.
- PCP PEER treats nonzero external address/port suggestions as exact (implicit PREFER_FAILURE) and rejects mismatching conntrack ports before publishing/installing the endpoint.
- PCP MAP honors PREFER_FAILURE for explicitly requested occupied local ports, deletes wildcard requests only against wildcard entries, and preserves ignored external-address fields on zero-lifetime deletion.
- PCP MAP/NAT identifies existing state by internal address/protocol/port, checks the assigned port and ACL, reuses static mappings with infinite lifetime, refreshes same-nonce mappings on their assigned port, and returns NOT_AUTHORIZED plus remaining lifetime for nonce mismatch. Table enumeration fails closed; failed installation keeps the original suggested port in the error response.
- NAT existing-map lookup excludes remote-host-filtered redirects: source and regression present.
- Existing-map PREFER_FAILURE treats a zero external-port suggestion as unspecified: source and regression present.
- Local socket collision with a zero-port suggestion can continue allocation with PREFER_FAILURE: source and regression present.

### Exact source HEAD Actions

- MiniUPnP NFQUEUE SSDP packet framing regression: in_progress (run 51475321662)
- MiniUPnP select descriptor bounds regression: in_progress (run 51475321666)
- MiniUPnP options parser whitespace and pointer safety: in_progress (run 51475321669)
- Process lifecycle inventory - 7f362acfa0e12ad6ac89b00b8fc925440c091e3f: in_progress (run 51475321581)
- 802.1x event-loop, descriptor and RADIUS safety: in_progress (run 51475321631)
- XY-C1 Firmware Validation: in_progress (run 51475321555)
- HTTPD Authentication and Security Regression: in_progress (run 51475321636)
- MiniUPnP SSDP M-SEARCH header bounds regression: in_progress (run 51475321617)
- miniupnpd atomic configuration publication regression: in_progress (run 51475321601)
- MiniUPnP UDP datagram receive framing regression: queued (run 51475321652)
- MiniUPnP network and lease text input safety: queued (run 51475321627)
- NVRAM transaction boundary audit: pending (run 51475321635)
- AI handoff documentation contract: queued (run 51475321697)
- MiniUPnP nftables rule callback ownership regression: in_progress (run 51475321656)

### Recent commits

- `7f362acfa0e1` fix(miniupnpd): allow zero-port MAP allocation with PREFER_FAILURE
- `e8eb6ef76fa7` docs: refresh PCP maintenance session handoff
- `2dddc147f31c` fix(miniupnpd): honor zero-port PCP MAP suggestions
- `b1fc379e6058` test(miniupnpd): update PCP MAP remote-host contract
- `5bae3c80fc12` fix(miniupnpd): exclude remote-host-filtered redirects from PCP MAP reuse
- `ba609f9efcec` fix(miniupnpd): reset PCP MAP candidate loop state
- `69d45cade295` test(miniupnpd): fix PCP MAP refresh scan expectations
- `28c0560ddeec` docs: refresh PCP development session handoff
- `85201c8ae361` test(miniupnpd): correct static PCP MAP scan expectation
- `439bc37edd47` fix(miniupnpd): find existing PCP MAP by internal tuple

### First next tasks

1. Inspect the exact-HEAD config publication and nftables Actions, especially `scripts/test_miniupnpd_pcp_map_nat_port.py`. Repair real failures; do not call pending, missing, or cancelled checks PASS.
2. Review PCP MAP firewall/pinhole state identity against RFC 6887 §11.3. Compare internal tuple, nonce ownership, permission checks, lifetime and PREFER_FAILURE semantics with the NAT path; add production-function regression tests before changing code.
3. Recheck redirect backend enumeration result handling and remote-host-filtered IGD mapping treatment. Keep backend failures fail-closed and do not adopt restricted mappings as PCP state.

### Workflow rules

- Startup restoration once per conversation; do not repeat already completed audits.
- Source fix → regression → complete Git tree + atomic commit → exact-SHA Actions check. While checks are pending, continue independent review.
- Never force-push; ref updates must use freshly fetched main SHA, `force:false`, and `expected_sha`.
- Preserve the historical backup branch unchanged.

---

## 2026-12-23 — Current PCP maintenance handoff

- Source HEAD before this handoff update: `2dddc147f31cc3351e7fe78616c4dd5924f15676` (fix(miniupnpd): honor zero-port PCP MAP suggestions).
- Historical backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807` (read-only; do not move).

### Current implementation state

- PCP option processing enforces semantic lengths separately from four-byte padding, validates zero pad bytes, and stops after malformed or unsupported options.
- PCP ANNOUNCE parses trailing options, validates the client address against the UDP source, ignores received lifetime, rejects THIRD_PARTY outside MAP/PEER, and omits ignored optional options from successful responses.
- PCP PEER treats nonzero external address/port suggestions as exact (implicit PREFER_FAILURE) and refuses mismatched conntrack external ports before publishing/installing the endpoint.
- PCP MAP honors PREFER_FAILURE for occupied local ports, only deletes true wildcard mappings for zero internal-port wildcard requests, and preserves ignored external-address fields on zero-lifetime deletion.
- PCP MAP/NAT enumerates redirects by internal address/protocol/internal port, enforces existing-port PREFER_FAILURE and permissions, reuses static rows with infinite lifetime, refreshes same-nonce mappings on their assigned port, and returns NOT_AUTHORIZED plus remaining lifetime on nonce mismatch. Enumeration errors fail closed; failed add responses preserve the original suggested port.
- Remote-host filter exclusion in the NAT table scan and requested-port lookup: present in current source with regression.
- Zero external-port suggestion with PREFER_FAILURE against an existing assigned MAP: guard and static/dynamic regressions present.

### Exact source HEAD Actions

- XY-C1 Firmware Validation: in_progress (run 51475090862)
- HTTPD Authentication and Security Regression: in_progress (run 51475090713)
- miniupnpd atomic configuration publication regression: in_progress (run 51475090853)
- Process lifecycle inventory - 2dddc147f31cc3351e7fe78616c4dd5924f15676: in_progress (run 51475090718)
- 802.1x event-loop, descriptor and RADIUS safety: in_progress (run 51475090863)
- NVRAM transaction boundary audit: in_progress (run 51475090722)
- MiniUPnP select descriptor bounds regression: in_progress (run 51475090767)
- MiniUPnP nftables rule callback ownership regression: in_progress (run 51475090849)
- MiniUPnP NFQUEUE SSDP packet framing regression: completed / success (run 51475090736)
- MiniUPnP options parser whitespace and pointer safety: completed / success (run 51475090984)
- MiniUPnP SSDP M-SEARCH header bounds regression: completed / success (run 51475090840)
- MiniUPnP network and lease text input safety: completed / success (run 51475090769)
- AI handoff documentation contract: completed / success (run 51475090855)
- MiniUPnP UDP datagram receive framing regression: completed / success (run 51475090871)

### Recent commits

- `2dddc147f31c` fix(miniupnpd): honor zero-port PCP MAP suggestions
- `b1fc379e6058` test(miniupnpd): update PCP MAP remote-host contract
- `5bae3c80fc12` fix(miniupnpd): exclude remote-host-filtered redirects from PCP MAP reuse
- `ba609f9efcec` fix(miniupnpd): reset PCP MAP candidate loop state
- `69d45cade295` test(miniupnpd): fix PCP MAP refresh scan expectations
- `28c0560ddeec` docs: refresh PCP development session handoff
- `85201c8ae361` test(miniupnpd): correct static PCP MAP scan expectation
- `439bc37edd47` fix(miniupnpd): find existing PCP MAP by internal tuple
- `2df040a15e2e` docs: refresh cross-session development handoff
- `27338e91c744` test(miniupnpd): fix PCP MAP deletion source path

### First next tasks

1. Inspect any failed or queued exact-HEAD Actions. In particular, follow the atomic config publication job into `scripts/test_miniupnpd_pcp_map_nat_port.py`; do not treat missing, cancelled or pending checks as PASS.
2. Continue PCP MAP firewall/pinhole state-reuse review against RFC 6887 §11.3; compare identity, nonce, permissions and lifetime semantics with the NAT path, then add production-function regression coverage before changing behavior.
3. Review backend redirect enumeration errors and remote-host handling; keep the mapping scan fail-closed and never adopt a remote-host-restricted IGD rule as an unrestricted PCP mapping.

### Workflow

- Startup restoration is once per conversation; avoid repeating completed audits.
- Implement source fix → regression → one complete Git tree and atomic commit → exact-SHA Actions inspection. Continue independent tasks while checks are pending.
- Never force-push; re-fetch main before every ref update and use `force:false` with `expected_sha`.
- Preserve the historical backup branch unchanged.

---

## 2026-12-23 — Current development handoff

- Current `main`: `85201c8ae361c113c9073f535e3655869b3e87e2`.
- Historical backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807` (read-only; preserve unchanged).
- Current HEAD subject: test(miniupnpd): correct static PCP MAP scan expectation.

### Verified PCP work in current history

- PCP option parser validates semantic lengths separately from zero padding, requires zero padding octets, and stops after malformed or unsupported options.
- PCP ANNOUNCE parses option tails, validates the client address against the UDP source, ignores received lifetime, rejects THIRD_PARTY, and returns only the common response header on success.
- PCP PEER applies implicit PREFER_FAILURE semantics to nonzero external endpoint suggestions and rejects mismatching conntrack ports before publishing the endpoint.
- PCP MAP honors PREFER_FAILURE for occupied local sockets, matches wildcard deletion only against wildcard rows, and preserves ignored address fields for zero-lifetime deletion responses.
- PCP MAP/NAT now enumerates existing redirects by internal address/protocol/port before selecting a new external port; it checks PREFER_FAILURE and permissions against the existing external port, reuses static mappings with infinite lifetime, refreshes same-nonce mappings at the original port, reports nonce mismatch with remaining lifetime, and fails closed on enumeration errors. Error responses retain the original suggested external port when new installation fails.

### Exact-HEAD Actions

- MiniUPnP SSDP M-SEARCH header bounds regression: in_progress (run 51473335433)
- MiniUPnP UDP datagram receive framing regression: completed / success (run 51473335393)
- MiniUPnP select descriptor bounds regression: completed / success (run 51473335358)
- MiniUPnP NFQUEUE SSDP packet framing regression: in_progress (run 51473335318)
- AI handoff documentation contract: completed / success (run 51473335314)
- MiniUPnP options parser whitespace and pointer safety: in_progress (run 51473335290)
- MiniUPnP network and lease text input safety: completed / success (run 51473335283)
- HTTPD Authentication and Security Regression: in_progress (run 51473335273)
- MiniUPnP nftables rule callback ownership regression: in_progress (run 51473335266)
- miniupnpd atomic configuration publication regression: in_progress (run 51473335257)
- 802.1x event-loop, descriptor and RADIUS safety: completed / success (run 51473335228)

### Recent commits

- `85201c8ae361` test(miniupnpd): correct static PCP MAP scan expectation
- `439bc37edd47` fix(miniupnpd): find existing PCP MAP by internal tuple
- `2df040a15e2e` docs: refresh cross-session development handoff
- `27338e91c744` test(miniupnpd): fix PCP MAP deletion source path
- `9c811d6c3b8e` fix(miniupnpd): initialize IPv6 PCP delete log port
- `994a3be2d856` fix(miniupnpd): initialize IPv6 PCP delete log port
- `fff334dca949` fix(miniupnpd): preserve PCP MAP delete address fields
- `a5c25b15b9af` fix(miniupnpd): scope wildcard PCP MAP deletes to wildcard mappings
- `7e5319130834` test(miniupnpd): use production port probe policy in harness
- `960bd4f21699` test(miniupnpd): fix PCP MAP NAT harness include path

### Next task — do this first

1. Inspect the exact-HEAD atomic configuration publication job, especially `scripts/test_miniupnpd_pcp_map_nat_port.py`. If it failed, inspect job steps/logs and fix the cause in a separate atomic commit. A missing/queued run is not PASS.
2. Review the new NAT mapping-table enumeration against backend error codes and mappings with remote-host filters; add a focused regression before changing matching semantics.
3. Continue PCP MAP/PEER security review. Do not repeat completed option-padding, ANNOUNCE, wildcard-delete, or PREFER_FAILURE audits.

### Continuity rules

- Restore startup state once per conversation only. Keep implementation ahead of summaries.
- Source fix → regression → atomic tree/commit → exact-SHA Actions; pending checks do not block independent work.
- Never force-push. Re-fetch `main` before ref update and use `force:false` with exact `expected_sha`.
- Never move the historical backup branch.

---

# Session handoff update — 2026-12-23

## Repository state at handoff
- Repository: `Arlene206/padavan-4.4-2`
- Main baseline: `27338e91c7440a226bcdf84cf4450d66757de2c3`
- Backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`
- Exact push Actions observed for this main SHA:
  - MiniUPnP network and lease text input safety: queued (run 51471429650)
  - MiniUPnP NFQUEUE SSDP packet framing regression: queued (run 51471429636)
  - AI handoff documentation contract: queued (run 51471429727)
  - MiniUPnP UDP datagram receive framing regression: queued (run 51471429581)
  - miniupnpd atomic configuration publication regression: queued (run 51471429593)
  - MiniUPnP select descriptor bounds regression: in_progress (run 51471429616)
  - 802.1x event-loop, descriptor and RADIUS safety: in_progress (run 51471429580)
  - HTTPD Authentication and Security Regression: queued (run 51471429571)
  - MiniUPnP options parser whitespace and pointer safety: queued (run 51471429599)
  - MiniUPnP SSDP M-SEARCH header bounds regression: queued (run 51471429600)

## Work completed in this session
- Continued MiniUPnP security and regression work around IPv6 WAN pinholes and PCP MAP/PEER behavior. Recent validated slices include MAP nonce ownership on the NAT and IPv6 firewall paths, rejection of unsupported PCP FILTER requests rather than silently widening access, PREFER_FAILURE option validation, four-byte PCP option alignment/zero padding checks, and cleanup of IPv6 pinhole records on deletion.
- Fixed the IPv6 PCP MAP delete success-log path: `DeletePCPMap()` now copies the port-preserving internal pinhole port `iport2` to `eport2` before deleting the pinhole, avoiding an uninitialized value in the common success log. Added a regression source contract in `scripts/test_miniupnpd_pcp_map_delete.py` requiring that assignment inside the pinhole lookup/delete branch.
- The latest main commits observed were:
  - `27338e91c7440a226bcdf84cf4450d66757de2c3` — test(miniupnpd): fix PCP MAP deletion source path
  - `9c811d6c3b8e4a4207e56371460ab7b70a9e4c98` — fix(miniupnpd): initialize IPv6 PCP delete log port
  - `994a3be2d8567931a3dbdee552810f19b295cf70` — fix(miniupnpd): initialize IPv6 PCP delete log port
  - `fff334dca949c71db36d431fadf7d8e8235e51bc` — fix(miniupnpd): preserve PCP MAP delete address fields
  - `a5c25b15b9afa60bc69f6f5b1087ce8fd173766e` — fix(miniupnpd): scope wildcard PCP MAP deletes to wildcard mappings

## First task for the next session
1. Inspect the Actions run(s) for the exact main SHA above. If the PCP MAP deletion regression or the MiniUPnP configuration matrix fails, fetch the job log and repair the precise failing step before continuing.
2. Once CI is green, continue a focused audit of PCP PEER/FlowP DSCP rule lifecycle. Do not change feature-gated paths unless both add/remove semantics and the build configuration are verified; add rollback tests for any confirmed partial-install failure.
3. Re-check main before writing, use complete blob/tree/commit updates with `expected_sha`, never force-push, and update this handoff after each substantial validated slice.

## Validation boundary
- CI source/configuration tests are not a substitute for building and exercising the firmware on the physical router. No hardware runtime validation was performed in this session.
- Existing handoff material below is retained for prior startup instructions and historical context.

---

# SESSION_HANDOFF.md

# Cross-session execution mandate

Continue the same repository work across GPT conversations. Recover live Git state once, then execute; do not repeat completed audits or ask the user to choose the next task. Each logical slice is source change → focused regression → required validation → one atomic commit using one complete Git tree → non-forced main fast-forward update with an expected SHA. Use one atomic main commit per logical slice. Before context exhaustion, checkpoint material state accurately so the next GPT can continue without relying on chat history. Never force-push or write to the frozen backup branch.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session must compare this file with live main, relevant exact-SHA Actions, source baseline, verification boundary, blockers and the next executable task. If all facts and the first action are accurate, make no document change and no no-op commit. If facts materially change, update this file once in a consolidated commit.

## Current repository state

- Repository: Arlene206/padavan-4.4-2.
- Source and validation baseline at this checkpoint: main = 09bcf1bb2038504d29483524d90688e2aeedbf9f.
- Frozen backup: backup/pre-plugin-overhaul-2026-11-14 = 72f4f157a084f8184b9597ca5bf334b8080e5807; it remains read-only.
- This checkpoint refresh is a documentation-only child of the source baseline above. Re-read the live main ref before any write; concurrent automation may advance it.
- Relevant recent source commits: c2e4ffe5eb13f490fcf6dc1e06c12bdaa8f80f6e (native nftables UPnP RemoteHost DNAT matching), b3269675a67bb488f49098793145541b81108f34 and e9a22b6e891fbe180d386421a58dd098cd58da99 (safe pinhole description copies and corrected NUL regression literals), de233c4d28ef4c2a5aee5d5354c505273038ab4f (GetPinholeInfo SOAP result regression), and 2bf490ab4033b3bd72195ee37e9cefd119813bbe (signed IPv6 pinhole output-capacity validation). 09bcf1bb2038504d29483524d90688e2aeedbf9f aligns the workflow source contract with the formatter refactor.

## Active task

Continue the MiniUPnP / firewall correctness pass from the just-fixed pinhole path. The latest source fixes are:
- Native nftables DNAT now carries the validated IPv4 RemoteHost source match into the NAT rule as well as the filter rule. Invalid non-wildcard RemoteHost is rejected before rule/timestamp side effects; wildcard compatibility is retained.
- IPv6 pinhole descriptions are copied through a checked signed-capacity helper that safely truncates and always NUL-terminates. Invalid pointers or non-positive capacities fail without writing.
- IPv6 address output is formatted into a bounded local INET6_ADDRSTRLEN buffer, then copied only when the caller's signed capacity can contain the complete address and NUL. Short capacity returns ENOSPC without partial writes.
- GetPinholeInfo now has a dedicated regression for 704 on missing UID, 501 on backend failure and zero on success. No production SOAP mapper change was needed for this test addition.

The latest relevant MiniUPnP Actions on the exact baseline 09bcf1bb2038504d29483524d90688e2aeedbf9f completed successfully: run 51459625850 (miniupnpd atomic configuration publication regression) is PASS, including the nftables RemoteHost DNAT regression and IPv6 pinhole allocation/address policy ASan/UBSan regression. Other exact-head runs PASS: MiniUPnP network/lease text input 51459625785, options parser 51459625891, SSDP M-SEARCH 51459625776, UDP framing 51459625828, NFQUEUE SSDP 51459626192, select-FD bounds 51459625842, HTTPD security 51459625898, 802.1x event-loop/RADIUS 51459625880, and workflow size guard 51459625807.

## Verification boundary

- The AI handoff documentation contract run 51459625711 on 09bcf1bb2038504d29483524d90688e2aeedbf9f FAILED because this file lacked the mandatory checkpoint language and the current-repository/active-task/verification-boundary/first-action headings. This checkpoint refresh addresses that specific contract failure; verify the new exact-SHA run before treating it as resolved.
- XY-C1 firmware validation run 51459403648 is attached to source SHA 2bf490ab4033b3bd72195ee37e9cefd119813bbe, not this later documentation/checker SHA. At the last poll, its job had reached Build XY-C1 and was still IN_PROGRESS; TRX verification and artifact upload had not yet completed. Do not claim firmware PASS, TRX PASS or artifact availability until those steps complete successfully on one SHA.
- NVRAM transaction boundary audit run 51459403579 on SHA 2bf490ab4033b3bd72195ee37e9cefd119813bbe was still IN_PROGRESS at the raw userland ioctl/kernel NVRAM caller audit step. Continue unrelated source work rather than waiting.
- No router hardware validation is claimed.
- The first exact-head runs exposed real ancillary issues and were corrected in later commits: test NUL literal over-escaping, a missing dedicated SOAP result test, and a stale workflow assertion after a helper refactor. Judge current status from live Actions, not historical failures alone.

## Exact first action for the next GPT

1. Read the live main ref and the exact-SHA Actions triggered by this handoff checkpoint; verify whether the AI handoff contract now passes and whether the MiniUPnP regression remains green.
2. Poll XY-C1 run 51459403648 and NVRAM audit 51459403579 on their recorded SHA; inspect logs if either fails. Do not represent their results as belonging to a later SHA.
3. Continue the source-backed MiniUPnP / firewall audit from adjacent backend paths. The signed description and IPv6 output-capacity issue is fixed and its focused regression passed; do not repeat that audit unless a new caller or failure path is found.

## Operating rules

- Work on main only; backup branch remains frozen and read-only.
- Before every write, fetch the live main SHA and use it as both commit parent and expected_sha.
- Create all blobs, one complete Git tree and one commit for each logical task; update main with force=false. Never create per-file half-commits.
- Inspect Actions by exact commit SHA. PASS permits the next task; FAIL requires reading the failing step/log and fixing the root cause; PENDING permits independent work.
- Keep source commits small and atomic. Update dev_log.md with a concise dated record for each material source/CI correction; do not create routine archive snapshots.
- Record exact SHAs, tests and CI outcomes. Never fabricate builds, TRX files, uploaded artifacts or hardware results.