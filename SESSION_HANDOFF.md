# SESSION HANDOFF — 2026-12-25 (APN character-gate label fix applied)

# Cross-session execution mandate

Continue without repeating startup recovery. Use one atomic main commit per logical source/test slice: create all blobs, one complete Git tree and one commit, then update main with force=false and expected parent SHA. Before context exhaustion, update this handoff accurately.

## Current repository state

- Repository `Arlene206/padavan-4.4-2`; parent before this source change: `6007921e18998b2cff36b6fea42d347034d12496`; this commit adds the five APN script source changes as one atomic update.
- Protected backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`, unchanged.
- Startup recovery/protocol/branch audit already completed; do not repeat.

## Active task

- Dial-number validation is in six dynamic RAS scripts and tested PASS by COMGT run `51791079709` on parent `c914caf...`; Rogers error label is fixed and PTY raw-mode fixture is working.
- APN validation is represented in current test/UI/workflow files, but prior runtime attempts exposed integration issues. The test contract now expects `:apnvalid`; run `51792015030` on `6007921...` failed static validation because the five source files still used `:apnok`. This commit now changes all five APN scripts' loop success label to `:apnvalid`, preventing the pre-existing Sierra `:apnok` response-success label collision and aligning source with tests.
- APN alphabet remains 0–32 ASCII letters/digits/dot/hyphen. Generic/TD/T0 require nonempty; Sierra/NCM preserve optional-empty support. UI and ISP preset checks follow same policy.

## Verification boundary

- COMGT run `51791652901` on `b00b7e6...`: build and static checks passed; Generic, TD, T0 runtime APN tests passed; Sierra failed due duplicate `:apnok` label.
- COMGT run `51792015030` on `6007921...`: build and existing C regressions passed; new source contract failed because the label rename had not yet reached the source files. Do not count APN runtime as passed.
- AI handoff `51792014965` on `6007921...`: PASS. XY-C1 `51792014961` was still in progress at last poll; inspect Build, TRX and artifact upload individually.
- This commit's exact-head COMGT, AI handoff and XY-C1 results must be checked. No firmware L3 or hardware L4 claim.

## Exact first action for the next GPT

1. Inspect exact-head COMGT for this source change. Confirm dial suite and all five APN consumers reach runtime, including Sierra/NCM optional-empty and NCM length boundary. Repair remaining script/runtime errors from the job log.
2. Check same-SHA AI handoff and XY-C1 Build/TRX/artifact steps.
3. After modem regression passes, continue with a distinct caller-backed P1 from RC/PID1 result propagation, rollback or network-state consistency.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository, protected backup, current source/test SHA, exact-head Actions, validation boundary, blockers and first next task. Update material changes only; no no-op commits or unobserved test/build/artifact/hardware claims.
