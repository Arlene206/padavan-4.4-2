# Padavan 4.4 — Session Handoff

# Cross-session execution mandate

Continue the same repository development work across GPT conversations. Recover once, then implement a complete safe slice with one atomic main commit. Before context exhaustion, leave a truthful handoff checkpoint and the exact first action. Do not ask the user what to do next.

## Mandatory handoff checkpoint

Every session MUST inspect live repository state before ending. The checkpoint is mandatory; a document edit is conditional. Preserve an accurate handoff without no-op commits.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active development branch: `main` only.
- Parent main SHA for this checkpoint: `b4a3419b93823f633f2036d85022cee87edc82c6`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable.
- MAP deletion owns only DNAT/filter state; PCP PEER deletion owns exact seven-field SNAT tuple and peer metadata teardown.

## Active task

The real full-daemon build uncovered missing deprecated iptables cache-hint macros with current Ubuntu userspace headers:
- The Padavan 4.4 kernel UAPI still defines `NFC_UNKNOWN=0x4000`, `NFC_IP_SRC_PT=0x0200`, and `NFC_IP_DST_PT=0x0400`.
- Newer distro headers no longer export those compatibility hints, even though `struct ipt_entry` retains the `nfcache` field used by this legacy backend.
- Include `<linux/netfilter_ipv4.h>` and provide narrowly-scoped `#ifndef` fallbacks for the three historical values. Do not overwrite values when a platform header still provides them.
- Extend `scripts/check_miniupnpd_iptcrdr_peer_delete.py` to lock the legacy values and fallback guards. The full iptables/nftables daemon build remains the compile regression.

## Verification boundary

- External PCP PEER IPv4 address preflight and its sanitizer-backed production-function regression landed in `825f8f65c85df9798d49b5da160faec645511401`.
- The PCP PEER ordering checker was corrected in `a8a54a84ab6606ac6e1081187e367a4653745a4c`.
- The complete-daemon workflow job was added in `54fd778eee458f2f724a2a929855685df1d997a6`; the conntrack socket pointer warning was fixed in `b4a3419b93823f633f2036d85022cee87edc82c6`.
- Exact SHA `b4a3419b93823f633f2036d85022cee87edc82c6`: MiniUPnP config regression PASS; nft callback PASS; HTTPD PASS; 802.1x PASS; AI handoff validation PASS. Related UDP/NFQUEUE/SSDP, options, network-text and select regressions also PASS.
- On SHA b4, the full-daemon build installed all Ubuntu dependencies, compiled the common daemon objects and `pcpserver.o`, then failed in `netfilter/iptcrdr.c` because `NFC_IP_DST_PT`, `NFC_IP_SRC_PT` and `NFC_UNKNOWN` are not present in the current system UAPI headers. The nftables build was skipped by the sequential job. This is a source compatibility defect, not a missing package.
- XY-C1 run `51520438011` on SHA b4 was still building at last check; inspect final build/TRX/artifact steps for the exact source SHA. NVRAM audit run `51520437949` was still in progress. No firmware artifact or physical-router L4 result is claimed.

## Exact first action for the next GPT

Fetch live main and inspect every push-triggered run for this compatibility commit. Confirm the config regression and nft callback pass, then inspect the full-backend job: iptables must compile/link and the sequential nftables build must also produce `miniupnpd`. Read any exact failed compiler log and fix the first cause. Check XY-C1 only for its exact source SHA and require successful Build, TRX verification and artifact upload before claiming L3.

## Commit discipline

- Startup recovery was performed once for this work. Read `AI_DEVELOPMENT_PROTOCOL.md` only if a rule needs clarification.
- Create all changed blobs, one complete Git tree and one commit with live main as sole parent. Update main using `force:false` and `expected_sha=<observed main SHA>`.
- On a lease conflict, inspect the new main and reconcile; never force-push. No feature branches or PR detours.
- Keep `dev_log.md` newest-first, within its 20–119 root entry window. Avoid no-op and SHA-only documentation commits.
- Before context exhaustion, perform the mandatory handoff accuracy check. Edit this document only when checkpoint facts or the exact next action materially change.
