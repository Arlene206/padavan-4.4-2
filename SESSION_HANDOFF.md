# Cross-session execution mandate

## Current repository state

- Live `main` after this atomic change: THIS COMMIT (parent `06c8590ad710f3303b2e24de352fcf1f17ea73f6`).
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only and unchanged.
- The WINS selector-generation fix remains validated: Samba share stability #53181656332 PASS and workflow-size #53181656429 PASS on `f8a9d2fd08ef059bb7e995d97972b421a7c764f8`. Its later failed-hotplug WINS reconciliation fix is on `1752e307a65a8037ed255dc39df4bc23e5d88867`; the follow-up source-contract correction is `06c8590ad710f3303b2e24de352fcf1f17ea73f6`. On exact SHA 06c859, Samba #53183358139, AI docs #53183358106, workflow-size #53183358264, 802.1X #53183358186 and the six MiniUPnP source regressions #53183358220/#53183358158/#53183358155/#53183358270/#53183358096/#53183358198 PASS.
- Exact 06c859 HTTPD #53183358230 was still in progress at last poll. The older XY-C1 firmware validation #53181237335 on product SHA `96f8484a3c6b9e946b1fd769706144b620d25b12` passed Build XY-C1, TRX verification and artifact upload; artifact `18419062395` (13,098,321 bytes). That historical L3 evidence does not transfer to this new source tree.
- No local checkout, target cross-toolchain or physical router is available.

## Active task

### Validate the networkmap coherent ARP configuration snapshot

- `nmap_init()` previously fetched `lan_hwaddr`, `lan_ipaddr_t` and `lan_netmask_t` through three independent `nvram_safe_get()` calls. DHCP lease publication updates the temporary address/netmask as one NVRAM transaction, so networkmap could combine different generations; the safe getters also concealed backend/lock errors as empty values.
- This change replaces those reads with one checked `nvram_transaction`, copies each cached value before the next read, and rejects/clears missing, oversized, read-failed or transaction-release-failed snapshots. A primary read error survives a later release failure.
- Added a GNU89/ASan/UBSan host policy regression for transaction ordering and begin/read/missing/oversize/release errors. Updated both workflow path filters, Makefile dependency and the source contract checker.
- Exact-head Actions for THIS COMMIT are pending. No local host test, new firmware build, or hardware validation is claimed.

## Verification boundary

- The exact product/source commit created here must pass the networkmap signal-stability workflow, including the new ASan/UBSan policy test and `scripts/check_networkmap_signals.py`.
- Existing 96f8484 L3 Build/TRX/artifact success applies only to that older source tree. No current-tree L3 or L4 claim.
- PENDING does not block independent work. Diagnose any FAIL from its complete job log.

## Exact first action for the next GPT

1. Fetch push Actions for THIS COMMIT and verify networkmap policy regression, source-contract checker and workflow-size guard. For FAIL, inspect full job logs, fix and commit one atomic follow-up.
2. Reconcile the HTTPD run #53183358230 on parent `06c8590ad710f3303b2e24de352fcf1f17ea73f6` and inspect any still-pending exact-SHA workflow from the 1752 WINS source fix.
3. Continue a caller-backed P1 service-lifecycle/network-state defect outside the already closed WINS, iNIC and MAN snapshot slices. Keep the frozen backup unchanged.

## Mandatory handoff checkpoint

Before context exhaustion, finish the active safe slice, verify its exact commit SHA and relevant Actions, and leave the next task explicit. Inspect live `main` and exact-head workflows before ending. If no material fact changes, do not create a no-op documentation commit.

## Continuous execution rules

- one atomic main commit: stage all changed blobs in one complete Git tree, create one commit with the current `main` parent, then update `main` using the expected SHA and a non-forced compare-and-swap. Never publish per-file partial commits or force-push.
- Preserve the frozen backup and all historical handoff archives byte-for-byte. PENDING never blocks independent work; never claim tests, firmware artifacts or hardware checks that did not pass.
- The literal phrase `Before context exhaustion` is the mandatory checkpoint trigger.
