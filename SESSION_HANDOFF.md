# Cross-session execution mandate

Continue on live `main` as the same autonomous developer. Recover the repository state once, then implement concrete defects. Every logical slice is one atomic main commit: create all required blobs, one complete Git tree and one commit, then update `main` with `expected_sha` and `force=false`. Pending Actions do not block independent work. Never force-push, mutate the frozen backup, create development branches or PRs, publish partial multi-file changes, ask what to do next, or claim unobserved results.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; authorized development target: `main`.
- Current source checkpoint: `28cd6292b07abe3023829dd7cbead3478bb8c605`. Fetch live main before any later write and reconcile if another session advances it.
- Frozen archive: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify, recreate, delete, rename or develop from it.
- Preserve Linux 4.4, MIPS/uClibc, GNU89 and BusyBox ash compatibility. No physical-router L4 validation is claimed.

## Active task

The Optware startup/revocation hardening now covers both MTD/RWFS and removable-storage startup paths. Protected-listener revocation queues work and schedules deferred processing; it does not synchronously execute user-owned Optware stop hooks in PID 1. Removable-storage teardown uses `services_stor.c` retained child/process-group state, a control/result pipe, a private process group established before the child receives its launch token, a 30-second worker deadline, bounded retries, and `optware_lifecycle_lock.sh` serialization. The installed `opt-revoke.sh` runs reverse-order stop hooks while leaving `/opt` mounted; mount inventory errors fail closed. Reauthorization must not republish a pending Optware start marker until stop completion is confirmed.

The removable policy helper and C test cover launch gating, deadlines, process-group signal ownership, retry budget, restart eligibility and authorization polling. The Process source checker and USB hotplug workflow now locate C function definitions after their forward declarations by including the opening brace in the searched signature. The mount-state AWK scanner avoids `next` inside a `BEGIN` action, which BusyBox awk rejects.

## Verification boundary

- Latest source SHA: `28cd6292b07abe3023829dd7cbead3478bb8c605`.
- Exact-SHA push Actions last observed: Process lifecycle inventory `51935933945` PASS; Transmission identity `51935933940` PASS; Aria2 identity `51935933986` PASS; HTTPD security `51935933966` PASS. USB hotplug `51935934005`, Process fail-closed `51935934045`, and XY-C1 firmware validation `51935933976` were IN_PROGRESS at the last observation. Re-fetch exact-head results; do not infer their outcomes.
- Local removable-policy C regression: compiled with `cc -std=gnu89 -Wall -Wextra -Werror` and executed PASS. An AddressSanitizer-linked copy compiled but could not execute in the Python tool process because the ASan runtime was not first in its library list; this is not an ASan test pass.
- Full firmware compile, TRX artifact verification and physical-router L4 test are not established by this session. Do not claim them.

## Exact first action for the next GPT

Fetch the live `main` ref and exact-head Actions for `28cd6292b07abe3023829dd7cbead3478bb8c605`. Inspect the remaining USB hotplug, Process fail-closed and XY-C1 runs, then fix the first causal failure in a small atomic commit. Confirm that the prototype-aware source locators resolve the real function definitions and that the mount-state regression passes under the workflow's BusyBox-compatibility checks. Continue with code/test work rather than another broad audit.

## Before context exhaustion

Compare live main, exact-SHA Actions, production-source baseline, validation limits and the next task. Update this handoff only when resumable facts materially change.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
