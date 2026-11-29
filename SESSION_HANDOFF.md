# Cross-session execution mandate

Continue the same engineering stream on `main`; resume the active task rather than repeating recovery or completed audits. One logical source/test/workflow slice is one atomic main commit. Before context exhaustion, finish the current safe slice, record exact-SHA test and Actions state, and state one concrete first action.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; default development branch: `main`.
- Current main SHA at this checkpoint: `11c20af2244f0f18465de5103f09511352da84d0`; tree: `533f1ab626b779a138dfbb5875a31c3f1927e57f`.
- Frozen backup branch: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify it.
- Latest DHCP ancillary source commit: `11c20af2244f0f18465de5103f09511352da84d0` (`fix(libbb): reject truncated packet-info control data`); its immediate predecessor `e67d44e42bbd168a2de7dbfc44163c14992c112b` added bounds validation and host fixtures.
- Current code validates both IPv4 and IPv6 packet-info control-message lengths and offsets before reading address/ifindex bytes, zeros the ancillary buffer, and rejects `MSG_CTRUNC` with `EMSGSIZE`.
- DHCPv6 and XY-C1 workflow state for the packet-info source SHA: DHCP=completed/success (run 46303273778); XY-C1=in_progress/pending; Build XY-C1=in_progress/pending; Verify TRX output=pending/pending; Run actions/upload-artifact@cf430e030ddbb5b0abf93d22962f4752f3646cd9=pending/pending; Report host-only validation=pending/pending.

## Active task

Complete the shared BusyBox libbb UDP ancillary-data hardening slice:
- `trunk/user/busybox/busybox-1.24.x/libbb/udp_io.c` must reject truncated control data before cmsg iteration and validate complete IPv4/IPv6 packet-info payloads against the actual returned `msg_controllen`.
- The tests in `libbb/tests/udp_io_pktinfo_policy.c` cover valid v4/v6 records, undersized records, offsets beyond returned control data, overreported lengths, `MSG_CTRUNC`, and distinguish it from `MSG_TRUNC`.
- The DHCPv6 and XY-C1 workflows compile the GNU89 regression with warnings-as-errors and ASan/UBSan, and path filters include the production file plus its policy and test.
- Do not call this fully verified until the latest exact-SHA DHCP workflow passes and the XY-C1 run has a real Build XY-C1, TRX verification, and artifact upload result. A host-only run is not firmware evidence.

## Verification boundary

- Exact-SHA source commit under verification: `11c20af2244f0f18465de5103f09511352da84d0`.
- Actions discovered for that source SHA:
  - XY-C1 Firmware Validation: in_progress/pending (run 46303273746)
  - NVRAM transaction boundary audit: in_progress/pending (run 46303273767)
  - DHCPv6 IA publication and delegated-prefix retry regression: completed/success (run 46303273778)
  - Process lifecycle inventory - 11c20af2244f0f18465de5103f09511352da84d0: completed/success (run 46303273871)
  - USB storage hotplug stability regression: completed/success (run 46303273912)
- The earlier DHCP regression attempt on `e67d44e42bbd168a2de7dbfc44163c14992c112b` exposed two genuine test-fixture problems (an offset case that still fit in CMSG padding, then an unused fixture local under `-Werror`). Both were corrected in follow-up atomic commits; the subsequent exact-SHA DHCP workflow passed on `18aab817b5347f0764938a85c1efcb159492044e`.
- A subsequent production-source delta rejects `MSG_CTRUNC`; its exact-SHA CI must be used for final verification. Do not infer PASS from the earlier commit.
- Existing L3 evidence remains limited to XY-C1 SHA `4fa575df46523ec0ca94e32df5b62a96a1423df1`, where Build XY-C1, TRX verification and artifact upload passed. This does not validate newer source commits.
- No physical-router L4 validation is established.

## Exact first action for the next GPT

1. Fetch live `main` and Actions for exact source SHA `11c20af2244f0f18465de5103f09511352da84d0`. Inspect the DHCPv6 ancillary regression and the XY-C1 Build/TRX/artifact steps separately; if any job is pending, continue an independent source task rather than waiting.
2. If a check fails, use the exact failing job log and repair the production contract or fixture; do not weaken assertions to green the workflow.
3. If XY-C1 Build is skipped, check the firmware-input detector against `trunk/user/busybox/busybox-1.24.x/libbb/udp_io.c`; that production source change must be classified as a firmware input. Do not treat host-only PASS as L3.
4. After verification, select the next open stability/security defect outside the completed DHCPv6, HTTPD timeout, networkmap, Infosvr and LPRng slices. Keep changes small, tested and atomically committed.
5. Before context exhaustion, update this handoff and `dev_log.md` with the exact current HEAD, first unfinished task, test state and CI URLs.

## Mandatory handoff checkpoint

Mandatory handoff checkpoint: Every session MUST inspect live source baseline, active task, exact-head Actions, validation boundary, blockers and the exact first action against this file. The checkpoint is mandatory; a document edit is conditional. If these facts remain accurate, do not create a no-op handoff commit.

## Documentation anti-churn guard

Recovery is read-only by default. Never commit merely because a GPT has taken over, a recorded SHA is older than live main, CI completed or a conversation is ending. Correct actual validator/governance blockers or materially stale handoff facts only when they would misdirect the next GPT.

## Operating constraints

- Follow `AI_BOOTSTRAP_PROMPT.md` and `AI_DEVELOPMENT_PROTOCOL.md`.
- Only write to `main`. Re-fetch HEAD/tree before every write; create all blobs and one complete tree, then one commit with exact parent and non-forced `update_ref` using `expected_sha`.
- No feature branches, checkpoint branches, PRs, force push, reset/rebase/amend or partial multi-file commits.
- Never idle on PENDING Actions; continue independent work. Separate host L1/L2, firmware L3 and hardware L4 evidence.
- Preserve the frozen backup and GPT Session Rotator. Do not ask the user what to do next.
