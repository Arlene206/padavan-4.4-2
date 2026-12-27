# Cross-session execution mandate

Recover once, then execute. Before context exhaustion, finish the current safe slice and update this handoff with source baseline, exact-SHA test evidence, and the next concrete task. Each logical task uses one atomic main commit: create all changed blobs and one complete Git tree before creating the commit, then advance `main` with a non-forced compare-and-swap using the expected SHA. Do not create development branches or PRs, and never alter the immutable backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main and backup, compare this handoff with the current main SHA and exact-head Actions, and record material changes before ending. If all checkpoint facts and the first action are already accurate, conclude the checkpoint with no file change and no no-op commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Base `main` before this checkpoint repair: `598e6df2db6f5a27100a67beac6e4000db73b82c` (docs-only handoff state update). This commit restores the mandatory `## Active task` section required by the documentation validator.
- Immutable backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged and read-only.
- PR #1 remains closed/unmerged; valid prior work was ported directly to main at `74b66ff960457379518d13c723c44a3515e6a228`. No complete local checkout exists; use GitHub blobs/tree/commit/ref APIs.

## Completed work and exact-SHA evidence

- Dogcom CLI path hardening: `457dbc9efb1af94c7b67bf065f9dd2b7950c4e9e`; CLI host regression #52171229394 PASS.
- Dogcom DHCP/PPPoE parser guards plus fail-fast workflow: `1bef6e18e09bf041b94fd1322d5fb50d99827469`; exact Dogcom #52172811333 PASS (patch application, build/warning gate, CLI invalid-path cases, both parser modes).
- LAN DNS NULL normalization before legacy `foreach`: `4d33c54345cb68525323cc31bda157e9da22d77a`; WAN DHCP callback #52173463939 PASS; XY-C1 #52173463850 PASS and DBDC #52173464020 PASS for both JCG boards through firmware Build, TRX verification and artifact upload on that exact SHA. No physical L4.
- Aria2 extraction fail-fast: `95443ee499c9e240836310b118038915778d8034`; exact #52174695013 completed Make regression, upstream configure/compile, path-confinement runtime and shipped MIPS/uClibc helper link-check.
- Aria2 interrupted-extraction recovery: `43ddf51bbafd8f3273bf95698f28e455a4b3940c`; exact #52175051263 completed the make regression, configure/compile, safe nested outputs/traversal rejection and MIPS/uClibc helper link-check.
- Aria2 dependency-graph regression/docs follow-up: `21bc0e6063ec499f9372cb0418e28158188001d5`; exact Aria2 Action #52176174030 COMPLETED SUCCESS through parallel-make regression, upstream configure/compile, safe nested outputs/traversal rejection, and shipped MIPS/uClibc helper link-check. XY-C1 #52176173949 was host-only and correctly skipped production Build/TRX/artifacts because that commit changed only Aria2 tests/docs.
- Shadowsocks TPROXY cleanup hardening: `cce4a69e18c9daabec788fa8a1c92fe81d5a93e2`. Exact fixture corrections landed in `57a2444219b306107c043f5c52efb6893051622b` (line continuations) and `cfb474cbe136abc24d0e3476e8e7f1f0c67e34c4` (quoted-heredoc mock loggers). Exact Shadowsocks Action #52176334986 on cfb completed SUCCESS: shell syntax, full startup status regression including injected TPROXY policy-rule/route/ipset delete failures and successful cleanup, DNSMasq directive cleanup, bounded process lifecycle, lifecycle lock/action serialization, adblock publication, and shutdown ordering/ROMFS integration all PASS.
- AI handoff contract #52176334993 on cfb completed SUCCESS. Process inventory #52176334970 on cfb completed SUCCESS.


## Active task

- Aria2 FD9 fixture follow-up SHA `3f9f3a5a70de48513f20948ace04948dc713ed31`: process-identity #52181990862 PASS, inventory #52181990846 PASS and handoff validation #52181990827 PASS. Storage-hotplug #52181990848 was still in progress at last check; process-lifecycle #52181990867 failed after the PID1 clock policy regression itself printed PASS because `scripts/check_dev_init_boot.py` still asserted the pre-cee conditional polling gate.
- Correction to the PID1 SIGCHLD polling experiment: the unconditional `if (pid1_sigchld_reap_polling) break;` placed before console-child reap handling prevents the no-handler polling path from starting or restarting the recovery console. With an idle available console, the existing flow intentionally consumes the reaped-child flag and starts `run_shell(..., async_allowed)`; once its PID is published, the conditional guard returns to the outer WNOHANG drain. If there is no console, a shell child is outstanding, or wait-mask setup failed, the existing guarded break enters polling and avoids `sigsuspend` without a usable handler. The unconditional change is therefore reverted here, along with its overly strict contract rewrite.
- This corrective commit restores `init.c` and `check_pid1_signal_contract.py` to the verified pre-cee implementation. The broad `check_dev_init_boot.py` guard assertions already match that behavior. Do not treat the earlier unconditional-poll claim as a valid P1 fix.
- Aria2 process-identity host regression passes on 3f9; storage-hotplug and XY-C1 exact-SHA runs need final status. No complete local checkout or local shell run; no router runtime L3 or physical L4 is claimed.
- Continue the P1 RC/PID1 startup-result queue with a separate caller-backed defect after exact-SHA verification. The shared PID-file ENOENT path has already been validated with stable procfs/authority rechecks and live-process EAGAIN coverage.

## Verification boundary and outstanding Actions

- Aria2 FD9 process identity and source contract: exact 3f9 SHA #52181990862 PASS. Exact inventory #52181990846 PASS and handoff-record validation #52181990827 PASS.
- Storage-hotplug #52181990848 and XY-C1 firmware build #52181990842 were still running at last poll. Process-lifecycle #52181990867 failed in `scripts/check_dev_init_boot.py` at the stale `init_main_loop()` polling-guard assertion; its PID1 clock initialization regression printed PASS before that assertion. The current corrective commit restores the condition those checks require; verify only runs whose `head_sha` equals this corrective commit.
- PID1 emergency-shutdown-wait #52181553393 passed on cee, but the unconditional poll source change from cee is reverted here because it starved recovery-console startup/restart. The relevant current behavior is the conditional polling gate and asynchronous console-child supervision.
- Aria2 package configure/compile/confinement/MIPS helper validation remains exact to SHA `21bc0e6063ec499f9372cb0418e28158188001d5`, workflow #52176174030 PASS. No local MIPS build, router runtime L3, or hardware L4 claimed.

## Exact first action for the next GPT

1. Check storage-hotplug #52181990848 and XY-C1 #52181990842 against their exact 3f9 SHA; then check the corrective commit's process-lifecycle, PID1 emergency-wait, mdev security, Aria2 identity, storage-hotplug and XY-C1 runs by exact head_sha.
2. Confirm the restored conditional PID1 polling gate still polls when there is no console, a console child is outstanding, or wait-mask setup fails, while keeping console-shell reap/restart reachable when an interactive console is available.
3. Continue P1 RC/PID1 startup-result propagation with a distinct concrete caller-backed defect. Do not reopen the completed shared PID-file ENOENT policy absent new evidence.
