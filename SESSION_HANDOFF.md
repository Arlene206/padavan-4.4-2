# Cross-session execution mandate

## Current repository state

- Live development branch: `main` = `8f192f7385f20d01d16d50ddddd471fb3cbd91c0`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged and read-only.
- Latest production-source fix: `96a94d0daaa49b73c9a97dad193703c0ed49fdba` — `fix(rc): bind EAPOL modem gate to credential snapshot`. The current head `8f192f7385f20d01d16d50ddddd471fb3cbd91c0` is a workflow/checker-only follow-up; it does not change firmware product inputs.
- `trunk/user/scripts/files/sbin/dev_init.sh` remains tracked executable mode `100755`.
- The roadmap's active P1 queue remains the source of truth; do not edit the oversized root roadmap in routine handoffs.
- No local checkout, target cross-toolchain, or physical router was available. Do not claim local compilation, hardware verification, or firmware L3 unless the same production SHA has Build, TRX verification and artifact upload all PASS.

## Active task

- Fixed a real firmware-update abort rollback race. `start_auth_eapol_if_configured()` previously sampled `wan0_modem_dev` separately, then `start_auth_eapol_restore()` took a later EAPOL credential/config snapshot. A modem/interface transition between those transactions could combine the old “wired” identity with the new USB-modem interface and credentials, incorrectly launching EAPOL on the modem.
- The EAPOL snapshot now captures `wan%d_modem_dev` in the same NVRAM transaction as route mode, protocol, interface, auth mode and credentials (six fields without USB support; seven with USB support). It parses the modem device number using the shared legacy-compatible parser and rejects nonzero modem ownership before any launch. The rollback callback no longer performs a separate modem read.
- Added regression coverage for the interleaving (old standalone sample says 0; coherent later snapshot says modem device 17 and interface `wwan0`) and integer overflow. The EAPOL workflow compiles/runs the policy test both with and without `USE_USB_SUPPORT` under GNU89, `-Werror`, ASan and UBSan.
- Source/test/checker/workflow change is commit `96a94d0daaa49b73c9a97dad193703c0ed49fdba`. A follow-up corrected the LAN-auth workflow's stale static assertion: commit `8f192f7385f20d01d16d50ddddd471fb3cbd91c0`.
- A separate review of Samba selective stop confirmed `stop_samba_locked()` checks `wins_enable` before selective stop and deliberately leaves `nmbd` running when WINS is enabled; no additional defect was confirmed in that slice. Do not repeat it without new evidence.

## Verification boundary

Exact production-source SHA `96a94d0daaa49b73c9a97dad193703c0ed49fdba`:
- PASS: EAPoL configuration confidentiality and credential escaping #53148332075. The job compiled and ran the EAPOL snapshot regression in both default and `USE_USB_SUPPORT` configurations with ASan/UBSan; source-contract output included “EAPoL coherent WAN identity/credential snapshot contract: PASS”.
- PASS: WAN interface teardown #53148331896.
- PASS: Process lifecycle inventory #53148331999.
- FAIL (checker-only, repaired on a later SHA): LAN authentication NVRAM credential snapshot #53148331992 expected the old hard-coded six-field snapshot call. The new conditional six/seven-field code is correct; checker updated in `8f192f7`.
- PENDING at last poll: XY-C1 Firmware Validation #53148331993 and Wireless DBDC production cross-build #53148332083. Both are attached to exact production SHA `96a94d0...`; do not transfer their state to another SHA. No L3 claim until XY-C1 Build, TRX verification and artifact upload all PASS on that exact SHA.
- Exact current HEAD `8f192f7385f20d01d16d50ddddd471fb3cbd91c0`: PASS — LAN authentication NVRAM credential snapshot #53148743351; AI handoff documentation contract #53148743472; Workflow File Size Guard #53148743474; HTTPD Authentication/Security #53148743500. These runs have exact `head_sha=8f192f7...`.
- No local compile/test, target build, artifact checksum or physical-router L4 result is claimed.

## Exact first action for the next GPT

1. Refresh live `main` and the frozen backup. Poll XY-C1 #53148331993 and Wireless DBDC #53148332083, both for production SHA `96a94d0...`. If either fails, inspect its full failed-job log; if pending, continue independent work.
2. Continue a distinct P1 slice from `REFACTOR_ROADMAP.md`: trace a concrete remaining RC/PID1 startup-result or network-state caller path and reproduce a specific status/rollback defect before changing source. Do not repeat the completed init/signal/monitor-lock/EAPOL or Samba WINS audits without new evidence.
3. For a confirmed issue, change production code, add focused regression coverage and source/build contract, run the available host tests in Actions, then publish one complete Git tree and one atomic main commit. Check Actions attached to that exact SHA.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, frozen backup, exact-head Actions, source baseline, verification boundary and precise next task before ending.

## Continuous execution rules

- Develop only on `main`. Each logical slice uses one atomic main commit: create all blobs, create one complete tree, create one commit, then update main with the expected parent SHA and a non-forced compare-and-swap. No per-file intermediate commits, force-pushes, feature branches or PRs.
- For Git Data API tree writes, explicitly include every unchanged sibling entry in each changed directory. Do not rely on `base_tree_sha` to merge omitted entries. Rebuild nested trees bottom-up where necessary and compare the resulting commit's changed-file list before accepting it.
- PENDING is not a blocker for independent work. On FAIL, inspect the complete job log before changing code or a checker. Never transfer a result between different SHAs.
- Before context exhaustion, finish a safe source/test slice, publish it atomically, inspect exact-SHA Actions and leave an accurate handoff. Do not start work that cannot be safely completed with the remaining context.
- Do not ask the user what to do next or request repeated authorization. Do not create a no-op commit. Do not claim tests, commits, builds, firmware artifacts or hardware checks that were not actually performed.
- Recover old handoff history from Git history; preserve existing archives/indexes byte-for-byte and do not create routine snapshots.
