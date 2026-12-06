## Current repository state

- Development remains main-only. This atomic slice fixes the inverted recursive directory-creation logic in LPRng `checkpc.c::mkdir_path()`; source, policy header, host regression, source contract and CI integration are committed together in THIS COMMIT.
- Parent main SHA: `ca4de8f4c66f8fbc359c28726c294a97665f40dc`. On parent `ca4de8f4c66f8fbc359c28726c294a97665f40dc`, UDPXY select/fd safety #47659950956 PASS, AI handoff #47659951027 PASS, MiniUPnP select #47659951064 PASS, MiniUPnP NFQUEUE #47659951057 PASS, MiniUPnP UDP #47659951016 PASS, UDPXY multicast renewal #47659951029 PASS, Process lifecycle #47659950974 PASS, 802.1x #47659950983 PASS, and HTTPD #47659951097 PASS. NVRAM audit #47659950947 and XY-C1 #47659951002 remain IN_PROGRESS.
- XY-C1 #47659951002 is attached to parent product-source SHA `ca4de8f4c66f8fbc359c28726c294a97665f40dc`; at last inspection Build XY-C1 was in progress and TRX verification/artifact upload remained pending.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only.

## Active task

1. Resolve THIS COMMIT to its exact live main SHA and inspect the exact-head LPRng Checkread/Checkwrite/CheckPC Actions run. All original Checkread/Checkwrite and new recursive CheckPC source/runtime regressions must PASS.
2. Inspect the XY-C1 run attached to the new main SHA. The workflow path filter includes `trunk/user/LPRng/**`; however the current LPRng Makefile excludes `checkpc` from `TARGET` and active `ALL_OBJS`, so do not infer that the CheckPC translation unit was cross-compiled.
3. Continue the highest-priority caller-backed reliability task from the roadmap. Preserve the frozen backup.

## Verification boundary

- Local host regression for `lprng_checkpc_mkdir_policy.h` passed GNU89 `-Wall -Wextra -Werror` with AddressSanitizer and UndefinedBehaviorSanitizer, including recursive creation, idempotence, non-directory rejection, directory-symlink compatibility, EEXIST race recheck and invalid arguments.
- The Python source-contract checker and integrated GitHub Actions run for THIS COMMIT are pending at publication.
- The `checkpc` executable is excluded from the current package `TARGET` / active `ALL_OBJS`; host tests/source contracts cover the utility policy/wrapper, but this is not an L3 firmware-build claim. Hardware L4 remains NOT VERIFIED.
- Parent XY-C1 #47659951002 on `ca4de8f4c66f8fbc359c28726c294a97665f40dc` was IN_PROGRESS at production Build at last poll; TRX/artifact were pending. Recheck it only to close that prior source validation, not as validation for THIS COMMIT.

## Exact first action for the next GPT

Fetch live main and the frozen backup, resolve THIS COMMIT to its full SHA, then inspect its exact-head LPRng Actions job and XY-C1 run. Diagnose any source-contract, sanitizer or build failure from that exact run's logs before selecting another source fix. Keep CheckPC host verification distinct from firmware L3 and physical-router L4.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform an end-of-session accuracy checkpoint against live main, branches and exact-SHA Actions before ending.
Every session MUST inspect the live repository state and exact-head Actions; record relevant PENDING to PASS/FAIL changes.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

## Cross-session execution mandate

Each logical task must produce one atomic main commit: create all blobs, one complete Git tree, one commit parented by the immediately observed main SHA, then update main with a non-forced expected-SHA compare-and-swap. Never split one logical change into per-file commits, never force-push and never modify the frozen backup.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result and CI boundary. Do not stop at analysis or ask the user to choose the next task.
