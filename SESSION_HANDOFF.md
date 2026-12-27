# Cross-session execution mandate

Recover once, then execute. Before context exhaustion, finish the current safe slice and update this handoff with the source baseline, exact-SHA test evidence, and the next concrete task. Each logical task uses one atomic main commit: create all changed blobs and one complete tree before creating the commit, then advance `main` with a non-forced compare-and-swap using the expected SHA. Do not create development branches or PRs, and never alter the immutable backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main and backup, compare this handoff with the current main SHA and exact-head Actions, and record material changes before ending. If all checkpoint facts and the first action are already accurate, conclude the checkpoint with no file change and no no-op commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Base `main` before this slice: `95443ee499c9e240836310b118038915778d8034` (`fix(aria2): propagate source preparation patch failures`). This slice creates one atomic source+test+handoff commit; resolve the result SHA from live HEAD next time.
- Immutable backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged and read-only.
- PR #1 remains closed/unmerged; its valid earlier changes were ported directly to main at `74b66ff960457379518d13c723c44a3515e6a228`. No complete local checkout is available; use GitHub Git objects for main-only atomic commits.

## Completed work and exact-SHA evidence

- Dogcom CLI path hardening at `457dbc9efb1af94c7b67bf065f9dd2b7950c4e9e`; CLI host regression #52171229394 PASS.
- Dogcom DHCP/PPPoE parser guards and fail-fast CI at `1bef6e18e09bf041b94fd1322d5fb50d99827469`; exact Dogcom workflow #52172811333 PASS on that SHA (patch application, package build/warning gate, CLI invalid-path cases, DHCP/PPPoE blank/whitespace/value-less parser tests).
- LAN DNS NULL normalization before the legacy `foreach` macro at `4d33c54345cb68525323cc31bda157e9da22d77a`. WAN DHCP callback #52173463939 PASS on exact 4d33; NVRAM audit #52173464145, Process lifecycle #52173463858, DNSMasq #52173463966, WAN route #52173464142, firewall #52173463955, HTTPD #52173464005, 802.1x #52173464021, wireless #52173463870 and associated LAN/MiniUPnP/switch/Samba/signal/IPv6/resolver/AI host checks PASS on 4d33.
- DBDC production workflow #52173464020 on exact SHA 4d33 has now COMPLETED PASS: both JCG-Q10Pro/MT7915_DBDC and JCG-836PRO/MT7615_DBDC builds passed, as did RC/TRX verification and artifact uploads. (No physical-router L4.)
- XY-C1 #52173463850 on exact 4d33 remained `in_progress` at the last poll, with host checks still advancing and Build/TRX/artifact pending. Require all those stages before L3.
- Docs-only descendant `34b48536b4b0bcae0cd93d7d99bb6079a569edf0` synchronized handoff/dev log/roadmap; no exact push workflows ran for that docs-only SHA.

## Active task: Aria2 Makefile source-preparation correctness

1. Commit `95443ee499c9e240836310b118038915778d8034` fixed a genuine error-propagation defect: `extract_test` had a compound recipe where a failed `disable-doc-test.patch` could be masked by a later successful storage patch. It added `set -eu` and a make-driven regression using fake tar/patch tools. Exact workflow #52174695013 on 95443 checked out source, installed dependencies, downloaded upstream Aria2, applied the package patches, and its `Verify package setup is serialized under parallel make` step (including the regression) PASSED; upstream configure/compile was still in progress at last poll.
2. A second recovery defect was found in the same recipe: the documentation patch ran only inside `if [ ! -d $(SRC_NAME) ]`. If extraction completed and the patch failed or the build was interrupted, the next run saw an existing source directory and permanently skipped the missing documentation patch. This slice moves that patch to an unconditional idempotent forward-apply/reverse-dry-run check, just like the storage-path patch.
3. The expanded regression reproduces three states using the real Make target: failed forward patch cannot be masked; retry repairs an already extracted source directory; and an already-applied patch is accepted only when reverse dry-run verifies it. Exact-head workflow for this slice is pending. No local build/test because there is no full checkout.

## Verification boundary

- Dogcom L2 host validation PASS on exact SHA 1bef (#52172811333).
- LAN callback and broad host validation PASS on exact SHA 4d33; DBDC production L3 PASS for 4d33 (#52173464020, both boards, TRX and artifacts). XY-C1 #52173463850 still in progress at last poll; no aggregate current-main L3 claim until its TRX/artifact also pass.
- Aria2 first-step make regression PASSED on exact SHA 95443 in #52174695013; configure/compile, path-confinement runtime and MIPS/uClibc smoke were not yet complete at last poll. The additional interrupted-extraction regression in this slice is pending exact-head Actions.
- No local firmware build, no XY-C1 L3 for current main, and no physical-router L4 are claimed.

## Exact first action for the next GPT

1. Inspect exact-head Aria2 path-confinement Actions for this slice. Verify all three make-target cases pass; then require upstream configure/compile, path-confinement runtime, and MIPS/uClibc pinned-path smoke.
2. Poll XY-C1 #52173463850 on exact production SHA `4d33c54345cb68525323cc31bda157e9da22d77a` through Build, TRX and artifact upload. DBDC for 4d33 already passed on both supported boards.
3. Continue a distinct P1 service-lifecycle or network/router-state defect. Do not repeat closed Dogcom parser, DHCPv6 IA, DHCP route, APCLI/main-AP rollback, WDS/APCLI/DBDC startup, or LAN DNS macro slices absent new evidence.
4. Keep main-only complete-tree atomic commits, expected-SHA non-forced ref updates and the immutable backup unchanged. Record only exact-SHA evidence; never invent local tests or CI results.
