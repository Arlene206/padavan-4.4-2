## Current repository state

- Main-only continuous development. This commit is based on the immediately observed main SHA `da353116f933791018a978ef03eca50d3d7ee4cc`; fetch live main before the next write.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only.
- Production MTD source SHA `55d633c50c3ef380fa723e435a5746e1bbcc9239`: Flash MTD #47654922934 PASS (GNU89/ASan/UBSan ioctl/open/absolute-seek regressions and source contract), shared-stdio #47654922918 PASS, Process lifecycle #47654922969 PASS.
- Exact head `da353116f933791018a978ef03eca50d3d7ee4cc`: EEPROM MTD #47655252205 PASS after the checker was aligned with the shared absolute-seek helper; AI handoff #47655252194 PASS; MiniUPnP select #47655252181, NFQUEUE #47655252207, UDP #47655252208 and 802.1x #47655252209 PASS.
- AliDDNS target BusyBox 1.24 `mv -T`/exact-rename contract #47654665763 PASS; injected retry-lock symlink race/lifecycle #47653083753 PASS.
- XY-C1 #47654923041 for production source `55d633c50c3ef380fa723e435a5746e1bbcc9239` is still IN_PROGRESS at Build XY-C1; TRX verification and artifact upload remain pending. No firmware L3 claim.
- HTTPD authentication/security run #47655252210 was IN_PROGRESS on exact head `da353116f933791018a978ef03eca50d3d7ee4cc` at last poll.
- Physical-router L4 remains NOT VERIFIED.

## Active task

1. Verify this commit's exact-head Flash MTD workflow. Its source contract now checks that all MTD production/helper/test/checker paths remain in both push and pull_request filters.
2. Continue polling XY-C1 #47654923041 through Build, TRX verification and artifact upload; require all to PASS on its exact production-source tree before L3.
3. Poll HTTPD #47655252210 and inspect any failure from the exact job log. Keep the frozen backup read-only.

## Verification boundary

- MTD production source `55d633c50c3ef380fa723e435a5746e1bbcc9239`: Flash MTD #47654922934 PASS; shared-stdio #47654922918 PASS; Process lifecycle #47654922969 PASS.
- EEPROM MTD #47655252205 PASS and AI handoff #47655252194 PASS on exact head `da353116f933791018a978ef03eca50d3d7ee4cc`.
- AliDDNS BusyBox target compatibility #47654665763 PASS; retry-lock lifecycle #47653083753 PASS.
- XY-C1 #47654923041 remains IN_PROGRESS at Build; TRX/artifact pending. HTTPD #47655252210 was IN_PROGRESS at last poll.
- Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and confirm backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`. First inspect the new exact-head Flash MTD run for the push/pull_request path-filter contract. Then poll XY-C1 #47654923041 through Build, TRX verification and artifact upload; no L3 until all three pass on the production-source SHA. Check HTTPD #47655252210 for completion or inspect its failure log. Physical-router L4 NOT VERIFIED.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform an end-of-session accuracy checkpoint against live main, branches and exact-SHA Actions before ending.
Every session MUST inspect the live repository state and exact-head Actions; record relevant PENDING to PASS/FAIL changes.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

Each logical task must produce one atomic main commit: create all blobs, one complete Git tree, one commit parented to the immediately observed main SHA, then update main with a non-forced expected-SHA compare-and-swap. Never split one logical change into per-file commits, never force-push and never modify the frozen backup.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result and CI boundary. Do not stop at analysis or ask the user to choose the next task.