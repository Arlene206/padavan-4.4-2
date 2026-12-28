# Current authoritative handoff — 2026-12-28 (PID 1 dispatch, DHCP retry, GPIO cache recovery)

The startup protocol, relay records, initial main/backup comparison, and PR #1 check were completed once in this work period. Do not repeat that recovery audit. Work from the live main ref; the handoff itself may advance it.

## Current repository state

- Repository: Arlene206/padavan-4.4-2; development is main-only.
- Current main before this handoff repair: 93042ae1d1954239bbfc2975a0c2d91c79d2d79a.
- Latest product-source slice: GPIO sysfs discovery retry fix 5397aed3974d338fe3aeea0b0d311af45ab99cdf; DHCP/networkmap retry flow and checker descendants include e26f8193ca235b1a415db79c6034050f0e6af1f1.
- Latest XY-C1 workflow path-filter update: 82e3b7bff96c0fa39f4b20dbcd4d41a38917c368.
- Immutable backup: backup/pre-plugin-overhaul-2026-11-14 at 72f4f157a084f8184b9597ca5bf334b8080e5807; untouched and read-only.
- PR #1 remains closed/unmerged. Do not create branches or PRs and do not force-push.
- Each multi-file logical task must be written as one complete Git tree and one commit, then update main using force:false and expected_sha.

## Active task

Close the remaining XY-C1 build-path coverage gap for GPIO discovery inputs. The existing workflow now filters gpioutils.c and gpio_scan_cache_policy.h, but omits the public gpioutils.h header and scripts/check_gpio_scan_cache.py. The latter is currently treated as a generic non-firmware checker by scripts/check_xy_c1_firmware_inputs.py; add it to FIRMWARE_VALIDATION_CHECKERS so a change to this production contract checker also forces a target build. Extend scripts/tests/test_xy_c1_firmware_inputs.py to assert that all four production inputs are listed exactly once and classified as firmware inputs, while trunk/user/shared/tests/gpio_scan_cache_policy.c remains host-only.

The previous candidate about the unchecked init_gpio_leds_buttons() call is resolved and is not a defect: its definition is static void, it only invokes void LED_CONTROL() for cosmetic WiFi/PWR LEDs, and rc.h declares LED_CONTROL(int, int) as void. Do not invent a boot-failure status for this optional LED initialization.

## Work completed in this continuation

### PID 1 ownership of bridge-dependent service starts

- 68b2032b1f7d0d67cb9e6de509a2d56956030583 routed Samba and MiniDLNA RC aliases through PID 1; f8d39f45c026808db24622ab09ae19b8675669f8 did the same for networkmap restart. The short-lived command applet does not own authoritative br0 readiness.
- b262cf02e6f682debc7d8a9aa7c4dd2de100a01f, b725e1ad969db147616707153ae8fba9263da575, and 06bf873387b20599c87ad0ce3de5ee8f8814cdb8 aligned the source-contract checks.

### DHCP callback retry durability

- e6bf87abb9b21b97a8b2c94bbd6dba307363bfa1 changed the short-lived udhcpc bound callback to queue networkmap refresh through PID 1 instead of calling a bridge-readiness-dependent restart in the child process.
- b60ee8d7ebf729cb8057cb9847124d320069aa32, 59faeb46f2ddc18feab39ebe8c03e2784c869d43, 9501b680ba8052e61d9c17574f7f266aa1fbb09c, f16a8ad20e921dc5f5d476abf1f925db82ea64a8, 66439e8593a0317a97fddcb262e8dbc14713895b, and e26f8193ca235b1a415db79c6034050f0e6af1f1 established the private retry-marker flow and aligned caller/test contracts. The separate private marker avoids racing PID 1's completion cleanup of an older event marker; preserve the shared queue lock and marker lifecycle.

### GPIO discovery cache recovery

