## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`. Parent for generated TLV iterator correction: `7d67423199644d5dee4bdbb82e8202ac48d8329a`; fetch live refs before future writes.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable/read-only.
- PR #1 remains closed and unmerged; CA trust-store/AliDDNS changes are already represented on main.
- QMI receive-frame/TLV, WDS handle, WMS index, NAS mode and SMS address checks are already present; do not redo them.

## Active task

- QMI generated-response arena hardening was committed at `7d67423`: checked 2048-byte arena reservations; checked response string/array allocators; generated parser errors on allocation exhaustion and incomplete TLV headers; full-stream status-TLV validation; parser return guards in 10 CLI callbacks plus internal CTL CID callback; GNU89 ASan/UBSan policy test and Python source checker wired into the USB workflow.
- A post-commit source review found that the generator loop template retained its former `unsigned int ofs = 0` declaration after the new pre-read check, duplicating the declaration in the generated C block. This follow-up removes the duplicate and makes the checker require exactly one declaration before TLV parsing.

## Exact-head Actions checkpoint

- Parent main SHA `7d67423199644d5dee4bdbb82e8202ac48d8329a` (`7d67423199644d5dee4bdbb82e8202ac48d8329a`):
  - XY-C1 Firmware Validation #46164684483: in_progress at last check.
  - AI handoff docs #46164684472: in_progress at last check.
  - NVRAM transaction audit #46164684448: in_progress at last check.
  - USB modem stability #46164684456: in_progress at last check.
  - Process inventory #46164684431: in_progress at last check.
- The exact-head workflows for the current follow-up will be triggered by the generator, checker, log and handoff commit. Inspect their exact SHA runs after publication; do not assume the predecessor's pending status validates this correction.

## Verification boundary

- L1: source-level review identified a duplicate generated local declaration and the follow-up removes it; checker now enforces the single pre-read declaration.
- L2: isolated GNU89/ASan/UBSan arena arithmetic regression passed locally. Full repository USB source checker and firmware workflows are pending exact-head Actions.
- L3: no XY-C1 Build/TRX/artifact claim for the follow-up until exact-head workflow steps pass.
- L4: physical modem/router behavior NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live main and inspect exact-head USB, AI handoff, NVRAM, Process and XY-C1 workflow runs for this follow-up; inspect job steps/logs for any failure, particularly generated QMI source compilation and the new response-arena checker.
2. If parser hardening passes, implement the outstanding WMS odd-digit semi-octet length fix: the encoder writes a full odd final BCD byte with `0xf` filler but reports only the complete-pair count, allowing following TPDU data to overwrite the last digit and under-reporting SMSC length. Test exact byte/count results for 1–5 digits.
3. While workflows are pending, continue another independent stability/security slice.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Verify live refs, exact-head Actions, validation limits and the first action before ending; do not create a no-op commit.

## Cross-session execution mandate

Before context exhaustion, finish the current bounded source slice, commit atomically, inspect Actions for the exact SHA, and leave the next GPT an accurate first action.

- one atomic main commit per logical task; create all blobs, one complete Git tree, one commit, then update main with `force:false` and the expected parent SHA.
- PASS continues; FAIL requires causal diagnosis and repair; PENDING permits independent work without waiting.
- Never claim tests, firmware artifacts or physical modem/router checks that were not actually run.
