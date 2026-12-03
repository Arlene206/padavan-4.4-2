# Current session handoff — 2026-12-03

# Cross-session execution mandate

Continue the same main-only engineering job. For each logical slice, create all required blobs and one complete Git tree, then create one atomic main commit. Advance main only with a non-forced compare-and-swap using the exact parent SHA. Never force-push, create branches or PRs, and never modify the frozen backup. Inspect Actions by exact head SHA. While an Action is pending, continue independent work.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Before context exhaustion, inspect live repository state, exact-head Actions, active task, validation limits, blockers and the precise first action for the next session.
If checkpoint facts and first action remain accurate, explicitly conclude the check with no file change and no commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`.
- Main base immediately before this atomic DHCPv6 route-contract repair: `098b2980d2418a5e09bb71460ae7cb69d1aeace2`. This commit advances `main`; fetch the live ref before any next write.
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

- Exact checker-repair SHA `ad6ef5d2229075cc16f673b1c9dc1f36d45b8a46`: DHCPv6 IA publication #47178237145 PASS; AI handoff docs #47178237090 PASS; 802.1x #47178237160 PASS; MiniUPnP UDP framing #47178237085 PASS; MiniUPnP select bounds #47178237123 PASS.
- WAN DHCP callback #47178237255 failed because the checker required a multiline ownership-helper invocation to match as a single physical source line. Main commit `098b2980d2418a5e09bb71460ae7cb69d1aeace2` normalized whitespace in this assertion; exact follow-up WAN DHCP callback #47178957107 was IN_PROGRESS at last poll.
- WAN route status #47177676910 on source SHA `6047034b45ab26f858923ec6cff7b289922b9e9f` failed in an inline Python contract still requiring the removed `dhcp6_start_attempted` flag and one-argument `start_dhcp6c()` call. This commit updates the workflow contract to require initialization of the ownership output, the two-argument call, and rollback only while `dhcp6_client_started` is true.
- XY-C1 #47177676785 was still building production source SHA `6047034b45ab26f858923ec6cff7b289922b9e9f`; inspect Build, TRX verification and artifact upload before claiming new L3. The current `098b298` and this workflow-only commit do not change firmware source.
- The previous PID 1 SIGUSR1 source tree `67218c29a15e98cf6a9b81f1e4a1f4410486fbc6` retains its confirmed XY-C1 Build/TRX/artifact PASS (#47170529315). Physical-router L4 remains NOT VERIFIED.
- No local checkout/build or physical device was available in this execution. Do not claim local compilation or L4.

## DHCPv6 rollback ownership and CI contract repair

- The main source commit `6047034b45ab26f858923ec6cff7b289922b9e9f` changes `start_dhcp6c()` to report whether this attempt still owns a live client after environment-cleanup compensation. `wan6_up()` now stops DHCPv6 only when that output says this attempt left a client running.
- IA #47178237145 and AI handoff #47178237090 passed on checker commit `ad6ef5`. WAN callback #47178237255 first exposed the checker's multiline assertion; commit `098b2980d2418a5e09bb71460ae7cb69d1aeace2` normalized that assertion, and #47178957107 was pending at last poll. The remaining WAN route workflow assertion still referred to the old boolean attempted-start flag; this commit corrects it to the current ownership-output contract.
- UPnP investigation is closed without source change: `is_upnp_run()` maps UNKNOWN to false, but its sole caller only uses it as a hint; `start_upnp_locked()` holds the lifecycle lock, requires ABSENT before configuration, and repeats the ABSENT check immediately before launch. No duplicate-start/fail-open path was demonstrated.

## Exact first action for the next GPT

Fetch live `main` and inspect Actions attached to that exact SHA. Verify the WAN route status regression passes with the updated ownership-aware source contract, and check whether WAN DHCP callback #47178957107 passes after the whitespace fix. Reconcile XY-C1 #47177676785 with production-source SHA `6047034`; do not claim L3 unless Build, TRX and artifact upload all pass. While those checks run, continue a distinct open P1 item from the whole-repository dashboard rather than repeating the closed UPnP review. Preserve the frozen backup and PID 1 SIGUSR1 invariants.

