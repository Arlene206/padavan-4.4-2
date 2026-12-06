## 2026-12-06 UTC — Preserve reused OpenVPN private keys on chmod failure

- `make_cert()` removed `$1` whenever `chmod 600` failed, even when that path was a pre-existing CA, server or client key reused by the current invocation. The cleanup is appropriate for a newly generated partial key, but destructive for persistent key material.
- Track whether the key was created in this invocation. On mode-protection failure remove only the newly generated key; retain an existing key and fail the action without proceeding to CSR/certificate generation.
- Add a fake-chmod regression using a pre-existing CA key: injected chmod failure must leave its contents and original mode unchanged and must not create the CA certificate. Existing tests continue to require failed newly generated keys to be removed.
- Exact OpenVPN certificate Actions and XY-C1 firmware validation are required.

---
## 2026-12-06 UTC — Validate OpenVPN certificate lifetime in direct shell entry point

- `vpn_openvpn.c::ovpn_server_expcli_main()` already validates profile-export lifetimes with `openvpn_cert_days_valid_parse()` (1–36500 days), but direct invocations of `openvpn-cert.sh` accepted arbitrary `-d` text and passed it to OpenSSL's `-days` arguments.
- Validate a canonical positive decimal lifetime before creating the certificate-store lock or invoking any certificate action. Check digit count before numeric comparison to avoid shell integer overflow.
- Extend the fake-OpenSSL certificate workflow with invalid zero, negative, malformed, over-range, oversized and non-canonical leading-zero cases; assert no storage tree is created. Exercise exact accepted boundaries 1 and 36500 and assert both CSR and signing commands receive the unchanged value.
- This is a production shell validation fix plus host regression. Exact OpenVPN certificate workflow and XY-C1 firmware build are required.

---
## 2026-12-06 UTC — Correct the MTD fill regression case label

- Review of the new cleanup-retry regression found that `test_case="required directory creation failure"` was immediately overwritten by the directory-race case label, while the actual required-directory failure test had no label. Move the label to the test it describes; no test behavior or production source changes.

---
## 2026-12-06 UTC — Propagate raced MTD default-stage cleanup failures

- A no-clobber publication that loses to a regular user file intentionally preserves that file. However, `func_fill_publish_file()` ignored `func_fill_abort_file()` failure and returned success even when the unused private stage could not be removed.
- `func_fill_abort_file()` also cleared its tracked stage path before cleanup, preventing `func_fill_write_file()` from retrying after the publish helper reported the failure.
- Retain the stage reference until cleanup succeeds, propagate the first cleanup failure, and add an injected one-shot `rm` failure on the regular-file race path. The caller must retry cleanup, preserve the raced user file and stop before generating later defaults. Host and firmware BusyBox ash both run this regression.
- Production MTD shell and test/checker updates are atomic in this commit; exact Storage Actions and XY-C1 firmware validation are the verification gates.

---
## 2026-12-06 UTC — Align MTD storage checker with exact-target move helpers

- The Storage hotplug job on the corrected checker tree passed the generated-hook/Optware checks and reached `scripts/check_storage_safe_remove.py`. That checker still expected the old MTD `mv -n`/`mv -f` file publications and direct `mv` directory transactions.
- Match file publications to `mv -nT` and `mv -fT`; match load/restore backup, install and rollback calls to `func_move_directory_exact()`. Add an explicit source-contract assertion for the helper's `mv -nT` operation and source-absence postcondition.
- Re-run the exact Storage host and firmware BusyBox regressions after this checker-only update. No production shell source changed.

---
## 2026-12-06 UTC — Match MTD fill contract to exact-target publication

- The Storage hotplug run on `53dfea8252cbeb64230c5fc204266ad51d0fcebd` passed the embedded caller graph, then failed in `scripts/check_storage_safe_remove.py`: its MTD fill contract still expected `mv -n`.
- The production publisher uses `mv -nT` so a target created as a directory after preflight cannot receive the staged file as a child. The checked publisher also verifies the stage/target postconditions and cleanup.
- Change the source-contract expectation to `mv -nT`. Test/checker-only change; re-run Storage on the resulting SHA.

---
## 2026-12-06 UTC — Align HTTPD security source contract with MTD move helper

- Exact HTTPD security run on `1109ebd8a76d1c93f78cf2dccc1e2128876763f8` passed the preceding upload/auth checks and failed at the MTD restore wiring assertions.
- Production restore now routes previous-tree backup, staged-tree publication and rollback through `func_move_directory_exact()`; the workflow still expected the old direct `mv` strings.
- Assert the shared `mv -nT` helper, source-absence postcondition, and all three exact restore callsites. Test-only change; rerun the HTTPD security workflow on the new source SHA.

---

## 2026-12-06 UTC — Finish Optware checker repair and trigger coverage

- The clean Storage workflow restoration removed the invalid duplicated heredoc, and the YAML validator now passes. A redundant first `for optware_file` line remained above the new checked-publisher loop; remove it so the embedded Python block has a valid body.
- The lifecycle checker still had three stale string expectations: the helper's stage suffix is `$$`, its bounded allocator is written as `while ...; do`, and the stale-candidate fixture also uses `$$`. Match those exact source strings.
- Add the checker path to both Storage push and pull-request filters. This ensures edits to the Python checker actually invoke Storage caller-graph validation; current workflow-size/YAML checks are already green.

---
## 2026-12-06 UTC — Align Storage workflow with checked Optware hook publisher

- Exact Storage caller-graph run on `39a32299fb4d5369229e5c0b3c5479533ac115df` failed only in the inline source contract: it required each generated-hook callsite to invoke the path validator directly.
- The production callers correctly use `optware_lifecycle_create_default_file`; the shared helper performs component-by-component parent and target validation before creating and atomically publishing a default.
- Update the contract to require the checked publisher for all four hook callsites and separately require the helper's target-path validation. No production behavior changed; re-run exact Storage and Process workflows.

---

## 2026-12-06 UTC — Repair Optware source-contract checker fragments

- Exact Process/Storage startup runs passed the runtime Optware shell cases through host-link rollback, but the Python source checker still contained two orphaned generated-hook expression tails (four malformed lines) from an earlier edit.
- Remove those orphaned fragments and explicitly require PID-scoped bounded staging plus the stale-candidate recovery regression. Existing complete generated-hook publisher checks remain intact.
- Re-run exact Process and Storage Actions. No firmware behavior changed.

---
## 2026-12-06 UTC — Seed a live source tree for the restore destination-race test

- The new restore race case follows the existing intentional double-rename failure, which leaves `/etc/storage` absent and the rollback snapshot retained. Recreate a minimal previous tree before injecting the raced destination so the test exercises the real backup → install → rollback sequence and verifies the previous tree remains available.
- This is regression-fixture setup only; production code is unchanged.

---
## 2026-12-06 UTC — Make MTD storage-directory transactions race-safe

- MTD load and restore moved private directory trees with plain `mv`. If `/etc/storage` or a rollback pathname appeared as a directory after the preceding existence check, `mv` could treat it as a container and relocate the staged tree underneath it, while returning success.
- Add one checked directory publisher using BusyBox-supported `mv -nT`; after the move, require the private source path to be absent. `-T` prevents container semantics, `-n` preserves a destination raced into existence (including an empty directory), and the source postcondition detects the no-op success reported by no-clobber mode.
- Route load backup, install and rollback moves plus restore backup, install and rollback moves through the helper. The existing rollback flow now retains the previous tree if an external destination reappears.
- Add dispatch-time destination-directory race injections to both load and restore transaction regressions; verify marker preservation, no misplaced new content, rollback snapshot retention and recovery. Existing move-failure counters remain in sequence.
- Exact MTD, Storage host/BusyBox ash, Process and XY-C1 Actions are required after this change. No physical-router validation is claimed.

---
## 2026-12-06 UTC — Match stale Optware hook regression to the full generated script

- After fixing stale staging candidate selection, the exact Process/Storage startup checks advanced past the expected-collision mkdir and then exited during the stale-candidate test. The generated hook writes both `#!/bin/sh` and the `echo` command, but the test compared the complete file to only the echo payload.
- Compare the complete two-line script with `printf '%s\n'` so the regression checks actual generated bytes rather than an impossible one-line expectation.
- Re-run exact Process and Storage workflows; firmware build on the same source SHA remains the acceptance gate for target BusyBox compatibility.

---
## 2026-12-06 UTC — Prevent MTD default-file publication into raced directories

- `func_fill_publish_file()` used `mv -n` after checking the final path. A directory created after that check can be treated as a container by `mv`, moving the staged file under `target/file` before later validation notices the path changed.
- Use BusyBox-supported `mv -nT` to preserve no-clobber semantics while forcing a single exact destination. Use `mv -fT` for both single-file storage-hash checkpoint publications for the same directory-race guarantee.
- Extend the MTD fill host/BusyBox ash test with an `mv` wrapper that creates a destination directory at dispatch; assert that the directory and marker survive, no child `file` is written, and the private stage is cleaned.
- Exact Storage workflow must pass after this source/test change. No hardware validation is claimed.

---
## 2026-12-06 UTC — Skip stale Optware hook staging candidates before mkdir

- Exact Storage run `#47604533898` and Process lifecycle run `#47604422983` reached the generated-hook stale-stage regression but failed on the pre-created `.optware-default.$$.0` candidate. The allocator attempted `mkdir` on a known existing directory; the helper then exited before reaching the next candidate under the ash/bash test environments.
- Check candidate existence before `mkdir`: skip only an existing real directory, reject symlinks and non-directory leaves, and retain exclusive `mkdir` for the race between the check and creation. Suppress only the expected mkdir diagnostic; unrelated mkdir errors still fail closed.
- The stale-collision test now directly exercises the no-clobber candidate selection. Re-run exact Process, Storage (including BusyBox ash), and firmware build after this correction.

---
## 2026-12-06 UTC — Reject mkimage product IDs that cannot fit the firmware header

- Producer/consumer review found that HTTPD rejects product IDs longer than the 23-byte U-Boot tail field, but `mkimage` still used `strncpy(..., MAX_STRING)` and silently truncated an overlong `-n` value. This can make a generated image's embedded identity differ from the selected board ID. An omitted or empty `-n` also generated a blank identity.
- Validate non-empty `-n` and the `MAX_STRING` byte limit immediately after argument parsing and before opening the destination with `O_TRUNC`. Listing an existing image with `-l` remains unaffected.
- Add a command-level host regression that compiles the real mkimage source, checks exact 23-byte field output and short-ID zero padding, then verifies overlong, empty and omitted IDs fail without truncating an existing output. A focused Actions workflow runs the test; XY-C1 firmware validation also triggers on `trunk/tools/mkimage/src/**` for the same-SHA build/TRX/artifact gate.
- Exact-head CI is pending after publication. No local firmware image or physical router L4 test is claimed.

---
## 2026-12-06 UTC — Make reset_ss publication directory-race safe

- `reset_ss.sh` preflighted the final target, but published with plain `mv -f`. A directory created after the check could turn that move into a successful container move and place the staged file inside `start_script.sh/`.
- Publish with `mv -fT` so the final component is always treated as the exact destination. Also correct the private stage name from the literal-dollar `.stage.$.<attempt>` to a PID-scoped `.stage.$$.$attempt` namespace, reducing cross-invocation collisions and stale-stage exhaustion.
- Add a PATH-injected `mv` race regression that creates the destination directory immediately before the real move, then requires publication failure, marker preservation, no misplaced `file`, and stage cleanup. The existing Storage workflow runs this test on host and firmware BusyBox ash.
- Exact Storage workflow and XY-C1 build on the new production SHA are required. No router hardware validation is claimed.

---
## 2026-12-06 UTC — Make Optware default-hook staging recover from stale candidates

