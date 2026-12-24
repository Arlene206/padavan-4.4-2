# Padavan 4.4 — Session Handoff

## Startup protocol

At session start, read this file and inspect `main` plus the frozen backup branch once. Do not repeat completed audits. Preserve newer concurrent commits and always use the current remote head as the parent for new work.

## Continuous development protocol

Continue as the same autonomous developer across sessions. Prefer source fixes and executable regression tests over plans or documentation-only work. Do not ask the user to select the next task. Complete a safe logical slice before stopping.

## Atomic commit protocol

For each logical task, create all changed blobs, one complete Git tree, and one commit. Update `main` only with `force=false` and `expected_sha=<observed main SHA>`. Never force-push. Never update the frozen backup branch.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Parent main SHA for this checkpoint: `4b663278ac5919cf804e0229ad3c64638643a76f` — `fix(miniupnpd): normalize wildcard PCP mapping remote hosts`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807` (read-only; do not update).
- WAN ARP non-unicast gateway fix `e6b41852b6d25ec5fa457bdd3295b3097644fade` passed exact-SHA ARP run `51492560523`, workflow size guard `51492560429`, and AI handoff `51492560458`.
- WAN 6rd relay checker correction `1ce80daf535dd0bd6ec386ece7bee00db7f038a7` passed exact-SHA relay run `51493350500`, including C regressions, SIT identity rollback integration and parser source contract.
- DHCP callback 6rd renewal regression passed exact-SHA run `51493512458` on `4527fb44e8e2a13ec0589dcb762fd3d7c97ce7b9`; all 32 steps passed. Checker ownership fix `b03eb20545a2f3fa68be812f7d7871a0b5580ed3` keeps relay validation in `wan6-sixrd-relay-stability.yml` and the callback's renewal checker in push/PR filters.
- MiniUPnP TCP flag-match support was corrected in `94f4afa15d0e0830493164e8b5cda1f8b470fa3d`, `905474afecc085d37f7fed005d49a1a43196d14d`, `e4d0cbf84858219db5631478b9179accef7095ff`, and `a80671ba2b94ddeff172737c553451af3b367e22`. Exact-head `960606...` fixed workflow path parity; MiniUPnP config run `51494633515` passed all steps, including peer SNAT/DSCP compensation and TCP flag-match regression.
- Additional exact-head `960606...` PASS: HTTPD auth `51494633631`, AI handoff `51494633513`, workflow-size guard `51494633732`, UDP framing `51494633605`, options parser `51494633523`, select bounds `51494633792`, network/lease input `51494633745`, 802.1x safety `51494633508`, NFQUEUE SSDP framing `51494633516`, and SSDP M-SEARCH bounds `51494633613`.
- Concurrent commit `4b663278ac5919cf804e0229ad3c64638643a76f` normalizes wildcard PCP remote-host matching and is preserved as the parent of current work.
- New source defect: `iptpinhole.c:new_match()` used TCP payload length for UDP/UDP-Lite. In-tree Linux 4.4 registers `xt_udp` at a smaller payload size and `xt_check_match()` rejects mismatches, so UDP/UDP-Lite IPv6 pinhole rules could fail to install. This checkpoint fixes the production constructor and adds a regression.
- No MIPS firmware/TRX or physical-router validation is claimed unless exact-SHA Actions prove it.

## Active task

Verify this exact-main IPv6 pinhole protocol-specific match-size fix. TCP must use `struct ip6t_tcp`; UDP and UDP-Lite must use `struct ip6t_udp`; unsupported protocols must be rejected before match publication. Inspect the exact-SHA MiniUPnP configuration workflow.

## Regression and verification entry points

- `trunk/user/miniupnpd/miniupnpd-2.x/netfilter/iptpinhole.c:new_match()` — protocol-specific payload sizing and structure casts.
- `trunk/user/miniupnpd/miniupnpd-2.x/miniupnpd_pinhole_policy.h:miniupnpd_pinhole_match_data_size()` — protocol/layout mapping policy.
- `trunk/user/miniupnpd/miniupnpd-2.x/tests/iptpinhole_policy_test.c` — different TCP/UDP fixture sizes, UDP-Lite mapping and invalid-input transactional behavior.
- `scripts/test_miniupnpd_pinhole_api.py` — checks the production constructor consumes the policy and both actual structures.
- `.github/workflows/miniupnpd-config-stability.yml` — GNU89, `-Wall -Wextra -Werror`, ASan/UBSan pinhole regression and embedded source contract.

## Verification boundary

- Prior MiniUPnP config run `51494633515` is PASS only for parent `960606...`; it predates this source fix.
- This patch is not validated until new exact-SHA Actions pass the pinhole API test, compiled policy regression and embedded production source contract.
- Finding is supported by checked-in `xt_tcpudp.h`, `xt_tcpudp.c`, `ip6_tables.c`, and `x_tables.c`; no live firewall/kernel module or router execution is claimed.
- No MIPS firmware/TRX build or physical-router validation is claimed.

## Exact first action for the next GPT

Fetch live `main`; inspect its exact-SHA `miniupnpd atomic configuration publication regression` and AI handoff/workflow-size checks. Confirm the IPv6 pinhole API test, C policy regression and embedded production source contract all pass. If anything fails, inspect the exact failed step/log and correct the root cause. Do not revisit completed WAN ARP, WAN 6rd or TCP flag-match tasks without new evidence.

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

## 2026-12-23 autonomous development handoff

- Repository: `Arlene206/padavan-4.4-2`
- Exact source HEAD at this handoff: `d89973a0073e211d59a561f8647d7b503c6c8937`
- HEAD commit: `test(miniupnpd): declare redirect API in harness`
- This handoff records the repository state fetched immediately before this documentation commit. The next GPT must use the new documentation commit as `main` and preserve any concurrent changes.
- Current technical slice: IPv6 miniupnpd pinhole match payload sizing for TCP, UDP, and UDP-Lite.
- Source review result: UDPLite-specific IPv6 pinhole match payload sizing is NOT fully present; do not assume this fix landed. Inspect helper arity and calls first.
- Actions result for source HEAD `d89973a0073e211d59a561f8647d7b503c6c8937`:
- MiniUPnP select descriptor bounds regression (run 51499948700): completed / success
- MiniUPnP options parser whitespace and pointer safety (run 51499948736): completed / success
- MiniUPnP UDP datagram receive framing regression (run 51499948787): completed / success
- AI handoff documentation contract (run 51499948784): completed / success
- MiniUPnP NFQUEUE SSDP packet framing regression (run 51499948651): completed / success
- MiniUPnP SSDP M-SEARCH header bounds regression (run 51499948774): completed / success
- MiniUPnP network and lease text input safety (run 51499948655): completed / success
- miniupnpd atomic configuration publication regression (run 51499948721): completed / success
- HTTPD Authentication and Security Regression (run 51499948733): completed / success
- 802.1x event-loop, descriptor and RADIUS safety (run 51499948714): completed / success
- MiniUPnP nftables rule callback ownership regression (run 51499948843): completed / success
- CI interpretation: All returned push workflows for the current SHA report success.
- No local firmware build is claimed here. Only GitHub Actions results listed above count as CI evidence.
- Previously completed slices remain in repository history: DHCPv4 Option 212/6rd renewal detection; xt_tcp field compatibility; PCP MAP NAT wildcard normalization; PCP MAP deletion filtering for remote-host/port constrained rules; static NAT mapping metadata preservation; IPv6 PCP MAP PREFER_FAILURE zero-port rejection remains unchanged (do not reintroduce the rejected exemption).

### Exact first task for the next GPT

1. Fetch current `main` and read this handoff once; do not repeat the already-completed startup audit.
2. Inspect `miniupnpd_pinhole_match_data_size()` in `miniupnpd_pinhole_policy.h`, all call sites in `netfilter/iptpinhole.c`, and the C regression in `tests/iptpinhole_policy_test.c`. Confirm UDP-Lite uses `sizeof(struct ip6t_udplite)`, not `sizeof(struct ip6t_udp)`.
3. Check Actions for the exact source HEAD above (or the current main SHA if it has advanced). If failed, inspect logs and fix the concrete failure; if pending, proceed with an independent review item.
4. Next independent review candidate: inspect PCP firewall mapping renewal/rollback paths for correct pinhole lifetime preservation and ensure filtered pinholes cannot be refreshed as wildcard PCP mappings. Avoid changing IPv4-only UPnP permission matching into IPv6 code without a correct IPv6 policy model.



---

## 2026-12-23 — PCP protocol logging correction handoff

### Repository state and branch policy
- Repository: `Arlene206/padavan-4.4-2`.
- Main parent before this atomic source/test checkpoint: `6033ac0b0211cd022b790e4723b85c180e819f77`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; preserve it unchanged.
- Work remains on `main`; create one complete Git tree/commit per logical slice, then update with `force:false` and the freshly observed `expected_sha`.

### Completed in this slice
- Corrected the IPv6 PCP MAP firewall refresh log so `IPPROTO_UDPLITE` is reported as `UDP-Lite`, not `TCP`. The path already accepted UDP-Lite; only the refresh diagnostic string was wrong.
- Added an ASan/UBSan integration case that exercises the production `CreatePCPMap_FW()` function with a same-nonce UDP-Lite mapping and verifies the log label.
- The exact push/PR path filters in `.github/workflows/miniupnpd-config-stability.yml` already include `pcpserver.c` and `scripts/test_miniupnpd_pcp_map_firewall.py`; no trigger change was needed.
- The preceding UDP-Lite xtables sizing audit is closed: in this tree, `ip6_tables.h` aliases `ip6t_udp` to `xt_udp`, and `net/netfilter/xt_tcpudp.c` registers both IPv6 UDP and UDP-Lite with `sizeof(struct xt_udp)`. There is no distinct `struct ip6t_udplite` in this ABI; the current pinhole constructor's shared UDP/UDP-Lite payload layout is correct. Do not introduce a nonexistent structure.

### Exact-SHA verification boundary
- Parent main `6033ac0b0211cd022b790e4723b85c180e819f77` had `miniupnpd atomic configuration publication regression` run `51501164790` completed successfully, including the existing PCP MAP IPv6 firewall integration test and pinhole regressions.
- On that same parent SHA, AI handoff contract run `51501164876` and workflow-size guard run `51501164869` completed successfully. XY-C1 firmware validation run `51501164755` and NVRAM transaction boundary audit run `51501164844` were still in progress when observed; neither result may be attributed to this new commit.
- The new PCP MAP UDP-Lite refresh-log test is not validated until the new exact-SHA MiniUPnP configuration run completes successfully.
- No MIPS firmware/TRX success or physical-router validation is claimed.

### Exact first action for the next GPT
1. Fetch live `main`, identify the exact commit produced by this checkpoint, and inspect its `miniupnpd atomic configuration publication regression` run. If the UDP-Lite refresh regression fails, inspect that step's log and fix the test or production cause.
2. Poll parent-SHA runs `51501164755` (XY-C1 firmware validation) and `51501164844` (NVRAM audit) independently; inspect any failed step and keep their results tied to `6033ac0b0211cd022b790e4723b85c180e819f77`.
3. Continue the PCP MAP/PEER firewall lifecycle review from production functions and focused tests. Do not repeat completed option-padding, ANNOUNCE, wildcard-delete, port-selection, NAT mapping identity or UDP-Lite ABI checks without new evidence.

### Verification boundary
- The change is a diagnostic-label correction with host regression coverage; it does not alter firewall matching or lease behavior.
- GitHub Actions, not local firmware assumptions, determine this commit's validation state. No physical-router runtime test is claimed.


---

## 2026-12-23 — Superseding PCP UDP-Lite diagnostics repair checkpoint

### Exact SHA and observed CI failure
- Previous source commit: `cb1454c27d41a035b6166e749c6a287357b8163f`.
- Its exact-SHA MiniUPnP workflow run `51501836434` failed in `scripts/test_miniupnpd_pcp_map_firewall.py`: the extracted helper omitted `static const char *`, leading to implicit-int and pointer-to-int compiler errors under `-Werror`. The failed test step did not reach runtime assertions.
- This follow-up fixes the extractor signature and expands UDP-Lite diagnostics coverage; it is not validated until its own exact-SHA Actions run passes.

### Scope of the follow-up
- `CreatePCPMap()` summary now uses `pcp_map_protocol_name()`, so successful/failed UDP-Lite firewall MAP operations are not mislabeled TCP.
- All `DeletePCPMap()` firewall authorization, removal-success and removal-failure log branches now identify UDP-Lite correctly using the same helper.
- Added an ASan/UBSan production summary-path test and source-contract checks for each pinhole delete log.
- NAT MAP diagnostics remain TCP/UDP-specific because the NAT backend explicitly rejects UDP-Lite before using those paths.

### Exact first action for the next GPT
1. Fetch live `main`, obtain the follow-up SHA and inspect that SHA's `miniupnpd atomic configuration publication regression` job. Verify the C harness compiles and the production refresh/summary UDP-Lite assertions pass.
2. Poll the other Actions runs for that exact SHA; resolve any failures from their job logs, do not wait on pending independent checks.
3. Continue reviewing PCP MAP/PEER protocol and firewall lifecycle behavior. Preserve the frozen backup and use complete Git tree/commit objects plus non-force `expected_sha` ref updates only.

### Validation boundary
- The prior SHA's C compile failure is recorded above and is not to be described as a production regression.
- No firmware/TRX or physical-router test is claimed.


### Harness extraction micro-fix (2026-12-23)
- After the previous checkpoint, static inspection found the helper extraction anchor in Python contained two literal backslashes before `n`, not the single `\n` escape needed to create a line break at runtime. The follow-up below normalizes it. Check the latest exact-SHA Actions before assuming the test reached C compilation.


---

## 2026-12-23 — UDP-Lite xtables module autoload fix

### Diagnosis and implementation
- `trunk/linux-4.4.x/net/netfilter/xt_tcpudp.c` registers `udplite` for IPv4 and IPv6 with `IPPROTO_UDPLITE` and `sizeof(struct xt_udp)`, but lacked module aliases `ipt_udplite` and `ip6t_udplite`.
- `x_tables.c:xt_request_find_match()` composes a family prefix (`ip` / `ip6`) followed by `t_<match>` and calls `request_module()`. A modular `xt_tcpudp` build therefore lacked the alias names requested for UDP-Lite.
- Added both aliases. `scripts/check_miniupnpd_udplite_module_alias.py` verifies the aliases, both family registrations, protocol IDs, UDP-sized match payload, loader construction and Makefile inclusion. The existing MiniUPnP workflow runs this checker and watches all dependencies for push and PR.
- Do not change match payload sizing based on a nonexistent `struct ip6t_udplite`; the checked-in kernel ABI uses `struct xt_udp` for UDP-Lite.

### Exact first action for the next GPT
1. Check the exact-SHA Actions for this kernel alias commit, especially `miniupnpd atomic configuration publication regression`, and fix any failed step using its logs.
2. Independently poll prior PCP MAP follow-up run `51502280551` for SHA `369623a2ace17f54135f6bf08701458256ccdd77`.
3. Continue reviewing UDP-Lite firewall/module integration when supported by new code or build evidence.

### Validation boundary
- The alias fix awaits its own exact-SHA Actions result. No physical-router module load is claimed.
- Parent SHA `369623a2ace17f54135f6bf08701458256ccdd77` had its MiniUPnP configuration workflow queued at the time of the change; check that SHA separately.


### PCP MAP deletion harness dependency (2026-12-23)
- Follow-up Actions for SHA `369623a2ace17f54135f6bf08701458256ccdd77`, run `51502280551`, failed in the `PCP MAP idempotent deletion integration` step because the generated standalone C harness did not include the newly shared `pcp_map_protocol_name()` helper. Compile errors were an implicit declaration and consequent `%s` format-type warnings. Production behavior was not executed.
- This checkpoint adds that helper to the harness extraction list. Confirm the latest exact-SHA run before treating PCP MAP deletion coverage as passing.


### Final helper-extractor escape correction
- The previous test commit still had a double backslash in the Python helper extraction string. This checkpoint normalizes it to a single `\n` escape, so the helper signature passed to `extract_function()` contains a real newline between return type and function name. Confirm via exact-SHA CI.


### PCP peer checker compatibility correction (2026-12-23)
- On SHA `ff3ee328467c66cb5100d65bbf65380f84e7caaa`, MiniUPnP configuration run `51502687669` confirmed:
  - `Verify kernel xtables UDP-Lite module auto-load aliases`: PASS.
  - `Compile and run actual PCP MAP IPv6 firewall protocol integration regression`: PASS.
  - `Compile and run actual PCP MAP idempotent deletion integration regression`: PASS.
- The only failing step was `Verify PCP PEER conntrack lookup fail-closed semantics`; its source checker expected the pre-expansion `test_miniupnpd_pcp_map_firewall.py` C translation-unit assembly. This checkpoint updates that assertion to include the extracted protocol-name helper and `CreatePCPMap()`.
- Verify the latest exact-SHA run; the failure was a stale checker expectation, not a PCP PEER runtime or firewall regression.


---

## 2026-12-23 — Add target kernel build coverage for xt_tcpudp

### Exact parent verification
- Parent main `362df2b544a2a789ca62dff5e109cc6a40997669` has all 11 Actions runs completed successfully. This includes `miniupnpd atomic configuration publication regression`, covering the expanded PCP MAP UDP-Lite formatter and deletion paths, and the UDP-Lite module alias source contract.
- The previous compile/test harness defects and their exact failure SHAs are documented above; the parent SHA's final run now passes.

### Current workflow/test change
- XY-C1 kernel config enables `CONFIG_NETFILTER_XTABLES=y`, so `trunk/linux-4.4.x/net/netfilter/xt_tcpudp.c` is built into the target kernel. The module alias fix should therefore receive an actual target compile, not just the MiniUPnP source-contract check.
- Added this kernel source to the XY-C1 firmware workflow path filter and added a unit test for exact path inclusion plus production-input classification.
- Latest commit's exact-SHA XY-C1 firmware validation is required before claiming a target build result. No hardware run is implied.

### Exact first action for the next GPT
1. Check latest SHA's XY-C1 firmware validation run and any MiniUPnP Actions associated with the commit.
2. If the firmware job is pending, use available Actions time to continue independent protocol/module review; if it fails, inspect the failed build step and fix the actual issue.
3. Preserve the backup branch and continue using non-force expected-SHA commits.


### PCP MAP UDP-Lite NAT boundary regression
- Added a sanitizer-backed runtime test that prevents the IPv6 firewall support change from accidentally leaking UDP-Lite into the TCP/UDP-only NAT redirect backend. The test asserts the unsupported-protocol response and zero side effects across mapping, lease and port-probe operations.
- Existing workflow filters already include `scripts/test_miniupnpd_pcp_map_nat_port.py` for push and pull requests. Check the next commit's exact-SHA MiniUPnP run for this regression.


### PCP PEER UDP-Lite backend boundary
- Added a sanitizer-backed regression ensuring UDP-Lite PEER requests are rejected by the TCP/UDP-only NAT backend before conntrack or FlowP/redirect mutations. This complements the MAP NAT rejection test and avoids accidentally extending the MAP firewall protocol support to the unsupported PEER backend.
- Check the latest exact-SHA MiniUPnP workflow for the peer endpoint regression.


---

## 2026-12-23 — PCP PEER expiry must not invoke MAP deletion

### Defect and scope
- The cleanup snapshot contains both DNAT MAP entries and PCP PEER SNAT entries. The expiry loop previously called `_upnp_delete_redir(eport, proto)` for all entries, so a PEER expiring on an endpoint shared with a MAP could enter the DNAT deletion path and remove the unrelated MAP.
- The unused-rule counter routine also sent PEER entries through the ordinary DNAT counter lookup.

### Implementation checkpoint
- Added the complete translated flow key (`eaddr/eport, iaddr/iport, rhost/rport, proto`) and return it from the iptables and nftables peer enumerators.
- Added `delete_peer_redirect_rule_ex()` in both backends. iptables matches the exact SNAT rule, deletes the matching FlowP directions and attempts SNAT restoration if FlowP cleanup fails. nftables deletes only the matching peer SNAT rule handle.
- Expired PEER state now uses this exact peer API; ordinary MAP expiry remains on the existing DNAT path. Unused-rule counter cleanup skips PEER entries.
- Added a C full-tuple key policy regression, wired into MiniUPnP Actions. Per-peer timestamp/description sidecars remain a separate follow-up and still need full-tuple indexing.

### Exact first action for the next GPT
1. Inspect this commit's exact-SHA MiniUPnP Actions, especially the key policy test and target source build; fix any failures from job logs.
2. Continue with the PEER timestamp/description metadata collision: distinct remote flows sharing `eport/proto` must not inherit each other's lease.
3. Keep the frozen backup unchanged; create complete trees/commits and use non-force expected-SHA updates only.

### Validation boundary
- This implementation is not validated until this commit's exact-SHA Actions pass. No router runtime test is claimed.


### Latest CI correction — TCP match contract count
- SHA `f14bbc2e4a4293d4d48bb374b8e73d2185ba59ca` MiniUPnP run `51506012678` failed only at `Compile and run MiniUPnP TCP xtables flag-match regression`. The script asserted exactly two source calls to `miniupnpd_tcp_match_has_non_port_constraints()`, but exact PEER SNAT deletion introduced a valid third call to reject non-port TCP match options/flags.
- The follow-up changes the expectation to three and adds explicit checks that the PEER deletion site examines `option`, `flg_mask`, `flg_cmp`, and `invflags`. All other jobs on that SHA passed; verify this checker repair on its own exact SHA before declaring the branch green.


---

## 2026-12-23 — PCP PEER per-flow metadata collision follow-up

- Parent for the metadata slice: `05f7ea0fd1d5e2bf339801b6b59ad1dc1df3937a` (`test(miniupnpd): cover TCP match constraints in PCP PEER deletion`).
- `e56410978f64587dd943869f04c275e0d5316990` introduces `miniupnpd_peer_metadata_policy.h`, full-tuple iptables PEER description/timestamp lookup, separate nftables PEER timestamps, exact cleanup on peer deletion and an ASan/UBSan sidecar policy regression. It also wires the source contract and test into push/PR paths.
- Review caught one compile-order defect in that commit: the iptables sidecar pointer was defined after `shutdown_redirect()`. The follow-up moves its declaration before lifecycle functions; verify the follow-up SHA rather than treating `e564109...` as build-clean.
- `05f7ea0...` corrected the preceding stale TCP match checker; the parent SHA's all-green status is not yet known. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807` and must remain untouched.
- First action after this checkpoint: inspect exact-SHA `miniupnpd atomic configuration publication regression` for the metadata compile/test/source-contract steps, along with XY-C1 firmware and workflow-size Actions. Fix actual failures and do not claim router runtime or firmware artifact success without the corresponding exact-SHA proof.



