# SESSION HANDOFF — 2026-12-25 (latest checkpoint: PPPD/PPTP bounds and USB modem RAS paths)

# Cross-session execution mandate

Continue the existing development stream without repeating completed recovery or audits. Source changes follow one atomic main commit per logical slice, with all blobs and one complete Git tree created before a non-forced compare-and-swap update. Before context exhaustion, leave this handoff accurate and executable. Do not ask the user what to do next.

## Current repository state

- Repository: \`Arlene206/padavan-4.4-2\`.
- Live \`main\` at this checkpoint: \`3a53eade01368eab53da74d026695916057ddcb8\`.
- Protected \`backup/pre-plugin-overhaul-2026-11-14\`: \`72f4f157a084f8184b9597ca5bf334b8080e5807\`; unchanged and must remain untouched.
- The one-time startup recovery, bootstrap/protocol review, and branch check were already completed in this workstream. Do not repeat broad startup audits unless new evidence indicates drift.
- All source changes described below were created as complete Git trees and pushed to \`main\` with \`force:false\` and the expected parent SHA. No force push has been used.

## Active task

The previous handoff's modem local-control input-boundary task is now implemented in two atomic source slices:

1. \`60c49e68ef22609047ef040ba3351d9632ca3eb2\` — USB modem RAS peer path validation.
   - \`launch_wan_modem_ras()\` previously used small fixed \`call_file[16]\`/\`call_path[32]\` buffers and ignored both \`snprintf\` return values. Its only production caller is the current \`start_wan()\` loop, which iterates primary unit 0 only.
   - Added \`modem_wan_ras_peer_paths_format()\`: it rejects unsupported units and non-absolute peer directories, checks both formatting results for negative/truncated output, clears outputs on every failure, and prevents the RAS launch path from writing/executing/unlinking a peer file when path creation fails.
   - Added boundary tests for unit 0, negative and out-of-range values including \`INT_MIN\`/\`INT_MAX\`, invalid relative directories, and both output-buffer truncation cases.
   - Updated the existing modem source checker. No new workflow was needed: the existing USB modem workflow already builds/runs the regression under GNU89 ASan/UBSan and the XY-C1 source detector already watches the changed RC files.

2. \`3a53eade01368eab53da74d026695916057ddcb8\` — PPTP dial-number and PPP peer-options path bounds.
   - In \`pptp_call_open()\`, the old code copied into the 64-octet NUL-terminated wire field and narrowed \`strlen(phonenr)\` to a 16-bit length before clamping. The new helper clears the complete field, clamps to at most 63 data bytes, writes the NUL, then narrows the bounded length into \`phone_len\`.
   - In PPPD \`callfile(argv)\`, the old path-length expression was stored in an \`int\` and passed to \`slprintf\`. The new checked \`size_t\` path builder preserves rejection of absolute peer names and exact \`..\` components, allows nested peer names as before, checks addition overflow, and allocates/copies an exact-sized path.
   - Added GNU89 host tests for empty/short/exact-capacity/oversized dial numbers, complete zero-padding, peer path joining, traversal rejection, nested valid names, and length arithmetic overflow.
   - Added a source-contract checker and focused Actions workflow. Added every changed PPPD/PPTP source, header, Makefile, test, checker and workflow path to the XY-C1 firmware-input filter.

3. \`331b552f819455071aceec7d85da421b27c73bfb\` — bounded XUPnPD UI restart.
   - Revalidated the exact PID-file and \`/proc/<pid>/stat\` generation before SIGTERM and the bounded SIGKILL fallback. Replacement/unreadable/unknown generations fail closed; restart runs only after confirmed exit.

## Verification boundary

- USB modem RAS path: standalone GNU89 ASan/UBSan regression passed locally; exact-head USB modem workflow run \`51787410969\` on \`60c49e68ef22609047ef040ba3351d9632ca3eb2\` completed PASS, including the modem WAN regression and startup/firewall source-contract step. Exact-head XY-C1 run \`51787411181\` was still building at the last poll: Build XY-C1 IN_PROGRESS; TRX verification and artifact upload PENDING.
- PPPD/PPTP bounds: standalone GNU89 \`-Wall -Wextra -Werror\` ASan/UBSan harness passed; exact-head host regression run \`51788132072\` on \`3a53eade01368eab53da74d026695916057ddcb8\` completed PASS, including compile, execution, and production/source-filter checker. Exact-head XY-C1 run \`51788131928\` was IN_PROGRESS at the last poll, with Build XY-C1 still PENDING; TRX verification and artifact upload PENDING.
- XUPnPD: exact-head restart regression run \`51785484643\` completed PASS. Its matching XY-C1 run \`51785484582\` completed PASS, including Build XY-C1, TRX verification, and artifact upload.
- The AI handoff documentation workflow run \`51788131951\` on \`3a53eade01368eab53da74d026695916057ddcb8\` failed because this handoff had not yet included the required mandatory end-of-session checkpoint section. This edit adds that section; the new handoff revision must be revalidated by its exact-head Actions before claiming the documentation check PASS.
- A conditional or pending firmware job is not L3 evidence. Do not claim firmware L3 for the modem or PPPD/PPTP slices until their respective exact-SHA XY-C1 Build, TRX verification, and artifact upload steps all complete successfully.
- No physical router test was performed in this session. Physical-device runtime/L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live \`main\`; inspect exact-SHA XY-C1 run \`51787411181\` for \`60c49e68ef22609047ef040ba3351d9632ca3eb2\` and run \`51788131928\` for \`3a53eade01368eab53da74d026695916057ddcb8\`. Require Build XY-C1, TRX verification, and artifact upload to PASS separately for each SHA. Investigate any failure from its job logs; a pending build does not block an independent source task.
2. Inspect the AI handoff documentation contract on the new handoff commit. If it fails, use its exact job log to correct the current record and re-run the required checks; do not claim PASS prematurely.
3. Continue with another distinct caller-backed P1 defect from the current roadmap. Modify source, run focused tests, make one atomic commit, then inspect Actions for that exact SHA. Preserve the physical-router L4 boundary.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session must inspect live \`main\`, protected backup state, current source/test commit, exact-SHA test and Actions status, and the first next task before ending. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. Update this handoff when any of those facts or the first action changes. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit. Never create a no-op commit or claim a test, build, artifact, or hardware result that was not observed.


---

## Archived checkpoint notes