- Exact Storage and Process workflows on `75d3d3cd625776e99b790496341a13a8cfd05a9d` failed in the new startup regression before BusyBox ash validation. The fixture compared heredoc output against double-escaped `printf` strings, and the source checker contained an incomplete generated-hook assertion block.
- Correct the fixture with byte-accurate `printf '%s\\n'` expectations and require each generated hook variable to use the checked publisher.
- The helper used a literal `.optware-default.$` staging directory, not a PID expansion. Power loss after stage creation could leave that fixed path behind and block future startup. Use private PID-plus-attempt sibling directories, skip only stale real directories, and fail closed on symlinks/non-directory leaves or unrelated mkdir errors. Add a regression proving a stale candidate is preserved and a later attempt succeeds.
- Exact Storage and Process regressions, including BusyBox ash, must pass on the corrected SHA before treating the generated-hook change as verified. No hardware boot result is claimed.

---
## 2026-12-06 UTC — Publish Optware default hooks atomically

- The Optware mount path wrote four generated shell hooks directly to their final names and ignored every `cat`/`chmod` result. A short write or failed permission update could leave a truncated/non-executable file that later boots would mistake for an installed hook. The `S10iptables` setup also used `ln -sf`, replacing any existing regular user hook.
- Add shared lifecycle helpers that stage each default in a private sibling directory, check write and mode-setting status, and publish the complete inode with BusyBox `ln -T` without replacing an existing file. Existing regular defaults and custom S10 hooks remain user-owned. Create a missing S10 symlink with `ln -sT`, preserving existing custom symlinks and rejecting directory/symlink-parent destinations.
- Add ash regressions for write/chmod/link failures, cleanup, executable mode, custom-file preservation, custom-symlink preservation, and hostile directory paths. The Process lifecycle workflow now watches `opt-mount.sh` as well as the helper/test/checker. Exact Process and storage workflows on the resulting SHA are required; no hardware boot validation is claimed.

---

## 2026-12-06 UTC — Correct OpenVPN race-injector parameter expansion

- The first OpenVPN output-race commit used a raw JavaScript template for its shell mock. That preserved an escape before ${MOCK_MV_RACE_TARGET:-}, making the shell test the literal text rather than whether the variable is set. The destination comparison still gated the actual injection, but the guard was unnecessarily always true.
- Remove that backslash so the injector's guard performs the intended POSIX parameter expansion. The target comparison remains the one-shot selector; no production source behavior changes.
- The OpenVPN source now uses `mv -fT` at all three staged publication points. Its exact test workflow and the XY-C1 firmware build are running on the parent production commit; the follow-up test-only commit must rerun the OpenVPN workflow.

---

## 2026-12-06 UTC — Make OpenVPN staged publications reject raced directories

- Source review found three remaining check-then-rename publication sites in `openvpn-cert.sh`: the OpenSSL extension file, signed client/server certificates, and DH parameters. Each validated the destination, but plain `mv -f` could treat a directory created between validation and dispatch as a destination container, return success, and place the staged file under an unintended child name.
- Switch all three same-filesystem staged publications to `mv -fT`, which requires one explicit destination and makes a raced directory fail rather than redirect the write.
- Extend the OpenVPN host regression with a PATH-injected `mv` wrapper that creates a destination directory precisely at dispatch. Cover extension-file, certificate, and DH output; each test requires failure, retained CSR/last-good certificate where applicable, no staged-file leak, and no misplaced child file. Existing router BusyBox 1.24.2 already has the matching `-T` applet support and the storage suite exercises that applet.
- Exact OpenVPN private-key workflow and XY-C1 build on the resulting source SHA are required. This is source-level host regression coverage; no router hardware validation is claimed.

---

## 2026-12-06 UTC — Restore complete storage workflow and preserve quoted variables

- The first attempt to update the Optware generated-file assertion used JavaScript's string-replacement form with a replacement containing $'. ECMAScript interprets $' as the suffix after the matched text, truncating the assertion and duplicating the rest of the workflow; exact Storage run #47603260446 therefore failed before creating a job.
- Restore the complete workflow from clean ancestor 2c81ef4... (the intervening e0e9f0f commit changed only the Optware checker and handoff log), then apply the quoted shell-variable expectation using a replacement callback so "$system_init_d", "$iptables_script", "$wps_script", and "$lph_script" remain literal text.
- The restored file retains the corrected post-unmount home-link ordering contract and the chr(10) function-boundary delimiter. YAML validation and the full Storage workflow must pass on the resulting exact SHA.

---

## 2026-12-06 UTC — Correct PID-scoped Optware checker expectations

- Concurrent checker-only commit `2c81ef4766b32c7cc591bcd79444d672e1c30559` added coverage for the temporary home-link staging suffix but accidentally required the single-dollar literal `.optware-restore.$`. Production and regression fixture both correctly contain `.optware-restore.$$`, so Process run `#47603135619` would fail the source-contract check.
- Correct both Python expected strings to require the exact two-dollar shell PID expansion. No production or test behavior changes; this is a static-contract correction.
- Re-run Process lifecycle and storage workflow checks on the resulting SHA; keep previous canceled/in-progress run statuses attached to their exact heads.

---

## 2026-12-06 UTC — Match Optware generated-file validation to variable arguments

- Exact Storage workflow run `#47603019439` passed the first 54 checks and then passed the post-unmount restore-helper contract; the next source-graph assertion failed at Python line 1310. It expected calls such as `optware_lifecycle_validate_opt_path /opt "iptables_script" file`, but production correctly passes the generated path variable as `"$iptables_script"` (likewise `$system_init_d`, `$wps_script`, and `$lph_script`).
- Correct the checker to require the quoted shell variable reference for each generated file, preserving the fail-closed validation requirement without forcing a literal filename argument. Production shell code is unchanged.
- The independent YAML validator remains PASS; exact-head Storage workflow must rerun and reach the final caller-graph and checked-eject gates. Process lifecycle is separately validating the PID-scoped temp-path assertion on `2c81ef4...`.

---

## 2026-12-06 UTC — Pin PID-scoped Optware restore staging in source contract

- The actual teardown helper and injected-rename-failure fixture now both use `.optware-restore.$$`, but the Python source checker only required atomic `ln -s` + `mv -fT` replacement and cleanup. A regression to the earlier literal `.optware-restore.$` would not have been caught.
- Require the exact PID-expanded staging assignment in both production helper and test fixture. This is a checker-only regression-strengthening change; no shell behavior changes.
- The Process lifecycle workflow runs this checker and its ash teardown regression. Exact-head Process and Storage runs must pass after this update.

---

## 2026-12-06 UTC — Fix literal-newline delimiter in storage teardown checker

- The latest exact storage run `#47602767969` passed the first 54 executable checks, including all BusyBox ash Optware lifecycle tests, but the corrected source-contract section still contained `opt_umount.index("\\n}", ...)`. In Python this searches for literal backslash+n instead of the function-closing newline, so it would raise the same `ValueError: substring not found` as the previous checker failure.
- Use `chr(10) + "}"` to locate the actual function terminator. Preserve the new assertions that swapoff precedes unmount, the atomic home-link restore runs only after successful unmount, and localtime removal occurs after the home-link rename.
- This is a CI contract-only correction; production source is unchanged. The prior storage run remains FAIL, and exact-head validation plus a full new storage run are required.

---

## 2026-12-06 UTC — Update storage teardown contract for post-unmount host-link restoration

- Exact-head storage workflow run `#47602767969` executed the restored full caller-graph checker and failed at Python line 1269 with `ValueError: substring not found`. The stale contract still searched for the removed `# restore home` block and required home/localtime deletion before unmount.
- Production teardown now deliberately keeps both host links unchanged until `optware_lifecycle_umount_opt` succeeds, then stages the replacement home symlink with `ln -s` + `mv -fT` and removes localtime. Replace the obsolete order assertion with checks for the actual post-unmount helper call and atomic publication sequence; production code is unchanged.
- The exact-head YAML validator passed, and all preceding storage regression steps (including firmware BusyBox/ash Optware lifecycle tests) passed. Re-run the full storage workflow after this checker correction; its later gates were skipped after the stale assertion failed.

---

## 2026-12-06 UTC — Restore the storage workflow Python heredoc boundary

- Ruby Psych validation of exact SHA `a219a075c7b1f384b30d670f251069bcdf78f690` found invalid YAML at line 2658. A premature `PY` terminator and duplicated step header split roughly 550 lines of Python source-contract assertions out of the inline checker; the next `run:` command was consequently corrupted and GitHub created a failed zero-job storage workflow.
- Keep the Optware path, asynchronous RWFS startup/shutdown, spindown, and NFS caller assertions inside the original Python heredoc, remove the premature terminator and malformed duplicate step, and retain the single final `PY` plus the separate `check_storage_safe_remove.py` step.
- The independent YAML validator is now in place; exact-head validator and storage regression Actions must pass before treating this workflow as repaired. No firmware or hardware result is inferred from YAML parsing.

---

## 2026-12-06 UTC — Diagnose storage workflow runs that fail before job creation

- Storage workflow runs on several successive main SHAs (including `d363f13be4d66ddbd72fe3e6d001b102473a2dbb`) are reported as immediate failures with zero jobs and no job logs, while peer workflows on those SHAs execute normally. The storage workflow is below GitHub's documented 500 KB workflow-file trigger limit, so size alone does not explain the result.
- Add a small independent workflow that parses `.github/workflows/storage-hotplug-stability.yml` with Ruby Psych and asserts the root job map contains a valid `storage-hotplug` job with `runs-on` and a steps sequence. It triggers when either workflow file changes and can therefore diagnose YAML structure even when the large target workflow fails before creating jobs.
- The source test has not yet identified why GitHub creates the zero-job failure; keep that status unresolved until the new validator and a fresh storage workflow run provide evidence.

---

## 2026-12-06 UTC — Preserve both dollar signs in the staged-link PID suffix

- The previous follow-up commit attempted to change the literal temporary suffix to `.$$`, but the Git data writer's JavaScript replacement string treated `$$` as an escape and emitted only one dollar sign. The actual committed blob was re-read and this correction uses a replacement callback so the shell receives two literal dollar signs and expands `$$` to its PID.
- Verify the exact source and test blobs contain `optware-restore.$$` before publishing. No additional behavior change beyond making the staging pathname process-unique.

---

## 2026-12-06 UTC — Make staged Optware home-link name process-unique

- Review of the atomic host-link restore follow-up found that the new sibling symlink used the literal suffix `.optware-restore.$`; a bare dollar sign does not expand to a shell PID, so all teardown processes would contend for one predictable temporary pathname. This was fail-safe on collision but could prevent recovery and did not meet the unique-stage design.
- Use the current shell PID suffix `.optware-restore.$$` in the production helper and its injected-rename-failure regression. The same-process test computes the identical staging name; the existing atomic `mv -fT` behavior is unchanged.
- Exact Process lifecycle and XY-C1 Actions on the updated source SHA are required.

---

## 2026-12-06 UTC — Make Optware home-link restoration atomic

- The teardown helper removed `/home/admin` before creating its replacement symlink. If the subsequent `ln -sf` failed, the helper returned failure but left the host path absent even though the original Optware link could still be useful for recovery.
- Stage the replacement symlink beside the destination and publish it with BusyBox `mv -fT`, whose explicit-target mode was added in commit `11fcae039e8fb05580631ad5f327bf4ecbcda2ac`. A failed rename removes only the temporary link and retains the original host link; localtime is untouched.
- Extend the teardown regression with an injected rename failure and assert both original links survive and the temporary symlink is cleaned up. The source checker now requires this atomic replacement contract.
- Exact Process lifecycle and XY-C1 firmware Actions on the resulting SHA are required; no hardware validation is claimed.

---

## 2026-12-06 UTC — Correct newline delimiter in teardown source checker

- Exact Process lifecycle run `#47602083541` passed the complete shell teardown and startup regression sequence, including the new host-link ordering test, then the source checker raised `ValueError` because the previous patch searched for the two literal characters backslash+n rather than a newline before the function-closing brace.
- Replace the escaped delimiter with `chr(10) + "}"` so the checker locates the actual shell function terminator without Python escape ambiguity. No production source or host regression behavior changes.
- Re-run the exact Process lifecycle workflow on the corrected commit; `#47602083541` remains FAIL due solely to the checker delimiter defect.

