# Cross-session execution mandate

Recover once, then execute. Before context exhaustion, finish the current safe slice and update this handoff with the source baseline, exact-SHA test evidence, and the next concrete task. Each logical task uses one atomic main commit: create all changed blobs and one complete Git tree before creating the commit, then advance `main` with a non-forced compare-and-swap using the expected SHA. Do not create development branches or PRs, and never alter the immutable backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, compare this handoff with the current main SHA and exact-head Actions, and record material changes before ending. If all checkpoint facts and the first action are already accurate, explicitly conclude the checkpoint with no file change and no no-op commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- `main` before this slice: `1bef6e18e09bf041b94fd1322d5fb50d99827469` (`fix(dogcom): isolate parser hunks and fail fast in CI`); this slice creates a new complete-tree main commit.
- Immutable backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only and unchanged.
- PR #1 remains closed/unmerged; all valid work was ported directly to main in `74b66ff960457379518d13c723c44a3515e6a228`. No complete local checkout is available.

## Active task

- Dogcom CLI and DHCP/PPPoE parser safety patch is now valid on exact SHA 1bef. Dogcom host workflow #52172811333 PASS; patch applied, package built, compiler warning gate passed, four CLI invalid-path cases and DHCP/PPPoE blank/whitespace/value-less parser harness completed successfully.
- Exact 1bef host checks PASS: Process lifecycle inventory #52172811699, MiniUPnP select descriptor #52172811257, NFQUEUE SSDP #52172811601, SSDP M-SEARCH bounds #52172811290, workflow-size guard #52172811353, MiniUPnP lease/text input #52172811266, 802.1x #52172811276, HTTPD #52172811346, AI docs #52172811359, UDP receive framing #52172811335 and MiniUPnP parser whitespace #52172811321.
- Exact 1bef XY-C1 #52172811298 and DBDC #52172811271 were still in progress: XY Build step active; JCG-Q10Pro and JCG-836PRO cross-builds active; TRX/binary checks and artifact uploads pending. No L3 result yet.
- A separate exact 80f DBDC production build log #161320629402 exposed a real compiler diagnostic at net_lan.c:3651: `-Waddress` (address of lan_dns always true) and `-Wpointer/int` mismatch. Root cause is passing `lan_dns ? lan_dns : \"\"` directly to the unparenthesized `foreach(word, wordlist, next)` macro; `&wordlist[...]` binds before `?:`, so the expansion changes both type and control flow. The fix normalizes NULL into the parameter first, then passes the plain `lan_dns` identifier to foreach.
- Extended scripts/check_lan_dhcp_deconfig.py to assert the NULL normalization precedes foreach and that the macro receives a simple identifier, preventing regression of the precedence bug.
- Dogcom parser helper plan was not used: exact SHA 1bef minimal three-line unified hunks applied successfully and the full exact-head Dogcom workflow passed. Keep the working patch-based solution; no helper artifact was added.
- No router L4 validation is claimed.
## Verification boundary

- Exact SHA 1bef dogcom CLI/parser host regression PASS (#52172811333).
- Exact SHA 1bef Process inventory and inspected host regression workflows PASS; XY-C1 #52172811298 and DBDC #52172811271 are still in progress at last check, with Build active and TRX/artifact steps pending.
- LAN DNS macro argument bug has a source regression assertion, but the fix is not yet Actions-validated until the new exact-head WAN DHCP callback workflow passes.
- No local MIPS build or physical router L4 validation claimed.

## Exact first action for the next GPT

1. Inspect exact-head WAN DHCP callback-stability regression for this LAN DNS macro fix; require the source checker and all lease/deconfig/resolver tests to PASS.
2. Poll exact 1bef XY-C1 and DBDC production jobs through firmware Build, TRX/RC verification and artifact upload. Credit L3 only for all required steps on the same source SHA.
3. Continue from any new compiler warning or source failure found in those builds. Dogcom parser/CLI regression is PASS on exact SHA 1bef. Keep main-only complete-tree atomic commits with expected-SHA non-forced updates and leave backup unchanged.
