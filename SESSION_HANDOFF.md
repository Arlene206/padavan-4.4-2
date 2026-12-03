# Current session handoff — 2026-12-04

# Cross-session execution mandate

Continue the same main-only engineering job. For each logical slice, create all required blobs and one complete Git tree, then create one atomic main commit. Advance main only with a non-forced compare-and-swap using the exact parent SHA. Never force-push, create branches or PRs, and never modify the frozen backup. Inspect Actions by exact head SHA. While an Action is pending, continue independent work.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Before context exhaustion, inspect live repository state, exact-head Actions, active task, validation limits, blockers and the precise first action for the next session.
If checkpoint facts and first action remain accurate, explicitly conclude the check with no file change and no commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`.
- Main base immediately before this atomic DHCPv6 callback/route workflow contract repair: `702943f58b78eb9c68410c40bed2676807b22c38`. This commit advances `main`; fetch the live ref before any next write.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable. Legacy PR #1 remains closed/unmerged; do not resume it.
- Current product source includes PID 1 SIGUSR1 fail-closed initialization from `67218c29a15e98cf6a9b81f1e4a1f4410486fbc6` and the DHCPv6 start-rollback ownership fix from `6047034b45ab26f858923ec6cff7b289922b9e9f`. Checker/workflow/handoff descendants since `6047034` do not change firmware source.
- L3 is verified for product-source SHA `67218c29a15e98cf6a9b81f1e4a1f4410486fbc6` by XY-C1 run #47170529315: Build XY-C1, TRX verification and artifact upload all PASS. Artifact `XY-C1-firmware-67218c29a15e98cf6a9b81f1e4a1f4410486fbc6` was available and nonexpired. This does not prove physical-router L4.
- Physical-router L4 remains NOT VERIFIED.

## Active task

### PID 1 SIGUSR1 fail-closed initialization

- PID 1 blocks SIGUSR1 before installing handlers, captures the SIGUSR1 handler-install result independently, and only unblocks when both block and handler installation succeeded. Deferred MDEV retry alarm scheduling is gated on successful signal setup.
- Regression coverage includes success, handler failure, block failure and combined failure. The production policy tests compile under GNU89 with ASan/UBSan in MDEV Actions.
- Source commit: `67218c29a15e98cf6a9b81f1e4a1f4410486fbc6`. Checker integrations and follow-ups: `674960819ea0332a78d47e7498f8a35cd7dfc4b1`, `c4755ea7f163010edfc1b4e56902b0df797aeedb`, `008dcb9822bd55cfe519055dab6b4098e89e9652`, `07d9deeae90ae67974797b52ecbabd2b2e69adc4`, `489865e722c6d11bfa6d55b25ae636dff2200f45`.

## Verification boundary

- Exact main SHA `702943f58b78eb9c68410c40bed2676807b22c38`: AI handoff docs #47179179022 PASS; workflow-size guard #47179179081 PASS; MiniUPnP UDP #47179178921 PASS, NFQUEUE #47179179008 PASS, select #47179179140 PASS; 802.1x #47179178982 PASS.
- WAN route status #47179179033 FAILED after all C policy executables passed. Its final inline source checker compared offsets from `wan6_up` and the `native_dhcp6` substring as if they shared an origin; the failure was checker arithmetic, not a product compile/test failure. This commit calculates positions in one coordinate space.
- WAN DHCP callback #47178957107 (on `098b298`) passed earlier policy stages and failed in the later inline source contract because it still requested the removed one-argument `start_dhcp6c()` definition/call. This commit updates every stale reference in that workflow to the two-argument client-ownership API and asserts guarded rollback.
- XY-C1 #47179178870 on `702943` is a checker/workflow-only descendant and is not the product-source L3 proof. The relevant source SHA `6047034b45ab26f858923ec6cff7b289922b9e9f` still has XY-C1 #47177676785 IN_PROGRESS at the last poll; Build, TRX and artifact upload are not yet confirmed. Do not claim new L3.
- The previous PID 1 SIGUSR1 source tree `67218c29a15e98cf6a9b81f1e4a1f4410486fbc6` retains its confirmed XY-C1 Build/TRX/artifact PASS (#47170529315). Physical-router L4 remains NOT VERIFIED.
- No local checkout/build or physical device was available in this execution. Do not claim local compilation or L4.

## DHCPv6 rollback ownership and CI contract repair

- Source commit `6047034b45ab26f858923ec6cff7b289922b9e9f` changes `start_dhcp6c()` to report whether this attempt still owns a live client after environment-cleanup compensation. `wan6_up()` now rolls back only while `dhcp6_client_started` is true.
- Standalone source checker repairs landed in `ad6ef5` and `098b298`; exact IA #47178237145 passed. AI handoff #47178237090 and #47179179022 passed. Remaining stale references were found in the inline WAN callback workflow, and a coordinate-origin bug was found in the route workflow's new assertion. Both workflow contracts are corrected in this atomic slice.
- UPnP investigation is closed without source change: `is_upnp_run()` maps UNKNOWN to false, but its sole caller only uses it as a hint; `start_upnp_locked()` holds the lifecycle lock, requires ABSENT before configuration, and repeats the ABSENT check immediately before launch. No duplicate-start/fail-open path was demonstrated.

## Exact first action for the next GPT

Fetch live `main` and inspect Actions for that exact SHA. Verify WAN route status and WAN DHCP callback regressions pass with the corrected inline source contracts; inspect any new failure logs. Confirm the handoff and workflow-size gates remain green. Reconcile the production-source XY-C1 run #47177676785 on SHA `6047034`; do not claim L3 unless Build, TRX verification and artifact upload all pass. While those checks run, continue a distinct open P1 task from the repository dashboard. Keep the frozen backup immutable and preserve both the PID 1 SIGUSR1 and DHCPv6 callback ownership invariants.