---

## 2026-12-06 UTC — Anchor teardown ordering check to the actual unmount call

- The exact Process-lifecycle run `#47601914390` successfully executed the new teardown regression: both successful host-link restoration and the deliberately failed home-path case passed, and the startup rollback regression also passed. The job then failed in the Python static checker because its pre-existing `stop_caller.index("optware_lifecycle_umount_opt")` search now matched the new explanatory comment before the final package-client check, rather than the actual unmount call.
- Anchor the ordering assertion to the exact executable line `if ! optware_lifecycle_umount_opt; then`. Suppress stderr from the intentionally failing `rm -f` fixture so expected negative-path validation remains clean. No production source behavior changes.
- Re-run exact Process lifecycle Actions on the corrected SHA; prior run remains recorded as FAIL due to the stale source-check anchor.

---

## 2026-12-06 UTC — Initialize teardown host-link test globals

- The extracted `optware_restore_host_links()` helper logs through the same `self_name` global that `opt-umount.sh` initializes before calling it. The teardown test runs with `set -u` and sources only the helper function, so its deliberately injected home-path failure would otherwise abort on an unset variable before validating the return path.
- Initialize the caller's `self_name=opt-umount.sh` value in the isolated test fixture. Production source and teardown ordering are unchanged.
- The exact Process lifecycle regression run for the parent SHA is still executing; the corrected test will run on this commit.

---

## 2026-12-06 UTC — Restore Optware host links only after successful unmount

- Review found that `opt-umount.sh` restored `/home/admin` and removed `/etc/localtime` after swapoff but before the final package-client recheck and `umount /opt`. If a package client appeared or both unmount attempts failed, `/opt` remained mounted while the host paths had already been redirected or removed; the caller returned failure with a partially torn-down system.
- Move host-link restoration after confirmed `optware_lifecycle_umount_opt` success. Check each removal/link operation and return a visible failure if restoration cannot complete. Package-client or unmount failures now leave the existing host links untouched for safe retry.
- Extend the teardown host regression with isolated link targets and a failure case proving localtime is not removed when home restoration fails. Extend the source checker to enforce unmount-before-restoration ordering and reject pre-unmount host-link mutations. Exact Process lifecycle and firmware BusyBox ash Actions are required; no hardware validation is claimed.

---

## 2026-12-06 UTC — Initialize Optware rollback test globals

- Exact process-lifecycle run `#47601442292` passed the earlier shell and source checks, then failed when the new rollback harness exercised the swapoff-failure branch: the test sourced only selected functions from `opt-mount.sh` under `set -u` without defining that script's `self_name` global. The production caller initializes it before the functions run.
- Initialize the same `self_name=opt-mount.sh` fixture value before sourcing the extracted functions. This is a test-harness-only repair; rollback behavior is unchanged.
- Re-run the process-lifecycle suite and the firmware build on the new exact commit. The storage workflow's separate jobless failure remains unresolved and must be tracked independently.

---

## 2026-12-06 UTC — Enforce Optware failed-setup rollback in CI source contract

- Extend the Optware lifecycle source checker to verify that the bind mount is marked as owned only after a successful bind, every pre-service post-bind error takes the common rollback path, and rollback verifies swapoff before attempting unmount. The checker also protects the intentional fail-closed choice to retain /opt when service-hook rollback may be incomplete.
- Require the new regression marker that covers successful rollback, swap-inventory failure, unmount failure, lock release and retry recovery. No production source changed in this contract-only follow-up.
- The exact process-lifecycle workflow exercises the shell test and this checker; storage-hotplug workflow dispatch still has a separate zero-job failure and must not be reported as passing.

---

## 2026-12-06 UTC — Correct Optware rollback fixture link recreation

- Review of the new rollback regression caught two test-only defects before treating it as validated: subsequent scenarios recreated symlinks without first removing the links left by the previous scenario, and the swapoff-failure assertion accidentally required the localtime link to be both present and absent.
- Make link recreation idempotent and assert that both host links remain in place when swap inventory/swapoff is uncertain. Production rollback code is unchanged in this correction.
- Re-run the exact-head native-shell and BusyBox ash tests before closing the rollback slice.

---

## 2026-12-06 UTC — Roll back partially initialized Optware bind mounts safely

- Review found that several setup failures after `mount -o bind "$2/opt" /opt` released the lifecycle lock and exited without undoing the new bind mount. The removable filesystem could remain pinned after an invalid child path, failed SSH-key setup, generated-file path rejection, or NVRAM startup-request failure. Home/localtime host links could also remain redirected to a setup that never completed.
- Add explicit ownership tracking for the bind mount and host links, and a common abort path. It first requires a complete swap inventory and verified `swapoff /opt/.swap`, then retries `umount /opt`; only after a confirmed unmount does it restore `/home/admin` and remove the Optware localtime link. Any uncertain swap/unmount result retains the mount and links and returns failure.
- Route every pre-service post-bind setup failure through the rollback path, including the removable-storage NVRAM request failure, and check the home/SSH permission updates. A service-hook startup failure deliberately retains /opt: the lifecycle helper may have incomplete stop rollback, so detaching executable/data paths would be unsafe.
- Extend the existing Optware startup regression to exercise successful rollback, unreadable/failed swap release, failed unmount, lock release and retry recovery. This host regression is also included in the firmware BusyBox ash workflow step; exact current-head storage and process Actions are required. No physical device validation is claimed.

---

## 2026-12-06 UTC — Close fsck log destination-directory rename race

- `automount_publish_private_log()` prechecked the final path, but BusyBox 1.24.2 `mv` could treat a directory created immediately after that check as a container and move the staged diagnostic inside it. The post-move check noticed the directory but could not undo the unintended placement.
- Add BusyBox `mv -T` / `--no-target-directory` support for a single explicit destination and use `mv -fT` for the private-log publication. The regression injects directory creation in the shell `mv` dispatch wrapper after preflight and verifies the staged file stays in its private staging directory, not in the raced directory.
- The storage workflow now reruns this exact regression with its firmware BusyBox 1.24.2 applet first on `PATH`, in addition to host coreutils. No hardware L4 validation is claimed.

---

## 2026-12-06 UTC — Repair Optware path-contract CI assertion

- The follow-up storage workflow source checker contained an unterminated Python string in the loop that verifies the four generated Optware destinations. This was introduced alongside the corrected symlink-parent fixture and prevented the workflow contract from running cleanly.
- Build the expected source fragment from each variable name and assert its matching quoted shell argument and `file` kind. The test fixture now removes the real `etc` directory before creating its parent symlink.
- Test-only/workflow-only follow-up; no production behavior changed. Verify the exact-head storage workflow and firmware validation status.

---

## 2026-12-06 UTC — Correct Optware symlink-parent regression fixture

- Exact storage-hotplug run `#47600606673` exposed a test setup error: the regression created a real `etc` directory, then used `ln -s source existing-directory`, which placed the symlink inside that directory instead of replacing the parent component. The production validator correctly accepted the still-real parent.
- Remove the fixture directory before creating the intended `etc -> external-directory` symlink. The test now exercises the actual parent-component rejection path; production code is unchanged.
- Re-run the exact storage workflow on this test-only correction. No firmware hardware validation is implied.

---

## 2026-12-06 UTC — Keep storage CI contracts aligned with hardened path publication

- The exact storage-hotplug run on `f62021c5ddbb2ec0408dfbd35d0c327f6a3a78ca` passed its first 54 executable steps, then the source-contract step failed because it still required the old remove-and-create-empty-target implementation for fsck log publication. This was a stale assertion, not a shell regression.
- Update the workflow contract to require preservation-safe staged rename, prohibit destination pre-deletion, and check the injected-move-failure and symlink-to-directory regressions. Add static checks for the new Optware path-component guard, each privileged generated-file target, and the BusyBox ash regression.
- No production source changed in this follow-up. The original failure remains recorded; the new exact-head storage workflow must pass before this checkpoint is closed.

---

## 2026-12-06 UTC — Reject symlinked paths inside removable Optware trees

- Security review found that the bind-mounted `/opt` root was checked for symlinks, but its child paths were trusted. A removable filesystem could provide a dangling symlink such as `/opt/etc/profile -> /etc/rc.local`; the existing `[ ! -f ]` test treated it as missing and privileged `cat >` followed it into the router rootfs. Symlinked parent directories also redirected `mkdir -p`, `chmod`, and SSH-key copies outside the removable tree.
- Add a path-component validator for paths rooted beneath `/opt`. It rejects every symlink (including dangling leaves), non-directory ancestors, and leaves of the wrong type while allowing absent paths intended for creation. Create parent directories one at a time instead of using `mkdir -p`, and validate profile, swap, home, SSH, and generated script destinations before use.
- Extend the existing Optware startup regression to cover a symlinked parent, a dangling output symlink, an outside-root traversal, a symlinked directory leaf, and preservation of an external sentinel. Exact storage hotplug workflow uses the firmware BusyBox ash build for this test; verify it on the resulting SHA.
- This is a privileged removable-media path-boundary fix. It changes shell setup code, not kernel/driver build inputs; no hardware L4 validation is claimed.

---

## 2026-12-06 UTC — Preserve last-good filesystem-check logs on publication failure

- Review found that `automount_publish_private_log()` removed the current FAT/NTFS checker result before renaming the complete staged log. If the final `mv` failed, the cleanup path then deleted the empty replacement too, losing the last successful diagnostic snapshot.
- Replace the old target directly with the fully written sibling stage using `mv -f`, which atomically renames regular files and replaces a non-directory symlink itself. Reject directories (including symlinks to directories) so `mv` cannot reinterpret the target as a container.
- Extend the extracted-function host regression with an injected final-move failure, asserting the previous log remains byte-for-byte intact and the stage remains available for cleanup; also reject symlink-to-directory destinations without writing into their target.
- Exact storage hotplug regression and all exact-head checks triggered by this three-file source/test/dev-log change are required. No physical USB device test is claimed.

---

## 2026-12-06 UTC — Publish OpenVPN extension configuration atomically

- Source review found that `write_ext_cfs()` removed the live OpenSSL extension file before writing its replacement directly. A short write, disk-full condition or interrupted `cat` therefore destroyed the last-good file and could leave truncated signing policy behind.
- Generate the replacement inside an exclusive private sibling staging directory, require non-empty output and mode 0600, revalidate the destination, and publish with a same-filesystem rename. Every pre-publication error removes the stage and preserves the existing file.
- Extend the existing OpenVPN certificate-key workflow with a fault-injected `cat` that emits partial output and fails. The regression asserts old extension contents, previous certificate and CSR are preserved, no signer runs, and no staging directory leaks; a success case checks full contents and mode 0600.
- Exact OpenVPN certificate-key Actions on the resulting source/test SHA are required. Firmware build impact is not expected because only the user-space OpenVPN certificate shell helper and its host regression change.

---

## 2026-12-06 UTC — Record RStats WISP fail-closed slice and exact firmware CI boundaries

- Production SHA `c688a25b2895ef018468e20a2b4ca79a9ff70b81` replaces RStats' legacy Boolean WISP query with checked `get_wan_wisp_active_status()`. UNKNOWN classification now skips WAN history mutation for that sample instead of treating a transient error as active WISP; speed-counter sampling still advances.
- New `rstats_wisp_history_policy.h` and regression cover active/inactive states, EACCES, ENODEV, negative status→EIO, invalid Boolean and NULL output. Exact RStats #47597354074 PASS, including GNU89/ASan/UBSan policy and cross-process lock tests.
- Exact c688a25 host checks PASS: PID 1 #47597353995, AI handoff #47597354066, process inventory #47597354003, HTTPD #47597354191, AP/router #47597354019, workflow size #47597354098, process lifecycle umbrella #47597354190 and NVRAM audit #47597354030. XY-C1 #47597354052 is still at Build step #43; detector #42 PASS, TRX #44 and artifact #45 PENDING. No L3 claim for c688a25 yet.
- Prior WAN/IPv6 firmware baseline `0c9c04834245c1a243f012d7c0e53eeed37a5132` is L3 verified: XY-C1 #47596242904 Build/TRX/artifact PASS, artifact #15965281526, 12,947,891 bytes, SHA-256 `3acfca13d1fc31008ce7fabf3b820a2d1a989a2dc66676840950a3d03719d63a`; IPv6 checks #29–33 PASS.
- ZeroTier same-argv executable replacement regression is closed at L2: #47595788098 PASS on `dc4f7c9b35942256fb685046fce6dc75a867de30`, with the explicit post-snapshot executable-same-argv assertion PASS. Live overlay and physical-router L4 remain unverified.

