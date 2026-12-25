# SESSION HANDOFF — 2026-12-24

## Latest checkpoint — 2026-12-24 — Restrict L2TP account metadata and harden EAPoL rollback regressions

- Latest source checkpoint before this documentation update: `dbd490b25c35adb324ab45173d3436e339b4b923`, parent `b034f9b95a31c7ea4f1d68c846da3e6f778e8c00`.
- This source checkpoint changes three files in one atomic tree/commit:
  - `trunk/user/rc/src/l2tp_config_file.h`: generated L2TP/LAC configuration is now published mode `0600` instead of `0644`. The file contains the configured PPP account name (WAN/VPN identity); the privileged `xl2tpd` process is started by rc, so world-readable access is unnecessary.
  - `trunk/user/rc/src/tests/l2tp_config_file.c`: the publication regression now requires owner-only mode `0600`.
  - `.github/workflows/l2tp-config-stability.yml`: static contract checks require the owner-only fchmod and the regression assertion.
- Exact Actions for `dbd490b25c35adb324ab45173d3436e339b4b923` have not yet been positively verified in this handoff snapshot. Do not claim the L2TP workflow PASS until its run for this exact SHA completes successfully. If the workflow is not present for the SHA, verify the path-filter configuration and exact run metadata rather than assuming.
- No physical-router L4 test is claimed.

## Current repository state

- Source checkpoint: `dbd490b25c35adb324ab45173d3436e339b4b923`.
- Frozen backup branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. It is read-only; do not update or force-push it.
- This handoff-only commit is intended as a direct child of the source checkpoint above. Re-fetch live `main` at session start and record the actual head; a rotator may have advanced it after this snapshot.
- Repository startup protocol was restored earlier in the preceding development session. Do not repeat already-completed audits or re-open closed tasks without new evidence.
- All development pushes in this sequence used complete blobs, one full Git tree, one commit, and `update_ref(force=false, expected_sha=...)`. Never use force push.

## Active task

1. First inspect Actions for source checkpoint `dbd490b25c35adb324ab45173d3436e339b4b923`, especially the `L2TP Config File Stability` job. Verify it is running against this exact SHA and inspect all steps. PENDING must not block independent work.
2. After Actions verification, continue auditing the L2TP config writer in `trunk/user/rc/src/net_ppp.c`. The writer serializes values that originate in WAN/VPN configuration into xl2tpd config syntax. Check whether peer/account values containing CR/LF or config metacharacters can inject extra xl2tpd directives; establish input validation and add a focused regression only if an actual unescaped path is confirmed.
3. Check the permissions of the PPP options file referenced by the L2TP config (`/tmp/ppp/options.wanN`). That file can contain authentication secrets; verify the exact creation path, mode, ownership, and the user context of pppd/xl2tpd before changing anything.
4. Continue with a separate concrete source defect after these checks. Do not treat a suspected issue as confirmed without tracing the caller and runtime permission requirements.

## Source work preserved

- `a32e7bf03e6928efa6b6fc4ee83ba2fc896968e1` introduced coherent NVRAM transactions for LAN authentication credential reads/writes, EAPoL mode/user/password snapshots, and the WAN UI auth group. The earlier question whether `auth_kabinet_read_value()` could mix values from different NVRAM generations is closed by this change.
- `2325383d63ee3180e301e1d15dab3bfe22c85e70` corrected the EAPoL static checker to expect the transactional snapshot helper and fixed the credential tuple rollback test's write indices.
- `d571711a2dfc75bc723e2f672a1d7e2417949338` updated the WAN firewall checker for the transactional WAN auth group. Its first helper-body extraction was broken; `220e0cb5d0865875307e299580b91c1c33eb822e` repaired it by using the existing `body()` parser. The corresponding checker defect is closed.
- `308eed4ba2886c62c499dda10a2e610e7fff24a5` fixed EAPoL daemon-start rollback: save the previous `/etc/wpa_supplicant.conf` before stopping current daemons, restore the old configuration/service pair when the new supplicant or CLI launch fails, remove the newly published file when no old config existed, and preserve the launch errno. Added a mode-0600 same-directory backup policy and regression coverage.
- `980321fdc86608f1643da9b35d94c3a56d6a9dd0` added `O_NONBLOCK` before opening the existing WPA config, so a FIFO path cannot hang before the regular-file check. The FIFO regression runs a child with bounded polling.
- `65ef65bb7fcf85f31170701dd1c5bb6d7832945d` added symlink-source rejection coverage (`O_NOFOLLOW` must return `ELOOP`, and the target must remain unchanged).
- `b034f9b95a31c7ea4f1d68c846da3e6f778e8c00` fixed a race in the FIFO regression: after the final sleep, reap once more with `waitpid(WNOHANG)` before declaring the child blocked.
- `dbf2518f08086c76f552873644b7295cbb6d6976` corrected the PPP username/password rollback fixture's expected setter count (the failed write and both rollback attempts are counted).
- `63446dd665b5b24b5210e9cbc0a20e5f63544e4c` corrected the EAPoL test checker to inspect parameterized calls in the test's `main()`, not assume every call is argument-free.
- `851fb26f22dce70872257481109759be84523061` updated the WAN checker for grouped PPP credential staging; `84ba02a18ef325969592ddfab2fa98686cc6ba5d` fixed its fixture binding so the checker reads `wan_nvram_status_policy.c` instead of an undefined `wan_test`.
- `8a70be5331a3462e6d3e081f308ded109193202c` and `c9b4e612fc827cd0120fc0fc30f26e0a255a4af8` corrected stale process-lifecycle assertions for the new transactional EAPoL and LAN-auth getters.
- `2ff793c9ae1de1e1ea8e63106a168dac31cd7555` added a PPP auth tuple regression for rollback of a previously absent username key. Its first Actions attempt exposed a missing local `int i` declaration in the fake setup. `f2e71093b8d5e7804b345009b0ab9afe71270a53` fixed that compile failure; WAN route operation status regression run `51706765971` completed successfully on the corrected checkpoint.
- `f2e71093...` confirms the transaction rollback fixture models `NULL` as key removal. Kernel/user-space inspection showed `nvram_set(name, NULL)` follows the `nvram_unset()` path and removes the tuple; the absent-key rollback case is now covered. This NVRAM NULL-value semantics investigation is closed.

