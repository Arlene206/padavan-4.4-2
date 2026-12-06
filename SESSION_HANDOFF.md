## Current repository state

- Live main at the start of this slice: `05ca3f7ebc51898794e95ff285e185e5dc50c853`. Its previous fix added an explicit Samba passdb trigger, but a source-include audit showed the broader issue: at least 18 other local headers included by `services_stor.c` were also absent from the XY-C1 top-level path filter.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, unchanged/read-only.
- USB NDIS tri-state fix `b91bf4839a9eb12e3d000739567f4fca98e4a7ba`: only ENODEV proves absence; other ioctl failures remain UNKNOWN. Production RC include fix `7f689b47e9e8fe8726726706e4e87fe906d781a3` has exact XY-C1 Build/TRX/artifact PASS; L3 only for that SHA.
- MAC converters: compact `mac_conv()` and colon-form `mac_conv2()` validate raw input before conversion; exact MAC #47675817187 PASS on `1ee420a80e01dfab9fe6e04c12499b25c4fca767`.
- HTTPD NVRAM manual commit now fails closed on unreadable `nvram_manual`; exact HTTPD #47676347673 PASS on `1e7ad965e9663b1cbb66fc77a44ecfca897d8dd3`.
- Samba passdb EINTR cleanup fix `b974f63cebc9ee180b589c197e6f6c5b3f19e287`: bounded eight-interruption retry; ENOENT succeeds; other errors preserved. Samba #47676609759 on b974 and descendant #47676668561 on cf1 both PASS.
- Storage home-link fix `cf1ecf10cc25b0cff80f4f6fbfa926744b2af152`: rejects replacement of unexpected non-symlink `/home/admin` entries. Storage hotplug #47676668648, storage workflow syntax #47676668628, Process #47676668787, HTTPD #47676668644, AI docs #47676668546 and NVRAM raw-path audit #47676668622 PASS. XY-C1 #47676668933 remains at Build XY-C1; TRX/artifact pending.
- Firmware validation coverage finding: the explicit single Samba header path was not enough. A source-include scan of `services_stor.c` found 18 other directly included local headers omitted from the path list (including notify/nvram/process/storage/FTP/Samba policy headers and `switch.h`). The dynamic input detector itself treats production RC headers as build-required, but it cannot do so when an omitted path prevents the workflow from being started.
- This commit replaces the narrow explicit path with `trunk/user/rc/src/**`. The detector still skips the target build for files in `tests/` and builds for production sources; the new regression verifies the wildcard is present, representative production headers classify as firmware inputs, and RC test files stay host-only.
- Exact 05ca XY-C1 #47677017411 was queued/in progress at last poll with the detector test still pending. This commit changes the workflow path filter itself, so its exact-head XY workflow is expected to run and build. Physical router L4 NOT VERIFIED.

## Active task

1. Verify exact-head detector unit tests after broadening the RC source path; ensure production files trigger the build while `tests/` paths remain host-only.
2. Inspect exact-head XY-C1 Build/TRX/artifact, and poll prior cf1 #47676668933 separately.
3. Continue another source-backed reliability defect; main-only atomic commits, backup immutable.

## Verification boundary

- `7f689b47e9e8fe8726726706e4e87fe906d781a3`: XY-C1 #47673931116 Build/TRX/artifact PASS; L3 only for that SHA.
- `1ee420a80e01dfab9fe6e04c12499b25c4fca767`: MAC #47675817187 PASS; its XY-C1 #47675817200 did not complete Build/TRX/artifact at last recorded poll.
- `1e7ad965e9663b1cbb66fc77a44ecfca897d8dd3`: HTTPD #47676347673 PASS; exact XY/NVRAM/Process results are historical/pending as recorded in earlier entries.
- `b974f63cebc9ee180b589c197e6f6c5b3f19e287`: Samba #47676609759 PASS.
- `cf1ecf10cc25b0cff80f4f6fbfa926744b2af152`: Samba #47676668561, storage #47676668648, workflow syntax #47676668628, Process #47676668787, HTTPD #47676668644, AI docs #47676668546 and NVRAM #47676668622 PASS. XY #47676668933 Build in progress, TRX/artifact pending; no L3 claim.
- `05ca3f7ebc51898794e95ff285e185e5dc50c853`: current detector fix added explicit passdb header trigger; exact XY-C1 #47677017411 was pending. The broad RC source trigger in this commit requires new exact-head validation.
- Physical router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and inspect its exact XY-C1 firmware run. Require detector tests to pass, then Build, TRX verification and artifact upload on the same SHA. Confirm the source path wildcard correctly covers RC production headers while host-only test files skip the target build. Poll cf1's prior XY run separately. Continue with a distinct caller-backed reliability defect.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform a handoff checkpoint before ending.
A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

Each logical task must be one atomic main commit: create all blobs, one complete Git tree, one commit parented by the immediately observed main SHA, then update main non-forcibly with expected-SHA compare-and-swap. Never split a multi-file work into partial commits, force-push, modify the frozen backup, or create a development branch or PR.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result and CI status.
