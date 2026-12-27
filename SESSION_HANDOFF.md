# Cross-session execution mandate

Recover once, then execute. Before context exhaustion, finish the current safe slice and update this handoff with the source baseline, exact-SHA test evidence, and the next concrete task. Each logical task uses one atomic main commit: create all changed blobs and one complete Git tree before creating the commit, then advance `main` with a non-forced compare-and-swap using the expected SHA. Do not create development branches or PRs, and never alter the immutable backup.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Parent `main` for the current syntax repair: `769a59910e598972c241c9e897d56a824ce76edb`.
- Immutable backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only.
- PR #1 remains closed/unmerged. No complete local checkout was used.

## Active task

- The current `main` contained an invalid duplicated return type, `int int restart_ftpd(void)`, introduced by the FTP restart errno commit `bdd54ad044e68b402b186d060975ebaa760bddcd`. This slice removes only the extra `int` token.
- The surrounding FTP restart errno fix keeps the first failure across enable-state reads, storage preflight, stop/probe, restart launch, firewall reconciliation, diagnostics and storage-lock release; its behavior is unchanged by this syntax correction.
- Latest parent `769a59910e598972c241c9e897d56a824ce76edb` Actions were mostly queued/in progress when checked. The relevant `XY-C1 Firmware Validation` run was queued, so there is no production cross-build evidence yet. `USB storage hotplug` run #52151462405 for ancestor `bdd54ad...` was IN_PROGRESS at last check.
- The previous checker-only storage hotplug correction commit `33b3b00dfd4a7d638c8f48d20337dad78e0d54de` had its run cancelled when a newer main commit arrived; it must be validated again on this source-bearing descendant.
- A separate MiniUPnP errno-preservation slice is on this parent; its exact `MiniUPnP daemon lifecycle` run #52151658661 was IN_PROGRESS. The handoff heading repair `314dd7d646c6ce90fed08bf7b821bdb8c38875fb` had passed AI handoff Action #52150765688.

## Verification boundary

- The duplicate C type specifier is a confirmed syntax defect. This patch is a one-token source repair; no local host compile or target compiler was run from this connector-only session.
- Require the exact SHA `XY-C1 Firmware Validation` Build, TRX verification and artifact upload before claiming L3. Physical router validation remains NOT VERIFIED.
- The storage hotplug checker now asserts the lock errno capture → diagnostic → restore → return contract; its run on the checker commit was cancelled by later pushes, so verify it again at the new exact SHA.

## Exact first action for the next GPT

1. Query every push Action for the syntax-repair SHA. Require `XY-C1 Firmware Validation` to complete Build, TRX verification and artifact upload, and require `USB storage hotplug stability regression` and `AI handoff documentation contract` to pass. Inspect every failed job log before changing source or checker assertions.
2. Poll the parent `769a59910e598972c241c9e897d56a824ce76edb` `MiniUPnP daemon lifecycle` run #52151658661 and the `USB storage hotplug` run #52151462405 only for useful failure context; they do not validate this commit.
3. After exact-head failures are repaired, continue the next distinct caller-backed P1 issue from `REFACTOR_ROADMAP.md`, prioritizing RC/PID 1 startup propagation and service lifecycle first-error/rollback. Do not repeat the `try_start_stor_apps()` or storage lock errno audits.
4. Continue source/test → one atomic full Git tree/commit → exact-SHA Actions. Pending CI does not block independent engineering; no force push, no PR, and no development branch.

## Prior completed verification

- Storage-daemon lock-failure errno preservation commit `4e57daaaed334794e46d0f018e68c7c81da87bfe`: exact `storage-service-stop-errno` Action #52150420704 PASS.
- Handoff heading repair commit `314dd7d646c6ce90fed08bf7b821bdb8c38875fb`: exact AI handoff documentation Action #52150765688 PASS.
- Earlier PID 1 SIGCHLD repair `5dac71981e4ac616052ff455f113ebf9aafb078a`: XY-C1 Build, TRX verification and artifact upload PASS.
- Immutable backup `72f4f157a084f8184b9597ca5bf334b8080e5807` remains unchanged.