- 5397aed3974d338fe3aeea0b0d311af45ab99cdf fixed search_gpio_led() and search_gpio_btn(): transient opendir, readdir, or closedir errors no longer become a permanently cached empty mask. Cache publication occurs only after a complete successful scan; a successful empty scan is still cacheable.
- That slice added gpio_scan_cache_policy.h, a GNU89 host regression, source-contract checker, and .github/workflows/gpio-scan-cache-regression.yml.
- The initial GPIO run exposed a missing <stddef.h> in the regression test; 2383ea198fc27683ad624d1a3dc08b544073b323 fixed it.
- 82e3b7bff96c0fa39f4b20dbcd4d41a38917c368 added the production GPIO implementation and policy header to the XY-C1 firmware path filter and a detector regression. The header/checker extension described above remains the next task.

## Verification boundary

- Exact SHA 2383ea198fc27683ad624d1a3dc08b544073b323: GPIO sysfs/device-tree discovery retry regression #52402863262 PASS; process lifecycle inventory #52402863305 PASS; NVRAM transaction boundary audit #52402863276 PASS.
- Exact SHA 82e3b7bff96c0fa39f4b20dbcd4d41a38917c368: process inventory/lifecycle fail-closed #52403534225 PASS; workflow size guard #52403534260 PASS.
- XY-C1 Firmware Validation #52403534149 on exact SHA 82e3b7bff96c0fa39f4b20dbcd4d41a38917c368 remained IN_PROGRESS at last check, with Build XY-C1 active and TRX verification/artifact upload pending. Do not claim L3 until all build, TRX, and artifact steps pass on a source-containing SHA.
- Wireless DBDC production cross-build #52402753653 on 5397aed3974d338fe3aeea0b0d311af45ab99cdf completed SUCCESS for both JCG-Q10Pro / BOARD_MT7915_DBDC and JCG-836PRO / BOARD_MT7615_DBDC. This is evidence for that ancestor only.
- WAN DHCP callback #52402469659 on e26f8193ca235b1a415db79c6034050f0e6af1f1 completed PASS.
- AI handoff documentation contract #52404403128 on 93042ae1d1954239bbfc2975a0c2d91c79d2d79a FAILED because the handoff lacked the required ## Current repository state heading. This commit restores all four required handoff headings and keeps the mandatory checkpoint rule; a new exact-head docs run is required.
- No full local firmware build is claimed. Physical-router testing is NOT VERIFIED; L4 is not claimed.

## Exact first action for the next GPT

1. Fetch live main, then atomically add trunk/user/shared/src/gpioutils.h and scripts/check_gpio_scan_cache.py to the XY-C1 path filter; add the checker to FIRMWARE_VALIDATION_CHECKERS; and extend the existing GPIO path-filter unit test. Run/trigger the exact host contract and XY-C1 Actions for the new SHA.
2. Recheck XY-C1 #52403534149 on 82e3b7bff96c0fa39f4b20dbcd4d41a38917c368. If it fails, inspect the failed step/log. The DBDC two-board run #52402753653 is already PASS on its ancestor.
3. Continue an independent caller-backed P1 defect only after a concrete failure is established; do not re-audit completed boot-start candidates or speculate about optional-service status.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before ending a session, inspect the live repository state and exact-head Actions relevant to changed source/test commits. Record any PASS/FAIL/PENDING transition that changes the verification boundary. If all checkpoint facts and the first action remain accurate, explicitly conclude the checkpoint with no file change and no commit. Never create a no-op commit just to refresh a SHA.

# Cross-session execution mandate

Continue the same repository work across GPT conversations: recover once, then execute. Every logical source/test slice uses one atomic main commit built from one complete Git tree and advanced by a non-forced compare-and-swap. Before context exhaustion, finish the safe current slice and record the exact commit SHA, test evidence, CI status, and next concrete task. Do not ask the user what to do next.

## Continuity constraints

- Do not repeat the startup protocol/branch audit completed in this work period.
- Keep backup branch 72f4f157a084f8184b9597ca5bf334b8080e5807 untouched.
- Preserve first-error semantics, tri-state UNKNOWN handling, bounded waits, process identity validation, fail-closed cleanup, and firmware/kernel compatibility.
- Keep dev_log.md chronological; archive only when the repository protocol's entry threshold is reached.
