# 2026-12-09 — Session handoff: USB modeswitch config and parser hardening

# Cross-session execution mandate

Recover the repository once per session, then continue the same authorized engineering task across conversations. Work on `main` only. For each logical change, create every blob, one complete Git tree and **one atomic main commit**, then update `main` using `force:false` and `expected_sha` equal to the fetched parent. Validate the exact commit SHA with GitHub Actions. Do not wait on pending workflows when independent work is available. Before context exhaustion, finish a safe source slice and leave an accurate first action here. Do not ask the user what to do next.

## Current repository state

- This checkpoint is based on source HEAD `80f5d5c65ac5ce565b9713fae6196fb721f89aa9`; after this documentation commit, refetch live `main` before every further write.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Immutable; never modify, delete, rename, merge or use as a workspace.
- Historical `work/*` refs and closed PR #1 remain read-only. Development and validation stay on `main`.
- Startup protocol, handoff log and main/backup state were restored once in this workstream. Do not repeat completed startup audits.
- No local checkout or MIPS cross-toolchain is available. Do not claim local C compilation, product firmware build or physical-router validation.
- Root `dev_log.md` has 94 dated entries after this checkpoint and remains far below its 512 KiB hard cap. `REFACTOR_ROADMAP.md` is about 127.6 KiB and near its size ceiling; avoid broad rewrites.

## Active task

Continue source-backed maintenance without re-auditing completed USB numeric fields, string bounds or cached config-source behavior. The next concrete checks are exact-SHA XY-C1 Build/TRX/artifact evidence and completion of the NVRAM ioctl/kernel API audit. If those jobs remain pending, continue independent code review; only fix a proven defect and preserve the atomic tree/commit/main-ref protocol.

## Completed engineering and current source coverage

Recent USB modeswitch coverage includes bounded CLI message copies and config string copies; bounded config file/embedded lines; rejection of excess config parameters; a single configuration source per invocation; strict numeric full-token/range validation; overflow-free release-delay arithmetic; USB descriptor-width checks; checked libusb opens; VID/PID matching; device-list ownership cleanup; fail-closed descriptor scans; all-interface alternate-setting preflight; MBIM scan error policy; reset handle cleanup; driver-disconnect handling; and special-mode transfer failure cleanup.

Recent logical commits:
- `bfdce7ee4838373667ce21ce9e5ad3abd60313a9`: abort driver scanning when kernel-driver query/detach reports device disconnect.
- `c2c258c1b4f55ad2285df02ed64182cd0368b3f7`: stop retrying terminal USB reset errors and close/clear the handle exactly once.
- `0e90f37902f02a91771df75df5f1c9e4ea0fd977` and `184c8f6fbeb21d4f933ead06a46637e810a3a36f`: route fatal special-mode failures through shared cleanup and nonzero exit.
- `e9535210da54c0facabb7c5268bd5864a3384d4b`: guard all 20 MobileAction control/interrupt transfers against device disconnect.
- `4b8a1a6e34171f0ed0e49eee8ee2c8e61167725a`: strict CLI/config numeric parsing, widened reset/check fields and overflow-free release-delay decomposition.
- `59287ad1ddffe593239442a124f5ee99da02ab34`: fix numeric checker regex; exact USB #48277021495 and HTTPD #48277021831 PASS.
- `2d5343d37067e7c16bf9e2868b1110e0b9b5014d`: reject config parameter inventory overflow; exact USB #48277662496, HTTPD #48277662565, Process #48277662454 and NVRAM #48277662422 PASS.
- `6ed936e59b98ce22c7a60afcd5bf26cbbe05dc56`: reject repeated `-c`, `-f`, `-t` config sources; document their mutual exclusion.
- `91bf3cbe1c778b4289ef90b2712ed43044057e2d`: repair the config-source checker to use actual C source boundaries.
- `866d3d6310559c163a8c65727f9b9d39c436057e`: replace `ParseParamString`'s raw `strcpy` with a capacity-aware helper and add boundary regression coverage.
- `8a71c3bc47b0979734cee777df4cf1adb7561e5a`: normalize config-copy diagnostic newline.
- `4b53c6c9ce312a8276be0f200269653f51209e17`: load and inspect `usb_modeswitch.h` in the checker and require it in CI paths.
- `d57b4b3d46b023f400ef904dc1db9f1a3e8d27e9` / `80f5d5c65ac5ce565b9713fae6196fb721f89aa9`: add and then correct the four `ParseParamString` destination declaration contract in the Python checker.

All four current `ParseParamString` destinations (`TargetProductList`, `MessageContent`, `MessageContent2`, `MessageContent3`) are `LINE_DIM` arrays. The full-line config reader limits the source string, and the bounded copy helper checks the true destination size. No further string overrun is currently evidenced.

## Exact-SHA validation

For current main `80f5d5c65ac5ce565b9713fae6196fb721f89aa9`:
- USB modeswitch #48279690181: PASS; GNU89 ASan/UBSan regression and Python source/CI contract both passed.
- HTTPD security #48279690242: in progress at the last poll; fetch final status rather than assuming.
- Its production-bearing parent `8a71c3bc47b0979734cee777df4cf1adb7561e5a`: NVRAM #48279238736 PASS; XY-C1 #48279238703 remains in progress at Build XY-C1 after 47 pre-build checks. TRX verification and artifact upload are outstanding.
- The previous production SHA `6ed936e59b98ce22c7a60afcd5bf26cbbe05dc56`: NVRAM #48278510746 PASS and Process #48278510939 PASS; its XY-C1 #48278510772 was still pending at Build.
- No L3 firmware/TRX/artifact or L4 physical-router claim is justified until same-production-SHA Build, TRX verification and artifact upload all pass.

Known checker-only failures and fixes:
- #48278510790 on `6ed936e...`: checker boundary searched literal escaped newlines; C regression was not the failure; fixed in #91bf.
- #48279117139 on `866d3d...` and #48279238899 on `8a71c3...`: Python checker referenced `header` before loading it; the C GNU89 regression passed; fixed in #4b53.
- The first destination contract in #d57b over-escaped the regex and failed to match the C declaration; fixed by #80f5 and exact USB #48279690181 PASS.
Do not misreport any of these static-checker failures as C sanitizer failures.

## Verification boundary

- GitHub Actions is the available host-test environment. No local C build, MIPS/uClibc runtime, modem hotplug test or physical-router L4 is claimed.
- L1 source review, L2 host/Actions, L3 product firmware/TRX and L4 physical-device evidence are distinct.
- A source commit is not firmware evidence. L3 requires Build XY-C1, TRX verification and artifact upload all pass on the same production-source SHA.

## Exact first action for the next GPT

Fetch live `main`, frozen backup and exact-SHA Actions. First inspect HTTPD #48279690242 for its final result. Then inspect XY-C1 #48279238703: establish whether Build passed and whether TRX verification and artifact upload have run on the same production-bearing SHA. Confirm NVRAM #48279238736 remains PASS. Diagnose any failing job from its actual log. If jobs are pending, continue independent source-backed maintenance; do not wait or ask for another task. Confirm the AI documentation contract on this new checkpoint, especially the required `## Active task` section.

## Mandatory handoff checkpoint

Every session must inspect live main, exact-SHA workflow results, frozen backup immutability, root log count/size and whether this first action is accurate. The checkpoint is mandatory; a document edit is conditional. If all checkpoint facts and the first action remain accurate, leave this file untouched and do not create a no-op commit.
