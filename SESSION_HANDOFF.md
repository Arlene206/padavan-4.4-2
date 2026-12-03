# Current session handoff — 2026-12-03

# Cross-session execution mandate

Continue the same main-only engineering job. For each logical slice, create all required blobs and one complete Git tree, then create one atomic main commit. Advance main only with a non-forced compare-and-swap using the exact parent SHA. Never force-push, create branches or PRs, and never modify the frozen backup. Inspect Actions by exact head SHA. While an Action is pending, continue independent work.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Before context exhaustion, inspect live repository state, exact-head Actions, active task, validation limits, blockers and the precise first action for the next session.
If checkpoint facts and first action remain accurate, explicitly conclude the check with no file change and no commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`.
- Main base immediately before this atomic DHCPv6 checker/handoff correction: `6047034b45ab26f858923ec6cff7b289922b9e9f`. This commit advances `main`; fetch the live ref before any next write.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable. Legacy PR #1 remains closed/unmerged; do not resume it.
- Current product source includes PID 1 SIGUSR1 fail-closed change at `67218c29a15e98cf6a9b81f1e4a1f4410486fbc6`. Descendant commits `6749608`, `c4755ea`, `008dcb9`, `07d9dee`, and `489865e` changed checker/workflow/handoff files only, not firmware source.
- L3 is verified for product-source SHA `67218c29a15e98cf6a9b81f1e4a1f4410486fbc6` by XY-C1 run #47170529315: Build XY-C1, TRX verification and artifact upload all PASS. Artifact `XY-C1-firmware-67218c29a15e98cf6a9b81f1e4a1f4410486fbc6` was available and nonexpired. This does not prove physical-router L4.
- Physical-router L4 remains NOT VERIFIED.

## Active task

### PID 1 SIGUSR1 fail-closed initialization

- PID 1 blocks SIGUSR1 before installing handlers, captures the SIGUSR1 handler-install result independently, and only unblocks when both block and handler installation succeeded. Deferred MDEV retry alarm scheduling is gated on successful signal setup.
- Regression coverage includes success, handler failure, block failure and combined failure. The production policy tests compile under GNU89 with ASan/UBSan in MDEV Actions.
- Source commit: `67218c29a15e98cf6a9b81f1e4a1f4410486fbc6`. Checker integrations and follow-ups: `674960819ea0332a78d47e7498f8a35cd7dfc4b1`, `c4755ea7f163010edfc1b4e56902b0df797aeedb`, `008dcb9822bd55cfe519055dab6b4098e89e9652`, `07d9deeae90ae67974797b52ecbabd2b2e69adc4`, `489865e722c6d11bfa6d55b25ae636dff2200f45`.

## Verification boundary

- On exact main SHA `6047034b45ab26f858923ec6cff7b289922b9e9f`, DHCPv6 IA publication #47177676834 FAILED only in the later Python source checker: all preceding GNU89/Werror/ASan/UBSan C test executables passed; `check_dhcp6c_ia_publication.py` still searched for the old one-argument `start_dhcp6c()` signature.
- WAN DHCP callback #47177676836 and Process lifecycle #47177676897 were IN_PROGRESS at the last check. The WAN checker `check_dhcp6c_start_presence.py` also contained a deterministic Python NameError: it referenced `generation` before assigning it. Both checker repairs are included in this atomic commit.
- Other exact-head runs then observed: DHCPv6 client config durability #47177676680, WAN IPv6 static DNS #47177676838, WAN 6rd #47177677237, WAN native-route rollback #47177676759 and IPv6 service-type #47177676815 SUCCESS. XY-C1 #47177676785, AP/router #47177676796, NVRAM #47177676646, HTTPD #47177676671 and WAN route #47177676910 were IN_PROGRESS at last check.
- XY-C1 #47177676785 is the relevant production-source Build/TRX/artifact run for the DHCPv6 client-start rollback ownership change. Do not claim new L3 until all three steps pass on the exact source tree.
- The previous PID 1 SIGUSR1 source tree `67218c29a15e98cf6a9b81f1e4a1f4410486fbc6` retains its confirmed XY-C1 Build/TRX/artifact PASS (#47170529315). Physical-router L4 remains NOT VERIFIED.
- No local checkout/build or physical device was available in this execution. Do not claim local compilation or L4.

## DHCPv6 rollback ownership and CI contract repair

- The main source commit `6047034b45ab26f858923ec6cff7b289922b9e9f` changes `start_dhcp6c()` to report whether this attempt still owns a live client after environment-cleanup compensation. `wan6_up()` now stops DHCPv6 only when that output says this attempt left a client running.
- The exact-head IA regression passed every compiled GNU89/ASan/UBSan executable before its Python source checker failed on the old one-argument signature. The WAN callback source checker had a separate variable-order error (`generation` was used before it was assigned). This atomic slice aligns both checkers with the current implementation and does not alter product code.
- UPnP investigation is closed without source change: `is_upnp_run()` maps UNKNOWN to false, but its sole caller only uses it as a hint; `start_upnp_locked()` holds the lifecycle lock, requires ABSENT before configuration, and repeats the ABSENT check immediately before launch. No duplicate-start/fail-open path was demonstrated.

## Exact first action for the next GPT

Fetch live `main` and inspect Actions attached to that exact SHA. Verify that DHCPv6 IA publication and WAN DHCP callback workflows pass with the corrected checkers, and inspect any failure logs. Reconcile XY-C1 #47177676785 with the exact production-source tree; do not claim L3 unless Build, TRX and artifact upload all pass. While Actions are pending, continue a distinct open P1 item from the whole-repository dashboard rather than repeating the closed UPnP review. Preserve the frozen backup and PID 1 SIGUSR1 invariants.