### nftables sidecar harness refinement
- Removed a non-behavioral function-pointer truth assertion from the C test to keep `-Werror` clean.
- The source checker now verifies peer sidecar removal in both exact PEER expiry and parent MAP cleanup paths against the full nft backend source.


---

## 2026-12-23 — PCP PEER sidecar harness correction

- Parent checkpoint: `da5e28c2f0bc0d2899859171773c64f1c0591373`.
- MiniUPnP config run `51507020748` compiled both production IPTC handle variants but failed its found-PEER assertion: the isolated harness had no matching sidecar fixture after production stopped sharing MAP descriptions. It now seeds the full translated key and clears metadata on each reset.
- nft callback run `51507020753` failed a checker assertion missing the address-of operator in the compatibility-delete call; the checker now expects production's `&peer_key`.
- Next: inspect exact-SHA MiniUPnP config and nft callback runs for both fixes, then continue with any actual production/build failures. No router runtime is claimed.



### IPTC test fixture ownership follow-up
- The full-tuple PEER lookup fixture allocates a metadata sidecar; its extracted harness explicitly clears the list and verifies it is empty before exit so the workflow's ASan leak check covers the new fixture.
- Verify exact-SHA MiniUPnP config run `51507367753` and nft callback run `51507367851` for the previous harness/checker corrections, then verify this fixture cleanup on the current head's corresponding runs.



