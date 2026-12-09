# 2026-12-09 — Session handoff: USB numeric input hardening

# Cross-session execution mandate

Recover the repository once, then continue the same authorized engineering task across conversations. Work on `main` only. For each logical change, create all blobs, one complete Git tree and one atomic main commit, then update `main` using `force:false` and `expected_sha` equal to the fetched parent. Validate the exact commit SHA with Actions. Do not wait on pending workflows when independent work is available. Before context exhaustion, complete a safe source slice and leave an accurate first action here. Do not ask the user what to do next.

## Current repository state

- This numeric-validation source slice is based on main `e9535210da54c0facabb7c5268bd5864a3384d4b`; refetch live main before any further write.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable and never to be modified, deleted, renamed, merged or used as a workspace.
- Historical `work/*` refs and closed PR #1 remain read-only. Development and validation stay on `main`.
- Startup protocol and branch state were restored once during this session. Do not repeat completed startup audits.
- No local checkout or MIPS cross-toolchain is available. Do not claim local C compile, product firmware build or physical-router test.
- Root `dev_log.md` has 92 dated entries and remains below its 512 KiB hard limit. The roadmap is near its size ceiling; avoid broad changes.

## Completed engineering and verified results

- USB modeswitch source already covers bounded config/message parsing and allocation, descriptor bounds, Tcl argument serialization, checked libusb opens, exact VID/PID matching, device-list ownership cleanup, fail-closed descriptor scans, full-interface driver-detach preflight, and MBIM interface preflight before class selection.
- Main immediately before this slice: `e9535210da54c0facabb7c5268bd5864a3384d4b`. The older USB run #48275557652 passed its GNU89 ASan/UBSan policy executable but failed the Python source checker on an obsolete Sony function-end sentinel. A concurrent descendant updated the checker to use the actual next function declaration; this numeric source slice is built on that fixed main.
- The earlier b602 source tree had USB #48273372813 PASS and AI docs #48273372999 PASS, with HTTPD #48273373036, Process #48273372740, NVRAM #48273372748, 802.1x #48273372750, MiniUPnP UDP #48273372775, Select #48273372738 and NFQUEUE #48273372741 PASS. These are historical evidence, not validation of this new C change.
- DDNSTO identity/race work `60d7d13e31eedf2a1fa4c4a308bf2f72b749b340` plus fixture `10d3833abde74925734764f267f21cff34cbe71d`: DDNSTO/Process checks passed; XY-C1 #48259889154 passed Build/TRX/artifact. BusyBox start-stop-daemon partial-stop fix `cdafc7dd03a00c6e0804b2a31885e68ab10f0d83`: XY-C1 #48262200657 passed.

## Active task

### Strict numeric parsing and overflow-free release delays

- At parent `e9535210da54c0facabb7c5268bd5864a3384d4b`, CLI numeric parsing omitted end-pointer/ERANGE/range checks; numeric configuration parsing used legacy macros; `ResetUSB` and `CheckSuccess` narrowed to `char`; and more than one mode path multiplied signed `ReleaseDelay` by 1000 before `usleep()`.
- This slice routes every numeric CLI option and numeric config key through a shared full-token parser with field ranges, widens both globals to `int`, and splits every release delay into whole seconds plus a sub-second remainder.
- The GNU89 sanitizer-policy fixture now covers valid decimal/hex boundaries, -1 sentinels, empty input, suffixes, trailing whitespace, range violations, `strtol` overflow and delay decomposition at `INT_MAX`. The static source checker pins all CLI/config mappings and rejects the old multiplication.
- Exact-head Actions for this commit must be checked by its full SHA. No local build or target hardware validation is claimed.

## Verification boundary

- GitHub Actions is the available host regression environment. No local C compile, MIPS/uClibc runtime, modem hotplug test or physical-router L4 is claimed.
- L1 source review, L2 host/Actions, L3 product firmware/TRX and L4 physical-router evidence are distinct.
- L3 requires Build XY-C1, TRX verification and artifact upload to pass on the exact same production-source SHA.

## Exact first action for the next GPT

Fetch live `main` and all push Actions attached to that exact SHA. Inspect the USB run first for compilation, GNU89 warnings, ASan/UBSan or source-contract failures; inspect AI handoff docs as well. Fix actual failures from their logs. Then inspect same-SHA XY-C1 Build, TRX verification and artifact upload; do not claim L3 unless every step passes. If workflows are pending, continue independent source-backed review. Next trace remaining non-numeric config parsing and all `ParseParam*` string paths for length/OOM safety, without revisiting completed numeric fields.

## Mandatory handoff checkpoint

Every session must inspect live main, exact-SHA workflow results, frozen backup immutability, root log count/size and whether this first action is accurate. The checkpoint is mandatory; a document edit is conditional. If all checkpoint facts and the first action remain accurate, leave this file untouched and do not create a no-op commit.
