# SESSION HANDOFF

## Latest active slice — HTTPD workflow Samba close contract

- Parent before this slice: `81166e721529bdf1ea547f999f2539aeb8675857`.
- HTTPD run #47708769230 on `d53e45cc6fe421054667e8fa42165d47957a1e2a` failed only at the cross-cutting Samba writer source assertion: it still expected `if (fclose(fp) != 0)` although production had moved to `samba_config_file_close_segment(&fp)` after the stream-error preservation fix. Update the workflow to assert the new checked close before the duplicate-share scan and reject the obsolete branch.
- The _eval source-checker whitespace correction is committed as `81166e721529bdf1ea547f999f2539aeb8675857`; exact-push validation is still required. Shared-stdio run #47708769195 on `d53e45cc6fe421054667e8fa42165d47957a1e2a` SUCCESS. Samba corrected test-literal commit `991878baf6be238079f75bcf660324dc93595933` has exact Samba run #47708830235 pending; XY-C1 #47708830246 pending.
- Exact first action: inspect the exact-push _eval and HTTPD runs for this workflow update; fix the first causal failure. Then confirm the corrected Samba regression/source contract and XY-C1 Build, TRX verification and artifact upload. Physical router L4 NOT VERIFIED.

## Latest active slice — _eval close-range source-checker whitespace

- Parent before this slice: `991878baf6be238079f75bcf660324dc93595933`.
- Exact _eval run #47708769331 passed the GNU89 ASan/UBSan regression binary, then failed the static checker because a multiline production call was compared against a no-whitespace token after the checker had collapsed line breaks to spaces. The source is correct; normalize whitespace for this call assertion.
- Shared-stdio run #47708769195 on `d53e45cc6fe421054667e8fa42165d47957a1e2a` SUCCESS. Samba test literal correction is in main at `991878baf6be238079f75bcf660324dc93595933`; corrected Samba run #47708830235 pending. XY-C1 run #47708830246 pending.
- Exact first action: inspect the new exact-push _eval run and require both the sanitizer regression and complete static source contract to pass. Then inspect Samba #47708830235 and XY-C1 #47708830246 through Build, TRX verification and artifact upload. Physical router L4 NOT VERIFIED.

## Cross-session execution mandate

Recover once, then execute. Use one atomic main commit per logical slice: create all blobs, one complete tree and one commit; update main only with force:false and expected_sha equal to the parent head. Never force-push. Before context exhaustion, close the active safe slice, commit it, and leave an accurate first task with exact SHA/test/CI state for the next session. Do not repeat the completed startup audit.

## Current repository state

- Repository: Arlene206/padavan-4.4-2; parent before this correction: d53e45cc6fe421054667e8fa42165d47957a1e2a.
- Frozen backup branch backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807; read-only.
- Root dev_log.md has 54 records before this commit and 55 after it, below the 120-record rotation threshold.

## Active task

1. P1 — Preserve execvp failure errno and avoid flushing inherited stdio in the forked child. _eval() previously called perror(argv[0]) then exit(errno); diagnostics could alter errno and exit() ran inherited stdio flush/atexit handlers. The new path saves errno (fallback EIO), restores it for perror(), and uses _exit() with a bounded errno-style child status.
2. Extended the dedicated _eval policy test for ENOENT, EACCES, errno==0 and out-of-range values. The source contract now requires saved errno and _exit, and rejects exit(errno).
3. This commit also brings forward the inherited-descriptor fix from 046764ce644d72e4fab7a6c5c11dd563c368bfb1: _eval closes descriptors 3 through _SC_OPEN_MAX, with a bounded fallback and injectable regression coverage through descriptor 299.
4. The shared stdio request-argument hardening from b2543fb9d5f0f3dae86dca59fb9c85589e29c0cf remains in main. Exact shared-stdio #47708416095 passed all sanitizer executables but failed the Python checker because import re was missing. Checker follow-up c930f19aa6a319c9391cea4adc9ccfaa7038ee80 restored import re; exact-head rerun is still required.
5. Concurrent Samba share-config segment-close error propagation is present from 92e86896a16ed6d56416046ae2f924dce9080601, with its test naming follow-up 1a24769aa0be5c549015aff484bc0c9dcb2e2df6. Exact Samba workflow #47708626949 on 1a24769 failed at compile because the regression contained a two-backslash character literal; this correction uses the proper C NUL literal. Rerun the Samba workflow on the new exact SHA; do not transfer prior results.
6. Earlier _eval redirection setup fix ce59572090bed595f6523ae6fd54082bd78a44d7 exact dedicated workflow #47707447585 PASS. FRP storage path trust regression #47707234646 PASS.
7. Physical router L4 remains NOT VERIFIED.

## Verification boundary

- No full local checkout or router firmware compile is available.
- Exact-head dedicated _eval workflow must pass the output-redirection, inherited-fd and exec-status GNU89 ASan/UBSan tests plus Python source contract.
- Exact-head shared-stdio workflow must pass retry-progress, text-file comparison, fd2str, chomp, stdio request-boundary and complete source-checker steps.
- Firmware L3 requires exact-source XY-C1 Build, TRX verification and artifact upload. Host L2, firmware artifact L3 and physical router L4 are distinct evidence levels.

## Exact first action for the next GPT

Fetch live main and exact-push Actions for this correction. First confirm the Samba GNU89 compile and injected stream-error regression now pass, then check its complete source-contract step. Also inspect the dedicated _eval and shared-stdio jobs for the current source head. Confirm exact-head XY-C1 Build, TRX verification and artifact upload all SUCCESS before marking firmware L3. Continue other source-backed work while independent runs remain pending.

## Verification discipline

Report exact SHA/run evidence only. Do not transfer parent-SHA test results or infer firmware L3/L4 from host tests.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before ending, inspect live main, exact-SHA Actions, root dev-log count and frozen backup SHA. If all facts and the next first action remain accurate, explicitly conclude the checkpoint without another commit.
