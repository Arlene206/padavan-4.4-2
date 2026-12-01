# Current handoff — 2026-12-01

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`. Engineering baseline before this IGMPproxy build correction: `9965fb67d306cb36bf27e5970935b2f1277db8f7`; continue on live `main` only.
- Frozen backup branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable, read-only, never modify or delete.
- Startup protocol recovery is complete. Use complete Git-tree commits and one atomic main commit, then update `main` with `force:false` and exact `expected_sha`. No development branches, PRs or force pushes.
- RStats bounded speed-ring catch-up `d065152c0ef5b1646cacf339e874185a21247d1c` passed exact RStats, Process, AI handoff and XY-C1 Build/TRX/artifact checks. Do not repeat it.

## Closed slice — NFS startup mount revalidation

- Production change `7de46354c1081bbac302b4ab4ee588c23c9bffa5` revalidates reserved nfsd/rpc_pipefs mount tuples before startup state setup and before truncating etab, rmtab and xtab; conflicting or unreadable inventory aborts before the next destructive write.
- The regression injects an unexpected rpc_pipefs mount after initial preflight. Xtrace confirmed the guard detects the conflict and exits before truncation; the newline sentinel fixture and workflow checker binding were corrected.
- Exact NFS lifecycle #46575912680 and AI handoff #46575912726 passed on descendant `71d81d1e703dc97a94eabfa23a9d1658c1d10c6c`. XY-C1 #46574625239 on the NFS production source SHA passed Build, TRX verification and artifact upload. No router hardware L4 claim.

## Closed slice — FRP daemon effective-UID identity

- `trunk/user/frp/frp.sh:frp_process_matches()` now checks the `Uid:` row in `/proc/<pid>/status` after exact executable and NUL-delimited argv validation, validates all four numeric UID fields, and requires effective UID 0. A non-root lookalike is a definite mismatch; missing/unreadable/malformed metadata while the proc directory exists remains UNKNOWN and blocks signals.
- Regression fixtures cover non-root exact-argv impostors, missing status metadata, and no-signal behavior.
- On exact descendant SHA `06f05488fba4c02565909d2532a0be2a55e74d65`: FRP lifecycle #46579807247 PASS, Process inventory #46579807355 PASS, AI handoff #46579807012 PASS, and XY-C1 #46579807194 PASS including Build, TRX and artifact upload. No physical-router L4 claim.

## Closed slice — Make WireGuard resolver teardown match exact DNS tokens

- The AWK filter now initializes per-record `drop=0`, removes a nameserver only when its second field exactly equals one of the configured addresses, and removes configured domains token-by-token from a multi-domain `search` line. Overlapping resolver addresses and unrelated domains remain intact.
- Exact descendant `f1078370f657fa5c662a40fbde413780759677be`: WireGuard host #46591456744 PASS; Process inventory #46591456778, AI handoff #46591456739 and XY-C1 #46591456775 were IN_PROGRESS at last poll. Follow-up exact-head results are required before calling this fully verified.

## Closed slice — Remove WireGuard route data from eval execution

- `ip_ro_add()` now validates `-4`/`-6` and destination, then invokes `ip "$@"` with distinct route destination/gateway/device/metric/table arguments. Its route token cannot be reparsed as shell syntax.
- Exact SHA `6ad762c9304c5f9b94cc1334746617f9fd5152d0`: WireGuard host #46592274846 PASS, Process #46592274819 PASS, AI handoff #46592274760 PASS, MiniUPnP select/NFQUEUE/UDP and 802.1X PASS; XY-C1 #46592274941 remained IN_PROGRESS.

## Closed slice — WireGuard parser and direct-command argument regressions

- The parser fixtures now reset process globals between every independent config, and the direct privileged address/MTU assertions seed their own `INTERFACE=wg0` state.
- Exact SHA `9ef6507b5abe114594e058b62fbd1259197fd510`: WireGuard #46593818937 PASS (all syntax, private-config, resolver and parser/argv regressions); Process inventory #46593819144 PASS; AI handoff #46593818861 PASS; MiniUPnP select/NFQUEUE/UDP #46593819082/#46593818926/#46593818888 PASS; 802.1X #46593818844 PASS.
- These were host checks on a test-only descendant; no new XY-C1 or hardware L4 result is inferred. The inherited firmware run #46592976891 on production-source SHA `7524c4303311a02c139a585859d0f36caec23552` was still IN_PROGRESS at last observation.

## Closed slice — DHCPv6 receive cleanup pointer initialization

- `client6_recv()` now initializes the peer-name cleanup pointer to `NULL` before malformed-option paths can jump to the shared `fail:` cleanup. The follow-up Python checker selects the final of two valid `free(a);` sites using `.rindex()`.
- Exact successor SHA `5330e733ed3c41fd58cd765910c14242368cfdee`: DHCPv6 IA publication/delegated-prefix retry #46594582449 PASS; MiniUPnP select/NFQUEUE/UDP #46594582404/#46594582570/#46594582524 PASS; 802.1x #46594582528 PASS; AI handoff #46594582494 PASS. The earlier #46594307336 on parent `427edd82` was a checker-only FAIL; the corrected run on `5330e733` is green.
- XY-C1 #46594307289 is still IN_PROGRESS on production source SHA `427edd82b54ef04fa091864272539a6b6224e9d9`; all host checks and pre-build validation steps had passed, with Build running and TRX/artifact pending at last observation. Verify its final outcome separately; it is not a build of the checker-only descendant.

## Closed slice — DHCPv6 receive cleanup pointer initialization

- client6_recv() now initializes the peer-name cleanup pointer to NULL before malformed-option paths can jump to the shared fail: cleanup. The follow-up Python checker selects the final of two valid free(a); sites using .rindex().
- Exact successor SHA 5330e733ed3c41fd58cd765910c14242368cfdee: DHCPv6 IA publication/delegated-prefix retry #46594582449 PASS; MiniUPnP select/NFQUEUE/UDP #46594582404/#46594582570/#46594582524 PASS; 802.1x #46594582528 PASS; AI handoff #46594582494 PASS.
- XY-C1 #46594307289 on production source SHA 427edd82b54ef04fa091864272539a6b6224e9d9 later completed successfully; exact jobs reported Build, TRX verification and artifact upload success. This is the inherited product-source build, not a build of later checker/test-only commits.

## Active task — Correct the switch VLAN topology regression mock and complete fail-closed verification

- The production change on SHA 0c3b52b30c7b2a7acf8ba421ab9329ae3c275283 introduced the tested ordered sequence: WAN down → VLAN rules → bridge mode; startup power reconciliation prevents blanket PHY power-up after any switch setup error; runtime reconfiguration retries WAN quiesce and skips WAN restart when VLAN apply fails.
- Exact-head WAN route #46595867847 and WAN DHCP callback #46595867747 both failed at the new bridge_init_policy.c host test. Root cause is a regression-mock indexing error only: the mock included the preceding WAN-power callback in its action index when storing a rule's VID/priority/tag fields. Store rule values by rule_id; keep the call-order log indexed by callback order. No production compile failure is indicated by these two logs.
- Exact SHA 0c3b52b30c7b2a7acf8ba421ab9329ae3c275283: MiniUPnP select/NFQUEUE/UDP, IPv6 service-read, manual resolver, detect_link signal, detect_internet signal, Samba, 802.1x, Firewall startup, Wireless radio and AI handoff checks passed; WAN route and WAN DHCP callback failed only at this assertion. Process inventory, DNSMasq lifecycle, watchdog, HTTPD security, NVRAM audit and XY-C1 Build are/were in progress at last observation.
- Corrected exact-head bridge test and static source contract, plus all exact-head workflow and XY-C1 Build/TRX/artifact results, are pending.

## Verification boundary

- The atomic Git commit/ref update succeeded; the host policy regression itself failed in its mock bookkeeping, not in a source/firmware assertion.
- After correcting the mock, the WAN route workflow must get past the C regression and its inlined ordering/source checks; XY-C1 #46595867949 on exact source SHA 0c3b52b30c7b2a7acf8ba421ab9329ae3c275283 must complete Build/TRX/artifact. Physical switch hardware L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Refresh live main; inspect exact-head WAN route and WAN DHCP callbacks after correcting the regression mock.
2. Check exact-head XY-C1 #46595867949 Build/TRX/artifact plus Process, DNSMasq, watchdog, HTTPD and NVRAM audit results; diagnose actual failed jobs from their exact logs.
3. Continue independent stability/security work while pending Actions execute.



## Mandatory handoff checkpoint (end-of-session accuracy checkpoint)

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state, source/test/build baseline, exact-head Actions, unresolved blockers, validation boundary and exact first action. A meaningful exact-head Actions transition from PENDING to PASS/FAIL is checkpoint information. If all facts and the next action are already accurate, explicitly conclude the check with no file change and no commit.

## Operating constraints

- For every logical change: modify source, add regression, run required validation, create all blobs and one complete Git tree/commit parented to refreshed `main` as one atomic main commit, then update main with `force:false` and exact `expected_sha`.
- Preserve security, architecture, compatibility, exact process identity, bounded waits and fail-closed UNKNOWN handling. Never publish partial multi-file commits or rewrite history.
- Do not claim hardware L4 or a target-build result without exact-SHA evidence.

# Cross-session execution mandate

Before context exhaustion, finish the safe slice, update exact-SHA verification state, and leave the next GPT a precise first action. Continue the same implementation stream across GPT conversations. Do not ask the user what to do next.
