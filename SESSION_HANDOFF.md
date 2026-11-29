## 2026-11-29 — WSDD2 netlink parser bounds checkpoint

- Parent main SHA: `500378742b4c0cbb2bb28878e7150124d037cd6d`. This slice hardens route-notification parsing in `wsdd2`, independent of the DHCPv6 timestamp validation fix.
- Confirmed defect: although `netlink_recv()` checked `MSG_TRUNC`, `is_new_addr()` cast netlink payload to `ifaddrmsg` before validating message-specific length and cast `IFA_CACHEINFO` payload to a full struct without checking size. `RTA_NEXT` subtracts aligned lengths from unsigned `size_t`; a truncated final alignment tail can underflow and move the cursor past the datagram.
- The replacement parser validates every netlink message boundary and nested IFA attribute using `memcpy` into aligned locals, including DELADDR attributes. It rejects short/oversized headers, missing ifaddr payloads, short cacheinfo, malformed attrs, partial padding and trailing bytes; it permits fully padded records and a final record omitting all its own padding. Cacheinfo new/old semantics and `MSG_TRUNC` fail-closed behavior remain intact.
- Isolated GNU89/`-Wall -Wextra -Werror` ASan/UBSan parser regression: PASS locally. Integrated source-contract and exact-head Actions pending for this commit.
- Parent `5003787...`: DHCPv6 wait-timestamp checker #46260606435 PASS; MiniUPnP descriptor bounds #46260606436 and AI docs #46260606427 were IN_PROGRESS. The previous DHCPv6 checker failure #46260489883 was repaired on the parent. Results do not transfer to this SHA.
- Prior verified slices remain SHA-specific: LPRng #46259126746 PASS on `be7ca299df8aa80c7bc3e96457bf3bd125eccf99`; LLMNR TCP #46257668195 PASS on `546b54221ddf1defad2c7b9775908bda412b7dc6`; infosvr/XY-C1 #46248386694 passed Build/TRX/artifact on `c0f7ee7a06a9f9a05bf0cc38e7dbadae37cf5b97`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; development only on `main`.
- Startup recovery completed once. Do not repeat bootstrap, completed audits or backup review.
- Active engineering slice: validate WSDD2 netlink message headers and nested IFA attributes without integer underflow or out-of-bounds reads.

## Active task

1. Inspect exact-head `wsdd2 netlink receive regression` for this commit. Fix only the first causal failure if present.
2. Inspect same-SHA XY-C1 Build, TRX verification and artifact upload. L3 requires all three to pass on one production-source SHA.
3. Continue independent P1 userland stability/security work while unrelated checks remain pending. Do not repeat LPRng, LLMNR, infosvr, DHCP or completed Process/USB audits.

## Verification boundary

- Netlink parser unit regression: PASS locally in isolated GNU89/`-Werror`/ASan/UBSan harness.
- Integrated source-contract check and exact-head Actions: PENDING for this commit.
- Exact-source XY-C1 Build/TRX/artifact: NOT VERIFIED; parent `5003787...` had no L3 completion and does not validate this SHA.
- L4: NOT VERIFIED; no physical router, MIPS runtime or live network interoperability test is claimed.

## Exact first action for the next GPT

Fetch live `main`, inspect exact push run for `wsdd2-netlink-recv-regression.yml`, review GNU89 ASan/UBSan and source-contract steps, then inspect same-SHA XY-C1 Build/TRX/artifact. If pending, continue an independent userland stability/security task.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and compare the active source SHA, exact-head CI transitions and first independent next action before ending. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit.

Compare live main and the product-source SHA before ending. Update this file only when the active task, validation, blocker or first action materially changes. Do not make docs-only commits for routine CI transitions.

# Cross-session execution mandate

Continue the same authorized development work without asking what to do next or requesting repeated authorization. For each logical fix, inspect callers and error paths, add regression tests, run tests and publish one atomic main commit. For multi-file changes, create all blobs, one complete tree based on the fetched main tree, and one commit with the fetched main SHA as its sole parent; update main using non-forced compare-and-swap against that exact parent. Never force-push, create development branches/PRs or modify the frozen backup. Pending Actions do not block independent tasks. Before context exhaustion, finish a safe slice, verify exact-SHA Actions and leave an accurate first next action. Never claim unrun tests, artifacts or hardware validation.
