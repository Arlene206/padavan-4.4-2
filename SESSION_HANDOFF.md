# 2026-12-09 — Session handoff: USB modeswitch interface preflight

# Cross-session execution mandate

Recover once, then continue the same authorized engineering task across conversations. Use one atomic main commit per logical slice: create all blobs, one complete tree and one commit, then update main with a non-forced expected-SHA compare-and-swap. Inspect exact-head Actions, continue independent tasks while checks are pending, and finish a safe slice before context exhaustion. Before context exhaustion, leave an accurate first action and verification record. Do not ask the user what to do next.

## Current repository state

- Active branch: `main`; this slice is based on `40658e33efd6bf2b517aedb89c1ade71db06300f`. Refetch live main before every subsequent write because parallel development can advance it during a session.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable; never modify, delete, rename, merge, or use as a workspace.
- Historical `work/*` refs and closed PR #1 remain read-only. Development and validation stay on `main` only.
- Startup protocol, frozen backup, roadmap, handoff and current log were recovered once in this session. Do not repeat completed startup audits.
- No local checkout or MIPS cross-toolchain is available; no local C compile, firmware build or router test is claimed.
- The roadmap is near its size ceiling. Update only a specific module row when a material verified status changes; avoid broad rewrites.

## Completed engineering and verified results

- USB modeswitch chain before this slice includes bounded config-line and message parsing/allocation, descriptor-width checks, safe dispatcher Tcl serialization, checked libusb opens, descriptor-array validation, checked MBIM scans with requested VID/PID matching, and release of repeated libusb device-list references.
- Main `40658e33efd6bf2b517aedb89c1ade71db06300f` USB host regression #48270293699 PASS. The previous checker failures #48269878847 and #48270138265 were caused by an obsolete static assertion expecting the old sentinel-based device-list acquisition; the GNU89 ASan/UBSan C policy binary passed both times. The assertion was updated and current parent check passed. XY-C1 #48270138276 was still building at the last poll for the unchanged production-source tree; inspect it again, and do not infer L3 until Build, TRX verification and artifact upload all pass.
- MBIM VID/PID matching production fix `8e2d579b98c058e7564090a6cde8752fa57f6237` had USB argument regression #48269114425 PASS. It is historical evidence for that source slice, not a substitute for the later device-list production change.
- DDNSTO production identity fix `60d7d13e31eedf2a1fa4c4a308bf2f72b749b340` plus fixture follow-up `10d3833abde74925734764f267f21cff34cbe71d`: exact DDNSTO #48260177231 and Process #48260177245 PASS; XY-C1 #48259889154 passed Build/TRX/artifact on the corresponding production-source tree.
- BusyBox start-stop-daemon partial-stop semantics fix `cdafc7dd03a00c6e0804b2a31885e68ab10f0d83`: host regression and dependent checks passed; XY-C1 #48262200657 was later confirmed PASS. The old handoff's pending note was stale.
- Older source verification details and hardware evidence boundaries remain in `dev_log.md` and `REFACTOR_ROADMAP.md`. Reopen a completed area only with new source or CI evidence.

## Active task

### USB modeswitch: complete per-interface descriptor preflight before detaching drivers

- At parent `40658e33efd6bf2b517aedb89c1ade71db06300f`, `detachDrivers()` silently skipped a malformed interface alternate-setting array. If any other interface was valid, the function still returned success; most mode-switch call sites ignore the detach return and may continue with an incomplete driver inventory.
- This slice adds a callback-backed policy that validates every interface's signed positive alternate-setting count and non-NULL pointer before the first `libusb_kernel_driver_active()` query or `libusb_detach_kernel_driver()` call. Any invalid or uninspectable interface frees the config descriptor and aborts before driver-side effects.
- Added GNU89 host-policy fixtures for a complete set, a malformed later interface (zero/negative count, NULL array), and invalid callback arguments. The Python contract pins preflight/abort before enumeration and kernel-driver access.
- Exact-head Actions for the new commit must be polled by its full SHA. Host USB PASS is necessary but not L3; only same-production-source XY-C1 Build, TRX verification and artifact upload PASS can establish firmware L3. Physical-router L4 remains separate.

## Verification boundary

- GitHub Actions is the available host regression environment. Do not claim local tests, MIPS/uClibc runtime, hardware hotplug behavior or physical-router L4 unless new evidence is recorded.
- L1 source review, L2 host/Actions, L3 product firmware/TRX and L4 physical-router behavior are distinct evidence levels.
- Historical #48269878847 and #48270138265 failed only at the checker after the C regression binary passed; their traces identify a stale checker substring for device-list acquisition. Parent #48270293699 subsequently passed the full USB workflow.

## Exact first action for the next GPT

Fetch live `main`, then fetch every push Action attached to that exact SHA and inspect the USB job steps/log if anything failed. Check XY-C1 run #48270138276 for Build, TRX and artifact completion on the production source unchanged since that run. If still pending, continue an independent task. After this preflight slice passes, investigate whether non-`LIBUSB_ERROR_NOT_SUPPORTED` failures from `libusb_kernel_driver_active()` and `libusb_detach_kernel_driver()` should keep their legacy best-effort behavior or abort; trace their callers and compatibility requirements before changing behavior.

## Mandatory handoff checkpoint

Before ending, inspect the live main head, exact-SHA workflow results, frozen backup immutability, root log entry count/size, and whether this handoff still states the real next action. The checkpoint is mandatory; a document edit is conditional. Do not create a no-op commit or a documentation-only commit merely to synchronize a SHA or record a check that can remain in the next useful source commit.
