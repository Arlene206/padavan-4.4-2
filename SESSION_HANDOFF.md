# 2026-12-09 — Session handoff: USB modeswitch scan safety

## Cross-session execution mandate

Recover the repository once, then continue the same authorized engineering task across conversations. Work on `main` only. For each logical change, create all blobs, one complete Git tree and one commit, then update `main` with `force:false` and `expected_sha` equal to the fetched parent. Validate the exact commit SHA with Actions. Do not wait on a pending workflow when independent work is available. Before context exhaustion, complete a safe slice and leave an accurate next action here. Do not ask the user what to do next.

## Current repository state

- Main at the start of this checkpoint: `723639a2d975c30764feba586de19fd4d5f50307`. This handoff update will add one documentation-only descendant; product source is unchanged by that checkpoint.
- The product-source tree included in the current main is already present at `1253e846d41ff7b6e93c4508904a757075cb90c4`. The only changes after that source/test baseline are the Python checker correction and this handoff checkpoint.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Immutable: do not modify, delete, rename, merge, or use it as a workspace.
- Historical `work/*` refs and closed PR #1 remain read-only. Keep all new development on `main`.
- Startup protocol, frozen backup state, roadmap, handoff and current root log were recovered once in this session. Do not repeat completed startup audits.
- No local checkout or MIPS cross-toolchain is available in this session. No local firmware build, router test or physical-hardware result is claimed.
- Root `dev_log.md` is approximately 85 KB with 89 dated entries, below its 384 KiB rotation target and 512 KiB hard limit. Do not rotate it yet. `REFACTOR_ROADMAP.md` is approximately 127 KB; update only a specific module row when verified status materially changes.

## Completed engineering this session

### USB modeswitch dispatcher and descriptor handling

- `dffadf77ad218a82d22f36f7def05c4a189d8dde`: addressed raw `argv` interpolation into Tcl brace syntax in `dispatcher.c`. Added bounded `\\xHH` list-element serialization, worst-case buffer sizing, fail-closed argument-limit handling, accepted-argument counting and interpreter failure cleanup. Tcl command-injection payload was reproduced locally with `tclsh`. Follow-ups `b74b2759d78d995db45786c8c0edcb45743423d0` and `3f1912af97418aa0b6b4e6fddb86e0d8779017b2` corrected generated Tcl newline escapes and a static checker regex. The Padavan package Makefile does not build the dispatcher in this tree; do not claim this dispatcher is built into the firmware unless integration is separately implemented and validated.
- The descriptor/MBIM hardening chain includes `c6243a5fff1cbeecc826b7c3985ef66d7283e480`, `2401a4895a640c2151a9a77e888b688914322c2e`, `eb32d423f7668687c842045a2fd5ab28248b1d56`, `286c399d422094f4d9e509a99b80e6f77a4a5dec`, `79db4a34cce349559432c4d3b77061714bfa6835`, `3be2c9460507636c4e310b47d61d13ae21361823`, `7b3a051f439c47eb5e576c0e4554e68d8427208b`, `840c38da6910b956f76e4cc1a1f663610610f6be`, `8e2d579b98c058e7564090a6cde8752fa57f6237`, `4d75beac2cb10d0bf7262b34cf83d972ac39e928`, `5ae2d1e6cbd664f1417d2bb0ea8422a2322ba034`, `40658e33efd6bf2b517aedb89c1ade71db06300f`, `d5a166e9fc023e03c4bd0b8f425e09bad2bbc53f`, `5da384c4c9d2853158c60d0dc475a3df0144adb2`, and `03fd14195dd80e1633e5d9a120e2aeb38bcbca3e`. They cover checked device/config descriptors, signed alternate-setting counts, independent bounded MBIM device/interface iteration, mandatory VID/PID matching in default mode, device-list reference cleanup, complete interface preflight before driver detach, and fail-closed scan errors.
- `4d75beac...` fixes a repeated `libusb_get_device_list()` leak in `search_devices()`: count-bounded enumeration, an explicit reference retained for the selected device, freeing the enumeration list, releasing the previous selection on replacement, and releasing the final reference in `close_all()`.
- `840c38da...` fixes the shared outer/inner MBIM loop index and uses count-bounded independent indices. `8e2d579b...` also ensures MBIM search always matches requested VID/PID; bus/address filtering is additionally applied only in bus/device mode.
- `d5a166e9...` preflights every interface and alternate-setting array before any driver-detach side effect. `5da384c4...` changes failed device descriptor scans into the distinct `USB_MODESWITCH_DEVICE_SCAN_ERROR` result. All four callers (initial target count, default lookup, Sony re-enumeration and post-switch recount) abort instead of treating an incomplete scan as a valid no-match; bus/device mode filters unrelated devices before descriptor queries.
- `03fd1419...` extends fail-closed behavior to failed or malformed target-class configuration descriptors and missing first alternate-setting data. A negative libusb status is preserved; malformed successful output maps to the libusb OTHER status value (`-99`). The associated C policy test covers the synthesized status.
- Related host-test/source-checker fixes are in `7b3a051f...`, `3f1912af...`, `2e7f83da...`, `5ae2d1e6...`, `40658e33...`, `1253e846...`, and `723639a2...`. Do not mistake a checker-only commit for a new production-source change.