---

## 2026-12-06 UTC — Match mandatory checkpoint wording exactly

- The second handoff-contract run caught a wording mismatch: the checker requires the exact sentence “The checkpoint is mandatory; a document edit is conditional.” The handoff had the same meaning but used “This checkpoint”; normalize the sentence exactly rather than weakening the check.
- The handoff still includes the mandatory `## Verification boundary`, current production SHA, exact CI boundary, and first action to poll XY-C1 run #47596242904. No production source changed.

---

## 2026-12-06 UTC — Restore mandatory end-of-session checkpoint contract

- The docs-only checkpoint `7e5855b9f15743a2a835bd4f34b3acc5361874a0` triggered AI handoff documentation check #47596750000, which correctly rejected missing mandatory checkpoint wording and the missing `## Verification boundary` section.
- The handoff is corrected with the exact required sections and governance language: inspect live repository state, capture exact-head CI transitions, keep documentation edits conditional, and use one atomic main commit with non-forced expected-SHA updates. No-op documentation commits remain prohibited.
- The same checkpoint run also exercised MiniUPnP NFQUEUE/SSDP packet framing, select descriptor bounds, UDP receive framing, and 802.1x event-loop safety; all four regressions PASS on `7e5855b...`.
- The active build boundary is unchanged: XY-C1 run #47596242904 is still in progress on production source SHA `0c9c048...`; MIPS build is underway and TRX/artifact checks are pending.

---

## 2026-12-06 UTC — Preserve UNKNOWN WAN state and recover WAN LED after transient read failures

- `989fad8452dde124751d49d9f3b3231e7a87992c` adds status-returning WAN IPv4 address and gateway queries. Address lookup failures are distinct from a confirmed missing address; checked NVRAM gateway reads distinguish missing keys from backend failures. Internet detection retries UNKNOWN before changing per-host probe state, and WAN LED updates retain the prior state on UNKNOWN.
- `fbc48580291b2996312ed47d24def1fb41e93e23` adds a checked AP-client association query around `SIOCGIWAP`, preserving socket/ioctl/close errno through WISP status. `dc4f7c9b35942256fb685046fce6dc75a867de30` carries that status into the AP-client association wait loop instead of converting a failed query into a timeout.
- `0c9c04834245c1a243f012d7c0e53eeed37a5132` fixes a real retry gap in the initial LED change: preserved UNKNOWN state could stay stale forever without a physical link transition. A shared non-WISP WAN LED refresh helper now checks modem identity first; timer polling retries WISP, modem identity, gateway and address failures until a complete known snapshot returns. The retry latch clears on known success, including known link-down.
- Targeted pure-policy regressions and source contracts were added/extended for absent-versus-UNKNOWN WAN inputs, retained LED state, AP-client MAC/error decoding, WISP error propagation and wait-loop propagation. The WAN IPv4, detect-link and AP-client Actions passed on their exact source SHAs.
- Intermediate failures were stale source-contract assumptions, not production test failures: USB modem checker assumed identity lookup stayed inline in `dl_handle_link_wan()`; WAN route and HTTPD checkers expected the old AP-client boolean caller. Follow-up test-only commits `73cf0d6aa296b1807120e10225365ff2810a8d69`, `915db104331a4ea90361f0dd6604ee0a1254589b`, `71e8c033147f59fe4fe01d71adced7687c8a6063`, and `63a03a834d87c9f623dbd7fcfc7249636d5cb957` updated these contracts to the checked call graph. USB modem identity, WAN route, HTTPD and AP-client regression checks now pass.
- On production SHA `0c9c048...`, detect-link, WAN IPv4, AP/router checked consumer, process inventory, HTTPD, USB storage and NVRAM transaction audits all PASS. The exact-head USB modem workflow initially failed its stale inline-helper assertion; the checker-only follow-up `63a03a...` passes all four triggered workflows.
- XY-C1 run #47596242904 still validates production SHA `0c9c048...`: host checks passed and the MIPS firmware build is in progress; TRX verification and artifact upload have not yet been reached. No firmware-build L3 or hardware L4 claim is made.
- Current main at this entry is `63a03a834d87c9f623dbd7fcfc7249636d5cb957`; frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.

---

## 2026-12-06 UTC — Align USB modem WAN LED contract with fail-closed identity

- Owner commit `fbc48580291b2996312ed47d24def1fb41e93e23` checks WAN IPv4 address/gateway reads and propagates AP-client SIOCGIWAP failures through `get_wan_wisp_active_status()` rather than collapsing them into disconnected.
- It also defers WAN LED updates when USB modem identity is unknown: `dl_handle_link_wan()` logs and defers; `dl_update_leds()` sets `wan_led_known = 0` and skips the WAN LED write.
- USB modem identity workflow #47595246223 on `989fad...` failed because its embedded contract still demanded legacy boolean fallback calls in the two LED functions. These calls are correctly absent; unknown identity must not be guessed as non-modem.
- Update the contract to assert a known non-modem branch, an explicit unknown-identity defer, and suppression of the WAN LED write behind `wan_led_known`. No production C source changed in this test-only correction.
- AP-client association status workflow and XY-C1 workflow for the new source changes are queued/in progress on this exact parent and must be reconciled after commit.

---

## 2026-12-06 UTC — Record successful SVLAN bounds regression and pending firmware build

- The dedicated RTL8367C SVLAN bounds workflow #47594648313 on exact docs/checker SHA `04e63f34db2584431379923bda9b8d9890a62d34` PASS. It validates both 2-word SP2C and 5-word MC2S setter loops against their header length macros and rejects the prior pointer-walk pattern.
- On exact production/source SHA `ff7962b8994087318a31f10a3705fda789561601`, Process umbrella #47594562352, NVRAM audit #47594562366, HTTPD #47594562353, MiniUPnP select #47594562347, UDP #47594562360, AI docs #47594562343 and workflow-size guard #47594562331 PASS.
- XY-C1 #47594562318 is still IN_PROGRESS at Build XY-C1. The source commit includes both the WSDD2 `basename()` declaration fix and the RTL8367C SVLAN bounded-write fix, and its XY workflow path filter now explicitly includes the SVLAN driver/header. Do not report L3 until this run finishes Build, TRX verification and artifact upload.

---
## 2026-12-06 UTC — Fix SVLAN bounds checker for vendor header encoding

- Exact regression #47594562325 on `ff7962b8994087318a31f10a3705fda789561601` failed before running any source assertions: `Path.read_text(encoding="utf-8")` raised `UnicodeDecodeError` on a non-UTF-8 vendor byte in `rtl8367c_asicdrv_svlan.h`.
- Change only the header read to Latin-1. The checker needs ASCII `#define` lines and Latin-1 maps every byte deterministically, so the numeric macro parser remains reliable without rejecting vendor comments.
- Re-run the dedicated regression on the exact follow-up SHA; XY-C1 #47594562318 remains the production compile gate for both SVLAN setter changes.

---
## 2026-12-06 UTC — Remove one-past-end reads from RTL8367C SVLAN setters

- The MIPS build log reported an array-bounds warning at `rtl8367c_asicdrv_svlan.c:779`: `rtl8367c_setAsicSvlanSP2CConf()` wrote its second 16-bit register word, incremented the pointer, then dereferenced element 2 of a 2-word array. Source inspection found the same latent one-past-end dereference in `rtl8367c_setAsicSvlanMC2SConf()` (5-word array / 5 iterations).
- Replace both pointer-walk loops with direct `array[i]` writes bounded by the matching `RTL8367C_SVLAN_*_LEN` macro. Preserve register order and propagate the first ASIC write error. The separate member-configuration setter is not changed because its fourth word is intentionally used by a trailing register write.
- Add a source-contract regression and dedicated workflow; extend XY-C1 path filters to cover the driver and header, ensuring the kernel change triggers firmware-build validation.

---
## 2026-12-06 UTC — Restore canonical handoff heading and checkpoint phrase

- AI handoff docs #47593785036 on `7ef02a708aa0485d66a4e55754c32c05bd02f123` failed because the handoff used `## Active production task` instead of the exact `## Active task` heading and omitted the required literal `Before context exhaustion`. Restore both contract elements.
- The earlier production XY-C1 #47592744220 on `54f4d9bfbb03b482f71bb96356b402d51ba07ace` subsequently completed SUCCESS through production-input detection, Build XY-C1, TRX verification and artifact upload (L3 for that snapshot only).
- On exact `7ef02a...`, WSDD2 netlink, async signal, signal wakeup, hostname, Process lifecycle, HTTPD, MiniUPnP NFQUEUE/UDP/select and 802.1x regressions PASS; NVRAM audit #47593785117 and XY-C1 #47593785026 remain IN_PROGRESS. The fd-set workflow run was not observed in the returned list.

---
## 2026-12-06 UTC — Declare POSIX basename in WSDD2 cross-build source

- The exact XY-C1 run #47592744220 on production SHA `54f4d9bfbb03b482f71bb96356b402d51ba07ace` passed host regressions and firmware-input detection, then entered the MIPS cross-build. Its log reported an implicit `basename()` declaration in `trunk/user/wsdd2/src/wsdd2.c:572`, followed by an int-to-pointer initialization warning.
- Add `<libgen.h>` after `wsdd.h`, preserving the latter's `_GNU_SOURCE` feature-test setup before system headers. Strengthen the existing WSDD2 fd-set source checker to require the header and ensure it precedes `basename(*argv)`.
- No local firmware toolchain is available. Validate the source/checker change with the exact-head WSDD2 fd-set Action and a new XY-C1 run; the existing `54f4...` build remains pending at Build XY-C1.

---

## 2026-12-06 UTC — Restore exact AI handoff heading after contract failure

- The checker-only follow-up `8ed2fa4b60570ea0e26a61bc0f15b42992443daa` corrected the Wireless standalone regression assertion from undefined `guest_test` to the already-loaded `regression` buffer. Exact Wireless #47592886474 PASS, and HTTPD #47592886435, 802.1x #47592886613, MiniUPnP select #47592886448, UDP framing #47592886495 and NFQUEUE #47592886418 also PASS.
- AI handoff docs #47592886477 then failed because the previous handoff heading was `## Active source task: ...`, but the contract requires the exact `## Active task`. Restore the canonical heading; preserve the existing section content. No product C source changes in this docs correction.
- Process umbrella #47592886564 remained in progress at the last poll. The current production XY-C1 candidate remains #47592744220 on `54f4d9bfbb03b482f71bb96356b402d51ba07ace`, still in progress then.

---

## 2026-12-06 UTC — Fix wireless guest restart regression checker variable

- Exact Wireless #47592744213 on production SHA `54f4d9bfbb03b482f71bb96356b402d51ba07ace` compiled and passed the GNU89/ASan/UBSan policy tests plus the prior source contracts, including `Wireless guest LAN isolation status aggregation: PASS`.
- It then failed because the new static assertion referenced undefined `guest_test`; the checker already loads `trunk/user/rc/src/tests/wireless_guest_isolation_policy.c` into `regression`. Correct the assertion to use that existing binding. The workflow's duplicate inline checker has its own valid `guest_test` binding.
- Test/checker and handoff only; the production change to roll back all available guest AP bands on shared isolation rebuild failure remains unchanged. Rerun Wireless on the exact resulting SHA.

---

## 2026-12-06 UTC — Assert bridge-startup isolation-failure argument propagation

