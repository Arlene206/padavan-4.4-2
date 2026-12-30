# Session Handoff

# Cross-session execution mandate

This repository is one continuous engineering effort across ChatGPT conversations. Continue from the exact live `main` state and the recorded active task; do not restart completed audits. Ship each logical change as one atomic main commit. Before context exhaustion, finish the current safe slice, record its commit and exact validation state, and leave the next GPT one concrete first action. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active development and validation target `main`.
- Live `main` before this correction: `ef33686847d10c751955ff38992ba21aae2f1770` (documentation-only descendant of the latest product-source fix).
- Latest relevant production/source baseline: `ed36bc14d0229329c82194efab99a76e088c6e4e` — normalize the `clear_if_route4()` eval result before returning it to the LAN restart caller.
- Frozen archival backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Never modify, rename, delete, reset, or use it for development or validation.
- PR #1 is closed and unmerged. It is not a development or validation target.
- Use complete Git trees and one commit for multi-file logical changes; advance `main` only with a non-forced compare-and-swap using the exact parent SHA.
- Preserve GNU89, uClibc/MIPS, existing ABI, device compatibility, and runtime ordering. Source-contract checks supplement runtime regressions.
- No local checkout or local firmware build was available in this session. No new firmware artifact or physical-router validation is claimed.

## Active task

### LAN IPv4 route cleanup status contract and exact-head checker repair

- Production fix `ed36bc14d0229329c82194efab99a76e088c6e4e` changed `trunk/user/rc/src/net.c::clear_if_route4()`: clear errno, capture `eval("ip", "route", "flush", ...)` into `command_status`, then return `rc_service_eval_failure_errno(command_status, errno)`. LAN restart consumes this result through `lan_restart_stop_errno()`; raw child wait statuses must not be interpreted as errno values.
- The shared eval-failure helper regression already covers success, positive child wait statuses, captured syscall errno, and the EIO fallback. The source-order assertion in `scripts/check_ipv6_service_type_status.py` was updated with the production fix.
- Investigation of the exact push runs on source SHA `ed36bc14d0229329c82194efab99a76e088c6e4e` found a repeated stale matcher, not evidence of a new runtime defect:
  - #52670825724 USB modem WDM/NDIS — failed at “Verify WAN startup and firewall result propagation”; `scripts/check_modem_wan_start_status.py:1421` still expected the old raw `return eval(...)` expression.
  - #52670825766 Firewall Startup — failed at the UPnP/firewall result step when it invoked the same checker; the terminal assertion was the same stale route matcher.
  - #52670825769 Process inventory/lifecycle — failed in the RC boot service status aggregation step when the shared checker reached that assertion.
  - #52670825688 XY-C1 firmware validation — LAN restart first-error policy regression passed; the subsequent checker failed on that same stale assertion. This failed run is not an L3 success.
  - #52670825737 HTTPD Authentication/Security — the inline source contract in `.github/workflows/httpd-security.yml` independently expected the old raw eval expression. The switch policy runtime regression and WAN route flush runtime regression passed before the inline Python assertion failed.
- Commit `d13b426aa4f16df9762c799e54d3a6e13fcfe83f` changed both stale source contracts to require the actual ordered pattern: `errno = 0` → captured `eval()` → `rc_service_eval_failure_errno()`, and prohibits returning raw `eval()` from `clear_if_route4()`. Review of its committed diff caught a missing indentation level in the expanded HTTPD heredoc block; this follow-up fixes that workflow syntax. No product C source or runtime behavior changes.
- The live documentation-only tip `ef33686847d10c751955ff38992ba21aae2f1770` also triggered AI handoff validation run #52671243300, which failed because this handoff lacked the required literal `## Active task` heading. Restore that heading while recording the exact investigation and correction state.

## Verification boundary

- The exact-head failures listed above are observed on `ed36bc14d0229329c82194efab99a76e088c6e4e`; they do not indicate that the source fix itself failed its shared runtime regression. The checker/handoff correction is committed as `d13b426aa4f16df9762c799e54d3a6e13fcfe83f`; its HTTPD inline block indentation was corrected in the current follow-up. Exact-SHA push Actions for the corrected head remain required.
- Exact-head run #52671243300 on `ef33686847d10c751955ff38992ba21aae2f1770` failed only with: `handoff missing required section: ## Active task`. Restore the section and validate the corrected handoff on its new main SHA.
- Other `ef33686847d10c751955ff38992ba21aae2f1770` push workflows observed pending at the last inspection: #52671243281 MiniUPnP select descriptor bounds, #52671243399 UDP datagram receive framing, #52671243375 options parser whitespace/pointer safety, #52671243333 NFQUEUE SSDP packet framing, and #52671243326 802.1x event-loop/descriptor/RADIUS safety. #52671243391 MiniUPnP SSDP M-SEARCH header bounds was PASS. Pending jobs are not PASS and do not block independent engineering.
- Do not claim local host builds, firmware L3, image artifacts, or hardware L4 without direct evidence. Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live `main` once and inspect the push-triggered Actions for the exact SHA produced by the checker/handoff correction. For each failure, read the first causal failed step and job log; do not count older-SHA or PR results.
2. Continue the caller-backed route-cleanup audit in `trunk/user/rc/src/net.c` and `trunk/user/rc/src/net_lan.c`: trace every `flush_route_caches()` caller and confirm whether a raw `eval()` result reaches an errno/status-domain consumer before making any change. Do not normalize an unrelated path without caller evidence.
3. Continue bounded production work as source → meaningful regression → one atomic commit → exact-SHA Actions. A pending run does not stop independent tasks.

## Mandatory handoff checkpoint

**The checkpoint is mandatory; a document edit is conditional.** Before ending a session, inspect live `main` and the frozen backup, compare the source baseline with this file, and recheck relevant exact-head Actions. Verify the active task, validation boundary, blockers, and exact first action for the next GPT.

If a next-session-critical fact is missing, stale, or changed, update this file and commit the correction. Record relevant Actions that move from PENDING to PASS/FAIL. If all checkpoint facts and the first action remain accurate, explicitly conclude the check with no file change and no commit. Do not manufacture a documentation-only commit.

## Mandatory execution rules

- Recover once per handoff, then implement; do not repeat completed audits or replace source fixes with documentation.
- Work in this order: source change → targeted regression → atomic commit → exact-SHA Actions inspection.
- One logical task, one complete Git tree and one atomic main commit. Never create per-file half-commits, force-push, or modify the frozen backup.
- Never claim tests, Actions, firmware artifacts, or hardware validation that were not directly observed.
- Keep this handoff complete and update it before the next session ends.
