# SESSION HANDOFF

## Latest active slice — safe stdio request bounds

- The stdio request-boundary slice was prepared against parent b2543fb9d5f0f3dae86dca59fb9c85589e29c0cf. Product change: safe_fread()/safe_fwrite() validate stream/buffer arguments, item-count range (INT_MAX), size*nmemb overflow and zero-length requests before clearing stream state or performing I/O.
- Pure policy/header test: trunk/user/shared/src/shutils_stdio_request_policy.h and trunk/user/shared/src/tests/shutils_stdio_request_policy.c. Shared-stdio workflow compiles with GNU89, -Wall -Wextra -Werror and ASan/UBSan; XY-C1 filter watches the product header. Check exact head's Actions before claiming L2/L3.
- A checker-only regex correction was applied because the Python checker must match the C function declaration with actual regex word-boundary/whitespace operators.
- First task: inspect exact-head shared-stdio run, verify the new policy test and source contract. Then verify XY-C1 Build, TRX and artifact on the exact product-source SHA. Physical router L4 NOT VERIFIED.


## Latest active slice — stdio request bounds

- Product-source parent before this slice: `046764ce644d72e4fab7a6c5c11dd563c368bfb1`. This change hardens `safe_fread()` / `safe_fwrite()`, whose public return type is `int` while request dimensions are `size_t`; it preflights NULLs, zero-item requests, `INT_MAX` and total byte-size overflow before touching the stream.
- New pure GNU89 policy/test: `trunk/user/shared/src/shutils_stdio_request_policy.h` and `trunk/user/shared/src/tests/shutils_stdio_request_policy.c`. CI compiles with `-Wall -Wextra -Werror -fsanitize=address,undefined`; source checker verifies both wrappers apply the guard before their retry loops.
- This is a product-source change. Prior host/firmware CI evidence on older SHAs does not validate this change. Confirm exact-head shared-stdio L2 and XY-C1 Build + TRX + artifact before claiming L3. No local firmware build; hardware L4 NOT VERIFIED.
- First action after this commit: fetch exact-push Actions for the new SHA, resolve first shared-stdio failure if present, then verify XY-C1 on that exact product SHA. Continue another independent source-backed slice while pending workflows run.


## Cross-session execution mandate

Recover once, then execute. Use one atomic main commit per logical slice: create all blobs, one complete tree and one commit; update main only with force:false and expected_sha equal to the parent head. Never force-push. Before context exhaustion, close the active source slice and leave an accurate first action. Do not repeat the completed startup audit.

## Current repository state

- Repository: Arlene206/padavan-4.4-2; parent before this slice: 5f2ea6c05d96edfe21da8e50339217706256f9f6.
- Frozen backup branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only.
- Startup protocol and branch recovery were completed once; do not repeat broad audit.
- Root `dev_log.md` has 49 records before this commit and 50 after it, below the 120-record rotation threshold.

## Active task

1. P1 — Close all inherited descriptors in `_eval()` before exec. The old loop closed only fd 3..255, allowing any inherited fd >=256 to leak into external commands unless its creator had independently set FD_CLOEXEC. The child now closes through the process `_SC_OPEN_MAX` limit; unknown limits use a bounded 65536 fallback, low limits preserve the prior 3..255 cleanup, and the upper bound is clamped to INT_MAX.
2. Extended `shutils_eval_redirect_policy.h` with an injectable full-range close helper and added GNU89 ASan/UBSan cases for descriptors 3..299 plus unknown/low/normal/oversized limits. The existing dedicated `_eval` source checker now requires the sysconf lookup and full-range close loop.
3. Concurrent source task on main parent `091af2d0d2da209f717815f13a91e8185d3567b0` narrowed transparent EINTR retries in `safe_fread()` and `safe_fwrite()` to byte-sized elements because stdio reports complete elements and cannot safely resume a partially transferred multi-byte element. Its exact source SHA was `e2e34fad45b83bc9cfa98859a0b8b9c18dfb9724`; shared-stdio #47707819023 PASS and `_eval` regression #47707819211 PASS. Its docs-marker follow-up commit `5f2ea6c05d96edfe21da8e50339217706256f9f6` restored the required handoff checkpoint wording after AI handoff #47707703723 had failed for that literal omission. Preserve both source and docs changes.
4. Prior `_eval` output-redirection fail-closed implementation `ce59572090bed595f6523ae6fd54082bd78a44d7` had exact dedicated regression #47707447585 PASS. Concurrent FRP path-trust hardening `345aa0db94c1af7d797edf1d18dd617d5356a482` had FRP lifecycle regression #47707234646 PASS.
5. This slice changes `shutils.c`, `shutils_eval_redirect_policy.h`, its regression, source checker, root dev log and this handoff. Exact-head dedicated regression and exact-source XY-C1 Build, TRX verification and artifact upload remain mandatory.
6. Physical router L4 remains NOT VERIFIED.

## Verification boundary

- No local full checkout or full firmware build is available; no full firmware compilation is claimed.
- The new range test must pass in the exact-head dedicated GNU89 ASan/UBSan workflow together with the source contract. Shared stdio and all focused Actions are SHA-specific.
- Firmware L3 requires the exact source SHA's XY-C1 Build, TRX verification and artifact upload. Host Actions L2, firmware artifact L3 and physical router L4 are separate evidence levels.

## Exact first action for the next GPT

Fetch live main and inspect exact-push Actions for this slice. First require the dedicated `_eval` range/redirection sanitizer regression and static source contract to pass. Fix any causal failure. Then confirm exact-head XY-C1 Build, TRX verification and artifact upload all SUCCESS before marking firmware L3. Continue independent source-backed tasks while workflows are pending.

## Verification discipline

Report exact SHA/run evidence only. Do not transfer parent-SHA results to this slice or infer firmware L3/L4 from host tests.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before ending, inspect live main, exact-SHA Actions, root dev-log count and frozen backup SHA. If all facts and the next first action remain accurate, explicitly conclude the checkpoint without another commit.