- Exact Wireless #47592361176 on `364c9bb870d266c51e9dd5f8224a2591392f5969` passed after correcting two stale source-contract assertions. The production path now rolls back pre-existing guest APs if bridge-startup isolation fails.
- Add an explicit normalized-call assertion proving `init_bridge()` passes `guest_isolation_status != 0` to `wireless_guest_init_bridge_fail_closed()`; merely checking that the status expression exists later in the function was not sufficient to guard propagation.
- Test/checker and handoff only; no product C source changes. Verify exact-head Wireless and Process regression results after this commit.

---

## 2026-12-06 UTC — Repair guest-isolation rollback source contract after exact-head failure

- Exact Wireless #47591497238 on `946b363a4a35f7e2b951d37f942706eaccac2fc5` failed because the standalone checker retained the obsolete two-flag guard. The first correction then failed exact run #47591620672: the added predicate assertion did not account for the production call being split across lines. GNU89/sanitizer policy binaries and earlier source checks passed before this source-contract failure.
- Normalize whitespace in the standalone checker and duplicate inline workflow matcher before checking the isolation-failure predicate, its initialization and the combined three-trigger rollback condition. No product C source changed in either checker correction.
- Rerun Wireless on this exact checker fix and reconcile outstanding exact-head CI. XY-C1 must execute Build/TRX/artifact on a production-input-changing SHA before any L3 claim.

---

## 2026-12-06 UTC — Roll back guest AP enable attempts after unknown link probes

- In both 5 GHz and 2.4 GHz guest-control paths, an enable request could exit on an UNKNOWN main-radio or guest-VIF link probe without entering fail-closed rollback. The existing rollback gate only tracked VIFs confirmed down before startup, so a possibly active guest AP could remain outside verified isolation.
- Add an explicit unknown-state rollback policy and retain that reason through the control function's final error gate. The existing rollback then requests AP down, detaches possible bridge memberships, and verifies the down postcondition. Disabled requests and successful probes do not trigger the new rollback path.
- Add policy regression cases for disabled, successful and failed/unknown states; extend the C-source checker and the wireless workflow's duplicate inline contract. The first exact-head run exposed stale checker expectations; these are now updated. Exact-head Wireless, HTTPD, XY-C1 and workflow-size results for `e5653738213fc193eb249e8d1351e02794f37dd0` remain pending at handoff.

---

## 2026-12-06 UTC — Align firmware image product IDs across maker and HTTPD

- HTTPD compared only the first 12 product-ID bytes, while the U-Boot mkimage producer allocates a 23-byte field. This rejected valid 13-byte board IDs and accepted prefix collisions such as a header containing `XY-C1evil` for `XY-C1`.
- Ralink image generation also passed the board-folder name as `-n`, but HTTPD compares the selected board's `BOARD_PID`. For JDCLOUD-RE-CP-02, these are `JDCLOUD-RE-CP-02` and `RE-CP-02`, respectively, so the stock image could fail its own upload check.
- Make the maker extract `BOARD_PID` from the selected `board.h`; extend the parser to compare the complete zero-padded 23-byte field; reject empty configured IDs; and cover 13-byte, 23-byte, overlong, embedded-suffix and prefix-collision cases. Add HTTPD/XY-C1 triggers and source contracts. Exact-head sanitizer and firmware Build/TRX/artifact validation pending.

---

## 2026-12-05 UTC — Normalize errno-less ifconfig ioctl failures

- `ifconfig()` uses a legacy positive-errno status ABI for ioctl failures. Each of its five ioctl branches copied raw `errno` into `ret`; if a failing ioctl shim returned -1 without setting errno, `ret` remained zero and the routine fell through the cleanup label as apparent success.
- Normalize every failed ioctl to its positive errno or EIO before the shared close-preservation path. The positive errno return ABI, socket/name-error `-1` convention and all successful behavior remain unchanged.
- Add an EIO status-policy regression and source-contract coverage requiring all five ioctl failure sites to use the fallback. Exact-head Interface IRQ, Process and XY-C1 validation required.

---

## 2026-12-05 UTC — Synchronize process regression with bridge errno policy

- Exact-head Process lifecycle #47584561239 on `b6e205e` failed at its bridge source contract after the sanitizer and earlier policy steps completed. The checker still required `br_add_del_bridge()` and `br_add_del_if_internal()` to save errno verbatim and restore via the old direct assignment.
- Replaced the stale matcher with production-order checks for EIO fallback and save → close → restore on bridge creation, member-name validation, ifindex lookup, membership inventory and final bridge add/delete ioctl. This does not relax behavior or modify product code.
- Exact-head Process and Interface IRQ regressions must be rerun; XY-C1 #47584561283 was still building the same product SHA.

---

## 2026-12-05 UTC — Complete bridge member-name errno fallback

- The first `br_add_del_if_internal()` member-name copy path still copied errno verbatim, unlike the bridge-name and membership-inventory paths. If `copy_ifname()` failed without setting errno, the returned failure could again have errno zero and violate the source contract's EIO normalization.
- Normalize that remaining path to EIO before close, then restore through `netutils_errno_after_close()`. No bridge operation, ownership or idempotency behavior changes.
- Exact-head sanitizer/source-order workflow and AI handoff documentation check are required; this commit also compresses redundant recent roadmap entries because the previous roadmap exceeded the documented 128 KiB limit.

---

## 2026-12-05 UTC — Repair workflow block indentation

- The source-contract correction in c845373 updated the ifconfig and bridge-mutator errno matchers, but its continuation lines lost the workflow block's leading indentation. GitHub created a failed workflow run with zero jobs (#47584242655), rather than executing the Python contract.
- Restored consistent 10-space YAML block indentation and 14/18-space Python continuation indentation without changing the assertions or production code. Re-run the exact-head workflow and verify that a real job is created before interpreting results.

---

## 2026-12-05 UTC — Refresh errno workflow source-order assertions

- The bridge hardening commit passed compilation of the GNU89 errno policy binary, but the production source-order step exposed two older stale assertions: ifconfig and the existing bridge mutator matcher still expected raw saved errno assignments after the code had already adopted EIO fallback. The bridge membership helper count also increased from two to three when the newly normalized membership-query failure path was added.
- Updated these assertions to verify the exact EIO-normalizing save → close → restore sequence and the additional membership inventory failure branch. The failure was in the workflow's source matcher, not a runtime/policy executable.
- Exact-head Interface IRQ/errno and WAN route workflow outcomes remain required.

---

## 2026-12-05 UTC — Normalize bridge inventory and mutation errors

- Review of the shared bridge ioctl paths found three error-reporting gaps: bridge create/delete and empty-inventory queries copied errno after close without an EIO fallback; the membership snapshot path overwrote the precise interface-name error with EINVAL; and the initial membership-query failure branch could return -1 with errno still zero.
- Preserve precise copy errors (EIO only if unset), capture ioctl errno before cleanup, and restore failures via netutils_errno_after_close(). Normalize errno-less mutation/inventory errors to EIO without changing bridge ownership or idempotency rules.
- Extend the interface errno workflow source contract to cover bridge create/delete, empty inventory, bridge-name validation and the membership snapshot failure path. Exact-head host and XY-C1 validation pending.

---

## 2026-12-05 UTC — Align WAN VLAN source checker with errno normalization

- Exact-head WAN route workflow #47583793223 on `78e204785b3bec5292d548478aa70993ed29e32a` passed all 43 preceding runtime/policy steps, then failed at the production checker because it still required the old literal `errno = saved_errno` after `get_interface_flags()` had correctly switched to `netutils_errno_after_close()` and normalized missing syscall errno to EIO.
- Updated the source contract to verify both copy and `SIOCGIFFLAGS` failure ordering, EIO fallback and the shared close-preservation policy. No product source or runtime assertion was changed.
- Exact-head WAN route rerun is required. On the same parent, Interface IRQ errno #47583793306, AI handoff docs #47583793292 and workflow-size guard #47583793373 PASS; XY-C1 #47583793249 and Process inventory #47583793262 remained IN_PROGRESS at the prior poll.

---

## 2026-12-05 UTC — Normalize errno-less interface flags query failures

- `get_interface_flags()` returned `-1` after interface-name or `SIOCGIFFLAGS` failure but could leave `errno` at zero when a syscall shim or unusual failure path supplied no error number. Checked consumers use errno to distinguish optional interface absence from UNKNOWN; an empty error is not a valid absence classification.
- Normalize missing errno to `EIO` and use the shared errno-after-close helper on both error paths. Successful flag values and the legacy `-1` error return remain unchanged.
- Extend the existing interface errno workflow's production source-order contract; the compiled policy regression already asserts the errno-less `EIO` fallback. The same handoff commit restores the exact lowercase cross-session mandate required by the AI documentation check, which failed on #47583634240 because the phrase was capitalized.

---

## 2026-12-05 UTC — Preserve interface-name errno in legacy MTU lookup

- Adjacent review found the legacy `get_interface_mtu()` getter used the same lossy cleanup pattern as the IPv4 address getter: `copy_ifname()` failure was followed by `close()` and returned `INADDR_ANY` without restoring the original errno.
- Preserve the exact interface-name error across descriptor cleanup with `netutils_errno_after_close()` and retain the legacy `INADDR_ANY` failure sentinel plus the existing 1500-byte ioctl-failure fallback.
- Extend the production source-order checks in the existing GNU89/ASan/UBSan interface errno workflow. Exact-head CI and same-SHA XY-C1 Build/TRX/artifact validation remain required.

---

## 2026-12-05 UTC — Preserve interface-name errno in IPv4 address lookup

- `get_interface_addr4()` collapsed every `copy_ifname()` failure to `EINVAL` after closing its socket. Overlong names therefore lost the specific `ENAMETOOLONG` diagnostic, and descriptor cleanup was allowed to run before the primary error was saved.
- Save the original error (falling back to `EIO` only when errno is unset), close the descriptor, then restore it through the shared errno-after-close policy. The legacy `INADDR_ANY` return sentinel and successful lookup behavior are unchanged.
- Extend the GNU89/ASan/UBSan policy regression and the production source-order contract in the interface errno workflow. Exact-head host Actions and XY-C1 Build/TRX/artifact validation are required; no local checkout is available in this session.

---

## 2026-12-05 UTC — Sync SSH firewall checker with first-error precedence

- Exact SSHD run #47582524459 on `95af78c18c4a48aa1f73100272242fc0e9043892` PASS: GNU89/ASan/UBSan policy regression, cross-process lock regression and the updated start/rollback checker all passed.
- The broader Process lifecycle run #47582411343 on `33efe93ce4835ff64a126f3cbc89ab7ce91495fd` failed in `scripts/check_sshd_firewall_status.py`: it still expected the old unconditional `errno = firewall_errno` assignment after restart, despite the new primary-startup-error preservation logic. It also used the first `if (start_status != 0)` (the new pre-firewall errno capture) as the position for its stop/firewall ordering check. Update the contract to require the guarded fallback errno assignment, saved startup errno restoration and the final return check via `rindex`.
- Production SSH code unchanged in this checkpoint; exact Process lifecycle rerun required. Firmware L3 checks for Aliyun source `9588b53` and earlier source `8dd74d1` should be polled independently.
---
## 2026-12-05 UTC — Fix SSHD source-check assignment matcher

- Exact `33efe93ce4835ff64a126f3cbc89ab7ce91495fd`: compiled GNU89/ASan/UBSan SSHD policy regression PASS and cross-process lock regression PASS. The Python source contract failed because its ordering check used the first occurrence of `firewall_refresh_needed =`, which was the local variable declaration before the restart body’s postcondition, not the later assignment. Narrow the matcher to the assignment immediately followed by `sshd_firewall_refresh_required`; production C and policy tests are unchanged.
- AI handoff docs #47582411247 PASS. Exact SSHD source-check step was the sole failure in run #47582411512; inspect its rerun. Process inventory #47582411591 and XY-C1 #47582411534 were queued at last poll.
---
## 2026-12-05 UTC — Recheck selected SSH daemon after restart and preserve first errno

