# SESSION HANDOFF

## Latest active slice — Samba intermediate config stream errors

- Current parent before this slice: `69bd3c8ce2a739d7733f1c89eb69fa26e76ca44e`.
- `write_smb_conf_unlocked()` closes the staged smb.conf stream between generated share sections, scans the accumulated file for duplicate share names, then reopens it in append mode. The close path previously checked only `fclose()`; it did not check `ferror()` first. A prior `fprintf()` failure can set the stream error indicator even when the subsequent close itself succeeds, losing that failure before final publication.
- Added `samba_config_file_close_segment(FILE **)` to preserve prior stream errors, adopted it at the per-share boundary, and added injected-ferror regression coverage proving the incomplete candidate is discarded and the active smb.conf remains unchanged. Samba workflow source contract now requires the helper at the production call site.
- Local compile/test NOT RUN (no local checkout). Exact Samba Actions and exact product-source XY-C1 Build/TRX/artifact are the next verification gates. Physical router L4 NOT VERIFIED.
- Exact first action: inspect the exact-push Samba share workflow and XY-C1 for the commit introducing this slice; fix any causal failure, then continue another caller-backed storage/config boundary audit while unrelated Actions are pending.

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
