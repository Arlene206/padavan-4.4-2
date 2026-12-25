# SESSION HANDOFF — 2026-12-25 (APN pseudo-modem label collision)

# Cross-session execution mandate

Continue without repeating startup recovery. Use one atomic main commit per logical source/test slice: create all blobs, one complete Git tree and one commit, then update main with force=false and expected parent SHA. Before context exhaustion, update this handoff accurately.

## Current repository state

- Repository `Arlene206/padavan-4.4-2`; parent before this APN label correction: `b00b7e6f492b70a61febdc1259f1947320cff592`; correction publishes all five APN scripts, regression and handoff as one complete Git tree/commit.
- Protected backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`, unchanged.
- Startup protocol/branch recovery was already completed; no broad repeat audit.

## Active task

- RAS dial-number hardening: six dynamic COMGT consumers check 1–32 ASCII digits/*/# before ATD. Rogers malformed failure label has been corrected to `:dialerror`.
- COMGT run `51791079709` on `c914caf...` completed PASS for the dial-only pseudo-modem suite, confirming the Rogers and T0 dial cases after the PTY `tty.setraw()` correction.
- APN hardening adds 0–32 ASCII letters/digits/dot/hyphen validation in Generic, TD-SCDMA, T0, Sierra and NCM before AT command interpolation. Generic/TD/T0 remain nonempty; Sierra/NCM allow empty. UI matches. All current 226 nonempty ISP presets fit; max 26.
- The first APN exact-head COMGT run `51791652901` on `b00b7e6...` passed build, old C checks, static contracts and reached runtime. Runtime passed through Generic, TD and T0 APN cases, then Sierra failed with duplicate label because its original success-response handler already defined `:apnok`. This commit renames the newly added character-loop success label to `:apnvalid` in all five scripts and updates the source assertion.

## Verification boundary

- Exact COMGT `51791652901` on `b00b7e6...`: FAIL at Sierra due duplicate APN label; all earlier steps passed. Not an APN PASS yet.
- AI handoff `51791652818` on `b00b7e6...`: PASS. XY-C1 `51791652888` was still running at last poll; fetch job steps and separate Build, TRX and artifact upload results.
- The exact-head Actions for this label-correction commit are not known until push runs arrive. No firmware L3 or physical-router L4 is claimed.

## Exact first action for the next GPT

1. Fetch live main and exact-head COMGT run for this correction. Confirm Sierra no longer fails duplicate labels, then ensure NCM, Sierra/NCM optional-empty and APN max/overlong boundary regressions all finish PASS.
2. Check exact-head AI handoff and XY-C1; require Build, TRX verification and artifact upload on the same SHA for firmware L3.
3. Once APN and dial pseudo-modem tests pass, continue a distinct caller-backed P1 from RC/PID1 result propagation, service rollback or network-state consistency.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository, protected backup, current source/test SHA, exact-head Actions, validation boundary, blockers and first next task. Update material changes only; no no-op commits or unobserved result claims.
