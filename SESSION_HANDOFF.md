## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`. Parent for QMI generated-response parser hardening: `13d765deb2aa1f941a0c726dac4752981fcf2c59`; fetch live refs before each write.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable/read-only, do not modify.
- PR #1 remains closed and unmerged; its CA trust-store/AliDDNS work is integrated. Do not resume the legacy PR.
- QMI receive-frame/TLV, WDS handle, WMS message-index, NAS mode and SMS-address checks are already integrated; do not repeat those tasks.
- WMS comment repair is at `8718963`; exact-source contract repair is at `13d765d`.

## Active task

- QMI generated response parsing used a fixed 2048-byte arena. `__qmi_copy_string()` copied peer-sized strings without checking remaining capacity, and the generator allocated variable arrays using peer-controlled count × element-size with an aborting allocator. Malformed modem TLVs could overrun the arena or abort uqmi.
- Generated parser iteration treated a truncated final TLV header as end-of-stream; `qmi_check_message_status()` returned immediately after its result TLV and ignored malformed trailing TLVs.
- This atomic slice adds checked arena byte/array reservations, non-aborting response allocators, generated-parser allocation and malformed-TLV errors, full-stream status validation, and return-code guards at all 10 CLI response parser call sites plus the internal CTL CID callback.
- Focused verification: `.github/workflows/usb-modem-identity-stability.yml` compiles GNU89/Werror/ASan/UBSan arena boundary tests and runs a source checker tying the policy to the production allocator, generator, TLV loop and every callback.

## Exact-head Actions checkpoint

- Parent main SHA `13d765deb2aa1f941a0c726dac4752981fcf2c59`:
  - USB modem WDM/NDIS stability #46163673315: in_progress at last check.
  - AI handoff docs #46163673342: in_progress at last check.
  - Process inventory #46163111161 and NVRAM audit #46163111119 passed on predecessor `8718963`, not this parent.
  - XY-C1 #46163111041 was in progress on predecessor `8718963`; not an exact-parent result.
- Predecessor USB #46163111045 passed the WMS GNU89 ASan/UBSan regression, then failed a Python source check because an overbroad negative substring assertion matched the valid GSM 03.38 range. `13d765d` removed that assertion and two stale ASCII-only helper assertions; exact-head rerun #46163673315 was pending at last query.
- This QMI parser slice requires fresh exact-head USB and AI checks. Inspect whether XY-C1 is triggered by touched production paths; verify Build, TRX and artifact upload before claiming L3.

## Verification boundary

- L1: reviewed `data/gen-code.pl`, the arena allocator, TLV stream validation and every command parser call site. Gaps were unchecked string/array allocations, silent acceptance of incomplete trailing TLV headers, early status return before validating trailing TLVs, and ignored response parser errors.
- L2: GNU89/Werror/ASan/UBSan arena tests and source integration checker are wired into USB Actions. Local compile/test NOT RUN in this API-only session.
- L3: no exact-head XY-C1 firmware build, TRX or artifact-upload result claimed for this commit.
- L4: physical modem/router behavior NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live main and inspect exact-head USB arena regression/source checker, AI handoff validation and XY-C1 Build/TRX/artifact evidence for this commit; inspect logs for any failure.
2. If these checks pass, fix the open WMS odd-digit semi-octet length bug: `pdu_encode_semioctet()` writes the final odd digit and filler byte but returns only the complete-pair count, allowing the next TPDU field to overwrite the digit and under-reporting SMSC length. Add exact output-byte/count tests for 1–5 digits.
3. While Actions are pending, select another independent P1 stability/security defect. Keep changes on main with a complete Git tree, one commit and a non-forced expected-SHA update.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before ending, inspect live refs, exact-head Actions, verification limits and the first next action. If all remain accurate, do not create a no-op handoff commit.

## Cross-session execution mandate

Before context exhaustion, finish the current bounded source slice, commit atomically, inspect Actions for the exact SHA, and leave the next GPT an accurate first action.

- one atomic main commit per logical task; create all blobs, one complete Git tree, one commit, then update main with `force:false` and the expected parent SHA.
- PASS continues; FAIL requires causal diagnosis and repair; PENDING permits independent work without waiting.
- Never claim tests, firmware artifacts or physical modem/router checks that were not actually run.