## Exact Actions evidence on recent source/test checkpoints

- `f2e71093b8d5e7804b345009b0ab9afe71270a53`: WAN route operation status regression run `51706765971` — completed/success. This is the exact run that validated the absent-PPP-username rollback regression after the fixture compile fix.
- `c9b4e612fc827cd0120fc0fc30f26e0a255a4af8`: process inventory/lifecycle regression run `51705808584` — completed/success after its EAPoL transaction getter checker was corrected.
- `980321fdc86608f1643da9b35d94c3a56d6a9dd0`: EAPoL config stability run `51706063844` — completed/success; NVRAM transaction boundary audit run `51706063915` — completed/success.
- `84ba02a18ef325969592ddfab2fa98686cc6ba5d`: WAN route operation status regression run `51705628771` — completed/success after fixing the checker fixture binding.
- `63446dd665b5b24b5210e9cbc0a20e5f63544e4c`: EAPoL config stability run `51705094967` — completed/success after fixing parameterized test-call checking.
- Older confirmed parent-checkpoint regression results remain useful only as history; do not inherit PASS status across a newer SHA.
- `dbd490b25c35adb324ab45173d3436e339b4b923`: L2TP config stability result is not confirmed here. Re-fetch the exact run and record status after this handoff.

## Completed test failure diagnosis

- `2ff793c9...` WAN route status workflow failed at compile because `fake_auth_stage_init()` referenced `i` without a declaration; fixed in `f2e71093...`, then exact run `51706765971` passed.
- Earlier EAPoL workflow failures on `a32e7bf...` came from stale static assertions and an incorrect injected rollback write index; corrected by `2325383...`.
- `d571711...` WAN firewall checker failure was its own malformed function-body extraction; fixed by `220e0cb...`.
- Do not mark parent-SHA FAIL as a failure of later corrected source unless the same failure reproduces on that later SHA.

## Exact first action for the next GPT

1. Re-fetch live `main` and `backup/pre-plugin-overhaul-2026-11-14`. Preserve any newer rotator advancement and verify the backup is still `72f4f157a084f8184b9597ca5bf334b8080e5807`.
2. Fetch Actions by exact head SHA `dbd490b25c35adb324ab45173d3436e339b4b923`. Confirm the L2TP config workflow's permission regression is green; if it fails, inspect the exact job log and fix the assertion or implementation without claiming PASS prematurely.
3. Continue the two L2TP follow-up checks under Active task: config-line injection from untrusted line breaks, then permissions of the PPP options file containing secrets.
4. Commit each logical repair atomically (complete blob set → one full Git tree → one commit); update `main` only with `force=false` and the freshly fetched `expected_sha`.
5. Keep the backup branch untouched and leave the next handoff with exact commit SHA, exact Actions run IDs/statuses, and the next source task.

## Reviewed without a new confirmed defect

- The current L2TP config writer creates a same-directory temporary file, rejects symlink/foreign-owner directory states, uses `mkstemp`, flushes/fsyncs the file, renames atomically, and fsyncs the parent directory. The owner-only mode correction in `dbd490b...` is in addition to those protections.
- The generated L2TP config contains a PPP account name and an options-file path; the config writer observed here does not itself emit the PPP password. The options-file mode still requires a separate trace.
- The prior storage-lock, LAN-auth redirect, PID-file, K95/Optware, MiniUPnP, SSH firewall apply, WDS/APCLI, DHCP-route, and Shadowsocks-duplication investigations were already reviewed in earlier sessions. Do not repeat them without new evidence.
- No physical-router L4 test is claimed.
