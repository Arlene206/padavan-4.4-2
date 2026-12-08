## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Live `main` at checkpoint: `b834d9cbab68aed6ffff8766cb305054f4f5afca`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. It remains untouched; legacy PR #1 is closed and unmerged.
- Continue on `main` only. For each logical change create all blobs and one complete tree, commit once, then update with `force:false` and `expected_sha`. Re-fetch main before every write; other sessions may advance it.
- This session used only GitHub APIs. No local shell/C tests or firmware builds were run.

## Current active work

### NFS exports override self-reference guard

`write_nfsd_exports()` previously accepted a valid custom `/etc/storage/exports` target even when its resolved path chain reached the `/etc/exports` entry that the writer replaces. Publishing `/etc/exports -> /etc/storage/exports` in that case creates a symlink cycle.

The new path policy canonicalizes parent directories without following the final entry, then walks each symlink using `lstat/readlink` with a 40-link bound. It rejects a self-reference and fails closed when the chain cannot be inspected. Tests cover absolute and relative direct links, intermediate links, a parent-directory alias, an independent target, a dangling link and a symlink loop.

Current checkpoint commit: `b834d9cbab68aed6ffff8766cb305054f4f5afca`. NFS exact-main workflow: No NFS run found for exact current main.

## Completed filesystem-hardening slices — do not repeat

- OpenVPN CSR identity fencing: `8bc66e5ee55242374ed3ca007f79caf5c7a5c36c`.
- OpenVPN staged TLS Auth/TLS-Crypt v2 key publication: `d93193f9f4d77175233f36ac01748b3b69b1b132`. New keys are privately staged, mode 0600 before publication, destination identity rechecked, then target-only renamed.
- ZeroTier uploaded planet leaf identity fencing: `1eb772b3277e23868708174f9e5816dcc6287833`. A newer upload replacing the path during NVRAM commit is preserved.
- ZeroTier same-inode upload mutation detection: `1c6fff91e663dcb29811a0cf1cdc645c8f653194` plus checksum correction `e5d761fe26e7fb7c38ebe26749dfd5c579365b90`. BusyBox 1.24 formats stat %y/%z at whole-second precision; XY-C1 config has `CONFIG_MD5SUM=y`, so the source uses md5sum to detect equal-size same-second mutations. The first static checker failure was a scope error (checksum assertions attached to `planet_body` instead of `planet_import_body`); checker-only fix committed as `97afba6672a34eab2b20935a1a34c6d8f097cea7`.
- NFS recovery-table alias-safe reset: `7ee4dfc75a0c9850df8aa5c63393255f16247a70`. `etab/rmtab/xtab` resets stage privately and rename onto the leaf; symlink/hard-link aliases are rejected.
- FRP watchdog/crontab target-only publication and hard-link winner rejection: `6a3c45e9ae765d56f1f89821e48b46a001f9b367`.
- Paired-config and Samba/FTP/Firefly/MiniDLNA config transaction primitives are already hardened; only revisit for a distinct defect.

## Exact CI evidence known at checkpoint

- OpenVPN certificate/private-key workflow #47943429362: SUCCESS on validation SHA `9514dc8bf8f8811c70db9bbc7794efc5a4cf72ef`; CSR identity, partial static-key output and destination-race regressions passed. HTTPD Auth/Security #47943429359 also SUCCESS on that SHA.
- ZeroTier lifecycle #47944637220: SUCCESS on exact source SHA `1eb772b3277e23868708174f9e5816dcc6287833`.
- NFS daemon start/reload #47945571934: SUCCESS on exact source SHA `7ee4dfc75a0c9850df8aa5c63393255f16247a70`.
- Latest ZeroTier checksum-contract rerun #47948456525: `completed/success` on `97afba6672a34eab2b20935a1a34c6d8f097cea7`.
- XY-C1 firmware validation #47948038833: `completed/success` on product-source SHA `e5d761fe26e7fb7c38ebe26749dfd5c579365b90`. Require Build, TRX verification and artifact upload all PASS on one exact product-source SHA before claiming L3.
- Hardware L4 (physical router/mounted filesystem) remains NOT VERIFIED.

## First actions for the next GPT

1. Poll the NFS workflow created for the latest main SHA `b834d9cbab68aed6ffff8766cb305054f4f5afca`. If it fails, inspect the exact failed compile/test/static-contract step and logs; do not claim the new path-chain guard passed without exact-head CI.
2. Poll ZeroTier checksum-contract rerun #47948456525 and XY-C1 firmware run #47948038833. Record Build/TRX/artifact separately and retain the product-source SHA.
3. Continue on a distinct privileged writer only after a concrete defect is found. Do not repeat OpenVPN, ZeroTier leaf/checksum, FRP, or NFS recovery-table work already listed above.

## Verification boundary and execution rules

- L1/L2: exact-head host Actions. Do not infer firmware compatibility from host tests.
- L3: XY-C1 firmware input detection, Build, TRX verification and artifact upload must all PASS on the same product-source SHA.
- L4: physical-router behavior is NOT VERIFIED unless explicitly tested.
- Target is BusyBox ash/uClibc on XY-C1. Verify applet semantics against in-tree BusyBox sources/configuration; GNU host behavior alone is not target evidence.
- Recover repository state once, then implement. Pending CI never blocks independent work. Keep each change atomic; never force-push or alter the frozen backup.

## Mandatory handoff checkpoint

Every session must inspect live main, backup and exact-head Actions before context exhaustion. Update this file only when first action, validation boundary, or CI state materially changes. If nothing changed, record no new commit.
