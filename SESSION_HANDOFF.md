# Cross-session execution mandate

Recover once, then execute. Before context exhaustion, finish the current safe slice and update this handoff with the source baseline, exact-SHA test evidence, and the next concrete task. Each logical task uses one atomic main commit: create all changed blobs and one complete Git tree before creating the commit, then advance `main` with a non-forced compare-and-swap using the expected SHA. Do not create development branches or PRs, and never alter the immutable backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main and backup, compare this handoff with the current main SHA and exact-head Actions, and record material changes before ending. If all checkpoint facts and the first action are already accurate, conclude the checkpoint with no file change and no no-op commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Base `main` before this slice: `34b48536b4b0bcae0cd93d7d99bb6079a569edf0` (`docs: sync handoff with exact-head validation`). This slice creates one atomic source+test+handoff commit; resolve the resulting SHA from live HEAD next time.
- Immutable backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged and read-only.
- PR #1 remains closed/unmerged; valid earlier work was ported to main at `74b66ff960457379518d13c723c44a3515e6a228`. No complete local checkout is available; use GitHub Git objects for main-only complete-tree atomic commits.

## Completed work and exact-SHA evidence

- Dogcom CLI path hardening is committed at `457dbc9efb1af94c7b67bf065f9dd2b7950c4e9e`; CLI host regression #52171229394 PASS.
- Dogcom DHCP/PPPoE parser blank/missing-value guards and fail-fast workflow are committed at `1bef6e18e09bf041b94fd1322d5fb50d99827469`. Exact Dogcom workflow #52172811333 PASS on that SHA: patch application, package build/warning gate, CLI invalid-path cases, DHCP/PPPoE blank/whitespace/value-less parser tests.
- LAN DNS NULL normalization before the legacy unparenthesized `foreach` macro is committed at `4d33c54345cb68525323cc31bda157e9da22d77a`. Exact WAN DHCP callback #52173463939 PASS on 4d33; Process lifecycle #52173463858, NVRAM audit #52173464145, DNSMasq #52173463966, WAN route #52173464142, firewall #52173463955, HTTPD #52173464005, 802.1x #52173464021, wireless #52173463870, and associated LAN, MiniUPnP, switch, Samba, signal, IPv6, resolver, and AI handoff host checks also PASS on 4d33.
- Exact production checks on 4d33: XY-C1 #52173463850 and DBDC #52173464020 were still `in_progress` at the last poll (XY Build; JCG-Q10Pro/MT7915 and JCG-836PRO/MT7615 firmware builds). TRX/binary verification and artifact uploads were pending. No current-tree L3 or physical-router L4 claim.
- Documentation-only descendant `34b48536b4b0bcae0cd93d7d99bb6079a569edf0` synchronized the previous handoff, dev log and roadmap. Its exact push workflow query returned no runs, consistent with docs-only path filters.

## Active task: Aria2 package extraction failure propagation

- The package Makefile serialized `download_test → extract_test → config_test → all`, but `extract_test` ran `tar xf` and the required `disable-doc-test.patch` before a later conditional storage-patch check, without `set -e` or explicit chaining. If the documentation patch failed while the later storage-path patch succeeded, the compound recipe returned success and allowed configure/build to continue with a partially prepared source tree.
- This slice adds `set -eu` at the start of that exact recipe and extends `tests/parallel_build_order.sh` to exercise the real Make target with fake tar/patch tools: the required documentation patch deliberately exits 23 while the later storage patch exits 0; `make extract_test` must still fail.
- This commit is the first exact-head validation of that new regression. No local test/build was possible without a checkout. The Aria2 path-confinement workflow is expected to run because both paths are within its configured filters; its host compile/path-confinement/MIPS helper checks are authoritative.

## Verification boundary

- Dogcom L2 host checks PASS on exact SHA 1bef (#52172811333).
- LAN DHCP callback and broad associated host checks PASS on exact SHA 4d33, listed above.
- XY-C1 #52173463850 and DBDC #52173464020 were pending on exact production SHA 4d33 at last poll; require Build, TRX/RC verification, and artifact upload before L3.
- Aria2 Make-target regression and its full host/path-confinement workflow are PENDING for the new commit. Do not mark PASS until exact-head Actions complete.
- No local host run, MIPS product build, TRX/artifact validation for current main, or physical router L4 is claimed.

## Exact first action for the next GPT

1. Inspect the Aria2 path-confinement workflow triggered by this slice. Confirm the new fake-patch regression observes nonzero `extract_test` when the documentation patch fails, while the parallel prerequisite contract, upstream compile, path-confinement tests and MIPS/uClibc pinned-path smoke all pass. Fix any actual failure.
2. Poll XY-C1 #52173463850 and DBDC #52173464020 for exact production SHA `4d33c54345cb68525323cc31bda157e9da22d77a`; require all Build/TRX/artifact stages for L3.
3. Continue a distinct P1 service-lifecycle or network/router-state defect. Do not repeat closed Dogcom, DHCPv6 IA, DHCP route, APCLI/main-AP rollback, WDS/APCLI/DBDC startup, or LAN DNS macro reviews absent new evidence.
4. Preserve main-only atomic complete trees, expected-SHA non-forced ref updates and immutable backup. Record exact SHAs; never invent local tests or CI results.
