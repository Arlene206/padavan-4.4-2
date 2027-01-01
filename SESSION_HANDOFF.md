# Cross-session execution mandate

## Current repository state

- Live `main`: `3b936f5068b13cf96189255b8dc5fbab4e21ddea`. Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only and unchanged.
- This session's atomic code commits: `22958ed` (PID 1 boot LED error propagation), `3d87922` and `8f807d5` (RC LED source-contract corrections), `7fa54e8` (GPIO brightness writes return errors), `1646c37` (USB trigger writes return errors), `384eb2b` (reject missing GPIO writer), `aef17c8` (preserve GPIO LED inventory scan failures), `f59ccf8` and `3b936f5` (repair scanner source-checker signature/diagnostic). All commits updated main using non-forced expected-SHA compare-and-swap. The GPIO LED slice now propagates scan/write failures into PID 1 boot status while preserving compatibility wrappers.
- Exact `aef17c8` GPIO sysfs/device-tree scan workflow #53195805655 PASS; exact `aef17c8` RC LED NVRAM/boot regression #53195805621 PASS. Exact latest-head `3b936f5` GPIO scan workflow #53195897475 PASS. At the last poll, XY-C1 #53195897525 for `3b936f5` was still running pre-build host checks; XY-C1 #53195805040 and both Wireless DBDC jobs #53195805130 for production source `aef17c8` were still building. These exact runs need follow-up; do not promote PENDING to PASS.
- The root log was rotated in this checkpoint: 100 old complete records moved verbatim to `docs/dev-log/2027/01/part-102.md`; 20 newest records remain in `dev_log.md`. The archive index records the byte count and Git blob SHA. `REFACTOR_ROADMAP.md` is unchanged because it is close to its 128 KiB hard limit.
- No local checkout or firmware cross-toolchain is available in this session. No current-source TRX/artifact L3 or physical-router L4 result is claimed.

## Active task

### Exact-SHA validation, then a distinct service/network result-propagation slice

The checked GPIO LED discovery fix is implemented and its focused host workflows passed. Poll the exact jobs listed above and inspect failed-job logs before further edits. While they are pending, continue an independent, caller-backed P1 review; do not reopen the completed WINS/DHCP/WAN callback identity audits or repeat the completed GPIO LED fixes.

## Verification boundary

- GPIO scan regression: #53195805655 PASS on `aef17c8`, and #53195897475 PASS on `3b936f5`.
- RC LED regression: #53195805621 PASS on `aef17c8`; it includes all three GNU89/ASan/UBSan LED policy suites and the source-contract step.
- Firmware validation: #53195897525 (`3b936f5`) was in progress before the build step; #53195805040 (`aef17c8`) was in the XY-C1 build step; DBDC #53195805130 (`aef17c8`) had both board cross-build jobs in progress. TRX verification and artifact upload were not yet complete in the latest poll. L3 remains unverified until Build, TRX verification and artifact upload all pass on one exact production-source SHA.
- Hardware L4 is NOT VERIFIED. No local C/Python test execution is claimed; executed host tests above were run by GitHub Actions.

## Exact first action for the next GPT

1. Fetch current `main` and frozen backup refs once; ensure main is still `3b936f5068b13cf96189255b8dc5fbab4e21ddea` and backup remains unchanged.
2. Poll #53195897525, #53195805040 and both jobs in #53195805130. Fetch job steps/logs for any failure; only mark the exact SHA that ran.
3. If all source-dependent checks pass, continue a new, evidence-backed P1 service/network status-propagation defect from `REFACTOR_ROADMAP.md`; make one small source+test change, validate, and commit atomically.
4. Before context exhaustion, leave the exact first task, source SHA, test results and CI state in this handoff.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session must inspect live refs and relevant exact-SHA Actions before ending. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, do not create a no-op commit.

## Continuous execution rules

- One logical slice, one atomic main commit: create every changed blob, one complete Git tree, and one commit using the current main parent; update `main` with the expected SHA and a non-forced compare-and-swap. Never publish per-file partial commits or force-push.
- A PENDING Action never blocks independent work. Diagnose FAIL from the job log and continue other safe work.
- Preserve the frozen backup and historical handoff archives byte-for-byte. Never claim tests, builds, firmware artifacts or hardware checks that were not actually performed.
- Before context exhaustion, finish the current safe slice and leave the next GPT an accurate first action, exact commit SHA, tests and CI state.