- Review of `restart_sshd_unlocked()` found that it accepted a merged RUNNING snapshot after `start_sshd_with_mode()` without confirming that the configured backend was still the one running. If the selected daemon exited after readiness, or the alternate backend appeared before the final sample, merged RUNNING could still produce success. Added a mode-specific final snapshot: mode 0 requires both backends ABSENT; mode 1 requires Dropbear RUNNING/OpenSSH ABSENT; mode 2 requires OpenSSH RUNNING/Dropbear ABSENT. UNKNOWN remains an error.
- The same path allowed later firewall configuration/restart to overwrite the primary startup errno. Capture the startup errno before firewall work; a successful-launch final mismatch returns ESRCH when both are absent or EBUSY when the wrong/multiple backend is present. Startup/postcondition failure status and errno take precedence over secondary firewall failures.
- Added GNU89 policy cases for all modes, wrong backend, both active and UNKNOWN; source contract pins detailed final inventory, mode-specific recheck before firewall work and primary errno restoration.
- Parent `a3671de7affbcaab97fedae35980f3b8cb7e0716`; source/test/checker/workflow path coverage confirmed. Local test execution unavailable without a checkout/toolchain; exact-head SSHD Actions and XY-C1 are required. Physical-router L4 remains NOT VERIFIED.
---
## 2026-12-05 UTC — Correct AliyunDrive late-UID fixture mode and generation count

- Exact `9588b5351d808d41b33c4413066a32102b43041e`: AliyunDrive launcher shell syntax PASS and bundled MIPSel CLI QEMU compatibility PASS; the lifecycle regression stopped at the first new procfs late-UID test. The primary UID shim's dispatch accepted only after-fourth/fifth/sixth modes, so the new `foreign-after-second` scenario returned UNKNOWN before incrementing the counter; the assertion exposed this fixture setup bug. Add the missing threshold-2 mode.
- The additional post-exe starttime read also shifts the existing reused-PID stop fixture by one stat observation: it now detects the mismatch on read 6 rather than read 5. Update the expected count; no expected signaling behavior changes.
- Extend the checker to require the newly enabled `foreign-after-second` fixture mode. The four late-race tests remain the required contract.
- The AliyunDrive lifecycle workflow #47581713567 failed only at that first fixture assertion; subsequent lifecycle/source contract steps were skipped. The Process lifecycle inventory workflow #47581713504 PASS, AI handoff #47581713533 PASS, MiniUPnP and 802.1x checks PASS on `9588b53`. XY-C1 #47581713569 remains IN_PROGRESS at last poll.
- Production change in `9588b53` remains: final-executable → final UID → final starttime recheck in both process inventory paths. This checkpoint adjusts regression fixture dispatch/counts and checker coverage only; rerun exact-head AliyunDrive and XY-C1 checks.
---
## 2026-12-05 UTC — Close AliyunDrive post-executable PID-generation/UID race

- AliyunDrive process inventory had a cross-observation gap in both procfs-only fallback and successful-pidof reconciliation: final executable inode/path was read after the last UID/starttime pair, then PID identity was published without another owner/generation check. A PID could be recycled while `stat -L /proc/PID/exe` followed the executable; a same-inode replacement could pass the last executable comparison.
- Add post-executable UID then starttime observations before either inventory path publishes a PID. UID is checked against the captured expected owner and starttime remains bound to the captured generation; vanished entries are skipped only when procfs confirms disappearance, malformed/inaccessible extant metadata remains UNKNOWN. Existing fail-closed behavior and exact-PID signaling remain unchanged.
- Extend deterministic fixtures to inject a foreign UID or reused PID generation on the observation immediately after final executable verification in both inventory paths. Preserve earlier-race, deleted-executable, multiple-instance and exact-PID signal tests.
- Parent `3d028026e150ed385f81e26781e0a13c859a9953`; this commit contains launcher, regression fixture, source contract checker, dev log and handoff. Local shell/Python execution is unavailable in this GitHub-only environment; preflight verifies source/test/checker ordering and fixture marker parity. Exact-head AliyunDrive Actions are PENDING until GitHub reports them.
- ZeroTier #47581295547 and AI handoff #47581295528 on `3d02802` PASS. XY-C1 #47580448227 on production SHA `8dd74d121c36492afe8aec37a1f618d4d4fe7f79` reports SUCCESS; confirm Build/TRX/artifact job steps separately before recording L3. Physical-device L4 remains NOT VERIFIED.
---
## 2026-12-05 UTC — Align ZeroTier source checker and handoff atomic-commit wording

- Exact `4933cc6bf093d6795eba8c4bb0bef55d42b768f2`: all three ZeroTier post-snapshot shell race cases passed, including same-argv executable-only execve after the signal-time matcher. The follow-up ZeroTier Python contract then failed because it asserted stale variable `zt_match_exe_final`, while production consistently names the verified final path `zt_match_exe_verified`. Updated only the checker to assert the actual production variable and retained its initial/middle/final starttime order checks.
- AI handoff docs #47581150700 failed because the handoff did not include the literal governance phrase `one atomic main commit`; added it to the existing main-only complete-tree/CAS execution rule. The earlier missing mandatory-checkpoint sentence is also retained.
- On exact `4933cc6`, the ZeroTier shell lifecycle and startup/shutdown regressions passed; the Python source contract failed at the stale variable assertion. AI handoff failed at the missing wording. The IPv6, Process inventory, WAN route and other listed regressions passed. XY-C1 #47581150613 was IN_PROGRESS; no L3/L4 claim.
- AliyunDrive review found a concrete final-observation race: both procfs fallback and pidof reconciliation read executable after the last starttime/UID validation, then publish without a fresh generation/owner pair. Next slice will add final post-exe starttime+UID checks and deterministic race tests in both paths.
---
## 2026-12-05 UTC — Move ZeroTier execve mutation into second matcher; satisfy handoff contract

- Exact `325fe3593d3cfbba94124ff0b0d327215698adbd`: IPv6 service-type #47580919993 PASS, Process inventory #47580919958 PASS and WAN route #47580919941 PASS. ZeroTier #47580919943 failed because the same-argv executable-only mutation occurred on NUL-to-newline translation call 2, in the first inventory, before the intended signal-time marker (the log showed the two earlier argv/executable mutation cases pass). The fixture now injects on translation call 4: second matcher, final argv snapshot, immediately before final executable recheck. No product source changed.
- AI handoff docs #47580919987 failed because `SESSION_HANDOFF.md` omitted the exact required sentence `The checkpoint is mandatory; a document edit is conditional.`; restored it and kept the checkpoint mandatory/no-op-edit conditional.
- Exact `325fe3` XY-C1 #47580920005 was IN_PROGRESS; no L3/L4 claim.
- The next source task is a confirmed AliyunDrive inventory validation gap: both procfs-only and successful-pidof paths perform final executable validation after the last generation/owner observations, then publish without repeating generation+UID checks. Add post-exe checks and race fixtures for each path; preserve UNKNOWN behavior.
---
## 2026-12-05 UTC — Correct IPv6 cleanup matcher and ZeroTier execve race fixture

- ZeroTier lifecycle #47580448425 (`8dd74d121c36492afe8aec37a1f618d4d4fe7f79`) and #47580479118 (`d11fa45513f3cc34db42f1bf3b1f0591678be003`) failed at an over-broad executable-readlink count. When argv changes, the final cmdline comparison rejects the process before the final exe readlink (3 observations); the same-argv executable-only case reaches the final exe probe (4 observations). The fixture now asserts the correct count per mode and retains mutation-marker checks. Production shell logic is unchanged.
- IPv6 service-type #47580000721 (`37bd8e809ecf98d7e6e57020065d09e4294ea646`) and #47580123851 (`096ad09a96c5d0fdcb988270b423248d09591da9`) passed their three compiled GNU89/ASan/UBSan regressions, then failed because the Python checker searched one-line cleanup signatures while production uses `int\nclear_if_*6(char *ifname)`. The checker now derives the source signature from the split declaration; checked-probe, error propagation, absence skip and argv-cleanup ordering assertions remain.
- Parent handoff checkpoint `1436be9330354127f72bb247eae0d5ea7becd60a`: AI handoff #47580653185 PASS; roadmap is 127961 bytes (below 131072). WAN route #47580479100 and Process inventory #47580479011 passed on its parent `d11fa45`. Exact ZeroTier/IPv6 reruns for these corrections are pending.
- XY-C1 #47580448227 on production SHA `8dd74d121c36492afe8aec37a1f618d4d4fe7f79` and #47580000722 on production SHA `37bd8e809ecf98d7e6e57020065d09e4294ea646` were IN_PROGRESS at last poll. No firmware L3 or hardware L4 claim.
---
## 2026-12-05 UTC — Close process-identity and IPv6 source-build gaps

- ZeroTier: moved the final `/proc/PID/exe` check after the final argv read. Added an executable-only execve race with identical argv; this closes the previously unchecked ordering window before TERM/KILL authorization.
- Shared process inventory: final stat generation check now runs after the final cmdline read; deterministic fixture reuses the PID while preserving comm/argv and expects UNKNOWN/EAGAIN. Exact d7 Process regression #47579751126 PASS.
- IPv6: removed duplicate `int` tokens from `clear_if_addr6`, `clear_if_route6`, and `clear_if_neigh6`. The service checker now guards those signatures; WAN-route checker no longer assumes one-line return-type formatting.
- XY-C1 #47580000722 on the fixed IPv6 source commit `37bd8e8`: in_progress/pending at documentation checkpoint. Firmware L3 and hardware L4 are not claimed without successful build/TRX/artifact and physical router verification.
---
## 2026-12-05 UTC — Make OpenVPN TUN/TAP presence checks fail closed

- Replaced the four lossy `is_interface_exist()` decisions in OpenVPN TAP/TUN start/stop with a checked interface-index reader. Positive ifindex means present; only ENODEV/ENXIO mean confirmed absence. Permission, I/O, interrupted, zero-index and errno-less failures propagate instead of triggering duplicate `--mktun` or false-success `--rmtun` skips.
- Added `openvpn_interface_presence_policy.h`, a GNU89 regression covering present/absent/UNKNOWN and invalid output, source-order checks for all four lifecycle functions, and an ASan/UBSan workflow step. VPN client and XY-C1 path filters now include the new policy/test.
- Initial implementation commit `b0f704f808fe0feb0d2f695bbe7c6888258b9808` exposed a formatting-sensitive checker mismatch (`probe_errno=errno` vs expected spacing); corrected in `4e12621855715df828c85366e325d12f1072bb70` and strengthened stop checks to include TAP bridge removal and both `--rmtun` paths.
- Exact 4e Actions PASS: VPN server lifecycle #47578338274 (including TUN/TAP policy regression and source checker), OpenVPN client credentials #47578338213, Process inventory #47578338214, AP/router #47578338175, HTTPD #47578338204, IPv6 service-type #47578338205 and NVRAM audit #47578338167. Exact XY-C1 #47578338244 was still at Build; TRX/artifact pending, so firmware L3 is not claimed. Hardware L4 remains unverified.
---
## 2026-12-05 UTC — Repair WAN route IPv6 interface-probe source contract

- Exact-head WAN route run #47577155708 on `b36230a5f939c639601304bbbf8d80546661f877` failed in step 63, `Verify route result propagation and cleanup ordering`. Its inline source assertion still required `is_interface_exist()` in the three IPv6 address/route/neighbor flush functions, although `net6.c` had already switched to the checked tri-state reader. The 62 preceding steps, including compiled policy regressions, passed.
- Updated the workflow contract to require checked presence probe → error/errno propagation → confirmed-absence skip → argv-based `eval()` ordering, and to reject the lossy legacy helper in all three cleanup paths. No firmware production source changed.
- Parent main: `b36230a5f939c639601304bbbf8d80546661f877`. Exact-head WAN route, documentation and firmware-detector checks are required on this commit; firmware L3 is not claimed. Process inventory #47577155750 and AI handoff docs #47577155794 passed on the parent SHA. XY-C1 #47577155782 was still in progress at the last check.
---
## 2026-12-05 UTC — Align WAN-start checker with tri-state IPv6 sysctl writer

