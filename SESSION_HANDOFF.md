# Current authoritative handoff — 2026-12-28 (OpenVPN TAP rollback and PID 1 wait verification)

Startup protocol, relay records, initial main/backup comparison, and PR #1 check were completed earlier in this work period. Do not repeat that recovery audit. Continue from the live main and the engineering checkpoints below.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; development remains main-only. At this checkpoint, live main before the documentation commit is `802b9e5dfec422afdf646cf799b37cada5545b4b`. Treat this as the current engineering baseline; a documentation-only descendant does not require another SHA-refresh commit.
- OpenVPN production fix: `45e6aef1ba2dc6cb4b5eec3eba19b36ff3cd30ea` captures and restores an existing TAP interface's IPv4 address, UP and PROMISC flags on failed startup rollback. Checker-format follow-up: `7c73e58db49e4fddc002b956af62ccd8880fc719`.
- PID 1 recovery-wait follow-up: `802b9e5dfec422afdf646cf799b37cada5545b4b` removes an inaccurate "switching to blocking wait" diagnostic and adds positive backoff-status/errno regression coverage. This is the latest source/test checkpoint.
- Immutable backup `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; untouched/read-only. PR #1 remains closed/unmerged.
- Atomic writes remain mandatory: all files for a logical slice are committed through one complete Git tree and one commit; advance main with `force:false` and `expected_sha`. Never force-push.

## Active task: finish exact-source firmware validation and continue P1 lifecycle work

### OpenVPN TAP rollback fix

The defect was that TAP startup deliberately overwrote interface address/up/promiscuous state even when the device pre-existed, while rollback only detached the bridge membership. The fix snapshots state before mutation and restores it only when the daemon is confirmed ABSENT, the interface was not created by this startup attempt, and the snapshot is valid. RUNNING/UNKNOWN process states do not authorize cleanup; newly-created TAP and TUN paths retain their ownership handling.

Relevant files:
- `trunk/user/rc/src/vpn_openvpn.c`
- `trunk/user/rc/src/openvpn_start_rollback_policy.h`
- `trunk/user/rc/src/tests/openvpn_start_rollback_policy.c`
- `scripts/check_openvpn_tap_bridge_status.py`

### PID 1 recovery child-wait follow-up

Commit `802b9e5dfec422afdf646cf799b37cada5545b4b` extends the positive errno-style backoff failure regression and removes a log suffix that incorrectly claimed the code was switching to a blocking wait. Keep the child-reap path bounded and preserve the first failure; do not regress console-shell ownership or signal-mask fail-closed behavior.

## Verification boundary

- OpenVPN VPN server lifecycle run `#52415384078` PASS on exact checker commit `7c73e58db49e4fddc002b956af62ccd8880fc719`. The startup rollback policy binary (including the existing-TAP restore gate), TUN/TAP presence policy binary, and TAP source-integration checker all passed.
- OpenVPN PID-file authority run `#52415384018` PASS on exact `7c73e58db49e4fddc002b956af62ccd8880fc719`; its missing-authority/procfs checks and TAP source checker passed.
- HTTPD authentication/security run `#52415384155` PASS on exact `7c73e58db49e4fddc002b956af62ccd8880fc719`.
- The initial OpenVPN runs on source SHA `45e6aef1ba2dc6cb4b5eec3eba19b36ff3cd30ea` (#52415210084 and #52415210031) failed only because a source-contract assertion expected a wrapped C call on one line. The checker was corrected in `7c73e58db49e4fddc002b956af62ccd8880fc719`; both exact-head reruns above passed. The C policy and TUN/TAP tests had passed in the original runs as well.
- On latest checkpoint `802b9e5dfec422afdf646cf799b37cada5545b4b`, PID 1 emergency shutdown wait #52415866586, AP/router mode #52415866552, DNSMasq lifecycle #52415866536, RC timezone #52415866576, PID 1 mdev #52415866558, DNS forwarder #52415866640, PID 1 notification queue #52415866593, Process lifecycle inventory #52415866565, HTTPD #52415866585, and NVRAM #52415866587 completed PASS.
- Still PENDING on exact `802b9e5dfec422afdf646cf799b37cada5545b4b`: XY-C1 firmware #52415866621 (Build active; TRX and artifact pending); Wireless DBDC #52415866663 (JCG-836PRO/MT7615 and JCG-Q10Pro/MT7915 builds active; each TRX and artifact pending); USB storage hotplug #52415866584; Process inventory/lifecycle #52415866563. Do not infer a result from an older SHA.
- Older XY-C1 #52415210098 and DBDC #52415210124 are still associated with source SHA `45e6aef1ba2dc6cb4b5eec3eba19b36ff3cd30ea`; the newer exact-source runs above supersede them for current firmware L3 evidence.
- Storage hotplug #52410643743 passed on older SHA `593a39150212efd8e291d2c56ceab204f0cc0646`; the current exact-head storage run is the pending #52415866584.
- No local full-firmware build is claimed. Firmware L3 requires Build, TRX verification, and artifact upload on the same exact production SHA. Physical-router hardware L4 remains NOT VERIFIED.

## Work completed and continuity

### GPIO scan recovery
- `5397aed3974d338fe3aeea0b0d311af45ab99cdf` prevents incomplete sysfs scans from being cached as empty results.
- `2383ea198fc27683ad624d1a3dc08b544073b323` fixes a missing `<stddef.h>` in the GNU89 regression.
- `82e3b7bff96c0fa39f4b20dbcd4d41a38917c368` and `56aa3f90c0807a0347f04c2ce4f4df8f24e935ad` finish XY-C1 GPIO path filtering and detector coverage.

### Storage and PID 1 bridge ownership
- `4f357395602805db7bd6507e34a4c16494846c57` moves failed-stop rollback starts to PID 1.
- `a507e2415806e0e8ce651b4285b7622df127ca9b` also defers successful targeted-eject restarts from external applets and propagates retry-queue failure.
- `ddeb09fb9a1230fc57787b2ee13ff619db966544` removes a formatting-sensitive physical-eject assertion.
- `fb87c658d6d1f9428874d7bc7ca35f2debc0f670` corrects the DMS notification-dispatch assertion.

### Wireless and other PID 1 work
- Wireless error-status propagation source: `878a57ef6cb0df5fed9565fe3a24e03bcdf86047`, with contract followups `1cef05fb604d8fa1c8af6e25a53e2b2effdc8602` and `728d979ef0d2e5ebca2905f1d469111e4da4bd47`.
- Samba/MiniDLNA/networkmap bridge-dependent dispatch was moved to PID 1 in `68b2032b1f7d0d67cb9e6de509a2d56956030583`, `f8d39f45c026808db24622ab09ae19b8675669f8`, and followups.
- DHCP-bound networkmap refresh has a durable PID 1 retry marker, from `e6bf87abb9b21b97a8b2c94bbd6dba307363bfa1` through `e26f8193ca235b1a415db79c6034050f0e6af1f1`.

## Exact first action for the next GPT

1. Poll exact-head XY-C1 #52415866621 and both jobs in Wireless DBDC #52415866663 on `802b9e5dfec422afdf646cf799b37cada5545b4b`. If a build fails, inspect that job's logs; if Build succeeds, confirm the TRX and artifact steps before recording L3. Also reconcile pending USB storage #52415866584 and Process inventory/lifecycle #52415866563 without blocking independent work.
2. Continue the roadmap's P1 RC/PID 1 startup-result and service-lifecycle/rollback queue with a new, caller-backed defect; do not repeat the already completed focused trace of `init_router()`, DNSMasq LAN-readiness preflight, or the OpenVPN TAP rollback path.
3. Keep first-error semantics, UNKNOWN-preserving process identity checks, bounded child waits, and firmware/kernel compatibility. Implement a complete safe slice with regression coverage before committing.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before ending a session, inspect live repository state and exact-head Actions relevant to changed source/test commits. Record verified PASS/FAIL/PENDING transitions. If checkpoint and next first action remain accurate, state explicitly that no file update or commit was needed. Never make a no-op commit.

# Cross-session execution mandate

Continue the same repository work across GPT conversations: recover once, then execute. Every logical source/test slice is one atomic main commit built from one complete Git tree, advanced through a non-forced compare-and-swap with expected_sha. Before context exhaustion, finish the safe current slice and record commit SHA, test evidence, CI state, and next concrete task. Do not ask the user what to do next.

## Continuity constraints

- Do not repeat startup-protocol recovery, branch audit, completed GPIO coverage, or resolved source reviews.
- Keep backup branch `72f4f157a084f8184b9597ca5bf334b8080e5807` untouched.
- Preserve first-error semantics, tri-state UNKNOWN handling, bounded waits, process identity validation, fail-closed cleanup, and firmware/kernel compatibility.
