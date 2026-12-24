# Padavan 4.4 — Session Handoff

## Latest verified checkpoint — 2026-12-24

- Active repository: `Arlene206/padavan-4.4-2`; main parent for this repair: `ae12039844adee3c9fbf0c6bdd5cb1f4ac017e46`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable.
- The native full-daemon backend baseline passed on exact SHA `ad9f19d9c04c22b00fe3053f611b3e3c327fa53c` (run `51520914151`), with both iptables and nftables builds and PCP PEER enabled. Don't transfer this result to later SHAs.
- The rule-snapshot `saved_errno = EIO` fallback is present on current main. The PCP MAP differing-internal-address/protocol regression noted in the prior checkpoint is not yet reflected in the expected test/checker patterns and remains a follow-up.

# Cross-session execution mandate

Continue the same repository development work across GPT conversations. Recover once, then implement a complete safe slice with one atomic main commit. Before context exhaustion, leave a truthful handoff checkpoint and the exact first action. Do not ask the user what to do next.

## Mandatory handoff checkpoint

Every session MUST inspect live repository state before ending. The checkpoint is mandatory; a document edit is conditional. Preserve an accurate handoff without no-op commits.

## Current repository state

- Development branch: `main` only; do not create feature branches or PR detours.
- MAP cleanup owns DNAT/filter only. PCP PEER teardown owns exact seven-field SNAT tuples and metadata.
- Preserve the 20–119 root `dev_log.md` entry window and do not make SHA-only documentation commits.

## Active task

Verify the PCP MAP mismatch regressions committed in `f359dec170eb5c3817ed3b36e9709025e14619a1` (different internal IPv4 address and different protocol) on the exact CI SHA. The async-send state bug is fixed in `5ea74ded4912271899541eb71f8180a2ba9d73e4`, where both complete PCP PEER backend daemon builds and the strict state regression passed.

Continue the native-build warning cleanup with three narrowly scoped corrections:
- Mark the intentional ECreated → EConnecting switch fallthrough in `upnpevents_selectfds()` so GCC recognizes it.
- Convert the validated nonnegative iptables target-offset deltas to `size_t` only after checking `target_offset <= next_offset`, removing sign-compare warnings without changing bounds.
- Explicitly consume the iptables backend's unused `ifname` API argument with `(void)ifname;`; the full function has no interface-specific use.
- Static source contracts retain these three decisions; the full iptables/nftables daemon build checks compilation.

## Verification boundary

- Commit `5ea74ded4912271899541eb71f8180a2ba9d73e4`: exact config run `51522150289` PASS; its strict async-send state regression and full iptables/nftables PCP PEER daemon builds both passed. The XY-C1 run `51522150128` remained in progress at last read.
- Commit `f359dec170eb5c3817ed3b36e9709025e14619a1`: config run `51522509298` was in progress at the last check, including both backend dependency setup and PCP MAP IPv6 integration; AI handoff `51522509376` PASS. HTTPD, network/lease and several smaller regressions were also still running. The new MAP address/protocol tests require this exact SHA's final config result.

- Async-send repair SHA `5ea74ded4912271899541eb71f8180a2ba9d73e4`: strict C state regression passed in config job `159228262543`; config job subsequently reached the real PCP MAP IPv6 integration regression. Full iptables/nftables build job `159228263016`, nft callback `51522150033`, XY-C1 `51522150128`, HTTPD `51522150197`, and NVRAM `51522150058` were still in progress at last read. AI handoff `51522150041` PASS. Recheck final results; full daemon and firmware outcomes are not yet claimed.

- Exact SHA `ad9f19d9c04c22b00fe3053f611b3e3c327fa53c`: config regression and complete iptables/nftables backend build PASS; both backends built the PCP PEER daemon executable. AI handoff, HTTPD, NVRAM, 802.1x and process lifecycle also PASS.
- Exact SHA `a0a9716835ecb4507fe6f9a750ff2aaa94004cec`: SOAP const cursor, integer output-buffer sizing and dead-helper cleanup; config, nft callback, HTTPD and AI handoff PASS.
- Exact SHA `4e0b5e6cf7a0ff3593d82d7cd9e84fd891939e65`: initialized rule-snapshot errno fallback; config run `51521437767` PASS.
- Exact SHA `a22619a8d8def428963437181420d6425b224730`: NAT-PMP C90 declaration ordering; full exact-SHA config/backend result was not confirmed before newer pushes.
- Concurrent docs checkpoint `ae12039844adee3c9fbf0c6bdd5cb1f4ac017e46`: NFQUEUE, network/lease, UDP, SSDP M-SEARCH, options, select, AI handoff and 802.1x jobs PASS; it changed handoff/log only.
- Previous full build also reported upnpevents intentional fallthrough, iptables target-offset signedness and unused parameter, and deprecated libnftnl setters. Review these independently after the state fix is validated.
- No current firmware/TRX artifact or physical router L4 validation is claimed. Earlier XY-C1 runs on ad9, a0, 4e and a226 still require exact-SHA final status checks.

## Exact first action for the next GPT

Fetch live main. Inspect final exact-SHA Actions for the new PCP MAP mismatch tests, especially `51522509298`; read logs for actual failures. Verify the warning-cleanup commit's event callback, iptables peer/update source contracts, config regression and both complete backend daemon builds. Review remaining libnftnl deprecation diagnostics only if an API migration can be made compatibly with Padavan's supported versions. Verify XY-C1 separately by exact SHA and require Build, TRX verification and artifact upload.

## Commit discipline

- Startup recovery was already completed for this session. Read `AI_DEVELOPMENT_PROTOCOL.md` only if a rule needs clarification.
- Build all blobs, create one complete tree from freshly fetched main, create one commit with main as sole parent, then update main with `force:false` and `expected_sha=<observed parent>`.
- On a lease conflict, inspect the new main and reconcile; never force-push. Backup remains read-only.
- Keep `dev_log.md` newest-first, with 20–119 root headings. Avoid no-op commits.
- Before context exhaustion, perform the mandatory handoff accuracy check; change handoff only when the active checkpoint/next task materially changes.
