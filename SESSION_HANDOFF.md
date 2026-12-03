# Current session handoff — 2026-12-03

# Cross-session execution mandate

Before context exhaustion, finish each safe source/test slice in one atomic main commit per logical task, inspect exact-SHA Actions, and perform the mandatory end-of-session accuracy checkpoint. Do not ask the user what to do next or claim tests, commits, builds, firmware artifacts or hardware checks without evidence. Keep work implementation-led, avoid repeating completed audits, and preserve the frozen backup branch.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`.
- Main at this checkpoint: `f0bd0dc03afc5ec1be6260402c190e08cf207341`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; it remains unchanged/read-only.
- Main is 3 commits ahead of `8615cf5e08dc5215beb2f87071affea699607e89`. The compare contains only checker/workflow files; the firmware production source tree is unchanged from the successful XY-C1 source run on 8615.
- Recent source commits:
  - `44816ce69c8d726a775745091218daeaad487a9c`: merge initial detect_link LED notification errors into PID 1 boot status; add service-start status regression.
  - `8615cf5e08dc5215beb2f87071affea699607e89`: stop firmware rollback from killing the WAN-owned PPPD process through a broad residual service-name kill; use VPN endpoint ownership.
- Test-only follow-ups:
  - `f2f9b7446dea4469bd628753d8bf48a866aade97`: correct both normalized source-order checks for LED boot status.
  - `0d0b8580fa812f41299b008a95cf338cd440d4ad`: update VPN firmware-stop checker to endpoint-specific teardown.
  - `f0bd0dc03afc5ec1be6260402c190e08cf207341`: align optional-app, detect-internet and HTTPD test contracts with the WAN-PPP-safe endpoint stop design.
- Use one main-only Git Data transaction per logical slice: all blobs → one tree → one commit with the observed parent → `update_ref(force:false, expected_sha:<parent>)`. Never force-push; do not modify the backup branch.

## Active task

Continue the VPN callback/teardown lock investigation. A likely lifecycle deadlock and cleanup-loss path is now source-confirmed, but no lock-policy change has been committed yet.

Evidence collected from the current production source:

1. `vpn_server_lifecycle_lock.h` sets the normal lifecycle lock wait to 10 seconds. VPN up/down callbacks enter through this same lock.
2. PPPD launches IPCP down scripts asynchronously (`run_program(..., wait=0)`). Its `child_wait` default is 5 seconds; when that timer expires, `childwait_end()` sends SIGTERM to outstanding script children.
3. `stop_vpn_server_locked()` holds the lifecycle lock while synchronously stopping the PPPD sessions. A down callback started by PPPD therefore waits on a lock held by the caller that is waiting for PPPD to exit. The callback's 10-second lock wait outlives PPPD's 5-second child wait, so PPPD can terminate the callback before it reaches cleanup.
4. Normal `ipdown_vpns_main()` cleanup deletes the peer's firewall permission, prunes its lease row, removes its remote-LAN route, and invokes the down hook. After stopping sessions, `stop_vpn_server_locked()` currently calls `clear_vpns_lease_file()`, which unlinks the lease inventory but does not replay those per-peer firewall/route cleanup operations. This can discard the identifiers needed to clean stale state.
5. Client-side analogue remains to be confirmed/fixed: `ipdown_vpnc_main()` removes split-default and remote-LAN routes using `IPREMOTE`; `stop_vpn_client_locked()` does not visibly perform those route deletions itself.

Important implementation constraints:

- Do not merely increase `child_wait`: that extends the wait cycle. Do not merely reduce callback lock timeout without making the stop owner responsible for skipped cleanup.
- Preserve the lifecycle lock's serialization and strict PPPD PID/start-time identity checks. Avoid a lockless callback fallback that could race a legitimate restart.
- A promising server-side direction is to parse a complete, validated lease snapshot while the stop owner holds the lifecycle lock, then ensure per-peer cleanup is complete before deleting the lease file. The current lease parser validates four-field rows but only exposes the interface name; route cleanup can use `vpns_route_to_remote_lan(peer, ifname, NULL, 0)`. Preserve O_NOFOLLOW, root ownership, link-count, mode and bounded-inventory checks; do not publish partial parsing results.
- Lock ordering is lifecycle lock → lease lock in existing callbacks. Preserve that order. Handle partial cleanup retries deliberately because firewall deletion is not necessarily idempotent.
- Add a deterministic regression that models the PPPD child-wait/lock-owner ordering and proves both prompt child completion and retained cleanup obligations. Then add source-level integration assertions and the appropriate VPN workflow coverage.
- Keep WAN PPP outside VPN endpoint stop sets; do not regress the fix in `8615cf5e...`.

## Exact-SHA validation state

- Main `f0bd0dc03afc5ec1be6260402c190e08cf207341` exact push Actions:
  - Detect-internet signal lifecycle regression #47095465788: PASS.
  - AI handoff documentation contract #47095466127: PASS.
  - HTTPD authentication/security #47095465980: PASS.
  - Workflow file-size guard #47095465915: PASS.
  - Process lifecycle/inventory #47095465806: PASS.
- VPN server lifecycle regression #47095115489 on `0d0b8580...`: PASS. The later `f0bd0dc03afc5ec1be6260402c190e08cf207341` commit changed other checker/workflow files only; VPN production code and its workflow inputs were unchanged.
- XY-C1 firmware validation #47094656064 on `8615cf5e...`: completed PASS. Its single job completed the Cross-build, Build XY-C1, Verify TRX output and upload-artifact steps successfully. The current `f0bd0dc03afc5ec1be6260402c190e08cf207341` is three commits later with only checker/workflow-file differences, so the production firmware source tree is identical to the one built. This is valid L3 evidence for the current production source tree.
- On `8615cf5e...`, older runs #47094655888 (VPN server lifecycle) and #47094656338 (detect-internet) failed due stale test expectations that were subsequently corrected. VPN checker rerun #47095115489 passed; detect-internet exact descendant #47095465788 passed. Other cancelled runs were superseded by descendant pushes.
- Do not claim a local firmware build or physical router test: none was run in this session.

## Recent completed source work

- The PID 1 initial LED refresh notification now contributes its failure to the first-error boot status while later independent startup stages continue. A C regression proves first-error preservation and continued Optware/Crond attempts.
- Firmware rollback no longer kills all processes named `pppd` as residual cleanup. It uses VPN client/server endpoint ownership while retaining the shared lifecycle lock and leaving unrelated WAN PPP sessions alone.
- All multi-file source and checker changes above were committed as complete trees, not sequential contents-API file commits.

## Verification boundary

- L1: exact CI host regressions passed on main `f0bd0dc03afc5ec1be6260402c190e08cf207341`; the RC boot service status regression is included in Process lifecycle job #47095465806.
- L2: current production source has VPN server lifecycle #47095115489 PASS and the five exact-main suites listed above PASS. The earlier WAN/route and VPN-specific regressions from the source push are also green or superseded by corrected exact-descendant runs.
- L3: VERIFIED for the current production source tree through XY-C1 #47094656064 on `8615cf5e...`, with Build, TRX verification and artifact upload all PASS; only non-production checker/workflow files changed afterwards.
- L4: physical router flash, boot and runtime behavior remain NOT VERIFIED.

## Exact first action for the next GPT

Refresh the live `main` ref, then continue the VPN down-callback teardown work from the source evidence above. First inspect the complete lease-record and firewall-cleanup semantics and implement a deterministic regression; do not repeat the repository startup audit or touch the frozen backup.
