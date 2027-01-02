## End-of-session accuracy checkpoint (MANDATORY)

Before ending a development session or handing work to the next session, perform this checkpoint against live GitHub state; do not rely on remembered or earlier-session values:

1. Fetch `refs/heads/main` and record its exact commit SHA. Fetch `refs/heads/backup/pre-plugin-overhaul-2026-11-14` and confirm it has not been moved or modified.
2. Confirm the final commit SHA is reachable from the current `main`, and report the exact parent/commit relationship. Never claim a commit or push unless the live ref confirms it.
3. Query GitHub Actions for the exact source commit SHA. Record each relevant workflow as PASS, FAIL, IN_PROGRESS, or NOT RUN; inspect the first failing step and job log for every FAIL. Do not substitute a descendant's result for the source SHA without documenting the ancestry and changed files.
4. Distinguish host checks from firmware L3 evidence: L3 requires the relevant board Build, TRX validation, and artifact upload on a commit containing the production source change. Hardware L4 remains NOT VERIFIED unless actual hardware testing evidence exists.
5. Re-read the current `SESSION_HANDOFF.md`, `dev_log.md`, and roadmap after all edits; ensure the next task, exact commit SHA, test results, pending CI, and unresolved blockers match live state. If `main` advanced during the session, refresh and reconcile before handoff.


# 2027-01-02 — Current handoff checkpoint

## Current repository state

- Parent main: `a8e81c9ab6e9e5a8efad59da5e31455ce32a00dd`. Frozen `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; PR #1 is closed and unmerged.
- Exact-SHA checks on GFWList commit `a8e81c9`: GFWList HTTPS workflow #53323347983 PASS; AI handoff #53323348064 PASS; Process inventory #53323347979 PASS; process lifecycle regression #53323348139 PASS; XY-C1 #53323347980 PASS with Build XY-C1, TRX verification and artifact upload completed on that exact SHA. This is board-specific build evidence for the `a8e81c9` tree; DBDC is not inferred. The GFWList source change itself is script-only, and hardware L4 remains NOT VERIFIED.
- Previous CHNRoute commit `c1f4e569`: CHNRoute regression #53322809514 PASS; vendor source TLS scanner #53322809522 PASS; process inventory #53322809507 PASS; AI handoff #53322809590 PASS.
- Rolling history archive `docs/dev-log/2027/01/part-103.md` remains 100 complete oldest records, chronological, 139390 UTF-8 bytes; blob `c4f3b629180e3fbcf13f7467fb84273630e0fde2`. Root `dev_log.md` has 24 dated entries.

## Active task — DLink subscription command and transport safety

- `trunk/user/shadowsocks/ss/dlink.lua` interpolated the configured subscription URL into a shell command inside double quotes; a quote plus command substitution could execute shell code. Curl lacked `-f` and its process exit status was ignored.
- Subscription-derived values were also passed to logger/DBus through constructed shell strings. The stale-node removal command used the URL-loop counter `i` instead of the current DBus node key `line`.
- This slice adds `/etc_ro/ss/dlink_download.lua`: validates HTTP(S) URLs, rejects whitespace/unsupported schemes, shell-quotes the URL as one argument, restricts curl transfer and redirect protocols to HTTP(S), uses `-f`, and checks `io.popen:close()`.
- `dlink.lua` now uses the helper, quotes logger/DBus arguments, fixes stale-node removal, and aborts before DBus diff/update if any feed fetch fails, preventing a failed subscription from deleting existing nodes.
- A focused Lua 5.1 + mock-curl regression checks command substitution, HTTPS and legacy HTTP compatibility, invalid URL rejection, curl failure propagation, the failure-before-diff guard and the corrected DBus key.

## Verification boundary

- Local environment has no Lua interpreter. Run local `sh -n` and static source checks, but do not claim the dynamic Lua regression locally; the new exact-SHA GitHub Actions job installs Lua 5.1 and runs it.
- No firmware C changes. Firmware L3 is not applicable to this script/Lua-only slice; hardware L4 remains NOT VERIFIED.
- Exact-SHA results for the DLink workflow and shared Process/AI-doc jobs must be recorded after publication.

## Exact first action for the next GPT

1. Fetch live `main`; query push Actions for the exact DLink commit. On FAIL, inspect the first failing step/job log and fix it atomically.
2. Reconcile XY-C1 #53323347980 on source `a8e81c9`; do not infer L3 from descendants or partial build status.
3. Continue the broader Shadowsocks audit only after DLink validation; avoid duplicate audits of GFWList and CHNRoute already closed above.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before ending, reconcile the live main SHA, exact-SHA Actions, current root log count, archive inventory/hash/byte size, and the first concrete next task. Preserve accurate state; never invent or overstate tests, commits, builds, artifacts or hardware validation.

# Cross-session execution mandate

Use one atomic main commit per coherent slice. Build all file blobs and one complete Git tree before creating each commit. Update main with non-forced compare-and-swap using the expected current SHA; never create development branches, open PRs or force-push. Keep implementing independent safe tasks while CI is pending. Before context exhaustion, complete and verify the current safe slice and leave its exact first action here.
