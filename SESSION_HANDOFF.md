# Current session handoff — 2026-12-03

## Cross-session execution mandate

Continue the same main-only engineering job. Each logical slice uses all required blobs, one complete Git tree and one commit; advance main with a non-forced compare-and-swap using the exact parent SHA. Never force-push, create branches or PRs, and never modify the frozen backup. Inspect Actions by exact head SHA and continue independent work while checks are pending.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch `main`.
- Parent SHA for the current checker/CI regression repair: `d90e0fb2d3d1df73984d947b0aebe74aa9925f0c`. Fetch live main before every following write.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable and unchanged.
- Legacy PR #1 remains closed and unmerged.
- Latest fully verified firmware L3 producer is product-source SHA `b5781612fb3e19ec6b66c6adfbfe7a75b31bc7c`, XY-C1 run #47150320062 SUCCESS through Build, TRX verification and artifact upload (artifact `15749192132`, 12,920,191 bytes). Commit `d90e0fb2` changes PID 1 production source (`init.c`, policy header/test); the exact-head XY-C1 workflow #47154784815 was IN_PROGRESS at last poll. Do NOT claim L3 for d90 until its own Build, TRX and artifact steps all pass.
- No physical router test has been performed; L4 remains NOT VERIFIED.

## Active work

### Repair CI expectations after the PID 1 root-directory startup gate, and close the prior TTYD checker syntax defect

- Commit `d90e0fb2d3d1df73984d947b0aebe74aa9925f0c` adds a fatal startup prerequisite for failed `chdir("/")`: PID 1 captures errno immediately, logs failure and gates both `init_router()` and `router_ready`. Policy regression includes success, ENOENT, EACCES and missing-errno→EIO. Leave this production fix intact.
- Exact-head failures on d90:
  - Process lifecycle inventory #47154785128 and PID 1 mdev security #47154784952 failed in `scripts/check_dev_init_boot.py:457`. The compiled GNU89+ASan/UBSan `init_router_result_policy.c` passed; checker assertion `assert 'chdir("/");' not in loop` falsely matched valid assignment `chdir_result = chdir("/");`. This repair changes the assertion to reject only a standalone unchecked call.
  - HTTPD auth/security #47154784867 failed in its embedded Python check on the old router-init gate expression (line 81); the following `router_ready` expression was stale too. Both now include `directory_status == 0`.
  - USB storage #47154784860 failed parsing `scripts/check_storage_safe_remove.py:1172`: the FRP header assertion text was joined to the daemon loop as `"RCfor name ...`, with an orphaned duplicate assertion after the loop. This repair restores the loop boundary, removes the orphan and adds TTYD start/stop readiness/status checks.
- TTYD remains a script-owned transaction: C validates `ttyd_enable`, calls `stop_ttyd()` if disabled, or delegates enabled restart to `ttyd.sh restart`; the shell holds one lifecycle lock across stop/start, gates start on successful stop, preserves action status and rolls back a launch that fails readiness verification. This repair adds `ttyd.sh` to both storage workflow path filters and asserts the dependency in the checker.

## Verification boundary

- On d90: Process integration #47154785128 FAIL (stale checker assertion); PID 1 mdev #47154784952 FAIL (same assertion); HTTPD auth/security #47154784867 FAIL (stale embedded PID1 gate expectation); USB storage #47154784860 FAIL (checker syntax). AI handoff docs #47154785397 PASS; PID1 emergency shutdown #47154784873 PASS; PID1 notification queue #47154784902 PASS; Process lifecycle inventory base workflow #47154785011 PASS; DNSMasq #47154784983 PASS; DNS forwarder #47154785001 PASS; firewall #47154784816 PASS; watchdog #47154785178 PASS; 802.1x #47154785036 PASS; MiniUPnP UDP #47154784985 PASS; select #47154785049 PASS; NFQUEUE #47154784872 PASS; AP/router mode #47154784934 PASS; RC timezone environment #47154784987 PASS.
- d90 exact-head AliyunDrive WebDAV #47154785115 and NVRAM audit #47154784865 were IN_PROGRESS at last poll. XY-C1 #47154784815 was IN_PROGRESS; L3 remains unverified for d90 until Build, TRX and artifact succeed.
- Prior product-source SHA b578 L3 remains valid only for that tree. No physical L4 evidence.

## Exact first action for the next GPT

Fetch live main and check the exact-head Actions caused by this repair. Confirm storage passes the corrected Python checker (including TTYD lock/rollback/status and workflow dependency), Process and mdev pass `check_dev_init_boot.py`, and HTTPD accepts the new PID1 gates. Read logs and fix the next causal failure; continue independent work while runs are pending. Recheck the still-pending d90 AliyunDrive, NVRAM audit and XY-C1 runs by exact SHA. After CI repairs, continue P1 review of PID 1 `putenv()` results with actual libc semantics and boot environment requirements; do not gate router startup on optional environment failures without evidence. Keep L3 tied to its exact product SHA and L4 NOT VERIFIED.
