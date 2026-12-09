# 2026-12-09 — Session handoff: USB modeswitch transfer and config hardening

# Cross-session execution mandate

Recover the repository once per session, then continue the same authorized engineering task across conversations. Work on `main` only. For each logical change, create every blob, one complete Git tree and **one atomic main commit**, then update `main` using `force:false` and `expected_sha` equal to the fetched parent. Validate the exact commit SHA with GitHub Actions. Do not wait on pending workflows when independent work is available. Before context exhaustion, finish a safe source slice and leave an accurate first action here. Do not ask the user what to do next.

## Current repository state

- This handoff is written on top of source HEAD `2d5343d37067e7c16bf9e2868b1110e0b9b5014d`; after this docs commit, refetch live `main` before every further write.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Immutable; never modify, delete, rename, merge or use as a workspace.
- Historical `work/*` refs and closed PR #1 remain read-only. Development and validation stay on `main`.
- Startup protocol, handoff log and main/backup state were restored once in this workstream. Do not repeat completed startup audits.
- No local checkout or MIPS cross-toolchain is available. Do not claim local C compilation, product firmware build or physical-router validation.
- Root `dev_log.md` has 93 dated entries after this checkpoint and remains far below its 512 KiB hard cap. `REFACTOR_ROADMAP.md` is about 127.6 KiB and near its size ceiling; avoid broad rewrites.

## Completed engineering and current source coverage

Recent USB modeswitch work now includes bounded CLI/config message allocation and line reads, descriptor-width checks, Tcl argument serialization, checked libusb opens, VID/PID matching, device-list ownership cleanup, fail-closed descriptor scans, complete interface alternate-setting preflight, MBIM match rejection after partial scans, numeric full-token/range validation, overflow-free release-delay arithmetic, and failure cleanup for special-mode transfers.

This session's logical source changes:
- `bfdce7ee4838373667ce21ce9e5ad3abd60313a9`: fail closed on `LIBUSB_ERROR_NO_DEVICE` from kernel-driver query/detach; preserve NOT_FOUND/NOT_SUPPORTED handling.
- `c2c258c1b4f55ad2285df02ed64182cd0368b3f7`: stop retrying terminal USB reset errors and close/clear the handle once reset processing ends.
- `0e90f37902f02a91771df75df5f1c9e4ea0fd977` and `184c8f6fbeb21d4f933ead06a46637e810a3a36f`: replace fatal special-mode `exit(0)` paths with shared cleanup and nonzero failure.
- `e9535210da54c0facabb7c5268bd5864a3384d4b`: check all 20 MobileAction control/interrupt transfers for device disconnect before proceeding to the next request. Other transfer errors retain their existing mode-specific policy.
- `4b8a1a6e34171f0ed0e49eee8ee2c8e61167725a`: concurrent follow-on added strict integer parsing for all numeric CLI/config fields and safe delay decomposition; its first USB checker run failed on a malformed Python regex while the C sanitizer binary passed.
- `59287ad1ddffe593239442a124f5ee99da02ab34`: corrected the checker regex; exact USB #48277021495 and HTTPD #48277021831 PASS.
- `2d5343d37067e7c16bf9e2868b1110e0b9b5014d`: reject more than 50 stored config parameters instead of silently ignoring the remainder; add GNU89 policy boundary tests and a production source-order contract. Also corrected six double-escaped diagnostic newline sequences.

Earlier checker-only corrective commits `4e0f861907439a506a9d63d0550f08457f989d58` and `848ce17c9b2d394e2ca57fd236fa3b1b31877f58` bounded the Sony source contract to the correct function. `d287df7fe64eb06c4aa46f7ae33b05bb8be79c23` ensured driver/reset policy headers are workflow trigger inputs.

## Exact-SHA validation

For `2d5343d37067e7c16bf9e2868b1110e0b9b5014d`:
- USB modeswitch #48277662496: PASS, including GNU89 sanitizer policy executable and Python source/CI contract.
- HTTPD security #48277662565: PASS.
- Process lifecycle inventory #48277662454: PASS.
- NVRAM audit #48277662422: still in progress at “Audit raw userland ioctl paths and kernel NVRAM API callers”; do not label it PASS until complete.
- XY-C1 firmware #48277662464: 47 pre-build checks passed; currently in “Build XY-C1”. TRX verification and artifact upload are pending. Do not claim L3 until Build, TRX and artifact upload all pass on this exact production-source SHA.

For the numeric hardening parent `4b8a1a6e34171f0ed0e49eee8ee2c8e61167725a`, USB #48276780641 failed only in the Python checker (`re.PatternError` from a double-escaped word-boundary pattern); the C sanitizer step passed. The checker was fixed in descendant `59287ad1ddffe593239442a124f5ee99da02ab34`, where exact USB and HTTPD checks passed. Do not misreport the original failure as a C regression.

## Verification boundary

- GitHub Actions is the available host-test environment. No local C build, MIPS/uClibc runtime, modem hotplug test or physical-router L4 is claimed.
- L1 source review, L2 host/Actions, L3 product firmware/TRX and L4 physical-device evidence are distinct.
- A source commit is not firmware evidence. L3 requires the Build XY-C1, TRX verification and artifact upload steps to pass on the same production-source SHA.

## Exact first action for the next GPT

Fetch live `main` and its exact-SHA Actions. First inspect the completion of XY-C1 #48277662464 (Build, TRX verification and artifact upload) and NVRAM #48277662422. Diagnose any failure from the actual job log; do not infer a conclusion from a pending run. Then continue the remaining non-numeric config-input review without revisiting completed numeric fields: trace the `ParseParamString` macro's four destinations and verify their capacities against `LINE_DIM` and the bounded `ReadParseParam` line reader. Also inspect whether repeated `-c`/`-t` config sources are intentionally supported, since the parser caches its first loaded file; consult CLI documentation before changing that behavior. Keep any proven fix small, tested and atomic.

## Mandatory handoff checkpoint

Every session must inspect live main, exact-SHA workflow results, frozen backup immutability, root log count/size and whether this first action is accurate. The checkpoint is mandatory; a document edit is conditional. If all checkpoint facts and the first action remain accurate, leave this file untouched and do not create a no-op commit.
