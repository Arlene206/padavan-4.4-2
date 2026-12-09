# 2026-12-09 — Session handoff: USB modeswitch MBIM fail-closed follow-up

## Cross-session execution mandate

Recover the repository once, then continue the same authorized engineering task across conversations. Work on `main` only. For each logical change, create all blobs, one complete Git tree and one commit, then update `main` with `force:false` and `expected_sha` equal to the fetched parent. Validate the exact commit SHA with Actions. Do not wait on a pending workflow when independent work is available. Before context exhaustion, complete a safe slice and leave an accurate next action here. Do not ask the user what to do next.

## Current repository state

- Active branch: `main`; this logical slice is based on `96ad1d6acb1f94c8edd3de52fb3e076f1dbfe173`. Fetch live main before each subsequent write because concurrent changes may advance it.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable; never modify, delete, rename, merge or use as a workspace.
- Historical `work/*` refs and closed PR #1 remain read-only. Development and validation stay on `main` only.
- Startup protocol, current main state and frozen backup were recovered once in this session. Do not repeat completed startup audits.
- No local checkout or MIPS cross-toolchain is available. No local C build, target firmware build or physical-router test is claimed.
- Root `dev_log.md` has 89 dated entries and is approximately 85 KB, below its 384 KiB rotation target and 512 KiB hard limit. `REFACTOR_ROADMAP.md` is approximately 127 KB; update only a specific module row when a material verified status changes.

## Completed engineering and verified results

- USB modeswitch now includes bounded config/message parsing and allocation, descriptor-width checks, dispatcher Tcl argument serialization, checked libusb opens, requested VID/PID matching, bounded device-list enumeration and reference cleanup, fail-closed device/config descriptor scans, and complete interface alternate-setting preflight before driver detachment.
- Exact main `723639a2d975c30764feba586de19fd4d5f50307`: USB argument regression #48271729766 PASS; AI handoff docs #48271729747 PASS; HTTPD #48271729725 PASS; 802.1x #48271729888 PASS; MiniUPnP UDP #48271729776 PASS; MiniUPnP select #48271729908 PASS; MiniUPnP NFQUEUE #48271729739 PASS.
- USB #48271462536 on `03fd14195dd80e1633e5d9a120e2aeb38bcbca3e` failed only because the checker referenced `search_devices_start` before its declaration; the GNU89 ASan/UBSan policy binary passed. The checker was fixed on a descendant and exact-head USB #48271729766 passed.
- XY-C1 #48271462534 on production-source SHA `03fd14195dd80e1633e5d9a120e2aeb38bcbca3e` was still in progress at the last poll: detector passed, Build XY-C1 in progress, TRX verification and artifact upload pending. XY-C1 #48271617647 belongs to the older product-source SHA `1253e846d41ff7b6e93c4508904a757075cb90c4`. Do not claim L3 until Build, TRX verification and artifact upload all succeed on one exact production-source tree.
- Earlier source slices: `d5a166e9fc023e03c4bd0b8f425e09bad2bbc53f` adds full-interface driver-detach preflight; exact USB #48270777793 PASS. DDNSTO identity/race fix `60d7d13e31eedf2a1fa4c4a308bf2f72b749b340` plus fixture `10d3833abde74925734764f267f21cff34cbe71d`: DDNSTO #48260177231 and Process #48260177245 PASS; XY-C1 #48259889154 Build/TRX/artifact PASS. BusyBox start-stop-daemon partial-stop semantics fix `cdafc7dd03a00c6e0804b2a31885e68ab10f0d83`: XY-C1 #48262200657 later PASS.

## Active task

### USB modeswitch: require a complete scan before accepting an MBIM configuration

- At parent `96ad1d6acb1f94c8edd3de52fb3e076f1dbfe173`, `findMBIMConfig()` accumulated `scan_error` for failed device/configuration descriptor reads and malformed interface alternate-setting arrays. However, a later valid MBIM class hit returned `result_config` immediately and bypassed the final scan-error check. A partially observed enumeration could therefore be reported as success.
- This slice adds `usb_modeswitch_mbim_match_allowed(scan_error)`. The class-hit path frees the active configuration, then returns `USB_MODESWITCH_MBIM_SCAN_ERROR` if any earlier scan error exists; only a clean scan returns the matching configuration.
- The GNU89 policy regression covers clean and incomplete scan states. The Python source contract pins descriptor/list cleanup and error return before the success return.
- The immediately preceding AI handoff documentation run #48272445400 failed because the updated handoff omitted the exact required checkpoint phrase. This handoff restores the required `Mandatory handoff checkpoint` heading and `The checkpoint is mandatory; a document edit is conditional.` wording; exact-head AI docs must be verified again.

## Verification boundary

- GitHub Actions host tests are the available executable host environment. No local C compile, MIPS/uClibc runtime, live modem hotplug test or physical-router L4 is claimed.
- L1 source review, L2 host/Actions, L3 production firmware/TRX and L4 physical-router evidence are distinct.
- Checker-only descendants do not replace the matching product-source XY-C1 run. L3 requires Build, TRX verification and artifact upload to succeed on the same production-source SHA.

## Exact first action for the next GPT

Fetch live `main` and every push Action attached to its exact SHA. Inspect the USB job first and repair any failure from its job log; inspect AI handoff docs too because the prior documentation run failed on a missing exact phrase. Check XY-C1 #48271462534 for Build/TRX/artifact completion on production-source SHA `03fd14195dd80e1633e5d9a120e2aeb38bcbca3e`; this new MBIM C change requires its own exact-source XY-C1 run. If a build remains pending, continue independent source work. Next, trace every `libusb_kernel_driver_active()` and `libusb_detach_kernel_driver()` caller before deciding whether non-`LIBUSB_ERROR_NOT_SUPPORTED` errors retain legacy best-effort behavior or must abort switching.

## Mandatory handoff checkpoint

Every session must inspect the live main head, exact-SHA workflow results, frozen backup immutability, root log entry count/size and whether this handoff states the real next action. The checkpoint is mandatory; a document edit is conditional. If all checkpoint facts and the first action are already accurate, leave this handoff untouched and do not create a no-op commit.