- Exact XY-C1 #47576697069 on parent `c96e2e828c2890b7723b752b50ddd95d68596802` failed in `scripts/check_modem_wan_start_status.py` line 923, after the compiled RC LAN/WAN and NVRAM tests had passed. The checker still required the old negative-test `strcmp(all/default) != 0` and `is_interface_exist()` implementation removed by the IPv6 tri-state fix.
- Replaced the obsolete matcher with the current contract: global `all/default` sysctls bypass device lookup; concrete interfaces use the checked presence reader, propagate UNKNOWN errors, skip only confirmed absence, and write only when present. No product code changed in this correction.

---

## 2026-12-05 UTC — Keep IPv6 UNKNOWN interface probes from becoming successful skips

- net6.c used legacy is_interface_exist() at five state-changing sites: per-interface IPv6 sysctl writes, the bridge neighbor GC sysctl, and address/route/neighbor flushes. EACCES/EIO or an errno-less interface-index failure could be mistaken for absence, suppressing required work while returning success.
- Added ipv6_interface_presence_read() backed by existing tested wan6_interface_presence_status(): only ENODEV/ENXIO are valid optional absence; unknown probe results propagate. Sysctl paths return positive errno; cleanup helpers preserve their existing -1/errno convention.
- Extended check_ipv6_service_type_status.py to pin all five fail-closed call paths. Parent main 21e7c497d440022946b81c77cefa27659cd39c6c: all non-XY exact push Actions PASS; XY-C1 #47575902097 detector PASS, Build IN_PROGRESS, TRX/artifact PENDING. This child's exact-head validation is pending.

---

## 2026-12-05 UTC — Keep unknown iNIC interface state from clearing switch isolation

- `switch_config_vlan()` used `is_interface_up(IFNAME_INIC_MAIN)` to decide whether to read checked MLME state before clearing iNIC isolation. The boolean helper maps EACCES/EIO and other get-flags failures to false, so unknown could become “down” and bypass the radio-state precondition.
- Replace the lossy call with a direct checked flags probe. Successful results use IFF_UP; ENODEV/ENXIO are treated as expected optional absence; other failures and missing errno (EIO fallback) abort before the isolation-reset decision.
- Added regression cases in `bridge_init_policy.c` and source-order assertions in `check_bridge_init_waits.py`. Parent main: `e1adc23622f5e20cd5903f57020e64319debebae`; exact Actions pending. The ifconfig matcher correction is committed on e1adc and its rerun is pending.

---

## 2026-12-05 UTC — Correct ifconfig errno workflow source matcher

- The new `ifconfig()` positive-status errno helper and compiled GNU89/ASan/UBSan cases passed in #47575400907, but the production source-order script failed because it searched for a literal backslash-n before `err:`, not the actual label text.
- Replaced the brittle escaped-newline lookup with the unique `err:` label. This is a focused workflow contract correction; no C source behavior changed.
- Current product source SHA `31d9dcff3b70b864d1535c9f65b69c5f9e0f2d24`: XY-C1 #47575400914 detector passed, Build XY-C1 running, TRX and artifact upload pending. Exact docs, process inventory and workflow-size checks #47575400822/#47575400773/#47575400815 passed.

---

## 2026-12-05 UTC — Preserve ifconfig errno across socket close

- Caller trace: `start_lan()` handles LAN bridge address setup by passing both `ifconfig()` status and `errno` into `rc_lan_interface_failure_status()`. The shared helper returned positive errno statuses for ioctl errors, but the `err:` path called `close(sockfd)` without restoring errno.
- A close-side error could therefore mask the original interface ioctl failure for status-normalization and diagnostics. Preserve the established ifconfig return ABI (positive errno for ioctl failures, -1 for socket/name errors) while restoring the operation errno after close.
- Added `netutils_errno_status_after_close()` runtime cases and extended the Interface IRQ focused workflow's production source-order contract. Parent main: `a27e02b3a1986dbf011ab2c016c90824fa6fd98b`; exact-head host/source validation pending. Latest a27 handoff docs, process matcher and workflow-size Actions passed (#47574984934, #47574984892, #47574984889).

---

## 2026-12-05 UTC — Repair cross-session handoff and bridge errno integration contracts

- Exact-head AI docs runs #47574609289 and #47574790792 failed because the live handoff had the checkpoint sentence but lacked the required `# Cross-session execution mandate` and `## Active task` continuation sections. Added the mandatory cross-session atomic-main/CAS rule and current concrete validation state.
- Process-lifecycle run #47574508747 failed at one stale source assertion: the bridge member helper now restores errors through `netutils_errno_after_close(ret, saved_errno)`, while the workflow still expected the old direct `errno = saved_errno` string. Updated that assertion to follow the production helper; no production behavior changed.
- The bridge retry policy and test on `5e708565afac5b994e4318e2872d1267b167051a` passed the exact focused workflow #47574790891, including the new GNU89/ASan/UBSan bridge policy executable. XY-C1 #47574790920 remained pending. This combined docs/workflow correction responds to two real validator failures, not routine synchronization.

---

## 2026-12-05 UTC — Preserve failed bridge membership recheck errno

- After an add/delete ioctl returned an idempotent race status, `br_add_del_if_internal()` rechecked bridge membership. If the inventory ioctl failed, the old fallback restored EBUSY/EINVAL from the original mutation, hiding the recheck's EACCES/EIO cause.
- The new `bridge_membership_retry_errno()` policy chooses the recheck errno when membership is UNKNOWN, keeps the original mutation errno when a complete inventory shows the desired state was not reached, and normalizes missing errno to EIO.
- Added five policy regression cases and wired the standalone bridge policy test into the focused GNU89/ASan/UBSan workflow, with source-contract coverage and path filters for both files. Parent main: `ed4dab1d163b959a8dface18d4318573c864bba8`; exact-head Actions pending.

---

## 2026-12-05 UTC — Restore explicit mandatory accuracy checkpoint in live handoff

