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

A full-daemon compiler warning exposed a real async-send state mismatch:
- The queued packet's `struct scheduled_send.state` used anonymous enum values 1/2/3, but `sendto_schedule2()` had a second anonymous enum starting at 0/1/2.
- When the local EAGAIN/EWOULDBLOCK and EINTR states were copied to the queued struct, `get_sendto_fds()` and `try_sendto()` interpreted the values as different states, damaging retry behavior.
- This commit uses one named `enum miniupnpd_asyncsendto_state` for both producer and queued entry, preserves values 1/2/3, adds a C runtime/type regression and a source contract, and wires it into the MiniUPnP workflow.
- Both Linux backend Makefiles now declare the policy header dependency.

## Verification boundary

- Exact SHA `ad9f19d9c04c22b00fe3053f611b3e3c327fa53c`: config regression and complete iptables/nftables backend build PASS; both backends built the PCP PEER daemon executable. AI handoff, HTTPD, NVRAM, 802.1x and process lifecycle also PASS.
- Exact SHA `a0a9716835ecb4507fe6f9a750ff2aaa94004cec`: SOAP const cursor, integer output-buffer sizing and dead-helper cleanup; config, nft callback, HTTPD and AI handoff PASS.
- Exact SHA `4e0b5e6cf7a0ff3593d82d7cd9e84fd891939e65`: initialized rule-snapshot errno fallback; config run `51521437767` PASS.
- Exact SHA `a22619a8d8def428963437181420d6425b224730`: NAT-PMP C90 declaration ordering; full exact-SHA config/backend result was not confirmed before newer pushes.
- Concurrent docs checkpoint `ae12039844adee3c9fbf0c6bdd5cb1f4ac017e46`: NFQUEUE, network/lease, UDP, SSDP M-SEARCH, options, select, AI handoff and 802.1x jobs PASS; it changed handoff/log only.
- Previous full build also reported upnpevents intentional fallthrough, iptables target-offset signedness and unused parameter, and deprecated libnftnl setters. Review these independently after the state fix is validated.
- No current firmware/TRX artifact or physical router L4 validation is claimed. Earlier XY-C1 runs on ad9, a0, 4e and a226 still require exact-SHA final status checks.

## Exact first action for the next GPT

Fetch live main and inspect all push-triggered Actions for the async-send state fix. Confirm the new C/source regression, MiniUPnP config, nft callback and complete iptables/nftables builds. Read exact logs for failures. If green, implement the remaining PCP MAP mismatch regression and review the other build warnings for concrete correctness issues. Check XY-C1 per exact SHA and require build, TRX verification and artifact upload before any firmware claim.

## Commit discipline

- Startup recovery was already completed for this session. Read `AI_DEVELOPMENT_PROTOCOL.md` only if a rule needs clarification.
- Build all blobs, create one complete tree from freshly fetched main, create one commit with main as sole parent, then update main with `force:false` and `expected_sha=<observed parent>`.
- On a lease conflict, inspect the new main and reconcile; never force-push. Backup remains read-only.
- Keep `dev_log.md` newest-first, with 20–119 root headings. Avoid no-op commits.
- Before context exhaustion, perform the mandatory handoff accuracy check; change handoff only when the active checkpoint/next task materially changes.
