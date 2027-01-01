# Cross-session execution mandate

## Current repository state

- Live `main` after this atomic change: THIS COMMIT (parent `06c8590ad710f3303b2e24de352fcf1f17ea73f6`).
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only and unchanged.
- The WINS selector-generation fix remains validated: Samba share stability #53181656332 PASS and workflow-size #53181656429 PASS on `f8a9d2fd08ef059bb7e995d97972b421a7c764f8`. Its later failed-hotplug WINS reconciliation fix is on `1752e307a65a8037ed255dc39df4bc23e5d88867`; the follow-up source-contract correction is `06c8590ad710f3303b2e24de352fcf1f17ea73f6`. On exact SHA 06c859, Samba #53183358139, AI docs #53183358106, workflow-size #53183358264, 802.1X #53183358186 and the six MiniUPnP source regressions #53183358220/#53183358158/#53183358155/#53183358270/#53183358096/#53183358198 PASS.
- Exact 06c859 HTTPD #53183358230 subsequently PASS. On exact SHA b538679, networkmap signal/lifecycle #53183573661 PASS (including the GNU89 ARP snapshot regression and source checker), workflow-size #53183573627 PASS, process lifecycle #53183573753 PASS, HTTPD #53183573601 PASS, 802.1X #53183573623 PASS and six MiniUPnP regressions #53183573619/#53183573626/#53183573653/#53183573655/#53183573658/#53183573687 PASS. AI handoff docs #53183573689 FAIL only because the exact accuracy-checkpoint sentence was missing; this commit restores it. XY-C1 #53183573710 and NVRAM transaction audit #53183573633 were still in progress at last poll. The older XY-C1 firmware validation #53181237335 on product SHA `96f8484a3c6b9e946b1fd769706144b620d25b12` passed Build XY-C1, TRX verification and artifact upload; artifact `18419062395` (13,098,321 bytes). That historical L3 evidence does not transfer to this new source tree.
- Storage hotplug #53183103293 on product SHA 1752e307 completed FAIL after its tests passed: the inline source checker still expected the removed samba_nmbd_presence_may_have_changed() gate instead of samba_nmbd_dhcp_refresh_required(before, after, service_status). This commit updates that stale source contract. The matching Samba checker failure was corrected at 06c859, where Samba #53183358139 PASS.
- No local checkout, target cross-toolchain or physical router is available; a local clone attempt failed because this container could not resolve github.com.

## Active task

### Serialize manual Wi-Fi/guest transitions with PID 1

- `rc` applets (`radio2_*`/`radio5_*`) and the separate `gpio_btn` process previously called `manual_toggle_radio_*`, `manual_change_radio_*` and guest control functions directly. Those operations can restart a shared wireless driver or change guest bridge/isolation state while PID 1 is processing scheduled radio/guest controls or a full band restart. This created cross-process interleaving outside the serialized notification queue.
- This change makes every manual radio power/enable/guest action enqueue a dedicated `notify_rc_status()` event. PID 1 performs the existing checked operation and merges its result into the queue's incomplete marker. GPIO actions use the same path. The wireless source-contract workflow verifies all applet aliases, GPIO mappings, event branches and result propagation.
- Exact-head wireless-radio-state Actions are pending; local host tests are unavailable because the container cannot resolve github.com.

### Validate the networkmap coherent ARP configuration snapshot

- `nmap_init()` previously fetched `lan_hwaddr`, `lan_ipaddr_t` and `lan_netmask_t` through three independent `nvram_safe_get()` calls. DHCP lease publication updates the temporary address/netmask as one NVRAM transaction, so networkmap could combine different generations; the safe getters also concealed backend/lock errors as empty values.
- This change replaces those reads with one checked `nvram_transaction`, copies each cached value before the next read, and rejects/clears missing, oversized, read-failed or transaction-release-failed snapshots. A primary read error survives a later release failure.
- Added a GNU89/ASan/UBSan host policy regression for transaction ordering and begin/read/missing/oversize/release errors. Updated both workflow path filters, Makefile dependency and the source contract checker.
- Exact-head networkmap workflow #53183573661 PASS, including the GNU89 ARP snapshot policy test and source checker; workflow-size #53183573627 PASS. AI handoff docs #53183842368 and storage hotplug #53183842350 PASS on af76; the exact checkpoint wording and stale WINS helper assertion are repaired. Process lifecycle #53183573753, HTTPD #53183842354, 802.1X #53183842188 and six MiniUPnP workflows #53183842261/#53183842306/#53183842259/#53183842314/#53183842348/#53183842256 PASS. XY-C1 #53183842383 completed success but its firmware Build, TRX verification and artifact upload were all SKIPPED (host-only run); NVRAM audit #53183573633 PASS on b538. No current-source L3 artifact or L4 hardware validation is claimed.

## Verification boundary

- The exact product/source commit created here must pass the networkmap signal-stability workflow, including the new ASan/UBSan policy test and `scripts/check_networkmap_signals.py`.
- Existing 96f8484 L3 Build/TRX/artifact success applies only to that older source tree. No current-tree L3 or L4 claim.
- PENDING does not block independent work. Diagnose any FAIL from its complete job log.

## Exact first action for the next GPT

1. Check the exact wireless-radio-state Actions for THIS COMMIT, especially the enhanced `check_rc_service_alias_dispatch.py`; diagnose any FAIL from the complete job log and repair with one atomic follow-up.
2. Confirm live `main` and the frozen backup ref before the next write; do not repeat bootstrap or completed audits.
3. Continue a caller-backed P1 service-lifecycle/network-state defect outside the already closed WINS, iNIC, MAN and networkmap slices. Keep the frozen backup unchanged.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion, finish the active safe slice, verify its exact commit SHA and relevant Actions, and leave the next task explicit. Inspect live `main` and exact-head workflows before ending. If no material fact changes, do not create a no-op documentation commit.

## Continuous execution rules

- one atomic main commit: stage all changed blobs in one complete Git tree, create one commit with the current `main` parent, then update `main` using the expected SHA and a non-forced compare-and-swap. Never publish per-file partial commits or force-push.
- Preserve the frozen backup and all historical handoff archives byte-for-byte. PENDING never blocks independent work; never claim tests, firmware artifacts or hardware checks that did not pass.
- The literal phrase `Before context exhaustion` is the mandatory checkpoint trigger.
