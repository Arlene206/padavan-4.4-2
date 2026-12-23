# Cross-session execution mandate

This repository is maintained continuously across ChatGPT conversations. Treat each session as the next bounded work period of the same developer. Recover once, then prioritize production-source fixes, focused regressions and exact-SHA validation.

- Work on `main` only. One logical task = one complete Git tree and one atomic main commit. Update main with non-forced expected-SHA compare-and-swap.
- Never force-push, publish partial multi-file commits, or create branches/PRs. A PENDING independent workflow does not block other work.
- Do not claim a test, firmware build, artifact or hardware check without exact evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live `main`. Before context exhaustion, finish a safe implementation slice, record the exact production-source SHA and Actions state, and leave the next concrete task for the next GPT. Record the remaining verification boundary and first concrete action for the next session. If all facts and the first action are already accurate, explicitly conclude the checkpoint with no file change and no commit; do not create a no-op commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`.
- Current main: `304643df92cad5e53777545e961d920b3eec0064`.
- Latest production-source commit: `e41bf05798564b6dcfa8a7daa3c64b6df70ba598` (`fix(wan6): preserve SIT endpoint route on tunnel delete failure`). Later commits `c38b9415fd97db298bbb9dc0c6cb75d4e02be9da` and `304643df92cad5e53777545e961d920b3eec0064` are checker/regression updates only.
- Earlier production-source commits in this work period: MAN teardown snapshot fix `a8b361aa8c6aff977a22e34c32e406653130aff7`; disabled IPv6 cleanup `ecb912fffa21d23ea7d120864310ed2b4968ac0f` plus caller propagation `a5a7caf51a3af9ba785e552987cae2ba7f48acb6`; PCP MAP response port fix `29989b613d9167724f346b838a50618b4aa20400`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Preserve permanently; never use as a workspace.

## Active task

- Reconcile XY-C1 firmware validation run #51434224345 for production source `e41bf05798564b6dcfa8a7daa3c64b6df70ba598`; do not report TRX/artifact success while its Build step remains in progress.
- Keep implementing independent, caller-backed production defects while that build is pending. The current SIT endpoint route-preservation change has its updated WAN DHCP and WAN route checker runs passing on main.

## Completed production slices

- MAN route teardown: `a8b361a` clears gateway/address/netmask/DNS outputs if the transactional NVRAM snapshot fails. A separately checked gateway can authorize idempotent default-route cleanup, but incomplete fields cannot authorize host-/32 or DNS route deletion; persisted metadata remains available for retry.
- Disabled IPv6 lifecycle: `ecb912f` makes `wan6_up()` delegate disabled mode to `wan6_down()`; `a5a7caf` routes the checked disabled sentinel through WAN callbacks, static MAN launch and normal WAN startup so cleanup runs even without a preceding stop.
- SIT endpoint route preservation: `e41bf05798564b6dcfa8a7daa3c64b6df70ba598` moves owned endpoint-route cleanup until after successful deletion of an existing SIT tunnel. If tunnel deletion fails, the existing tunnel and its route/ownership record remain intact for retry; if the tunnel is already absent, orphaned route cleanup still runs. The regression in `304643d` now verifies presence probe → old tunnel deletion → owned route cleanup → replacement tunnel creation.
- PCP MAP NAT response: `29989b6` removes the erroneous success-path overwrite of the selected external port with the internal port. After collision scanning, the PCP response retains the actual port passed to the NAT redirect backend. A GNU89 ASan/UBSan regression covers no-collision selection, collision increment, replacement, zero-port defaulting and PREFER_FAILURE behavior.

## Verification boundary

- Current main test head `304643df92cad5e53777545e961d920b3eec0064`: WAN route operation #51434702708 PASS; WAN DHCP callback state #51434702678 PASS; HTTPD authentication/security #51434702714 PASS; AI handoff contract #51434702850 PASS; workflow-size guard #51434702762 PASS.
- SIT/disabled IPv6 source checker #51434468721 PASS on test head `c38b9415fd97db298bbb9dc0c6cb75d4e02be9da`, which contains production source `e41bf05`. WAN DHCP and route checkers were corrected in `304643d` to assert the new safe order; the two exact-head workflows above then passed.
- The first exact-head SIT checks on source `e41bf05` had stale checker expectations: IPv6 service-type #51434224985 failed on a call-count assertion that matched a comment; WAN DHCP #51434224219 and WAN route #51434224301 expected route cleanup before old-tunnel deletion. Checker fixes landed in `c38b941` and `304643d`; the exact follow-up source checks now pass as recorded above.
- XY-C1 firmware validation #51434224345 is still IN_PROGRESS on production-source SHA `e41bf05798564b6dcfa8a7daa3c64b6df70ba598`; latest observed job step 55 (`Build XY-C1`) remained IN_PROGRESS, while step 56 (TRX verification) and step 57 (artifact upload) were PENDING. Re-fetch before claiming build/TRX/artifact success.
- PCP exact final test head `fcdadb4e838cf811afd3d80a6cf6415b26c13727`: MiniUPnP atomic config #51433529519 PASS; MiniUPnP nft callback #51433529620 PASS; HTTPD #51433529616 PASS. These include the PCP MAP NAT response-port regression.
- Disabled IPv6 callsite follow-up: WAN DHCP #51430533837 PASS and checker #51431874428 PASS. Earlier native route #51430218955, 6rd #51430218949, WAN route #51430219024, static DNS #51430219127, NVRAM #51430218882 and DHCPv6 IA #51430219014 all PASS on `ecb912f`.
- MAN teardown/route/DHCP/IPv4/AP-router/process/HTTPD/NVRAM host suites passed on exact source `a8b361a` (runs #51427461795, #51427461718, #51427461750, #51427461690, #51427461849, #51427461687, #51427461595 and #51427461807).
- No physical-router test was performed. The latest combined-source XY-C1 build, TRX and artifact outcome remains unverified until run #51434224345 completes.

## Exact first action for the next GPT

1. Fetch XY-C1 run #51434224345 for source SHA `e41bf05798564b6dcfa8a7daa3c64b6df70ba598`. Confirm Build, TRX verification and artifact upload individually; if it fails, inspect the failed job steps and logs before changing source.
2. Continue with a distinct caller-backed networking/service-lifecycle defect. Do not repeat the already closed MAN snapshot, disabled-IPv6 caller propagation or SIT endpoint-route teardown reviews without new evidence.
3. Keep each logical source fix, regression, checker/workflow integration and required log update in one atomic tree/commit. Continue independent safe work while unrelated Actions are PENDING.

