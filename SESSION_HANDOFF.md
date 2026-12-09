# 2026-12-09 — Session handoff: USB modeswitch MBIM descriptor preflight

# Cross-session execution mandate

Recover the repository once, then continue the same authorized engineering task across conversations. Work on `main` only. For each logical change, create all blobs, one complete Git tree and one atomic main commit, then update `main` using `force:false` and `expected_sha` equal to the fetched parent. Validate the exact commit SHA with Actions. Do not wait on pending workflows when independent work is available. Before context exhaustion, complete a safe source slice and leave an accurate first action here. Do not ask the user what to do next.

## Current repository state

- Active branch: `main`; this slice is based on `8fdb9c24f9fac052c65e6d8f68d5087974482667`. Refetch live main before every further write because concurrent sessions can advance it.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable; never modify, delete, rename, merge or use as a workspace.
- Historical `work/*` refs and closed PR #1 are read-only. Development stays on `main`.
- Startup protocol, current main and backup state were recovered once in this session. Do not repeat completed startup audits.
- No local checkout or MIPS cross-toolchain is available. No local C compile, target firmware build or physical-router test is claimed.
- Root `dev_log.md` has approximately 90 dated entries (about 86 KB), below its 384 KiB rotation target and 512 KiB hard limit. `REFACTOR_ROADMAP.md` is near 128 KiB; update only a specific module row when verified status changes.

## Completed engineering and verified results

- USB modeswitch includes bounded config/message parsing and allocation, descriptor-width checks, dispatcher Tcl argument serialization, checked libusb opens, requested VID/PID matching, bounded device-list enumeration and reference cleanup, fail-closed device/config descriptor scans, complete interface alternate-setting preflight before driver detachment, and MBIM match rejection after an already-observed scan error.
- Exact main `723639a2d975c30764feba586de19fd4d5f50307`: USB regression #48271729766 PASS; AI handoff docs #48271729747 PASS; HTTPD #48271729725 PASS; 802.1x #48271729888 PASS; MiniUPnP UDP #48271729776 PASS; MiniUPnP select #48271729908 PASS; MiniUPnP NFQUEUE #48271729739 PASS.
- Commit `8fdb9c24f9fac052c65e6d8f68d5087974482667` added a guard so `findMBIMConfig()` cannot return a later MBIM class hit after an earlier descriptor error. Its C policy binary passed, but USB run #48272756186 failed in the Python checker because the cleanup-order assertion searched for a list release after the terminal error return. The assertion is corrected in this slice.
- AI handoff run #48272756313 failed because the handoff lacked required exact phrases `one atomic main commit` and the top-level `# Cross-session execution mandate`; this handoff now supplies both, as well as the required end-of-session checkpoint heading/wording.
- XY-C1 run #48272756077 was in progress on source SHA `8fdb9c24f9fac052c65e6d8f68d5087974482667` at the last poll. This slice changes production C again; require a fresh exact-source XY-C1 build, TRX verification and artifact upload before claiming L3.
- Earlier production fix `d5a166e9fc023e03c4bd0b8f425e09bad2bbc53f` added complete interface preflight before driver detach; USB #48270777793 PASS. DDNSTO `60d7d13e31eedf2a1fa4c4a308bf2f72b749b340` plus fixture `10d3833abde74925734764f267f21cff34cbe71d`: DDNSTO #48260177231 and Process #48260177245 PASS; XY-C1 #48259889154 Build/TRX/artifact PASS. BusyBox stop semantics `cdafc7dd03a00c6e0804b2a31885e68ab10f0d83`: XY-C1 #48262200657 later PASS.

## Active task

### USB modeswitch: preflight the complete MBIM configuration before class selection

- At parent `8fdb9c24f9fac052c65e6d8f68d5087974482667`, `findMBIMConfig()` validated each `altsetting` array inside the class-search loop. A valid MBIM class on an earlier interface could therefore return the configuration before a malformed later interface in the same configuration was inspected.
- This slice adds a forward declaration for the existing active-config reader and invokes `usb_modeswitch_all_interface_altsettings_are_valid()` across every interface before reading any interface class. An incomplete configuration is freed, marked as a scan error and skipped; no MBIM class can short-circuit the preflight.
- The existing GNU89 ASan/UBSan fixture covers an invalid later interface after a valid first interface. The Python checker now asserts per-config preflight/cleanup precedes the class loop and also corrects the prior guard-order mistake.
- The preceding #48272756186 USB run passed the sanitizer binary but failed the checker ordering expression; the preceding #48272756313 AI docs run failed exact handoff wording. Both are addressed here and need exact-head verification.

## Verification boundary

- GitHub Actions is the executable host-test environment available in this session. No local C compile, MIPS/uClibc runtime, live modem hotplug test or physical-router L4 is claimed.
- L1 source review, L2 host/Actions, L3 product firmware/TRX and L4 physical-router evidence remain separate.
- L3 requires Build XY-C1, TRX verification and artifact upload to pass on the same production-source SHA. A checker-only commit is not firmware evidence.

## Exact first action for the next GPT

Fetch live `main` and every exact-head push Action. Inspect USB # and AI handoff documentation first; diagnose any failure from the job log. Check XY-C1 for this production-source commit and do not claim L3 until Build/TRX/artifact all pass. If the build remains pending, continue independent source work. Then inspect all `libusb_kernel_driver_active()` and `libusb_detach_kernel_driver()` callers; libusb documents `NOT_FOUND` for an already-detached interface, `NO_DEVICE` for disconnect, and `NOT_SUPPORTED` for unsupported platforms. Decide whether existing best-effort handling should remain, using caller semantics and platform compatibility before changing behavior.

## Mandatory handoff checkpoint

Every session must inspect live main, exact-SHA workflow results, frozen backup immutability, root log count/size and whether this first action remains accurate. The checkpoint is mandatory; a document edit is conditional. If all checkpoint facts and the first action remain accurate, leave this file untouched and do not create a no-op commit.
