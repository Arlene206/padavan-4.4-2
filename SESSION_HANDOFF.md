## 2026-11-29 — Reject empty DHCPv4 client identities before lease lookup

- Parent main SHA: `1cc7f3e9c30888deb2e814b8c57896665d82dea2`. Exact-head checks on this parent: DHCP lease-file atomic-write regression #46259502776 PASS (GNU89, `-Wall -Wextra -Werror`, ASan/UBSan fault injection and source contract); NVRAM transaction audit #46259502626 PASS; Process lifecycle inventory #46259502777 PASS; USB storage hotplug #46259502616 PASS; MiniUPnP descriptor bounds #46259502663 PASS; AI handoff contract #46259502609 PASS. XY-C1 #46259502648 remained IN_PROGRESS at last observation on this parent. Prior LPRng integration run #46259126746 PASS on its own exact parent SHA `be7ca299df8aa80c7bc3e96457bf3bd125eccf99`.
- Confirmed DHCPv4 table-identity defect: unused `g_leases[]` slots are all zero, but `find_lease_by_mac()` compared only six MAC bytes and could return the first unused slot for an all-zero `chaddr`. Packet ingress checked only `hlen == 6`. A malformed zero-`chaddr` DHCPREQUEST carrying requested IP `0.0.0.0` could then satisfy `requested_nip == lease->lease_nip` for the empty slot and elicit an invalid DHCPACK with `yiaddr == 0`.
- The server now rejects zero/invalid-length Ethernet `chaddr` before any lease lookup, and the lease lookup independently requires nonzero `lease_nip` so empty slots cannot match. GNU89 regression cases cover both the packet identity rule and occupied-vs-empty lease matching. The existing server-message workflow now also watches `leases.c`; XY-C1 already watches this source path.
- No local build/test was performed in this session. Exact-head DHCP server message-policy and XY-C1 checks are required; no hardware result is claimed.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active development only on `main`.
- Startup protocol and handoff recovery completed once. Do not repeat completed audits.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify it. Legacy PR #1 remains closed/unmerged.
- Most recent committed DHCP reliability fix: bounded consecutive `EINTR` retries in the atomic lease-file writer; exact-head workflow #46259502776 passed on parent SHA `1cc7f3e9c30888deb2e814b8c57896665d82dea2`.

## Active task

1. Inspect this commit's exact-head `DHCP server message-field integration` result first. Fix only the first causal failure.
2. Inspect exact same-SHA XY-C1 Build, TRX verification and artifact upload; L3 requires all three to pass on that source SHA.
3. Reconcile parent-SHA XY-C1 workflow #46259502648 against its own `head_sha`; do not transfer the result to this commit.
4. Continue another independent P1 userland stability/security defect from the whole-repository ledger without repeating closed LPRng, DHCP lease-clock or lease-file EINTR audits.

## Verification boundary

- DHCP lease-file atomic write EINTR bound and recovery tests: PASS on parent SHA `1cc7f3e9c30888deb2e814b8c57896665d82dea2` (run #46259502776).
- DHCP zero-chaddr/empty-slot regressions and source contract: added in this commit; no local execution claimed; exact-head Actions PENDING until observed.
- XY-C1 Build/TRX/artifact for this source SHA: PENDING until all three steps pass on the same SHA.
- L4: NOT VERIFIED; no physical DHCP/router/printer validation is claimed.

## Exact first action for the next GPT

Fetch live `main`, identify the exact push run for `udhcp-server-message-policy.yml`, inspect the GNU89 ASan/UBSan and source-contract steps, then inspect same-SHA XY-C1 Build/TRX/artifact. If either remains pending, continue an independent userland task rather than waiting.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and compare the active source SHA, exact-head CI transitions and first independent next action before ending. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit.

Compare live main and the product-source SHA before ending. Update this file only when the active task, validation, blocker or first action materially changes. Do not make docs-only commits for routine CI transitions.

# Cross-session execution mandate

Continue the same authorized development work without asking what to do next or requesting repeated authorization. For each logical fix, inspect callers and error paths, add regression tests, run tests and publish one atomic main commit. For multi-file changes, create all blobs, one complete tree based on the fetched main tree, and one commit with the fetched main SHA as its sole parent; update main using non-forced compare-and-swap against that exact parent. Never force-push, create development branches/PRs or modify the frozen backup. Pending Actions do not block independent tasks. Before context exhaustion, finish a safe slice, verify exact-SHA Actions and leave an accurate first next action. Never claim unrun tests, artifacts or hardware validation.