### Redirect-description checker update
- Exact run `51507367753` on `b95064d872a6a487905d593e0818a275b182a691` found a stale contract in `scripts/check_miniupnpd_redirect_desc.py`: it still required PEER add to allocate from the MAP `rdr_desc_list`. The checker now keeps MAP allocation checks intact and asserts PEER uses the full-tuple sidecar and only publishes after successful SNAT addition.
- Run `51507367851` (nft callback) completed successfully on `b95064d...` after the nft timestamp assertion repair.
- Next exact-SHA MiniUPnP config run must confirm the IPTC harness fixture/ASan cleanup and the new PEER checker contract.



---

## 2026-12-23 — PCP PEER rule enumeration and restart cleanup validation

- Current main checkpoint: `900e27f2341648035837e299f80338cbe2980600`.
- Source slice began at `4e4dd787dd519ff05d597dfb1166be7ea7aaedc2`; subsequent production refinement in `85caa8c6fa2e8f9e714ab84e496e198a5ffc8d60` inlined TCP match-field rejection to keep the backend source portable across the bundled xtables API variants.
- The iptables PEER index now walks the shared postrouting chain but counts only exact TCP/UDP single-tuple SNAT entries. It validates the variable-length match/target boundaries, exact source/destination masks, port ranges, and non-port match constraints; unrelated entries such as port-triggering MASQUERADE are skipped rather than returned as PCP PEER rules.
- The nftables PEER index now counts only TCP/UDP `RULE_NAT` + `NFT_NAT_SNAT` entries. Both backends clear process-local PEER metadata at initialization and remove surviving exact PEER rules one at a time, so a daemon restart cannot silently turn lost in-memory leases into permanent mappings.
- Added classifier policy cases and extended the extracted iptables harness to model the full legacy xtables entry layout, exact TCP/UDP ranges, and a MASQUERADE-before-SNAT enumeration case.
- Exact-SHA validation:
  - `900e27f2341648035837e299f80338cbe2980600`: MiniUPnP atomic configuration publication regression run `51512788251` — **success**; all 64 job steps completed successfully, including IPTC errno/source contracts, PCP PEER full-tuple metadata regression, both-backend metadata contract, and PCP endpoint integration tests.
  - `900e27f2341648035837e299f80338cbe2980600`: HTTPD Authentication and Security Regression run `51512788182` — **success**.
  - `5fbb6051e74a0bd67930a3d99d5ea54b832147d2`: nftables rule callback regression run `51512471283` — **success**. The nftables production file was not changed after the PEER filtering/cleanup implementation in the initial source slice; later commits repaired the associated source-checker signatures.
