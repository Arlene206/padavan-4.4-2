## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; all new development commits belong on `main`.
- Current product-source checkpoint: `719b8b183b5106d0dcaef0520d31dbbfa1871b5e` (`fix(udpxy): clean up failed server context initialization`). The follow-up checker/handoff correction is documentation/test-only and must not be mistaken for a newer firmware-source change.
- Frozen archive: `backup/pre-plugin-overhaul-2026-11-14`, last confirmed at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Preserve it unchanged. Startup branch recovery and legacy PR #1 preservation review were completed once; do not repeat them absent new evidence.
- Legacy PR #1 remains closed and unmerged; its CA trust-store and AliDDNS HMAC work is already ported to main.

## Active task

Complete the UDPXY select/pselect reliability slice, including both descriptor bounds and server-context initialization.

- Descriptor protection landed in `a6c1630ad2f5c0881021ed14fd64b794249f2858`: both `sloop_s.c` and `sloop_p.c` reject listener/statistics descriptors outside `FD_SETSIZE`, and close/compact invalid accepted-client descriptors before any fd-set access. Policy/test/checker are `udpxy_select_fd_policy.h`, `udpxy_select_fd_policy.c`, and `check_udpxy_select_fds.py`.
- The diagnostic newline was corrected in `6ebcdf0e6b9e3044b8c254e4f76250ecc488de21`; exact-head UDPXY run on parent `a246f1314765d9672092534e9789836070dce4ba` passed.
- Server-context lifecycle fix landed in source SHA `719b8b183b5106d0dcaef0520d31dbbfa1871b5e`: `init_server_ctx()` now starts with `-1` descriptor sentinels, rejects allocation-size overflow, and funnels allocation/pipe/fcntl errors through one cleanup path preserving errno. `free_server_ctx()` relinquishes pipe ownership before close and restores sentinels, so repeated cleanup cannot close stdin. Both select-loop callers now check initialization return values and release partial state on listener setup errors; the select loop also frees its accept array on multicast-address parsing failure.
- Production-linked test: `trunk/user/udpxy/src/test/udpxy_server_ctx_init.c` checks successful init/free twice, deterministic allocation-size overflow, and `pipe()` failure under a child `RLIMIT_NOFILE=3`.

## Exact-head CI evidence

For source SHA `719b8b183b5106d0dcaef0520d31dbbfa1871b5e` at the last inspection:

- UDPXY select descriptor bounds regression #46245521269: the descriptor-boundary ASan/UBSan test PASSed; the new production `ctx.c` ASan/UBSan failure-cleanup test PASSed; the final source contract failed because its Python checker searched for the two-character literal `\\n` instead of a function declaration split by an actual newline. This repair changes only those checker literals.
- AI handoff documentation contract #46245521240: FAIL because this handoff lacked the mandatory end-of-session checkpoint section and the exact `## Active task` heading. This repair restores the required handoff checkpoint and cross-session execution mandate.
- XY-C1 Firmware Validation #46245521239: IN_PROGRESS at `Build XY-C1` after the preceding source checks passed. Its Build, TRX verification, and artifact upload must be confirmed against the exact current source SHA; a pending run is not a blocker for independent tasks.
- Process lifecycle inventory #46245521189: PASS.
- MiniUPnP select descriptor bounds regression #46245521198: PASS.
- NVRAM transaction boundary audit #46245521225: IN_PROGRESS at raw userland ioctl/kernel NVRAM API caller audit.

For parent SHA `a246f1314765d9672092534e9789836070dce4ba`, UDPXY regression #46245208715, AI handoff #46245208693, and MiniUPnP select #46245208697 all PASSed. Do not transfer those results to `719b8b1`.

## Verification boundary

- L1: both select and pselect fd-set call paths plus `ctx.c` initialization/cleanup callers were inspected.
- L2: on `719b8b1`, both the FD_SETSIZE policy and production-linked server-context cleanup sanitizer binaries passed. The source checker and AI handoff validation are the two failed gates being repaired in the current follow-up.
- L3: NOT VERIFIED until the exact-current-SHA XY-C1 build, TRX check, and artifact upload all pass.
- L4: NOT VERIFIED; no physical IPTV/router validation is claimed.

## Mandatory handoff checkpoint

Every session MUST inspect the live repository state and compare it with this checkpoint before ending or handing off. Verify the product-source baseline, active task, relevant exact-head Actions, validation boundary, blockers, and exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information and must be reflected when it changes the active gate or the next required action. The checkpoint is mandatory; a document edit is conditional. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit.

# Cross-session execution mandate

Continue the same authorized development task across GPT conversations without asking the user what to do next. For each logical source fix, review callers/error paths, add regression coverage, run relevant tests, then publish one atomic main commit. Create all blobs, one complete Git tree, and one commit before updating `main` with non-forced compare-and-swap using the exact fetched parent SHA. Never force-push, create another development branch, or change the frozen archive. Match every Actions result to its exact `head_sha`; pending checks do not block independent work. Before context exhaustion, finish the safe slice and leave this handoff accurate. Never claim unrun tests, firmware artifacts, or hardware results.

## Exact first action for the next GPT

1. Fetch live `main`; inspect the new exact-head UDPXY and AI handoff runs created by this checker/handoff correction. Confirm the UDPXY production-linked lifecycle test, source contract, and all AI documentation checks.
2. Inspect exact-head XY-C1 #46245521239 (or its replacement run on the new source SHA), specifically `Build XY-C1`, TRX verification, and artifact upload. If pending, proceed with an independent fix rather than waiting.
3. Once UDPXY is fully green, continue the stability rotation with IGMPproxy's actual descriptor owners/callers, as the prior checkpoint found no confirmed committed IGMPproxy fd_set hardening. Do not retread completed LPRng, p910nd, Networkmap, or MiniUPnP slices without a new failing signal.