- Exact-head AI handoff workflow #47574508655 failed because `SESSION_HANDOFF.md` included a checkpoint heading but omitted the exact contract sentence `The checkpoint is mandatory; a document edit is conditional.`. The canonical protocol and bootstrap already require this accuracy check, so the live continuation record was incomplete relative to its governing contract.
- Added the required sentence and an explicit accuracy/no-op rule. Recorded the exact-head bridge source-check PASS (#47574508742) and XY-C1 state PENDING (#47574508596) so the next GPT starts with the actual remaining gate.
- This is a standalone docs-only correction allowed by the protocol's governance/validator-blocker exception; no firmware source changed.
---

## 2026-12-05 UTC — Preserve errno across bridge membership and teardown cleanup

- `br_add_del_if_internal()` did not preserve `copy_ifname()` failures across socket close for either interface name; `br_del_all_ifs()` had the same gap for bridge-name validation and initial port-inventory ioctl failure.
- The bridge teardown loop also returned generic failure without retaining its first errno across later detach, interface lookup, flag, VLAN-delete and descriptor-cleanup operations.
- Save/restore primary errors across early closes, retain the first failed cleanup errno, and normalize missing errno to EIO. Existing idempotent bridge membership and teardown behavior is unchanged.
- Expanded the GNU89 source contract to check each bridge failure path and first-error aggregation. Parent main: `cf42a7b39e85cff01aa78ecdb7c2c9b97b77eb62`; exact-head host and XY-C1 validation for this child are pending.

---

## 2026-12-05 UTC — Preserve errno across legacy interface and VLAN cleanup

- The same socket-close error masking remained in `ifconfig()`'s interface-name failure path and in the three public `vconfig_*` mutators. Their `copy_ifname()`/ioctl errors could be replaced by a later `close()` failure.
- Reused `netutils_errno_after_close()` for those paths, including ioctl failures in add/egress-map/delete wrappers. Invalid VLAN IDs above 4095 now explicitly return `-1` with `EINVAL`.
- Expanded the focused source contract to assert save-before-close/restore-after-close ordering for ifconfig and all VLAN wrappers. The generic ASan/UBSan helper runtime is unchanged and tracked by the same focused workflow.
- Parent main: `70239d48732c70cdee2348e502361b9845f253f0`. The preceding helper workflow and XY-C1 run for the parent are still in progress; the current code change triggers fresh exact-head regression and firmware validation.

---

## 2026-12-05 UTC — Preserve interface MTU and MAC setter errors across close

- `set_interface_mtu()` and `set_interface_hwaddr()` returned ioctl failures after closing their sockets without saving errno; a failing close could mask the primary kernel error. Malformed MAC text also returned `-1` without a deterministic errno.
- Added a shared errno-after-close policy, reused it in the IRQ adapter, and applied it to both setters' name-copy and ioctl failure paths. Invalid MAC text now reports `EINVAL`; successful results remain unchanged.
- Added GNU89/`-Werror` ASan/UBSan helper coverage and exact source-order checks. The XY-C1 path filter includes the shared policy and its regression source.
- Parent main: `b5270386d35f8763df895f35cbcd51d2f255915d`. The IRQ workflow, docs contract and workflow-size guard passed on `b5270386d35f8763df895f35cbcd51d2f255915d`; broader focused and XY-C1 validations are pending on the child SHA.

---

## 2026-12-05 UTC — Anchor interface IRQ source contract to function signature

- Review of the new interface IRQ workflow found its source locator encoded a literal backslash-n instead of a newline, so it could fail before evaluating the production function.
- Replaced the locator with the exact C function signature; errno save/close/restore ordering assertions remain unchanged. The GNU89/ASan/UBSan helper regression passed locally.
- Parent main: `1d2def82d4042fefb552fde5573c6a7568a342cc`. The corrected focused regression and XY-C1 integration checks require exact-head Actions; firmware L3 is not claimed.

---

## 2026-12-05 UTC — Preserve primary interface IRQ errors across socket cleanup

- `get_interface_irq()` returned `-1` after a bad interface-name copy or failed `SIOCGIFMAP`, but did not save the primary `errno` before closing its socket. A failing `close()` could replace the original validation/ioctl error.
- Capture the primary error on both failure paths before cleanup, then restore it after `close()`; normalize a missing error to `EIO`. Valid IRQ values, including zero, remain unchanged.
- Added a GNU89/`-Werror` ASan/UBSan policy regression and an exact source-order contract. Added the policy header and test to both XY-C1 firmware path filters.
- Parent main: `7863b18f9d92e955f3ee5cbee4336b07687c6bd5`. Local policy regression passed. Exact-head interface IRQ, XY-C1 and handoff Actions are triggered by this atomic commit; firmware L3 requires Build/TRX/artifact PASS. Hardware L4 remains NOT VERIFIED.

---

## 2026-12-05 UTC — Clear descriptor outputs on failed interface lookup

- `get_ifname_descriptor()` left caller-provided `ifindex` and optional `wan_no` untouched when the interface name was NULL or unknown. A failed lookup could therefore leak metadata from a previous successful lookup into later routing decisions.
- Added a small checked preparation policy that clears every non-NULL output before validating the required name/index arguments; the production adapter now invokes it before scanning the descriptor table. Existing matched-interface values and dynamic index lookup behavior are unchanged.
- Added GNU89/Werror ASan/UBSan coverage for NULL name, missing required output, optional WAN output, and an unmatched-name query. Extended the netutils source contract and both XY-C1 shared-header path filters for the production policy.

## 2026-12-05 UTC — Clear stale MTU output before validating interface names

- `get_interface_mtu_status()` returned EINVAL for a NULL or empty interface before clearing a valid `mtu` output pointer. Callers could therefore observe a stale MTU after a failed checked read, contrary to the status API's zero-on-error convention.
- Added a small injectable preparation policy that clears the output before validating the interface name, and made the production adapter call it before opening the socket. The public declaration now documents the output contract.
- Added NULL, empty, valid-interface and NULL-output regression cases under GNU89/Werror/ASan/UBSan; the focused host test passed. Added a source contract and both XY-C1 firmware path-filter entries for the new production header.

## 2026-12-05 UTC — Reject embedded NUL in sysfs counter streams

- The bounded WAN sysfs counter reader used `fgets()` and then parsed a C string. A record such as the bytes `123\\0garbage\\n` is read in full, but string parsing stops at the embedded NUL; the subsequent EOF check then sees no unread bytes and incorrectly accepts the prefix as counter 123.
- Replaced the line read with a bounded raw-byte read, explicit embedded-NUL rejection, and a framing check that permits at most one final newline. The output remains zero on every failure; overlong records fail with `EOVERFLOW`.
- Added binary fixtures for NUL before trailing data and NUL after the newline, plus trailing-record and capacity regressions. The GNU89/Werror ASan/UBSan host probe for the revised reader passed before commit; the WAN counter workflow source contract now requires the raw-byte and binary regression checks.
- XY-C1 already tracks both `net_ifstats_policy.h` and its test, so the production integration build will retrigger for this change.

## 2026-12-05 UTC — Clear stale hardware-address results on query failure

- `get_interface_hwaddr_status()` validated the interface name before clearing a valid output buffer. A NULL or empty interface therefore returned EINVAL while leaving stale MAC bytes visible. The legacy `get_interface_hwaddr()` duplicated the ioctl path and likewise left its output untouched on socket, name-copy or ioctl failures.
- Centralized output initialization: a valid six-byte destination is zeroed before interface-name validation. The legacy API now delegates to the checked status API and restores its `-1`/`errno` convention, keeping both entry points consistent.
- Added GNU89/Werror ASan/UBSan policy coverage for NULL, empty and valid interface arguments plus a source contract for both adapters. Added the production policy header to both XY-C1 path filters; exact firmware build/TRX/artifact remains required.
## 2026-12-05 UTC — Reject extra bytes and embedded NUL in WAN counter streams

- The production sysfs reader originally used `fgets()`, which could accept only the first line and hide a second record. A follow-up found that C-string parsing could also stop at an embedded NUL and accept a valid numeric prefix while ignoring the remaining bytes.
- Replaced the stream adapter with bounded raw-byte framing: reject embedded NUL, extra records/bytes after a final newline, and input that fills the bounded buffer. Keep the output value zero on failure.
- Added binary stream fixtures for NUL before trailing bytes and NUL after newline, as well as multi-line, over-capacity, empty and valid counter records. The first complete-stream implementation passed exact host regression #47568170562; the embedded-NUL follow-up exact run #47568786494 was still pending at the latest checkpoint.


## 2026-12-05 UTC — Guard public network utility NULL inputs

- Review of exported string utilities found missing pointer checks before `strcmp()`, `strncmp()` and `strlen()`. Added fail-closed guards to interface descriptor lookup, USB-network classification, hostname validation and WISP interface classification; descriptor lookup also rejects a missing required `ifindex` output.
- Added a source-contract step that verifies each guard appears before the first string dereference. Exact WAN sysfs/utility Actions #47568538765 on commit `9304d46f2ead4476963016ab099e06d67fd81fef` passed.


## 2026-12-05 UTC — Check sysinfo() before reading swap totals

- `get_swap_size()` ignored the return value of `sysinfo(&info)` and immediately read `info.totalswap`. Linux leaves the output structure undefined when the call fails, so the legacy wrapper could return an uninitialized value rather than its existing zero-on-error fallback.
- Route the call through a small injectable policy that returns zero on a missing/failing getter and reads `totalswap` only after success. Added GNU89/Werror ASan/UBSan tests for failed sysinfo, positive swap, zero swap, and a null getter, plus a source contract for the production adapter.
- Added the policy header to XY-C1 path filters so header-only source changes trigger firmware validation. The new host workflow checks exact failure behavior; XY-C1 Build/TRX/artifact remains required for integration.
## 2026-12-05 UTC — Include new Ethernet parser policy in firmware CI inputs

- The strict MAC parser production wrapper includes `ether_addr_parse_policy.h`. The XY-C1 workflow's path filter already watched `shutils.c` but did not list this newly introduced header, so the later header-only ASan fix did not automatically start a fresh firmware build.
- Added the policy header to XY-C1 production inputs. This workflow-file change itself also triggers an exact-head build, covering the final parser implementation and preventing future header-only changes from bypassing firmware integration validation.
## 2026-12-05 UTC — Short-circuit malformed MAC octet reads

- Exact Ethernet parser run #47567104276 on `1512f9e9372ef89ec83c9413963dbff50a257bc6` caught a real out-of-bounds read under ASan: the parser evaluated the low nibble at `text[1]` even when the high-nibble read had already identified an empty/one-byte input as invalid.
- Changed the parser to reject an invalid high nibble before reading the next byte, then validate the low nibble separately. Added a one-byte input regression alongside the empty-string case. Production output remains transactional; malformed strings still leave the destination unchanged.
- Exact Ethernet parser Action and XY-C1 firmware Build/TRX/artifact checks must pass on the resulting source SHA.
## 2026-12-05 UTC — Reject malformed Ethernet address text

- `ether_atoe()` used `strtoul()` without checking that each octet consumed hexadecimal digits or that separators were colons. It advanced one byte after every parse regardless of the character, so inputs such as malformed hex pairs or arbitrary separators could still be reported as six-byte MAC addresses and passed to `SIOCSIFHWADDR`.
- Replaced it with a strict, transactional parser for exactly six two-digit hexadecimal octets separated by five colons. It accepts upper/lowercase hex, rejects short/long/whitespace/junk/non-hex inputs, and leaves the caller's output unchanged on failure. Added GNU89/Werror ASan/UBSan unit coverage plus a source contract proving `set_interface_hwaddr()` checks parse failure before issuing the ioctl.
- The new focused parser workflow validates the host-side policy; XY-C1 firmware build is also required for the shared-library integration. No hardware MAC change is claimed.
## 2026-12-05 UTC — Reject invalid Ralink radio mode selectors

- Checked reads and AP-client startup/reconnect/WISP resolvers now reject `wl_mode_x`/`rt_mode_x` outside the documented 0–4 selector range. The follow-up resolver clears caller output on read or domain errors rather than leaking the invalid integer to callers.
- Added boundary regressions for negative, out-of-range and integer-extreme values, plus source-contract assertions for production checked-read consumers. Wireless radio state regression #47568538769 on descendant `9304d46f2ead4476963016ab099e06d67fd81fef` passed.


## 2026-12-05 UTC — Fix Python regex escaping in Redsocks contract

- The second exact Redsocks run on `e1fbe39688dfb1913bd73a0c08a2cc531a0088e9` still failed only in the static checker. The multiline-local assertion had been emitted with doubled backslashes inside a Python raw regex, so it searched for literal `\s`/`\b` text rather than whitespace/word boundaries. The shell syntax and full regression (including deleted executable behavior) passed again.
- Corrected the regex to use normal single regex escapes. No production/test behavior changed; exact Redsocks Actions rerun required.
## 2026-12-05 UTC — Correct Redsocks local-variable contract matcher

- Exact Redsocks run #47566122609 on `164f636c87214d1d5651c7a26a177f042b62efb1`: shell syntax and the complete lifecycle regression PASSED, including the new exact `(deleted)` executable-path stop case. The source-contract checker alone failed because its function-body extractor includes a leading blank line, while the new local-variable assertion inspected `splitlines()[0]`.
- Replace the brittle first-line check with a multiline declaration regex requiring `final_exe` in a shell `local` declaration. No production or test behavior changes; exact source-contract workflow rerun required.
## 2026-12-05 UTC — Preserve Redsocks identity after binary unlink

- Redsocks compared `/proc/PID/exe` only with `readlink -f BINARY_PATH`. During atomic package replacement, an old daemon can continue executing the configured image after its pathname is unlinked; Linux exposes the procfs executable path with the exact ` (deleted)` suffix. The old check returned UNKNOWN and blocked safe stop/replacement even though the path still identified the configured image.
- Accept only the exact canonical path plus kernel suffix, continue requiring both executable reads and all three PID-generation reads to match, and keep the final readlink in function-local scope. Added a file-backed regression proving the deleted-image daemon receives only identity-bound TERM and reaches ABSENT; foreign executable still fails closed.
- Exact Redsocks lifecycle Action and XY-C1 build required; no hardware result claimed.
## 2026-12-05 UTC — Preserve procfs stat errors during cmdline disappearance checks

- The initial cmdline read, the intermediate argv verification read and the final argv recheck all use a stat fallback when cmdline returns ENOENT/ESRCH. The inline logic mapped only confirmed stat disappearance to ABSENT, but discarded any other fallback stat error (for example EACCES) and surfaced the original cmdline ENOENT. That violated the process identity API's precise-error contract.
- Centralized this fallback: only confirmed ENOENT/ESRCH from stat maps to ABSENT; other stat failures remain UNKNOWN with their own errno; a still-present process keeps the cmdline error. Added fault injection for all three cmdline-read stages and EACCES fallback reads, including snapshot cleanup checks.
- Exact process-lifecycle Actions and XY-C1 build required.

## 2026-12-05 UTC — Correct Redsocks execve fixture newline escaping

- Exact Redsocks lifecycle run #47564366798 on 4489617a51575c12a9ebd3e5a8f3d76db9bdfb6f passed shell syntax and the existing procfs/PID-reuse/foreign-executable cases, then failed because the new readlink counter fixture used double-escaped printf newlines. Its counter file contained literal backslash-n bytes, so the assertion reported that the final executable lookup had not run.
- Corrected both counter initializers, the counter write and mocked readlink outputs to use a single printf newline escape. Production Redsocks source is unchanged; exact lifecycle rerun required.

## 2026-12-05 UTC — Release retained argv snapshot on final-stat failures

- Reviewing the new final cmdline recheck found that retaining the original argv snapshot through the final stat step also requires releasing it on every final-stat failure/absent return. Added cleanup for path construction, stat read/parse errors, and zombie/dead-state returns.
- Added fault injection for an EACCES on the second stat read and asserted all three allocations (scan context, argv0 and cmdline snapshot) are released. This is a memory-safety follow-up to the argv race fix; exact process-lifecycle regression rerun required.

## 2026-12-05 UTC — Recheck process argv after final procfs stat

- Process-inventory review found a remaining execve window: the scanner read cmdline twice, then checked start_time/comm once more. A process execing a different script under the same interpreter after the second cmdline read but before that final stat check kept the same start_time and comm, so the stale argv could still be accepted.
- Added a final cmdline comparison after the final stat verification, retaining the first cmdline snapshot until all checks complete. This preserves PID-reuse and disappeared-process handling while rejecting the same-interpreter execve race at the previously unobserved point.
- Added injected regression that changes argv on the third cmdline read while keeping PID, comm and start_time stable. Process-lifecycle regression and XY-C1 firmware build required; no router hardware test is claimed.

## 2026-12-05 UTC — Revalidate Redsocks executable identity across execve

- Redsocks already checked PID start_time before and after reading `/proc/PID/exe`, but start_time is unchanged by execve. A same-comm process could replace its executable between the first executable lookup and the final start-time read, then be published as the configured daemon and receive a later TERM/KILL signal.
- Added a final executable-path read after the second stat-generation read and require it to equal the initially verified target. A third stat-generation read brackets that final link observation, preventing a same-binary PID reuse from inheriting an earlier identity.
- Added a file-backed readlink fixture that holds PID/start_time constant while changing the executable path on the second `/proc/PID/exe` lookup. The stop regression must fail closed and send no signal. Exact Redsocks lifecycle Actions required.

## 2026-12-05 UTC — Align 802.1X signal helper checker with wrapped C declaration

- Exact 802.1X run #47564002255 on ff65e8457d6dcca93e04e34cba1f22bbd0c6bdf8 passed GNU89/Werror ASan/UBSan compilation and the deferred-signal runtime regression, then the static checker failed to find the helper because the C declaration intentionally puts `static int` and the function name on separate lines.
- Relaxed only the checker marker to anchor on the function name while retaining the body assertions for every checked registration and the fail-closed call site. Production behavior is unchanged; exact rerun required.

