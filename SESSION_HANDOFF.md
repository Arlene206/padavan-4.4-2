## Current repository state

- Repository: `Arlene206/padavan-4.4-2`. Current `main`: `9514dc8bf8f8811c70db9bbc7794efc5a4cf72ef`. Develop on `main` only; use complete Git blob/tree/commit construction and a non-forced expected-SHA update.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Do not modify it. Legacy PR #1 is closed and unmerged.
- Firmware product-source tip for the latest work: `d93193f9f4d77175233f36ac01748b3b69b1b132`. Validation-only successors `b187ceb8`, `988eb5aa`, `45619eac`, `c1274ffc`, and `9514dc8` changed the test fixture/helper and roadmap; no product firmware source changed after `d93193f`.
- This session made two OpenVPN fixes: CSR identity fencing in `sign_cert()` (commit `8bc66e5ee55242374ed3ca007f79caf5c7a5c36c`) and private staged/atomic publication of newly generated TLS Auth and TLS-Crypt v2 keys (commit `d93193f9f4d77175233f36ac01748b3b69b1b132`). Follow-up test fixture commits corrected the fake OpenVPN output/race fixture, mapped staged-key chmod fault injection, and moved the staging-leak assertion before use.
- GitHub connector only. No local shell suite, firmware build, target BusyBox execution, or physical-router test was performed in this session.

## Active task

### OpenVPN static secret staging and CSR identity fencing — L2 Actions PASS; firmware L3 pending

`sign_cert()` previously removed the caller's CSR pathname unconditionally after OpenSSL signed it. The implementation now snapshots device/inode/link count/owner/mode/size/timestamps, checks again after signing before publishing the certificate, and rechecks immediately before unlink. A CSR replacement is preserved; a changed request aborts publication while retaining the last-good certificate.

`make_ta_tc2()` previously let OpenVPN generate new `ta.key` and `stc2.key` contents directly at live paths. The new helper creates a private sibling stage, requires non-empty output, protects it as mode 0600 before publication, revalidates the destination, then uses target-only rename. Failed/partial generator output is removed without leaving a truncated final key. A destination that appears/replaces the leaf during generation wins and is preserved.

Regression coverage in `scripts/tests/openvpn_cert_key_permissions.sh` includes:
- CSR replacement during signing: replacement survives, last-good certificate remains and private stage is cleaned.
- Partial TLS Auth secret generator output: no live truncated key or stage leak.
- Destination replacement while generating a TLS Auth key: raced content survives and stage is cleaned.
- Existing permission, no-follow, rollback and certificate generation/concurrency cases.

Exact verification:
- OpenVPN certificate private-key permissions #47943429362: completed SUCCESS on validation SHA `9514dc8bf8f8811c70db9bbc7794efc5a4cf72ef`. Both shell syntax and full OpenVPN regression passed, including the new CSR, partial-output and destination-race cases.
- HTTPD Authentication and Security Regression #47943429359: completed SUCCESS on the same validation SHA.
- AI handoff documentation contract #47942816677: completed SUCCESS on product-source commit `d93193f9f4d77175233f36ac01748b3b69b1b132`.
- XY-C1 Firmware Validation #47942816604: still IN_PROGRESS on product-source SHA `d93193f9f4d77175233f36ac01748b3b69b1b132`. Firmware input detection and all host integration checks completed PASS; `Build XY-C1` was still running at last poll; TRX verification and artifact upload remained PENDING. L3 is not yet verified.
- Older XY-C1 run #47941809067 on CSR-only source SHA `8bc66e5` is also a prior pending run; use #47942816604 for the later product-source tree. Do not claim L3 until Build, TRX and artifact upload all pass on one exact production-source SHA.
- Hardware L4 remains NOT VERIFIED.

### Previous completed work — do not repeat

- FRP watchdog/crontab target-only publication: `6a3c45e9ae765d56f1f89821e48b46a001f9b367`; exact FRP regression #47940670509 PASS. Its hard-link seed and cron destination race slices are already implemented.
- Older RWFS, Optware, storage and paired-config hardening is recorded in Git history and the roadmap. Do not reopen without a distinct new defect.

## P2 review scope

Continue caller-backed privileged storage/configuration work only when a distinct writer has a concrete defect. Trace preflight, stage allocation, write, publish, rollback, cleanup and caller result propagation. Check leaf replacement, symlink/hard-link/directory races, partial writes, mode/owner/link count, durability and retained last-good state. Add fault injection at the real caller boundary.

Target compatibility remains BusyBox ash/uClibc on XY-C1. Check applet options against repository configuration and in-tree target use; GNU host behavior alone is not target evidence. Do not assume GNU `mv -T` or `mv -nT` semantics exist on target unless the firmware applet or target runtime proves it. Keep host L2, firmware L3 and hardware L4 separate.

## Verification boundary

- L1/L2: exact-head host Actions only; OpenVPN L2 PASS on validation SHA `9514dc8...`.
- L3: pending XY-C1 #47942816604 on production-source SHA `d93193f...`; require input detection, Build, TRX verification and artifact upload all PASS on that same source SHA.
- L4: physical router and mounted-filesystem behavior NOT VERIFIED.
- No local tests/builds were run; all PASS claims above are GitHub Actions evidence.

## Exact first action for the next GPT

1. Fetch live `main` and poll XY-C1 run #47942816604. Inspect the exact job steps and confirm whether Build, TRX verification and artifact upload completed. Record the exact production-source SHA and do not infer L3 from host-only checks.
2. While XY-C1 is pending, continue an independent P2 review on a distinct privileged writer. Do not repeat the completed FRP publisher or OpenVPN CSR/static-key slices.
3. If the run fails, inspect the failing step/log and fix the actual cause; otherwise continue the next independent source slice.

## Cross-session execution mandate

Recover once, then execute. Keep work continuous across conversations. Use one atomic main commit per logical slice, with all blobs and a complete tree created before the commit; update main using a non-forced compare-and-swap with the expected parent SHA. Never force-push, create a working branch, or modify the frozen backup. PENDING CI does not block independent work. Do not ask the user what to do next.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and exact-head Actions before context exhaustion. Before context exhaustion, record only material changes to the current first action, validation boundary or CI status. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit. Do not create a no-op commit.
