## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`. Parent for the QMI receive-frame hardening checkpoint: `48086a2b3b70ae7453575352d652c68e2018e830`; always fetch live refs at takeover.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; it is read-only and must not be modified.
- PR #1 is closed and unmerged; its CA trust-store bootstrap work is already integrated. Do not resume the legacy branch/PR.
- Main includes strict QMI WDS packet-handle, WMS message-index and NAS network-mode parsing changes; do not repeat those tasks.

## Active task

- QMI inbound response parsing: the stream receiver previously trusted the outer QMUX length to frame the packet while passing the embedded CTL/service TLV length to `qmi_check_message_status()` and generated response parsers without cross-validating it against the actual frame. An inconsistent length could let the TLV parser read beyond received modem data.
- Current atomic slice adds a single frame-boundary policy, validates marker, minimum header and exact payload length in `qmi_notify_read()`, discards malformed packets before dispatch, and adds GNU89 ASan/UBSan boundary tests plus a source-order CI checker.
- Focused workflow: `.github/workflows/usb-modem-identity-stability.yml`; it compiles the exact policy test and checks the production receive-path wiring.

## Exact-head Actions checkpoint

- Parent `48086a2b3b70ae7453575352d652c68e2018e830`: latest AI handoff, XY-C1, NVRAM and Process runs at last check:
  - AI handoff #46160945814: completed / failure.
  - XY-C1 Firmware Validation #46160945824: in_progress.
  - NVRAM transaction audit #46160945835: in_progress.
  - Process inventory #46160945859: completed / success.
  - USB modem identity #46160945825: completed / success.
- Previous Samba scanner regression on `b34a0197c066dc6ce75743a758b5e5b8ef8b76d7`: #46160499974 completed / success.
- The AI validator had failed on `b34a0197c066dc6ce75743a758b5e5b8ef8b76d7` (#46160499882) because the handoff used noncanonical headings and omitted the exact mandatory checkpoint sentence. This commit repairs both: the handoff now has the required `## Active task` / `## Mandatory handoff checkpoint` sections and the literal statement that the checkpoint is mandatory while a document edit is conditional.
- The new source commit requires a fresh exact-head USB modem/QMI regression, AI handoff validator, and XY-C1 source/build validation. Inspect the Build XY-C1, TRX and artifact-upload steps before claiming L3.

## Verification boundary

- L1: packet length data flow reviewed from `qmi_notify_read()` through `qmi_msg_get_tlv_buf()` and TLV status iteration.
- L2: new host test NOT RUN locally in this API-only session; exact-head USB modem Actions must compile/run GNU89 ASan/UBSan and the integration checker.
- L3: no new XY-C1 firmware result claimed for this commit.
- L4: physical modem/router behavior NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live main and inspect exact-head Actions for this commit. Confirm the new QMI inbound-frame dynamic test and source checker, AI handoff validator, and XY-C1 Build/TRX/artifact results; inspect logs for any failure.
2. If any run is pending, continue another independent P1 stability/security task without waiting. Do not reimplement the completed QMI WDS/WMS/NAS input validators or Samba full-line scanner.
3. Continue only on main with complete-tree atomic commits and non-forced expected-SHA updates. Preserve the frozen archive branch.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before ending, inspect live refs, exact-head Actions, verification limits and the first next action. If all remain accurate, leave the handoff untouched and do not create a no-op commit.

# Cross-session execution mandate

Before context exhaustion, finish the current bounded slice, commit atomically, check the exact commit SHA's Actions, and leave the next GPT an accurate first action.

- one atomic main commit per logical task; create all blobs, one complete Git tree, one commit, then update main non-forced with the expected SHA.
- PASS continues to the next task; FAIL requires causal diagnosis and repair; PENDING permits independent work.
- Never claim local tests, firmware artifacts or router hardware checks that were not performed.