- Intermediate failures on earlier commits were test-contract or harness mismatches discovered from logs and corrected (PEER function lookup selecting a call instead of its definition, stale policy-header path, old checker expecting the previous peer index variable, and exact legacy match fixture fields). Do not treat those intermediate SHAs as validated.
- The current checkpoint has exact-SHA MiniUPnP and HTTPD Actions green. No XY-C1 firmware image build, cross-target firmware artifact, or router runtime test is claimed for this checkpoint.

### Exact first task for the next session

Audit PCP PEER remote/internal IPv4 validation against the exact-SNAT enumeration and startup cleanup assumptions, especially whether unspecified or wildcard peer endpoints can reach `add_peer_redirect_rule2()`. If the request path can generate a wildcard tuple, either reject it before firewall mutation (with a production-function regression) or add an explicit ownership marker so startup cleanup cannot delete unrelated user SNAT rules. Then run actual target builds for both iptables and nftables configurations. Keep `backup/pre-plugin-overhaul-2026-11-14` frozen.


---

## 2026-12-23 — PCP PEER deletion ownership hardening

- Source checkpoint before this handoff update: `244fa8533f59402483b2276fefa97b803724429e`.
- Hardened iptables `delete_peer_redirect_rule_ex()` to use the same strict candidate shape as PEER enumeration. It validates entry/match/target offsets and exact lengths before reading variable-sized payloads; requires one SNAT range with matching min/max external address and port; checks TCP/UDP match payload size and non-port constraints; then applies the shared exact-SNAT classifier and full internal/remote port tuple before deleting.
- The rule backup now uses the validated `entry->next_offset` length. PEER tuple-key validity is checked before traversing or mutating the chain.
- Added source-contract regressions in `scripts/check_miniupnpd_peer_metadata.py` to keep the deletion path aligned with enumeration and prevent a broad/multi-range/extended-match SNAT rule from being mistaken for a PEER mapping.
- The policy unit tests already cover exact SNAT vs. MASQUERADE, protocol mismatch, range expansion, external address/port ranges, internal/remote port ranges, and non-port match constraints; the deletion code now calls that same tested classifier.
- Latest exact-SHA Actions observed: miniupnpd atomic configuration publication regression: completed/success (#51516404233); XY-C1 Firmware Validation: in_progress (#51516404105); Process lifecycle inventory - 244fa8533f59402483b2276fefa97b803724429e: completed/success (#51516404103); NVRAM transaction boundary audit: in_progress (#51516404056); HTTPD Authentication and Security Regression: completed/success (#51516404017)
- XY-C1 build run #51515216745 (source SHA 0546a605f21729a401ce4a68dcf0f1c7ddcffb05): in_progress. (the last earlier observation showed the build still running after static checks; the current run object above is the refresh at handoff).
- Previously confirmed green baselines remain: MiniUPnP config + HTTPD regression at `900e27f2341648035837e299f80338cbe2980600`; MiniUPnP config at `58a076eed675eca7c76a328bec6d63ca23fa90a6`; MiniUPnP config + nft callback checks at `8b5f1143d8133e8b00f806ecf5ba80a4c65a41b0`. Earlier XY-C1 firmware build at `de461b6ab9dcc64b8de7c632f2a608bdd27ced10` succeeded, but that predates the later shared PEER key validation.
- Backup remains frozen at `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not move or merge it.
- Do not claim firmware image or router runtime coverage for the latest source checkpoint until the exact relevant Actions complete.

### First task for the next session

Check Actions for the current main SHA `244fa8533f59402483b2276fefa97b803724429e`, especially the MiniUPnP config-stability job (runs the PEER deletion source checker and IPTC harness) and XY-C1 firmware build. Fix any exact-SHA failures from logs. Then add or run an actual target build for both `Makefile.linux` and `Makefile.linux_nft`; do not repeat the already-completed broad PCP endpoint audit.
