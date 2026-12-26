# Cross-session execution mandate

This repository is developed continuously across GPT conversations. Recover once, read this handoff and cited records, then execute source-backed work; do not stop at audit. Make small logical changes and atomic commits on main. Before context exhaustion, finish a safe slice, verify exact SHA and leave the next actionable task. Do not ask the user what to do next.

## Current repository state

- Repository Arlene206/padavan-4.4-2; development branch main only.
- Parent SHA for current checker correction: 44e6c8f913abacbbcbc9701ad7ea57dc62d0a76d; read live main for resulting SHA.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14 at 72f4f157a084f8184b9597ca5bf334b8080e5807; read-only.
- Source fixes: 70c38bcf85aabf557b98180bb1c21129013b27f3 (DHCPv6 callback primary errno), a4452a0cdbfd998f2b6fbe1f23fe91b2bc844724 (malformed IA lifetime discard), cae05499f0200491ba8aa4fb46f20ce1c1b92257/9e76f093030b125c180b49eadfa58ca3d981baff (callback early unlock diagnostics), 62ee71a7f106e6f607a13c1dfaf06888589c91e7 (stale DUID cleanup), d693307ba366fbbdf16fe32b8894e46820254f21 (detached daemon regression API).
- Checker fixes: 02c5fae854c5b74400388cc2e0247979a6d4fa56, f56236454583aa20233aca2ae6b5b2dc86002703, 52d9acabeb0b4fe8f0a1f4b636f879113240f0d3, f95cd5ad8423d49ac3295f1fe683ee7221f1940f, 599f328cf0b36661c8cd5320f03cf0b563128c50 and 44e6c8f913abacbbcbc9701ad7ea57dc62d0a76d.
- Frozen backup remains untouched. Callback retained-lock recovery already has fault-injection coverage.

## Active task

1. Current commit fixes a further stale assertion in `check_ipv6_service_type_status.py`: the LAN RADV checker used `radv_compact.index("errno=status;", radv_log)`, which searched after the diagnostic although `net_lan6.c:is_lan_radv_on()` correctly sets errno before logging and then calls `rc_service_lifecycle_restore_errno(status)`.
2. On parent SHA `44e6c8f...`, IPv6 service-type run `52019877929` failed only in the Python integration checker at line 828; all compiled C regressions had passed (WAN IPv6 teardown, transactional startup snapshot, DHCPv6 callback snapshot and earlier policy tests). The checker contract is corrected here; exact-head rerun required.
3. Earlier in the same series, XY-C1 run `52019235660` on `d693307...` failed at `check_firmware_update_notification.py:544` because the checker expected inline errno assignment, while production uses `rc_service_lifecycle_restore_errno(saved_errno > 0 ? saved_errno : EIO)`. The current main checker was updated in `44e6c8f...` to validate the shared helper and fallback; that XY checker change still needs exact-head validation.
4. On SHA `44e6c8f...`, exact-head Actions were: IPv6 service-type `52019877929` FAIL (the checker ordering bug corrected now); MiniUPnP datagram framing `52019877927` QUEUED. Query current main's exact-head Actions for IPv6 service-type, XY-C1, WAN DHCP callback and AI handoff. Then continue only with a concrete source-backed IPv6 startup/callback defect.

## Verification boundary

- On SHA `44e6c8f...`, IPv6 C regression binaries all passed through the callback snapshot test before the checker assertion raised ValueError. This is a checker-only failure, not a C regression failure.
- The commit also updated firmware-update checker expectations, but the XY-C1 workflow has not yet run against that exact checker version.
- No local Python/C execution, MIPS/uClibc firmware build, TRX/artifact verification or physical-router test is claimed.
- Do not transfer any PASS/FAIL from a predecessor SHA to the current one.

## Mandatory handoff checkpoint

The checkpoint is mandatory; document changes are conditional.

Before ending, inspect the live main ref, relevant exact-head Actions, current handoff, active task and verification boundary. Record material changes and next actionable task. A relevant PASS/FAIL transition is checkpoint information. If all facts and first action are already accurate, explicitly conclude no file change/no commit; do not create a no-op commit.

## Exact first action for next GPT

Read live main and query exact-head Actions for IPv6 service-type, XY-C1, WAN DHCP callback and AI handoff. Inspect failure logs. Then continue with the first confirmed source-backed IPv6 startup/callback issue. Re-fetch main before writes; create all blobs, one complete tree and commit, then update with force=false and exact expected_sha.

## Standing rules

- Source change -> regression -> atomic commit -> exact-SHA Actions. PENDING does not block independent work; FAIL requires diagnosis and repair.
- Never force-push, create branches/PRs or modify frozen backup.
- Do not claim tests, builds, artifacts or hardware checks that did not run.
