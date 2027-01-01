# Cross-session execution mandate

## Current repository state

- Live `main` base for this validation repair: `96f8484a3c6b9e946b1fd769706144b620d25b12`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only and unchanged.
- Current source product history includes the user-added RT3352 iNIC selector snapshot at `a3a642f2f960251a7534aff3143c3dfe121cd9d7`. Later commits `1d596203`, `e3627d64` and `d6033b46` repaired stale wireless/USB source contracts; no production C changed in those checker-only descendants.
- Exact push Actions on `d6033b463d50db2818c6c04e4e0698633cd84ce9`: Wireless radio #53179907087 PASS, 802.1X event-loop #53179907109 PASS, AI handoff docs #53179907042 PASS, HTTPD #53179907064 PASS, six MiniUPnP regressions #53179907080/#53179907067/#53179907068/#53179907020/#53179907070/#53179907130 PASS. No exact-head XY-C1 Build/TRX/artifact is claimed for this checker-only tree.
- No local checkout, target cross-toolchain or physical router is available.

## Active source task

### Complete validation of the WINS selector-generation race fix

- Commit `96f8484a3c6b9e946b1fd769706144b620d25b12` implements a checked post-transition `wins_enable` read after the Samba/storage transition and before DNSMasq refresh. The dual-generation policy refreshes when either endpoint is enabled or either selector read is unknown/invalid; stable known 0 -> 0 remains the no-refresh path.
- The exact-head Samba run #53181237326 compiled and ran the GNU89/ASan/UBSan Samba process-policy test successfully, including the new dual-generation cases, then failed at the inline source contract (embedded Python line 566). That contract still searched for the removed `samba_wins_dhcp_refresh_required()` call inside `restart_smbd()`; the new standalone WINS source checker was consequently skipped.
- The exact-head AI handoff run #53181237226 failed because this file did not contain the exact governance phrase `one atomic main commit`. This repair updates both stale contracts; it does not alter product C code.
- Storage hotplug #53181237289, workflow-size #53181237367, XY-C1 firmware #53181237335, storage-stop #53181237364 and process lifecycle #53181237436 were not terminal at the last poll; inspect their final status against their own exact SHA.

## Verification boundary

- On `96f8484a3c6b9e946b1fd769706144b620d25b12`, the new Samba process-policy compile/run passed; the workflow stopped at the stale inline WINS refresh source assertion before it could run the new standalone checker.
- AI handoff docs failed only because the atomic-commit rule lacked the exact required phrase. Both failures are addressed in this checker/handoff-only commit.
- Storage hotplug, workflow-size, XY-C1 and other exact-head workflows were pending/in progress at the last poll. No XY-C1 build/TRX/artifact PASS is claimed.
- No local host tests (no checkout), no new target firmware/TRX artifact, and no physical-router L4 validation are claimed.

## Exact first action for the next GPT

1. Inspect exact push-SHA Samba share stability, AI handoff docs and workflow-size. Confirm the inline WINS dual-snapshot contract and the standalone `check_samba_wins_restart_refresh.py` both pass.
2. Recheck storage hotplug #53181237289, XY-C1 #53181237335, storage-stop #53181237364, process lifecycle #53181237436 and all other runs launched on `96f8484a3c6b9e946b1fd769706144b620d25b12`. Do not claim firmware build unless Build XY-C1, TRX verification and artifact upload all pass.
3. Once those checks are green, continue a caller-backed P1 service-lifecycle/network-state defect outside the fixed WINS generation race and previously closed iNIC/MAN snapshot slices.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion, finish the active safe slice, verify its exact commit SHA and relevant Actions, and leave the next task explicit.

Inspect live main and exact-head relevant Actions before ending. Record material CI transitions and the next unfinished source task. Finish the current safe slice and leave an explicit SHA-scoped validation boundary. If these facts remain accurate, do not create a no-op documentation commit.

## Continuous execution rules

- one atomic main commit: stage all changed blobs in one complete tree and create one commit, then update main with the expected parent SHA using a non-forced compare-and-swap. Never publish per-file partial commits or force-push. Preserve unchanged tree entries.
- PENDING does not block independent work. Diagnose FAIL from full logs. Never claim unrun tests, firmware artifacts or hardware checks.
- Recover the project once per handoff. Do not ask what to do next or request repeated authorization. Preserve the frozen backup and all historical handoff archives byte-for-byte.
