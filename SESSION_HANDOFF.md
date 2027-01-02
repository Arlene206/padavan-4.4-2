## End-of-session accuracy checkpoint (MANDATORY)

Before ending a development session or handing work to the next session, perform this checkpoint against live GitHub state; do not rely on remembered or earlier-session values:

1. Fetch `refs/heads/main` and record its exact commit SHA. Fetch `refs/heads/backup/pre-plugin-overhaul-2026-11-14` and confirm it has not been moved or modified.
2. Confirm the final commit SHA is reachable from the current `main`, and report the exact parent/commit relationship. Never claim a commit or push unless the live ref confirms it.
3. Query GitHub Actions for the exact source commit SHA. Record each relevant workflow as PASS, FAIL, IN_PROGRESS, or NOT RUN; inspect the first failing step and job log for every FAIL. Do not substitute a descendant's result for the source SHA without documenting the ancestry and changed files.
4. Distinguish host checks from firmware L3 evidence: L3 requires the relevant board Build, TRX validation, and artifact upload on a commit containing the production source change. Hardware L4 remains NOT VERIFIED unless actual hardware testing evidence exists.
5. Re-read the current `SESSION_HANDOFF.md`, `dev_log.md`, and roadmap after all edits; ensure the next task, exact commit SHA, test results, pending CI, and unresolved blockers match live state. If `main` advanced during the session, refresh and reconcile before handoff.


# 2027-01-02 — Current handoff checkpoint

## Current repository state

- Parent main SHA for the current CHNRoute slice: `c3ebd66747e0740a45eda186e839901a8efe0c64`. Frozen `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807` and is read-only. PR #1 is closed and unmerged.
- The rolling log archive is valid: `docs/dev-log/2027/01/part-103.md` contains 100 oldest records in chronological order (139390 UTF-8 bytes; blob `c4f3b629180e3fbcf13f7467fb84273630e0fde2`), indexed by `docs/dev-log/INDEX.md`. Root `dev_log.md` had 22 dated records at this parent and remains below the 120-record rotation threshold.
- Transmission slice `a69fa4f397636a24dc9a6b59428f515cfeef0be3`: exact Transmission #53321963587 PASS; process inventory #53321963551 PASS; process lifecycle regression #53321963601 PASS; vendor source-download TLS policy #53321963496 PASS. AI handoff #53321963597 FAILED on that SHA for missing checkpoint wording; the mandatory wording was fixed in `c3ebd667`, and exact AI handoff #53322352784 PASS on `c3ebd667`.
- XY-C1 #53321963687 on `a69fa4f` remains IN_PROGRESS at Build XY-C1. Earlier vendor TLS source SHA `bd57c325`: XY-C1 #53321377166 and both DBDC builds #53321377182 remain IN_PROGRESS at their compile stages. Do not claim L3 unless the exact C-bearing source SHA completes Build, TRX verification and artifact upload.

## Active task — CHNRoute source transport

- Source audit found two plaintext APNIC fetches: build-time `trunk/user/chnroute/Makefile` used HTTP, and runtime `scripts/update_chnroute.sh` used HTTP. The runtime helper also accepted arbitrary configured custom URLs and invoked curl without a protocol restriction.
- This slice changes both APNIC defaults to the APNIC-published HTTPS endpoint `https://ftp.apnic.net/pub/stats/apnic/delegated-apnic-latest`; runtime custom/fallback URLs must be whitespace-free HTTPS, curl is pinned with `--proto '=https'`, and build-time wget uses `--https-only`.
- Regression coverage now rejects HTTP, FTP and whitespace-bearing custom URLs, rejects an HTTP fallback before curl, and asserts the curl protocol restriction and build-time URL policy.

## Verification boundary

- Isolated mock-curl reproduction of the updated CHNRoute regression PASS; shell syntax checks PASS. These were run in a temporary scratch directory from the current source/test content, not a full repository checkout. Exact commit Actions remain the authority and must be checked after publication.
- This slice changes scripts/Makefile only, not firmware C. Firmware L3 is not applicable to this source-download policy fix. Hardware L4 remains NOT VERIFIED.
- APNIC's official RIR statistics specification documents HTTPS access using the `ftp.apnic.net/pub/stats/<registry>/delegated-<registry>-latest` path.

## Exact first action for the next GPT

1. Fetch live `main` and inspect the exact-head `CHNRoute updater download and fallback regression` workflow. On FAIL, read the first failing step/job log and repair it; do not infer success from the temporary local mock.
2. Reconcile pending XY-C1 #53321963687 and vendor-source builds #53321377166 / #53321377182. If pending, continue independent work; do not wait idly or report L3 before Build, TRX and artifact upload all pass on one C-bearing SHA.
3. Continue the non-Makefile transport audit. A concrete next candidate is `trunk/user/shadowsocks/scripts/update_gfwlist.sh`: it passes the NVRAM-configured URL unquoted to curl and has no HTTPS scheme gate. Trace its configuration/default and callers, then add a targeted regression before changing behavior. The general scanner `scripts/check_source_download_tls.py` still only scans top-level package Makefiles.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before ending, reconcile the live main SHA, exact-SHA Actions, current root log count, archive inventory/hash/byte size, and the first concrete next task. Preserve accurate state; never invent or overstate tests, commits, builds, artifacts or hardware validation.

# Cross-session execution mandate

Use one atomic main commit per coherent slice. Build all file blobs and one complete Git tree before creating each commit. Update main with non-forced compare-and-swap using the expected current SHA; never create development branches, open PRs or force-push. Keep implementing independent safe tasks while CI is pending. Before context exhaustion, complete and verify the current safe slice and leave its exact first action here.
