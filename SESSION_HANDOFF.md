## Current repository state

- Main-only continuous development; concurrent sessions may move main, so fetch the live ref and exact-head Actions at every start. Parent before the current AliDDNS retry-counter slice: `cca3008a3ce179350244126c59d620e2336ecb81`; the bounded retry-counter normalization and its host/source regressions are committed in THIS COMMIT.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only.
- Storage code sequence: safe-remove swapoff errno `1ab8d64921ad7ddeac7e985c7627c3ce0fd45383`; physical eject failure errno `3a7af8c1f8756e3542d3fcef2f57032d88283e50`; per-disk errno `2e80077c41b64f1ce0775be90756d92ffb946996`; wrapper errno across unlock/retry `2872b83a8e8402d5139849c34ca017802e026edd`; safe-remove inventory normalization `91203969c54a8c43c69c39735405db40a439c5f4`; physical-eject swap/partition/mount inventory normalization `8201f145020e1e0b1f4bf44c93ca6643d3fb1744`.
- CI order: exact 9120 storage #47638998915 and HTTPD #47638999014 failed due old assertion requiring unlock before first result test; `2be53aeb` replaced assertion but its embedded Python block had bad YAML indentation, making HTTPD #47639365212 and storage #47639364146 immediately fail with zero jobs. This follow-up replaces the entire region with uniformly YAML-indented Python lines (10 spaces); no source code changed.
- WAN IPoE APCLI fix `8448cac09fc1e2304a167394cc3e5d3826078fbe` host checks WAN route #47637685714, WAN IPv4 #47637685485 and AI #47637685546 PASS. PPP/L2TP UNKNOWN + PDNSD source `9e0898800a92bb920ac9ffa326271b0581752456` L3 VERIFIED by XY-C1 #47636643426. Wireless WDS `e1c9598829175dd731116ad6b4f8bf076d00b4fc` and MLME `7a56680cef167907a6422c32f5e811c8c7427e41` L3 VERIFIED.

## Active task

1. Verify the exact-head AliDDNS API transport workflow for the corrupt retry-counter regression: shell syntax, lifecycle host test, source checker, and the new end-to-end backoff case must PASS.
2. Recheck XY-C1 #47639227121 on production source SHA `8201f145020e1e0b1f4bf44c93ca6643d3fb1744`; the host policy steps passed, but Build/TRX/artifact were still pending at last inspection. Do not claim L3 without all three succeeding on that same production source.
3. Continue another source-backed reliability slice if exact Actions are pending; storage inventory and errno boundaries are already covered.

## Verification boundary

- Exact storage correction parent `278bd8bc0058d6c80c307f1626e23fb546a38020`: USB storage hotplug #47639853769 PASS, HTTPD #47639853777 PASS. The earlier YAML failures were repaired by `736ee48b`; AI handoff required the literal checkpoint and atomic-commit clauses and exact first-action heading, all restored by `cca3008a3ce179350244126c59d620e2336ecb81`; AI handoff #47639950261 PASS on cca.
- The XY-C1 run for production source `8201f145020e1e0b1f4bf44c93ca6643d3fb1744` is #47639227121 (run #5461). All enumerated host/source-policy steps passed, including storage/inventory checks, but Build was still IN_PROGRESS and TRX verification/artifact upload had not completed at last inspection. The later XY run #47639853826 on checker/docs-only `278bd8bc` skipped firmware Build/TRX/artifact after its production-input detector; do not use it as firmware L3 evidence. MIPS/uClibc runtime and physical-router L4 NOT VERIFIED.
- The AliDDNS retry-counter source/test/checker changes in THIS COMMIT have no exact-head result yet. The parent cca AliDDNS workflow was not triggered by the preceding docs-only corrections; this new slice changes tracked paths and should trigger it.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only.

## Exact first action for the next GPT

Fetch live main and exact-head push Actions for the current SHA. Inspect the AliDDNS API transport run and confirm shell syntax, lifecycle regression, corrupt retry-counter cooldown test, and final source checker all pass. Recheck XY-C1 #47639227121 on production SHA 8201; require Build, TRX verification and artifact upload PASS on that same SHA before L3. If any are PENDING, continue another independent source-backed task instead of waiting. Do not touch the frozen backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and exact-head CI. Record PENDING→PASS/FAIL only when that changes the active task or first action; if all checkpoint facts and the first action are already accurate, make no file change and no commit.

# Cross-session execution mandate

Each logical task must produce one atomic main commit: create all blobs, one complete Git tree, one commit parented to the immediately observed main SHA, then update main with a non-forced expected-SHA compare-and-swap. Never split one logical change into per-file commits, never force-push, and never modify the frozen backup.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result, and CI boundary. Do not stop at analysis or request the user to choose the next task.
