## 2026-12-28 continuation checkpoint — current

## Current repository state

- Product source/test baseline: `7a546f6e1cbe8e25b359ffb315f84b4234a86f82`. Regression fixture fix: `983bb1dd78a3e2b91a3363e6a7809507cda8d20a`. Production storage rollback fix `829844baef69806bf786dd87caf06c915cb2f96c` restores whole-device nodes and child partitions independently.
- Storage checker fixes: `06f0005c831b023589dade939bab145e1ff1a514`, `07f05c5f66faa65317ea9657f7545442bb3b8e13`, `5cfa7814679449e60f078114d4056801956964f3`, and `b34cb6bd7de686895cc3e71203d5f0a20c2df802`. The b34 exact-head storage run passed its first 65 compiled/source checks and the first final assertion, then failed at line 4189 because a duplicate lower checker block still expected two separate phase flag assignments. Production has one combined declaration; this follow-up changes that stale check to the already-established whitespace-tolerant combined-declaration regex.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Never modify it. Startup recovery and backup-branch audit were already completed; do not repeat.
- Main-only atomic workflow: create all blobs, one complete tree and one commit, then update `main` non-forced with `expected_sha`. Re-fetch live main before every ref update.

## Active task

Close the final USB storage exact-head checker failure.

- Exact-head USB storage run #52455710419 on `b34cb6bd7de686895cc3e71203d5f0a20c2df802` completed 67 steps: 66 PASS, one failure in the last `scripts/check_storage_safe_remove.py` source contract.
- Failure is a stale duplicate phase-flag declaration check at line 4189. The actual `services_stor.c` declaration is `int storage_apps_stopped = 0, storage_eject_attempted = 0;`; the earlier checker block already validates it with a whitespace-tolerant regex. The current correction applies that same semantic contract to the extracted `storage_eject` body, leaving stop/eject/unmount ordering and snapshot-transfer assertions intact.
- Exact-head AI handoff documentation #52455710462 PASS. HTTPD #52455710467, 802.1x #52455710331 and all six triggered MiniUPnP checks #52455710440/#10441/#10453/#10461/#10492/#10510 PASS.
- Exact-head XY-C1 #52455710401 PASS as host-only validation: production-input detector succeeded but Build XY-C1, TRX verification and artifact upload were skipped because this commit only changes checker/documentation files. This is not L3 firmware evidence.

## Verification boundary

- The current combined-declaration checker correction and docs have not yet run on Actions. Require exact-new-head USB storage and AI handoff documentation PASS before closing the checker slice.
- Production storage rollback code has host regression coverage, but a same-source XY-C1 Build/TRX/artifact pass for post-`5e567e6` production source is not established in this session. The b34 XY run was host-only. Physical-router L4 remains NOT VERIFIED.
- Earlier storage checker failures were distinct and repaired in sequence: Python syntax, multiline call formatting, undefined policy binding, and now this duplicate stale phase declaration.

## Exact first action for the next GPT

Inspect exact-head USB storage hotplug and AI handoff documentation Actions for the combined phase-flag declaration assertion. If either fails, inspect its job log and fix the causal issue. Once both pass, resume a distinct caller-backed P1 reliability item from the roadmap; do not repeat startup recovery, PID 1 notification-queue review, Aria2 FD-9 review, or completed storage rollback analysis.

## Mandatory handoff checkpoint

Every session MUST inspect the live repository state before ending. The checkpoint is mandatory; a document edit is conditional. If all facts and the first action remain accurate, leave this file untouched and do not create a no-op commit.

# Cross-session execution mandate

Use one atomic main commit per logical source/test slice. This requires one complete tree and one atomic main commit, followed by a non-forced expected-SHA update; never expose partial multi-file states. Before context exhaustion, finish the current safe slice, commit and check exact-SHA Actions, then leave a factual first action for the next GPT. Continue across conversations; recover once, then execute. Do not ask the user what to do next.