### Other historical milestones retained

- DDNSTO process identity hardening: `60d7d13e31eedf2a1fa4c4a308bf2f72b749b340` plus `10d3833abde74925734764f267f21cff34cbe71d`; DDNSTO lifecycle #48260177231 and process inventory #48260177245 passed. XY-C1 #48259889154 passed Build/TRX/artifact on that older source tree.
- BusyBox start-stop-daemon partial-stop semantics fix: `cdafc7dd03a00c6e0804b2a31885e68ab10f0d83`; the old XY-C1 run #48262200657 was later confirmed PASS. That task is historical, not the current active task.
- Older source verification and physical-hardware evidence boundaries remain in `dev_log.md` and `REFACTOR_ROADMAP.md`.

## Exact validation status

- Latest main SHA at checkpoint: `723639a2d975c30764feba586de19fd4d5f50307`.
- Exact-head USB modeswitch regression #48271729766: **PASS**.
- Exact-head AI handoff documentation contract #48271729747: **PASS**.
- Exact-head HTTPD #48271729725, 802.1x #48271729888, MiniUPnP UDP #48271729776, MiniUPnP select #48271729908 and MiniUPnP NFQUEUE #48271729739: **PASS**.
- XY-C1 firmware validation #48271617647 on `1253e846d41ff7b6e93c4508904a757075cb90c4`: **PENDING** at last poll. All displayed host regression/setup steps had passed; `Build XY-C1` was in progress, while `Verify TRX output` and artifact upload were pending. The later main descendant `723639a2...` changes only the checker and log, not product firmware inputs, so this run covers the same product-source tree. Do not claim L3 until Build, TRX verification and artifact upload all complete successfully.
- USB regression #48271462536 on `03fd1419...` failed in the Python checker because a new source-slice assertion referenced `search_devices_start` before assignment. The host GNU89/ASan/UBSan policy binary passed. Checker anchor was corrected in `723639a2...`; exact-head USB #48271729766 now passes. USB #48271617533 on the intermediate `1253e846...` likewise predates that checker correction.
- L1 source review and L2 host/Actions are not L3 firmware validation. No physical router verification (L4) is available.

## Active task and first action for the next GPT

1. Fetch the live `main` SHA and confirm the frozen backup still points to `72f4f157a084f8184b9597ca5bf334b8080e5807`. Then poll XY-C1 run #48271617647: require `Build XY-C1`, `Verify TRX output` and `upload-artifact` all to succeed before recording L3. If it is still pending, continue independent source work instead of waiting.
2. Next source slice: trace the remaining return paths from `libusb_kernel_driver_active()` and `libusb_detach_kernel_driver()` in `detachDrivers()`. Distinguish `LIBUSB_ERROR_NOT_SUPPORTED` from genuine I/O/permission/interface errors, inspect all callers and the new all-interface preflight contract, then decide whether best-effort behavior remains compatibility-required or a failed detach must stop switching. Add tests and static contracts before changing runtime behavior.
3. After that, re-review the active USB modeswitch changes as a whole for resource lifetime and error propagation, and continue with the highest-priority concrete defect in the roadmap.

## Verification boundary and checkpoint rules

- GitHub Actions is the available host regression environment. Do not claim local tests, MIPS/uClibc runtime, image boot, modem hotplug behavior or router L4 without direct evidence.
- L1 = source review; L2 = host regression/Actions; L3 = product firmware build, TRX verification and uploaded artifact on the same production-source tree; L4 = physical-router behavior.
- Refetch main before every write because parallel development can advance it. Never force-push. If expected-SHA update fails, inspect the new head and rebuild on top of it; do not retry with force.
- Keep handoff between 8 and 24 KiB, hard limit 64 KiB, and maintain one active checkpoint. Update only when resumable facts materially change; do not create no-op commits merely to synchronize a SHA.
