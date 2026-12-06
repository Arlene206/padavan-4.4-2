## Current repository state

- Main-only continuous development. Parent before this YAML repair: `2be53aebefcb8a0489a17ffecca9d182ed3cc91e`; this commit repairs the indentation of the duplicated source-order assertions. Fetch live main each time because concurrent GPT sessions can advance it.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only.
- Storage code sequence: safe-remove swapoff errno `1ab8d64921ad7ddeac7e985c7627c3ce0fd45383`; physical eject failure errno `3a7af8c1f8756e3542d3fcef2f57032d88283e50`; per-disk errno `2e80077c41b64f1ce0775be90756d92ffb946996`; wrapper errno across unlock/retry `2872b83a8e8402d5139849c34ca017802e026edd`; safe-remove inventory normalization `91203969c54a8c43c69c39735405db40a439c5f4`; physical-eject swap/partition/mount inventory normalization `8201f145020e1e0b1f4bf44c93ca6643d3fb1744`.
- CI order: exact 9120 storage #47638998915 and HTTPD #47638999014 failed due old assertion requiring unlock before first result test; `2be53aeb` replaced assertion but its embedded Python block had bad YAML indentation, making HTTPD #47639365212 and storage #47639364146 immediately fail with zero jobs. This follow-up replaces the entire region with uniformly YAML-indented Python lines (10 spaces); no source code changed.
- WAN IPoE APCLI fix `8448cac09fc1e2304a167394cc3e5d3826078fbe` host checks WAN route #47637685714, WAN IPv4 #47637685485 and AI #47637685546 PASS. PPP/L2TP UNKNOWN + PDNSD source `9e0898800a92bb920ac9ffa326271b0581752456` L3 VERIFIED by XY-C1 #47636643426. Wireless WDS `e1c9598829175dd731116ad6b4f8bf076d00b4fc` and MLME `7a56680cef167907a6422c32f5e811c8c7427e41` L3 VERIFIED.

## Active task

1. Verify exact-head YAML syntax validator, HTTPD and USB storage hotplug after this indentation repair. Ensure the jobs are nonempty and test both save→unlock→retry→restore contracts.
2. Check exact-SHA XY-C1 Build/TRX/artifact; do not infer L3 from workflow-only changes.
3. While Actions are pending, continue an independent production-source reliability defect and its regression, avoiding duplicate storage inventory work.

## Verification boundary

- Exact 2be53aeb: HTTPD #47639365212 and storage-hotplug #47639364146 failed immediately with zero jobs due malformed embedded YAML indentation; AI handoff #47639366812, YAML validator #47639366825, MiniUPnP UDP #47639366792, 802.1x #47639366876 and MiniUPnP select #47639366873 were in progress at last check.
- This repair's exact-head CI remains pending until fetched. MIPS/uClibc runtime and physical-router L4 NOT VERIFIED.

## Exact first action for next GPT

Fetch live main and exact-head Actions. Inspect YAML validator, HTTPD, USB storage hotplug, AI docs, and XY-C1. Confirm both updated assertions run and pass after parsing. Continue one independent source task if some checks are pending.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and exact-head CI. Record PENDING→PASS/FAIL only when that changes the active task or first action; if all checkpoint facts and the first action are already accurate, make no file change and no commit.

# Cross-session execution mandate

Each logical task must produce one atomic main commit: create all blobs, one complete Git tree, one commit parented to the immediately observed main SHA, then update main with a non-forced expected-SHA compare-and-swap. Never split one logical change into per-file commits, never force-push, and never modify the frozen backup.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result, and CI boundary. Do not stop at analysis or request the user to choose the next task.
