## Current repository state

- Repository `Arlene206/padavan-4.4-2`; branch `main`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; untouched. Startup recovery and branch inventory were completed once; do not repeat.
- QMI bounded status-file I/O, MTD lock-directory owner validation and automount/spindown owner+hardlink protections have regression coverage. XY-C1 #46234532228 (`1e935140`) and #46234068594 (`5d915648`) passed for their exact older product revisions.
- LPRng MD5 digest/key and staging-open fixes are committed. The current stream-hardening slice extends the negative-read EOF distinction to all read loops in `md5_send()`, `md5_receive()` and `Pgp_send()`.
- A source-contract helper now enumerates each positive-read loop in those functions and asserts a negative-read guard immediately after its loop. Exact-head validation is pending.

## Active task

- LPRng authentication stream loops must not interpret `read() < 0` as EOF. The send, receive and PGP send functions now fail via their error path on negative reads.
- The common PGP error cleanup closes only initialized descriptors and guards error-report writes if the report tempfile could not be opened.
- The dedicated sanitizer workflow statically checks every positive-read loop in each of the three auth functions, as well as the existing MD5/key policy unit tests.

## Verification boundary

- This all-loop hardening and its strengthened source contract have not yet been validated on an exact-head SHA. The earlier MD5 sanitizer/runtime passes apply only to their recorded SHAs.
- Existing XY-C1 passes are for older product-source SHAs; no current LPRng target build or device L4 result is claimed. No local build was performed.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before context exhaustion, inspect the exact-head LPRng auth, XY-C1, AI docs, Process and NVRAM runs. Record material PASS/FAIL/PENDING transitions; if the same first action remains correct, do not create a no-op handoff commit.

# Cross-session execution mandate

Continue concrete stability/security fixes across userland and kernel. Each logical task uses one atomic main commit: all blobs, one complete Git tree, one commit, then a non-forced expected-SHA update. Do not create branches/PRs or modify the frozen backup. Pending CI does not block independent work.

## Exact first action for the next GPT

1. Verify the exact-head LPRng sanitizer and read-loop source contract; diagnose the first causal failure.
2. Check XY-C1 for the same product SHA. If host checks pass, proceed to another independent stability/security defect rather than waiting for firmware.
3. Do not claim current LPRng firmware or device L4 validation until the exact-source XY-C1 build, TRX check and artifact upload pass.

Do not fabricate commits, tests, firmware artifacts or hardware checks.
