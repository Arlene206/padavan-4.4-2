# Cross-session execution mandate

Continue on live `main` as the same autonomous developer. Recover repository state once, then implement concrete defects. Each logical task is one atomic main commit: create all required blobs, one complete Git tree and one commit, then update `main` with `expected_sha` and `force=false`. Pending Actions do not block independent work. Never force-push, mutate the frozen backup, create development branches or PRs, publish partial multi-file changes, or claim unobserved results.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; authorized development target: `main`.
- Parent main SHA for the OpenVPN TAP bridge error-propagation fix: `4e9400d72e5690662fb77bf0ee88dfcc417a08d8`. Fetch live main before any subsequent write.
- Frozen archive: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify, recreate, delete, rename or develop from it.
- Preserve Linux 4.4, MIPS/uClibc, GNU89 and BusyBox ash compatibility.
- No physical-router L4 validation is claimed.

## Active task

OpenVPN TAP startup and teardown previously ignored the return value from `br_add_del_if()`. A failed bridge attach therefore allowed OpenVPN startup to report success while the TAP port was disconnected; a failed detach was likewise ignored before attempting `--rmtun`. The helper is idempotent for already-satisfied add/delete requests, so check and propagate both operation results without breaking repeated calls.

The production fix stores the attach/detach status and returns immediately on failure. TAP device removal is not attempted unless the bridge detach succeeds. The new source-contract checker verifies the ordering and the idempotent helper contract; the OpenVPN PID-file-authority workflow runs it on every relevant push/PR.

## Verification boundary

- Previous exact-SHA build checkpoint: `80c328daf45499f257dc8e5f0dcad681e83920db`.
- XY-C1 Firmware Validation run `51940154829` on that exact SHA: SUCCESS. `Build XY-C1`, `Verify TRX output`, and artifact upload all completed successfully.
- Artifact: ID `17908603560`, name `XY-C1-firmware-80c328daf45499f257dc8e5f0dcad681e83920db`, 13,039,698 bytes, unexpired at observation. This establishes exact-SHA firmware build/TRX/artifact (L3) evidence only; hardware L4 remains NOT VERIFIED.
- AI handoff documentation contract on the same SHA: run `51940154752` SUCCESS. Other push workflows observed on that SHA (HTTPD, 802.1x and MiniUPnP regression suite) also completed SUCCESS.
- Concurrent independent commits `02eaed6dca187bf120e79d861e40718a8efb8d1f` and `4e9400d72e5690662fb77bf0ee88dfcc417a08d8` propagated syslog timezone configuration failures and aligned the source checker; they did not touch OpenVPN TAP or bridge helpers. Their latest observed Actions were partly IN_PROGRESS.
- Exact-head OpenVPN PID-file authority run `51941971507` on `77d89723da1093be28bacec0ed30633e88a20be8`: SUCCESS, including the new TAP attach/detach source contract. Workflow file size guard run `51941971424`: SUCCESS.
- Exact-head XY-C1 run `51941971423` remains IN_PROGRESS; its production build/TRX/artifact result is pending. The prior L3 artifact above belongs only to SHA `80c328daf45499f257dc8e5f0dcad681e83920db`.
- Exact-head AI handoff docs run `51941971457` failed because this handoff omitted the required end-of-session rule heading and sentence. This correction adds the validator-required mandatory checkpoint section. Recheck its descendant run before considering documentation CI green.
- No local checkout or target toolchain is available; no local firmware build/test is claimed.

## Current implementation checkpoint

Removable Optware and MTD/RWFS runtime revocation use deferred workers rather than executing user-owned hooks synchronously in PID 1. Result reads and waits use bounded EINTR retry, worker/group ownership is retained on UNKNOWN state, and teardown fails closed before signalling or clearing worker identity. The MTD/RWFS policy namespace collision, retry worker duplicate return type, stale integration checker and firmware-build detector gap were corrected in prior atomic commits.

The MTD/RWFS result and process-group retirement audit, PID 1 service-start result propagation audit, wireless/radio/guest-bridge audit, DHCP/route audit and several service-lifecycle scans were completed without confirming another production defect. Do not repeat broad scans without new evidence.

## Exact first action for the next GPT

Fetch live `main` and inspect the AI handoff documentation run triggered by this correction; confirm it passes on its exact SHA. Recheck XY-C1 run `51941971423` and confirm Build, TRX verification and artifact upload finish on the production source SHA. OpenVPN PID-file authority and workflow-size guard already passed on `77d89723da1093be28bacec0ed30633e88a20be8`. If XY-C1 remains pending, continue an independent, caller-backed service/network lifecycle task. No physical-router L4 claim.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every GPT must inspect live `main`, compare the current engineering baseline and active task with this handoff, verify relevant exact-head Actions and the validation boundary, and confirm the first action for the next session before ending. Update this file only when those resumable facts materially change. If all checkpoint facts and the first action remain accurate, explicitly conclude the check with no file change and no commit; never manufacture a no-op documentation commit.

## Before context exhaustion

Compare live main, exact-SHA Actions, production-source baseline, tests and validation limits. Update this handoff when resumable facts materially change.
