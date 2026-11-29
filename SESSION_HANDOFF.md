# Current continuation checkpoint — 2026-11-29

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; authorized development branch: `main`.
- Parent main SHA for this source/test milestone: `5490dea8e99b6f188dbbb7ed72520a64a4beb3c9`; the PID-publication fail-closed correction is THIS COMMIT.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Preserve permanently; do not modify.
- One-time bootstrap/protocol recovery is complete. Continue directly from the current engineering baseline; do not repeat completed audits.

# Cross-session execution mandate

Continue the same implementation stream across conversations. One logical slice, one atomic main commit. Prefer source fixes with focused regression tests over planning or re-summarization. Validate every landed commit against exact-SHA push Actions. PASS continues; FAIL is diagnosed and fixed; PENDING permits independent work. Use a complete Git tree and one commit, then update main with `force:false` and `expected_sha`; never force-push or create development branches/PRs. Before context exhaustion, finish a safe slice and leave an exact first action.

## Active task

### Networkmap required PID-file publication must fail closed

- The current main parent `5490dea8e99b6f188dbbb7ed72520a64a4beb3c9` had a concrete lifecycle defect in `trunk/user/networkmap/src/networkmap.c:main()`: `networkmap_pid_file_publish("/var/run/networkmap.pid", ...)` failure was logged but startup continued into `nmap_init()` and the scan loop. This left an unmanaged daemon whose service stop/restart helpers could not rely on its owned PID-file identity.
- This source/test milestone makes PID publication mandatory: retain the original errno (fall back to EIO if a lower layer reports failure without errno), report the error, close socket/client resources and return nonzero before scan initialization. The RC start path already waits for the detached child to remain visible; failed publication now terminates that child so its readiness postcondition can reject startup truthfully.
- `networkmap_pid_file_policy.h` adds the tested publication-error normalization helper. `networkmap_pid_file_policy.c` covers preserved errno, errno-less failure, negative fallback values, a failed republish retaining the old identity and a first failed publish leaving a fresh identity invalid. `scripts/check_networkmap_signals.py` pins error capture → cleanup → nonzero return and verifies this happens before `nmap_init()`.
- Existing `.github/workflows/networkmap-signal-stability.yml` already compiles the GNU89 PID policy regression with `-Wall -Wextra -Werror` and ASan/UBSan, and runs the source-contract checker. XY-C1 workflow already includes `trunk/user/networkmap/**`; no workflow path edits are needed.
- Local source-contract boundary checks passed while preparing this tree. Full C regression and Actions validation are pending for THIS COMMIT; no target firmware or hardware result is claimed.

### Previous completed SmartDNS validation slice

- Product source baseline `f5a1a24c91ce636e93a547880c2c13abe054d375` uses a discrete optional `-S` coredump token and shared daemon launcher; four argv variants passed.
- The successive checker fixes were `b6a16fc66dd4c10ffc9ff1d7afc7e767500bbd9e`, `80249bd189bcc1889575eaa54f4a2f03bb79b73b`, and `8714bceb9dcb90f15a12abfcf801220ff7e2fd34`.
- DNSMasq lifecycle #46313145368 PASS and MiniUPnP #46313145383 PASS on 8714. The handoff governance failure on that SHA was corrected by `5490dea8e99b6f188dbbb7ed72520a64a4beb3c9`; AI handoff #46313353323 and MiniUPnP #46313353333 PASS on 5490.

### Firmware verification boundary inherited from the product source

- XY-C1 validation #46312438205 is pinned to product-source SHA `f5a1a24c91ce636e93a547880c2c13abe054d375`. Last inspection showed Build XY-C1 IN_PROGRESS, TRX verification and artifact upload PENDING. Re-check rather than infer results from later checker/doc commits.
- Do not claim L3 until Build, TRX and artifact upload all PASS for the same product source SHA. Hardware/L4 remains NOT VERIFIED.

## Verification boundary

- Networkmap PID startup fail-closed source contract: PASS in static preparation against the fetched source; source/test/workflow Actions are pending.
- GNU89/ASan/UBSan PID policy regression: pending exact-head networkmap-signal Actions.
- XY-C1 Build/TRX/artifact for the new networkmap source SHA: pending exact-head firmware workflow.
- SmartDNS DNSMasq #46313145368, MiniUPnP #46313145383 on SHA 8714, and AI handoff #46313353323, MiniUPnP #46313353333 on SHA 5490: PASS.
- XY-C1 product run #46312438205 is still bound to f5a1; its final L3 status has not been established.

## Exact first action for the next GPT

1. Inspect networkmap-signal, AI handoff documentation and XY-C1 Actions for the exact SHA of THIS COMMIT. Diagnose the first failure from its job log; continue other independent work while any job is pending.
2. Re-check XY-C1 run #46312438205 for product SHA `f5a1a24c91ce636e93a547880c2c13abe054d375` and inspect Build, TRX and artifact outcomes individually.
3. Continue the next high-priority cross-module stability/security item from `REFACTOR_ROADMAP.md`; do not redo completed iNIC, timezone, U2EC FIFO, p910nd or TRGMII work.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Every session MUST compare live Git state with this checkpoint before ending, verifying the meaningful source/test/build baseline, active task, relevant exact-head Actions, validation boundary, unresolved blockers and exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. Update this file only when those facts materially change; if the handoff remains accurate, explicitly conclude the check with no file change and do not create a no-op commit. This is a required accuracy check, not a requirement to edit the file or create a documentation commit every session. The product-source baseline may predate live main when intervening commits only change tests or documentation.

