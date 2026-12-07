## Current repository state

- Repository: `Arlene206/padavan-4.4-2`. Current `main`: `7ee4dfc75a0c9850df8aa5c63393255f16247a70`. Develop on `main` only; use complete blob/tree/commit construction and a non-forced expected-SHA ref update.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Do not modify it. Legacy PR #1 is closed and unmerged.
- Current production-source changes: OpenVPN CSR identity fencing and TLS static-key staging (commits `8bc66e5` and `d93193f`), ZeroTier planet upload identity fencing (`1eb772b`), and NFS recovery-table alias-safe reset (`7ee4dfc`). Main's test-only follow-ups are included in the ancestry.
- No local shell tests or firmware builds were run in this GitHub-only session. Host validation below is exact GitHub Actions evidence; hardware L4 remains unverified.

## Active task

### Privileged filesystem publication hardening — OpenVPN, ZeroTier, NFS

OpenVPN `sign_cert()` now snapshots the submitted CSR device/inode/link-count/owner/mode/size/timestamps, rechecks after OpenSSL and before unlink, and preserves a raced replacement. New TLS Auth/TLS-Crypt v2 secrets are generated in a private sibling stage, required non-empty, mode 0600 before publication, and atomically renamed without following a destination path.

ZeroTier `zerotier_import_planet_file()` now snapshots the uploaded planet leaf identity and rechecks after private snapshotting, before NVRAM commit, and before final cleanup. A pre-commit replacement aborts and rolls back; a later upload arriving during the commit is preserved instead of being deleted. In-place mutation continues to import only the already captured private snapshot.

NFS `func_start()` previously redirected into `etab`, `rmtab`, and `xtab`. A symlink could make privileged startup truncate an unrelated file, while a hard link could truncate an alias. The new helper rejects symlink/non-regular/hard-linked leaves, stages a mode-0600 empty file in a private sibling directory, verifies leaf identity, and uses the firmware's BusyBox `mv -T` rename semantics for publication. Regression cases check symlink and hard-link sentinels remain intact and startup fails closed.

## Exact verification

- OpenVPN certificate/private-key workflow #47943429362: SUCCESS on validation SHA `9514dc8bf8f8811c70db9bbc7794efc5a4cf72ef`. Shell syntax and full OpenVPN caller regression passed, including CSR replacement during signing, partial static-secret output, and destination replacement. HTTPD Authentication/Security #47943429359 also SUCCESS on that SHA.
- ZeroTier lifecycle #47944637220: SUCCESS on exact source SHA `1eb772b3277e23868708174f9e5816dcc6287833`. It passed bounded lifecycle, persistent-config, RC integration, WAN-up failure propagation, and the new upload-leaf race regressions.
- NFS daemon start/reload #47945571934: SUCCESS on exact source SHA `7ee4dfc75a0c9850df8aa5c63393255f16247a70`. Shell syntax, lifecycle regression (including new symlink/hard-link cases), IPv4/IPv6 export ACL policy, EINTR-safe service wait, and RC status/path-filter checks all passed.
- AI handoff contract #47945571767: SUCCESS on exact main SHA `7ee4dfc75a0c9850df8aa5c63393255f16247a70`.
- XY-C1 firmware validation #47945571375: IN_PROGRESS on exact product-source SHA `7ee4dfc75a0c9850df8aa5c63393255f16247a70`. At last poll, checkout/ccache setup had completed and Go setup was running; firmware Build, TRX verification, and artifact upload had not yet completed. Do not claim L3 until all three pass on this exact SHA.
- Earlier XY-C1 #47944637051 on `1eb772b` was still in its Build step at last poll; the current run #47945571375 supersedes it.
- Host test Actions do not establish firmware L3 or physical-router L4. Target BusyBox/ash and MIPS/uClibc runtime behavior still needs hardware/target verification.

## Previous completed slices — do not repeat

- FRP watchdog/crontab target-only publication and hard-link winner rejection: `6a3c45e9ae765d56f1f89821e48b46a001f9b367`; exact FRP regression #47940670509 PASS.
- Paired-config transaction publisher/rollback and storage path hardening are already recorded in the roadmap and history.
- OpenVPN CSR identity fence, OpenVPN staged TLS static keys, ZeroTier planet upload leaf fencing, and NFS state-table staged reset are now implemented and covered by the Actions above. Do not re-audit these without a distinct new symptom.

## P2 continuation rules

Continue only on a distinct privileged writer with a concrete defect. Trace preflight, stage allocation, write, publish, rollback, cleanup, and caller result propagation. Check path/leaf substitution, symlink/hard-link/directory races, partial writes, mode/owner/link count, durability and retained last-good state. Add fault injection at the caller boundary.

Use the firmware's in-tree BusyBox sources/configuration to verify applet semantics. Do not assume GNU-only options, external coreutils behavior, or hardware-runtime success. Keep host L2, firmware L3 and physical hardware L4 separate.

## Verification boundary

- L1/L2: exact-head host Actions; OpenVPN, ZeroTier and NFS host suites above are PASS.
- L3: current XY-C1 #47945571375 on production-source SHA `7ee4dfc...` remains pending; require Build, TRX and artifact upload all PASS on one exact source SHA.
- L4: physical router and mounted-filesystem behavior NOT VERIFIED.
- No local test or build result is claimed.

## Exact first action for the next GPT

1. Fetch live `main` and poll XY-C1 run #47945571375; inspect all job steps, then record the exact source SHA and Build/TRX/artifact conclusions.
2. While that run is pending, continue a separate P2 review on a different privileged writer; do not repeat completed FRP, OpenVPN, ZeroTier, or NFS slices.
3. If the firmware run fails, inspect the actual failing step/log and fix the cause. Otherwise continue independent work.

## Cross-session execution mandate

Recover once, then execute. Keep work continuous across conversations. Use one atomic main commit per logical slice, create every blob and a complete Git tree before one commit, then update main using a non-forced compare-and-swap with the expected parent SHA. Never force-push or modify the frozen backup. Pending CI does not block independent work; do not ask the user what to do next.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and exact-head Actions before context exhaustion. Before context exhaustion, record only material changes to the current first action, validation boundary, or CI state. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit. Do not create a no-op commit.
