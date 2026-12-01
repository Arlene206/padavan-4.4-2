# Current handoff — 2026-11-30

## Branch and CI state
- Repository: `Arlene206/padavan-4.4-2`; current `main`: `049065b00b42a9d12503b8df76ff504e315b1857` (`fix(networkmap): tighten RFC 3021 scan state types`).
- Frozen branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Keep it read-only.
- Main history now includes the Firewall VTS checked-read fix `24e111fc18cb24d5989602721846407bb47c36ae` and its CI source-contract correction `4e5bada5e7e0b6bb392ae05dccbc098eaad73bb9`.
- Startup recovery and protocol/handoff reading were completed once in this continuing project. Do not repeat broad completed audits.

## Work completed in this continuation
- Firewall VTS: `include_vts_filter()` and `include_vts_nat()` no longer silently omit rules when checked reads for `vts_srcip_x`, `vts_proto_x`, `vts_port_x` or `vts_protono_x` fail. Required conversion failures return an error to abort staging and engage the enclosing core restore rollback. Malformed optional source-range syntax without a read error retains the legacy per-entry skip. Commit: `24e111fc18cb24d5989602721846407bb47c36ae`.
- Added GNU89 policy tests for required-read errors and compatibility of malformed optional source ranges; expanded `scripts/check_firewall_ip_nvram_status.py` for both emitters.
- First exact Firewall run `#46550682451` failed only in a later workflow-inline contract that still required the removed `if (!proto)` skip and obsolete log text. Its checked-read and VTS compile/run steps had passed. Updated the inline contract in `4e5bada5e7e0b6bb392ae05dccbc098eaad73bb9`; exact Firewall rerun `#46550876213` PASS.

## Exact-SHA verification boundary
- Source SHA `24e111fc18cb24d5989602721846407bb47c36ae`: Firewall #46550682451 FAIL on stale inline assertion only; WAN route #46550682661, HTTPD security #46550682632, Process inventory #46550682504, MiniUPnP UDP #46550682203, MiniUPnP SSDP #46550682370, FULLCONENAT #46550682337, IPv6 service type #46550682297, NVRAM transaction audit #46550682273, AI handoff #46550682193, WAN DHCP callback #46550682142, MiniUPnP select #46550682054 and 802.1x #46550682029 PASS. XY-C1 #46550682044 remains IN_PROGRESS; no Build/TRX/artifact result is claimed.
- Workflow/checker follow-up SHA `4e5bada5e7e0b6bb392ae05dccbc098eaad73bb9`: Firewall #46550876213, AI handoff #46550876216, MiniUPnP UDP #46550876237, MiniUPnP SSDP #46550876227, MiniUPnP select #46550876249 and 802.1x #46550876099 PASS. This commit changes only the workflow contract and dev log; it is not a new firmware-build claim.
- Current main SHA `049065b00b42a9d12503b8df76ff504e315b1857`: networkmap signal stability #46551154324, Process inventory #46551154273, MiniUPnP NFQUEUE #46551154431, MiniUPnP UDP #46551154331, MiniUPnP select #46551154267, AI handoff #46551154263 and 802.1x #46551154244 PASS; NVRAM boundary #46551154403 and XY-C1 #46551154256 IN_PROGRESS.
- No local checkout, local C test run or local firmware build is claimed. GitHub Actions are the only test/build evidence recorded here.

## First task for the next GPT
1. Inspect `handle_notifications()` in `trunk/user/rc/src/rc.c`, specifically the `RCN_RESTART_NETFILTER` branch. It currently calls `flush_conntrack_table(NULL)` even after `update_router_mode()` fails and skips the NAT/firewall rebuild, and also after a failed firewall restart. First confirm the transaction/rollback semantics of `restart_firewall()` in the production implementation. If a failed rebuild restores the old ruleset, add a focused regression and gate the destructive conntrack flush behind successful mode refresh and firewall restart; do not alter behavior unless the failure semantics confirm the defect.
2. Use the existing PID 1 notification queue regression workflow `.github/workflows/rc-notification-queue-stability.yml` and add a precise test/source contract for the chosen behavior.
3. Refresh main and each touched path before editing; create all blobs, one complete tree and one commit parented to the exact main SHA; update main with `force:false` and `expected_sha`. Check Actions for the exact resulting SHA.
4. The XY-C1 build for source SHA `24e111...` and the current-head build `049065...` were still pending at this checkpoint. PENDING does not block independent work.

## Mandatory handoff checkpoint
The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, source/test/build baseline, exact-head Actions, unresolved blockers, validation boundary and exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action remain accurate, explicitly conclude the check without a file change or no-op commit.

## Constraints
- Do not touch or rewrite the frozen backup branch.
- Do not force-push, create partially published multi-file commits, or infer PASS from PENDING/CANCELLED runs.
- Prefer implementation and regression tests over repeated audits or documentation-only changes.
- Before the next handoff, refresh exact main and all relevant Actions, then update this file and `dev_log.md` together in one atomic commit.

---

## Historical handoff records (preserved; superseded by the checkpoint above)

