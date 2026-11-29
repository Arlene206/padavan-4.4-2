## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; the only development branch is `main`.
- Parent main SHA for the current source correction: `a246f1314765d9672092534e9789836070dce4ba`. This commit fixes the UDPXY overflow-client diagnostic in both server-loop variants and extends its source contract. Fetch live `main` at takeover.
- Frozen archive: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Its preservation notice was read. Main is 5,823 commits ahead and the backup is one commit ahead of the common base only because it contains its warning file. Never modify or delete the backup.
- Legacy PR #1 is closed and unmerged. Its final discussion records the valid CA trust-store / AliDDNS HMAC work as ported and verified on main. Do not reopen or re-audit that completed preservation task.
- Startup recovery has been completed once for this takeover. Do not repeat it.

## Active engineering task

Complete and close the UDPXY `select()` / `pselect()` descriptor-boundary slice.

- Production guard landed in `a6c1630ad2f5c0881021ed14fd64b794249f2858`: both `trunk/user/udpxy/src/sloop_s.c` and `sloop_p.c` validate the listener and statistics pipe against `FD_SETSIZE`, then close/compact out-of-range accepted clients before constructing the fd set. Shared policy is `udpxy_select_fd_policy.h`.
- The GNU89 ASan/UBSan boundary regression covers -1, 0, FD_SETSIZE-1, FD_SETSIZE, FD_SETSIZE+1 and INT_MAX.
- The source contract initially had two ordering/whitespace mistakes. These are corrected in parent `a246f1314765d9672092534e9789836070dce4ba`; its exact-head UDPXY run now passes. This checkpoint additionally corrects a real logging defect: both loops used a double-backslash C string escape, printing literal `\\n` for dropped accepted clients. The source contract now pins the single escaped newline and rejects the double-escaped regression.

## Exact-head CI evidence

For parent SHA `a246f1314765d9672092534e9789836070dce4ba`:
- UDPXY select descriptor bounds regression #46245208715: PASS.
- AI handoff documentation contract #46245208693: PASS.
- MiniUPnP select descriptor bounds regression #46245208697: PASS.

For ancestor source SHA `a6c1630ad2f5c0881021ed14fd64b794249f2858`:
- XY-C1 Firmware Validation #46244934009: IN_PROGRESS at last inspection, in the cross-build job after all preceding host/source checks passed. This is not current-main validation.
- Earlier UDPXY regression #46244933938 failed on an ordering assertion, corrected in `9b07ffaf`; the later whitespace assertion failure on `9b07ffaf` was corrected in `a246f131`. Do not count either failed run as validation.

The current source correction should trigger XY-C1 because `.github/workflows/xy-c1-firmware-validation.yml` includes `trunk/user/udpxy/**` in its push filter. Verify exact current-main Build, TRX and artifact stages separately.

## Verification boundary

- L1: both production server loops and the source checker were inspected.
- L2: UDPXY sanitizer and source contract PASS on parent SHA `a246f1314765d9672092534e9789836070dce4ba`; the diagnostic-string regression in THIS COMMIT awaits exact-head Actions.
- L3: NOT VERIFIED for the current source until its exact-main XY-C1 Build, TRX verification and artifact upload all pass.
- L4: NOT VERIFIED; no physical IPTV/router test is claimed.

## Exact first action for the next GPT

1. Fetch live `main` and inspect push-triggered Actions for that exact `head_sha`; resolve any UDPXY or AI documentation failure from the first causal step/log.
2. Verify exact-head XY-C1 Build, TRX verification and artifact upload for the diagnostic correction. Do not substitute the still-running ancestor SHA.
3. Once this slice is green, continue the stability rotation with IGMPproxy's actual descriptor owners/callers; the prior handoff did not confirm a committed IGMPproxy fd_set change. Do not repeat completed LPRng, p910nd, Networkmap or MiniUPnP work absent a new failure signal.

