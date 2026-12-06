## Current repository state

- Main-only continuous development; concurrent sessions may move main, so fetch live ref and exact-head Actions at every start. Parent before current AliDDNS caller-wiring slice: `9c44e3a5f83bcba7ed403f392f8dc90a61b1a756`; both production retry callers now explicitly enter the bounded retry mode in THIS COMMIT.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only.
- Storage code sequence: safe-remove swapoff errno `1ab8d64921ad7ddeac7e985c7627c3ce0fd45383`; physical eject failure errno `3a7af8c1f8756e3542d3fcef2f57032d88283e50`; per-disk errno `2e80077c41b64f1ce0775be90756d92ffb946996`; wrapper errno across unlock/retry `2872b83a8e8402d5139849c34ca017802e026edd`; safe-remove inventory normalization `91203969c54a8c43c69c39735405db40a439c5f4`; physical-eject swap/partition/mount inventory normalization `8201f145020e1e0b1f4bf44c93ca6643d3fb1744`.
- CI order: exact 9120 storage #47638998915 and HTTPD #47638999014 failed due old assertion requiring unlock before first result test; `2be53aeb` replaced assertion but its embedded Python block had bad YAML indentation, making HTTPD #47639365212 and storage #47639364146 immediately fail with zero jobs. This follow-up replaces the entire region with uniformly YAML-indented Python lines (10 spaces); no source code changed.
- WAN IPoE APCLI fix `8448cac09fc1e2304a167394cc3e5d3826078fbe` host checks WAN route #47637685714, WAN IPv4 #47637685485 and AI #47637685546 PASS. PPP/L2TP UNKNOWN + PDNSD source `9e0898800a92bb920ac9ffa326271b0581752456` L3 VERIFIED by XY-C1 #47636643426. Wireless WDS `e1c9598829175dd731116ad6b4f8bf076d00b4fc` and MLME `7a56680cef167907a6422c32f5e811c8c7427e41` L3 VERIFIED.

## Active task

1. Verify exact-head AliDDNS API transport workflow for retry-counter and production caller-wiring regressions. Confirm both missing-keeper and missing-curl dispatches carry `x`, with normalizer, 19-minute lock/cooldown, and host/source checks passing.
2. Recheck XY-C1 #47640600702 on production source SHA `9c44e3a5f83bcba7ed403f392f8dc90a61b1a756`; it was IN_PROGRESS before Build/TRX/artifact at last inspection. Require Build, TRX verification and artifact upload PASS on one exact production SHA before claiming L3.
3. Continue independent source-backed work if Actions are pending; storage inventory and errno boundaries are covered.

## Verification boundary

- Storage safe-eject/errno history: `2872b83a` wrapper errno snapshot; `278bd8bc` checker fallback correction. Exact `278bd8bc` USB storage hotplug #47639853769 PASS and HTTPD #47639853777 PASS. AI handoff exact `cca3008a` #47639950261 PASS after required governance phrases and heading were restored.
- Exact `9c44e3a5f83bcba7ed403f392f8dc90a61b1a756`: AliDDNS transport #47640600750 PASS (normalizer/corrupt-counter lifecycle and source checker); HTTPD #47640600809 PASS; AI handoff #47640600654 PASS; process inventory #47640600629 PASS; 802.1x #47640600700 PASS; MiniUPnP UDP #47640600688 PASS; NFQUEUE #47640600775 PASS; select bounds #47640600726 PASS. XY-C1 #47640600702 remained IN_PROGRESS, with Build, TRX verification and artifact upload pending at last inspection.
- This caller-wiring commit adds the missing `x` selector to both production retry call sites and runtime dispatch tests. Its exact-head Actions are pending until fetched. MIPS/uClibc runtime and physical router L4 NOT VERIFIED.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only.

## Exact first action for the next GPT

Fetch live main and its exact-head push Actions. Verify the AliDDNS transport workflow for both production retry callers, the corrupt-counter/backoff regression and the source checker. Inspect XY-C1 Build/TRX/artifact on one exact production-source SHA. If any relevant work remains PENDING, continue an independent source-backed task rather than waiting; do not touch the frozen backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and exact-head CI. Record PENDING→PASS/FAIL only when that changes the active task or first action; if all checkpoint facts and the first action are already accurate, make no file change and no commit.

# Cross-session execution mandate

Each logical task must produce one atomic main commit: create all blobs, one complete Git tree, one commit parented to the immediately observed main SHA, then update main with a non-forced expected-SHA compare-and-swap. Never split one logical change into per-file commits, never force-push, and never modify the frozen backup.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result, and CI boundary. Do not stop at analysis or request the user to choose the next task.
