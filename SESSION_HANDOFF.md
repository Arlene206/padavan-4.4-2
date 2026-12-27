# Cross-session execution mandate

Recover once, then execute. Before context exhaustion, finish the current safe slice and update this handoff with the source baseline, exact-SHA test evidence, and the next concrete task. Each logical task uses one atomic main commit: create all changed blobs and one complete Git tree before creating the commit, then advance `main` with a non-forced compare-and-swap using the expected SHA. Do not create development branches or PRs, and never alter the immutable backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, compare this handoff with the current main SHA and exact-head Actions, and record material changes before ending. If all checkpoint facts and the first action are already accurate, explicitly conclude the checkpoint with no file change and no no-op commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Current `main` before this slice: `553432975c2d84a0a89a9178529ede6bfe4a0687` (`test(rc): align wireless capture source checks`).
- Immutable backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only and unchanged.
- PR #1 remains closed/unmerged. Work uses GitHub Git object APIs; no complete local checkout is available.

## Active task

- Main currently includes production fix 80f172cafca549a02b2a09433c4af0977996db8e that removed premature #undef RC_BRIDGE_CAPTURE_STATUS after init_bridge(); the macro now covers later switch link/storm/VLAN invocations.
- Exact 80f firmware validation completed successfully for both DBDC boards on the 80f production-source SHA: JCG-836PRO #52169373805 and JCG-Q10Pro #52169373805 both passed cross-build, DBDC RC/TRX verification and artifact upload. XY-C1 #52169373788 completed Build, TRX verification and artifact upload successfully as well. These runs validate production source tree at 80f; descendants through 553 contain only workflow/docs changes from 80f, confirmed by compare 80f...3a and the intervening workflow/docs commits.
- Exact 553432975c2d84a0a89a9178529ede6bfe4a0687 Process lifecycle regression #52170578556 PASS. Exact 3a WAN route #52170104059 PASS. Exact 3a host safety checks (802.1x, HTTPD, AI docs, workflow size, MiniUPnP) all PASS. Exact 3a XY workflow was host-only; its firmware build steps were skipped because no production input changed, so it is not separately described as a 3a firmware build.
- PVID error path audit found no source defect: MTK/RTL ioctl wrappers return positive errno; switch_status_read_vlan_pvid normalizes to negative errno and tests EIO/ENODEV; read-error precedence and restart-on-unknown-PVID are covered; rc_first_service_start_status keeps the first nonzero; rc_notify_merge_action_result intentionally collapses nonzero into sticky marker failure and is tested.
- Fresh production build logs for the successful 80f DBDC build exposed upstream dogcom CLI warnings: main.c compares the non-null array mode to NULL and reads file_path before initialization when -c is omitted; realpath return values are also unchecked before using their output buffers. This follow-up adds a pinned-source patch and host CLI regression before considering this defect closed.
- The source archive is dogcom v1.6.2-pdv from hanwckf/dogcom, built by trunk/user/dogcom/Makefile. The project patch is applied after extraction and before the package build. No local firmware build or physical router L4 validation is claimed.

## Verification boundary

- Only Actions with `head_sha` exactly matching the commit under test count as evidence.
- Do not treat queued, pending, cancelled or superseded workflows as PASS.
- No local compiler/test, MIPS firmware build, TRX verification, artifact upload or physical router validation is claimed.
- Physical router L4 remains NOT VERIFIED.
## Exact first action for the next GPT

1. Check the exact-head dogcom CLI regression workflow. Require host build to have no main.c uninitialized/address warnings and all four invalid/missing CLI path cases to return the expected status without crashing.
2. Confirm the Makefile patch step is idempotent on clean extraction and that firmware builds still compile the patched dogcom source. The 80f XY-C1 plus both DBDC boards already completed Build + TRX + artifact success on that production-source SHA.
3. Continue with the next actionable compiler/runtime issue from exact production workflows. Keep main-only complete-tree atomic commits and non-forced expected-SHA updates; backup remains immutable.
