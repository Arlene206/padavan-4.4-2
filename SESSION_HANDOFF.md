# Cross-session execution mandate

Continue development on `main`, using one atomic main commit per logical source/test/checker slice. Recover once, then execute. Before context exhaustion, finish the current safe slice and leave an accurate handoff checkpoint. The frozen backup branch is archival and immutable.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Live `main` before this checker correction: `debc7b940bda81ab3761264a52476971739e4d48`; fetch the live ref before every write.
- Main-only development; one full Git tree/commit and non-forced expected-SHA ref update per logical fix.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable.
- PR #1 remains closed/unmerged; its CA trust-store change is on main at `74b66ff960457379518d13c723c44a3515e6a228`.

## Active task

- Latest main before this follow-up: `debc7b940bda81ab3761264a52476971739e4d48`.
- Wireless radio-state workflow fix `d0d4b8be0228ff4512a77ab4f497724240b86b83` updated the guest/M2U inline matchers and the guest fixture paths. Its exact Wireless #52620494513 passed the inline step-9 checker but failed at step 25 in `scripts/check_wireless_radio_control_error.py:304`: this independent checker still expected a semicolon for a test invoked in the `() ||` chain. This follow-up corrects that duplicate matcher; exact-head Actions must verify it.
- Exact d0d4b8b: AI handoff #52620494393, workflow-size #52620494362, HTTPD #52620494522, 802.1x #52620494353, MiniUPnP network/lease #52620494482, UDP #52620494694, NFQUEUE #52620494328, select #52620494405, SSDP #52620494391 and options #52620494413 PASS. XY-C1 #52620494538 was IN_PROGRESS at last poll.
- IPv6 caller-ordering fix is on main at `427451dd978f811feeb4530c4e04b98cf59d290a`; all ten GNU89/Werror/ASan/UBSan compile/run steps passed there, including the new LAN snapshot-before-global-flush regression. Integration checker failed only due over-escaped newline markers; corrected in `debc7b940bda81ab3761264a52476971739e4d48`. Exact-head IPv6 results for debc7b9 must be checked.
- On exact 427451d, AI #52620359348, DNSMasq #52620359277, 802.1x #52620359359, MiniUPnP options #52620359247, select #52620359300, UDP #52620359321, SSDP #52620359302, NFQUEUE #52620359382, network/lease #52620359402, AP/router #52620359281, Firewall Startup #52620359449, WAN DHCP callback #52620359368 and Process inventory #52620359270 passed. WAN route #52620359353 failed at final integration checker line 1355; inspect as an independent stale checker/runtime issue. XY-C1 #52620359278, DBDC #52620359367, Process lifecycle #52620359442 and NVRAM #52620359316 were IN_PROGRESS at last poll.
- Firmware L3 remains verified only for product SHA `c86ccbbe267760d2a9b9b84407f810a07dcacc8c`; the IPv6 source change needs same-source XY-C1 Build/TRX/artifact. Physical-router L4 NOT VERIFIED.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains unchanged at `72f4f157a084f8184b9597ca5bf334b8080e5807`; PR #1 remains closed/unmerged.

## Exact first action for the next GPT

1. Verify exact-head Actions for this follow-up and the queued parent `d0d4b8b`; both Wireless radio-state inline checker and `check_wireless_radio_control_error.py` must pass.
2. Verify `debc7b9` IPv6 service-type exact-head result; the new callback regression passed on 427451d, and checker newline/tab escapes were repaired separately.
3. Diagnose WAN route #52620359353 at line 1355 from its full job context, then continue bounded network/wireless review. L3 is verified only for `c86ccbbe267760d2a9b9b84407f810a07dcacc8c`; physical-router L4 remains NOT VERIFIED. Preserve the backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. At each session end inspect the live repository state, exact-head Actions, blockers, and first actionable next step. A documentation edit is conditional on a material state change.

## Required execution rules

- Every logical fix is one atomic main commit assembled from a complete Git tree and advanced with a non-forced expected-SHA update.
- Modify source, add a meaningful regression, test, commit atomically, and inspect Actions attached to that exact SHA. PENDING does not block independent work.
- Never force-push, create a development branch/PR, or write the frozen backup branch.
- Do not claim tests, commits, builds, firmware artifacts, or hardware checks that were not actually completed.
