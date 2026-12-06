## Current repository state

- Main-only continuous development. This MTD source slice is parented to the live main SHA 390e922d9ecdf11f59a7709e85264171bae020a5; the next session must fetch live main and exact-head Actions before writing.
- Frozen backup branch backup/pre-plugin-overhaul-2026-11-14 remains 72f4f157a084f8184b9597ca5bf334b8080e5807, read-only.
- AliDDNS retry-lock publication is L2/ACTIONS VERIFIED on the pre-MTD parent: exact AliDDNS transport/lifecycle-lock run #47653083753 PASS, including the injected raced-symlink regression, cleanup and source contract. The c4a fixture failure #47652722188 was a newline-escape false negative; commit 390e922 corrected the sentinel and PID-unique .stage.$$ path.
- Parent 390e exact-head checks PASS: process inventory #47653083725; process lifecycle umbrella #47653083705; AI handoff #47653083772; HTTPD #47653083773; 802.1x #47653083784; MiniUPnP UDP #47653083742, NFQUEUE #47653083681 and select #47653083841.
- New MTD slice wraps only the read-only MEMGETINFO and MEMGETBADBLOCK probes with four bounded EINTR retries; destructive MEMERASE/MEMUNLOCK remain single-shot. Local GNU89 + ASan/UBSan fault-injection test PASS. Exact-head MTD host/source-contract and XY-C1 checks are pending at commit time.
- Parent XY-C1 #47653083824 was IN_PROGRESS at Build XY-C1, with TRX verification/artifact pending before this follow-up. It does not validate the MTD source in this slice; require a new exact-source XY-C1 Build, TRX and artifact PASS before L3.
- Physical-router L4 remains NOT VERIFIED.

## Active task

1. Verify the new read-only MTD ioctl retry helper with the exact-head Flash MTD host workflow; require both the GNU89/ASan/UBSan test and the source-contract step to PASS.
2. Verify the current MTD production source with exact-head XY-C1; require Build, TRX verification and artifact upload all PASS before L3.
3. Continue independent source-backed reliability work while pending Actions run. Keep the frozen backup read-only.

## Verification boundary

- Local test trunk/user/shared/src/tests/flash_mtd_ioctl_retry_policy.c: GNU89, -Wall -Wextra -Werror, ASan and UBSan compile/run PASS in this session.
- GitHub exact-head host workflow and firmware workflow for this new source change are PENDING at commit time; no Actions PASS or firmware L3 claim is made for it.
- Exact parent 390e AliDDNS/process/AI/HTTPD/802.1x/MiniUPnP workflows listed above are PASS. Parent XY-C1 #47653083824 was still building before this source change and cannot be used as the current-source gate.
- Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main, verify the frozen backup ref remains unchanged, then inspect Actions attached to the exact live main SHA. First poll the Flash MTD ioctl errno cleanup regression workflow for the read-only ioctl GNU89/ASan/UBSan regression and full source contract. Poll the exact-head XY-C1 run separately and require Build, TRX verification and artifact upload all PASS before marking this MTD source L3. On failure, inspect job logs and fix the actual failing contract; never use a parent or docs-only descendant as the source gate. Continue independent work while any unrelated workflow is pending. Frozen backup stays read-only; physical-router L4 NOT VERIFIED.


## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform an end-of-session accuracy checkpoint against live main, branches and exact-SHA Actions before ending.
Every session MUST inspect the live repository state and exact-head Actions; record relevant PENDING to PASS/FAIL changes.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

Each logical task must produce one atomic main commit: create all blobs, one complete Git tree, one commit parented to the immediately observed main SHA, then update main with a non-forced expected-SHA compare-and-swap. Never split one logical change into per-file commits, never force-push and never modify the frozen backup.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result and CI boundary. Do not stop at analysis or ask the user to choose the next task.