## 2026-12-26 — Discard malformed DHCPv6 IA lifetime options

- Repository: Arlene206/padavan-4.4-2; active ref main only.
- Base main: `70c38bcf85aabf557b98180bb1c21129013b27f3` (callback primary-error preservation fix).
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only.

## Completed slice

- Shared `update_prefix6()` handles IA_NA IAADDR and IA_PD IAPREFIX. It previously returned `-1/EINVAL` when preferred lifetime exceeded valid lifetime. That was then misclassified by `update_ia()` as a local kernel operation failure, causing `client6_recvreply()` to retry the entire Reply rather than discard only the offending option.
- RFC 3315 §22.6 and RFC 3633 §10 explicitly require discarding the individual address/prefix. Added `dhcp6c_ia_lifetimes_valid()`; malformed options now log, clear errno and return success before allocating/mutating the IA controller. Previously installed valid IA state remains intact; other Reply options may proceed.
- Added GNU89 regression coverage for finite/equal/zero/infinite valid pairs and finite/infinite preferred-lifetime violations. Extended the source contract to assert discard-before-controller-mutation and registration of the test.
- Source, policy, C test, source checker, dev log and this handoff are in one atomic commit.

## Validation boundary

- The predecessor SHA `70c38bcf85aabf557b98180bb1c21129013b27f3` had exact-head WAN DHCP callback run `52017386169`, DHCPv6 IA run `52017386194`, and XY-C1 firmware run `52017386127` queued at last inspection; their outcome was not yet known. They do not validate this new commit.
- Query the new commit's exact-head push runs, especially DHCPv6 IA publication/delegated-prefix, WAN DHCP callback, XY-C1 and process inventory.
- No local checker/C execution, target MIPS/uClibc build, TRX/artifact validation or physical-router test is claimed.

## Next tasks

1. Inspect this commit's exact-head IA/C callback/XY-C1 runs and repair genuine failures.
2. Continue the callback-session audit: stale-generation and non-DHCPv6 early-return unlock diagnostics, then retained-lock recovery across repeated stop/start.
3. Continue DHCPv6 IA edge-case work only where source-backed defects remain; keep individual malformed protocol options separate from local syscall retries.

## Standing invariants

- Re-fetch main before every write; create all changed blobs, one complete tree/commit, then update with `force=false` and the exact `expected_sha`.
- Never force-push, create feature branches/PRs, or touch the frozen backup.
- Do not claim local host tests, firmware L3 or hardware L4 validation unless performed.
