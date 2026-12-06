## Current repository state

- Main-only continuous development. The U2EC UDP discovery framing slice is committed in THIS COMMIT; verify live main before any subsequent write.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only.
- Exact parent `7eae61a65c2230bdd0cfbaae6434e982ff9ece41`: LPRng Checkread/Checkwrite workflow #47657433914 PASS; AI handoff #47657433994 PASS; 802.1x #47657433881 PASS; MiniUPnP NFQUEUE #47657433925, UDP #47657433888, select #47657434023 PASS; HTTPD #47657433905 PASS; process inventory #47657433811 PASS; LPRng SIGCHLD #47657433883 PASS. NVRAM #47657433915 and XY-C1 #47657433934 were IN_PROGRESS at last poll.
- New U2EC finding: discovery UDP received a 5-byte buffer with plain recvfrom(), allowing oversized datagrams beginning with GETIP to be silently truncated and accepted. This slice adds MSG_TRUNC exact-length validation and bounded EINTR retry, with short/oversized/success/retry tests.
- Physical printer L4 remains NOT VERIFIED.

## Active task

1. Poll the exact-head U2EC bounded TCP framing/socket stability regression for THIS COMMIT; require GNU89, ASan/UBSan runtime and the production source contract to pass.
2. Poll a fresh exact-head XY-C1 run through Build, TRX verification and artifact upload. All three must pass on the same source SHA before claiming firmware L3.
3. Continue independent reliability fixes while Actions are pending. Preserve the frozen backup.

## Verification boundary

- Parent `7eae61a65c2230bdd0cfbaae6434e982ff9ece41`: exact-head LPRng Checkread/Checkwrite #47657433914 PASS; AI handoff #47657433994 PASS; 802.1x #47657433881 PASS; MiniUPnP NFQUEUE/UDP/select #47657433925/#47657433888/#47657434023 PASS; HTTPD #47657433905 PASS; Process inventory #47657433811 PASS; LPRng SIGCHLD #47657433883 PASS. NVRAM #47657433915 was auditing raw ioctl paths; XY-C1 #47657433934 was still in progress.
- Focused U2EC UDP test compiled and passed with GNU89, AddressSanitizer and UndefinedBehaviorSanitizer. Exact-head U2EC and XY-C1 checks for THIS COMMIT are pending at publication. No firmware L3 is claimed.
- Physical-printer/router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and resolve THIS COMMIT to its full SHA; confirm the frozen backup SHA. Poll the U2EC socket stability workflow and XY-C1 run attached to that exact SHA. Diagnose any compile, sanitizer or source-contract failure from its job log before continuing; do not reuse parent `7eae61a` XY-C1 for this U2EC change.


## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform an end-of-session accuracy checkpoint against live main, branches and exact-SHA Actions before ending.
Every session MUST inspect the live repository state and exact-head Actions; record relevant PENDING to PASS/FAIL changes.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

Each logical task must produce one atomic main commit: create all blobs, one complete Git tree, one commit parented to the immediately observed main SHA, then update main with a non-forced expected-SHA compare-and-swap. Never split one logical change into per-file commits, never force-push and never modify the frozen backup.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result and CI boundary. Do not stop at analysis or ask the user to choose the next task.