# SESSION HANDOFF

## Current repository state

- Repository: Arlene206/padavan-4.4-2; main parent inspected for this slice: a01a00b901c407dbfabafa00436589e0dc2fbe05. Main-only development.
- Frozen archive branch backup/pre-plugin-overhaul-2026-11-14 remains at 72f4f157a084f8184b9597ca5bf334b8080e5807; sentinel checked previously, do not modify/delete. PR #1 is closed/unmerged historical AliDDNS work.
- Latest parent hardens descriptor inheritance: do not pass BusyBox start-stop-daemon -b/--background through storage_file_ops_exec, because its background path closes extra descriptors. The shared launcher fixture rejects those flags.
- Exact-parent Actions on 69dcd4b0104a50f8109771227877a2f313a40a07: USB storage #47810807871 PASS; storage-file no-follow #47810807802 PASS; process inventory #47810807736 PASS; HTTPD #47810807684 PASS; AP/router mode #47810807780 PASS; NVRAM transaction boundary #47810807731 PASS. XY-C1 #47810807685 was IN_PROGRESS at last inspection.
- On c7ccb26854efabc4560a09e8455faa5090563fd0, Aria process identity, 802.1x, MiniUPnP UDP/select/NFQUEUE, HTTPD, process lifecycle/inventory, storage-file no-follow and AI handoff checks passed. USB #47811720328 failed only at a stale Aria storage source-order assertion; the combined launcher/BusyBox ash checks were skipped. XY-C1 #47811720036 was still in progress at last poll.
- Aria2 1.37.0 configuration supports command event hooks. HTTPS mode selects SVC_ROOT=1; its config is stored on the removable-media tree. The active slice rejects configured hook commands in root mode only, retaining nobody-mode compatibility.
- Filesystem compatibility concern remains: automount uses umask=0 for VFAT/exFAT and NTFS-3G fallback; effective chmod semantics on ANTFS/UFSD are unverified. Keep private-mode checks fail-closed.
- No local MIPS/uClibc toolchain or physical router is available. Do not claim L3/L4 without exact artifact/hardware evidence.

## Historical completed source slice

### Removable-media target publication and service-root pinning

- The C media-link publisher now opens `/media`, the exact mountpoint and the fixed service-directory leaf using `openat(O_NOFOLLOW)` descriptors; it preserves `force_first_valid`, rejects cross-device targets and verifies that the visible target name still resolves to the pinned inode when publishing the compatibility link.
- Transmission validates only the C-managed `/mnt/transmission -> /media/<single-volume>/transmission` link, rejects arbitrary/symlinked volume parents and pins its resolved target on fd 8 for its daemon lifetime.
- Aria implements the equivalent managed-root check for `/mnt/aria`, pins the resolved root on fd 8, and keeps that descriptor inherited by its daemon. Existing Aria lifecycle and root-symlink regression coverage passed on the b4be storage run before its final checker failure.

## Active task

### Align Aria2 RPC authentication parsing with upstream config semantics

- Aria2 1.37.0's `OptionParser::parse` splits each config line at the first '=' and matches the option key exactly; it does not trim leading key whitespace or whitespace before '='. The initial last-value helper was too permissive and could accept ignored lines like ` rpc-secret=fake` or `rpc-secret =fake` as credentials while the effective `rpc-listen-all=true` remained unauthenticated.
- The follow-up now matches exact keys and retains exact values; regressions cover indented secret/user/password credentials and an indented listener override. The previous duplicate-value cases remain.
- Once this exact-head validation passes, continue the Aria per-download/session and runtime RPC path confinement review. Transmission's config/download/incomplete/watch directories are pinned by fd and config-tree leaves are strictly validated; no additional specific defect was confirmed in that slice.

## Verification boundary

- L1: the c7 USB failure was a stale source-order assertion and was repaired in 13119eb0117696bb2e78919e2d7d5ee0337341c3; exact-head USB #47812324899 and process inventory #47812324902 passed. cb340 TLS descriptor/drop-privileges slice failed in the shell fixture because fd 10/11 redirections are not POSIX; this fix switches to fd 5/6 and an explicit keep-fds mode. No local shell execution is available.
- L2: latest parent a01a00b901c407dbfabafa00436589e0dc2fbe05 had USB storage #47814818954 PASS, storage-file follow-up #47814931260 PASS, process inventory #47814931343 PASS, MiniUPnP UDP/NFQUEUE/select #47814931310/#47814931306/#47814931356 PASS, 802.1x #47814931297 PASS, HTTPD #47814931332 PASS, AP/router #47814931270 PASS, AI handoff #47814931454 PASS, XY-C1 host validation #47814931346 PASS (firmware Build/TRX skipped; not L3), and NVRAM transaction audit #47814931398 PASS. Exact SHA 17a595499f58a3fc5f007619b192dd6e6e0abe8d: USB storage #47816195253 PASS (including host sh and BusyBox ash startup tests), storage-file #47816195313 PASS, process inventory #47816195335 and #47816195243 PASS, MiniUPnP UDP/select/NFQUEUE #47816195276/#47816195432/#47816195341 PASS, 802.1x #47816195280 PASS, Aria2 identity #47816195214 PASS, HTTPD #47816195259 PASS, AI handoff #47816195320 PASS. XY-C1 #47816195294 still in progress at last poll (host checks passed; Build XY-C1 active).
- L3: NOT VERIFIED — no complete current MIPS/uClibc firmware/TRX result.
- L4: NOT VERIFIED — no physical router validation.

# Cross-session execution mandate

Recover once, then execute. Use one atomic main commit per logical multi-file slice: create all blobs, one complete Git tree and one parented commit, then update main with `force:false` and `expected_sha` equal to the fetched parent. Never force-push or modify the frozen backup. On PASS continue; on FAIL inspect the job log and repair; on PENDING continue independent work. Do not ask what to do next.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main, frozen backup, relevant exact-head Actions and the active task. Record material changes only; if this handoff remains accurate, do not rewrite it. Before context exhaustion, finish the current safe slice and leave exact source SHA/test/CI status. Never create a docs-only follow-up commit merely to chase completed CI.

## Exact first action for the next GPT

1. Check exact-head Actions for the exact-key RPC parser follow-up, especially USB storage hotplug. All prior 17a gates above were green; XY-C1 #47816195294 was building at last poll, so inspect its final result before treating L3 as verified.
2. Continue Aria per-download/session and runtime RPC path confinement review. The official 1.37.0 parser persists per-download `dir` and accepts `dir` in input/session entries; any confinement needs to preserve supported resume semantics and should not rely on a naive text filter.
3. Revisit Transmission persistence only if a concrete unsafe path or regression is identified. Keep commits atomic on main, use force:false plus expected SHA, and leave the frozen backup untouched.
