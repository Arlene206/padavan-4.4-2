## Current repository state

- Live main at the start of this checkpoint: 63a461ec700c7e8867825da7a740bf62325b8b1f. Current production WDS selector fix is in b8e77570e20f77b503aec49a992c936b4323947b; subsequent commits correct regression expectations and CI coverage without changing that production logic.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14 remains 72f4f157a084f8184b9597ca5bf334b8080e5807 and is read-only.
- Main-only development. Use complete Git data trees, one atomic main commit per logical task and a non-forced expected-SHA update. No feature branches, PRs, history rewriting or force pushes.

## Active task

1. Verify XY-C1 run #47632605309 on source snapshot e1c9598829175dd731116ad6b4f8bf076d00b4fc. Build XY-C1 was still running at last inspection; confirm Build, TRX verification and artifact upload all PASS before claiming WDS lookup L3.
2. Wireless all-VIF helper regression #47632337617 passed on source-equivalent tree 506c2784e71d75adb547aa4ff21f9360d37f7465. Initial run #47632288773 failed only because the test counted a NULL slot as a callback; the corrected test now expects one probe for active wds2.
3. AI handoff #47632776603 on e45b1ebe9eca3c1c33e05b467bc5992c01d7fe35 failed because SESSION_HANDOFF.md lacked the cross-session execution mandate and exact required heading levels. This checkpoint restores those required elements.
4. Wireless push paths already covered rtutils.c, wlan_ifname_lookup_policy.h and its test, but pull_request paths and the workflow's static path-contract tuple did not. This commit adds the same three paths to both.
5. Continue another independent caller-backed source task while CI is PENDING. Inspect an exact failed job log before changing code. Preserve PPP/L2TP conservative UNKNOWN-to-PPP_WAIT behavior absent a concrete defect.

## Verification boundary

- PPP peer-DNS source fa632c5481caa1a84c1cf2b74d17613e40e14e17: WAN DHCP callback #47630269143 PASS; XY-C1 #47630269064 Build/TRX/artifact PASS. L3 verified for that DNS source only.
- Radio aggregate source 58061d724a41bd5e51f0ea3d1cd4b8b241c51729: Wireless #47631492207 PASS; XY-C1 #47631492078 Build/TRX/artifact PASS. The later rtutils.c WDS1–WDS3 selector fix needs its own exact-source XY-C1 validation.
- Wireless all-VIF helper regression #47632337617 PASS on 506c2784e71d75adb547aa4ff21f9360d37f7465. The same-source XY-C1 run #47632605309 remains in progress at Build; no WDS L3 claim yet.
- AI handoff #47632776603 FAILED on e45b1ebe9eca3c1c33e05b467bc5992c01d7fe35 for the missing cross-session mandate. HTTPD #47632605348 was IN_PROGRESS on e1c959. MiniUPnP NFQUEUE #47632605313, UDP #47632605330, select-fd #47632605339 and 802.1x #47632605376 passed on e1c959.
- Production compatibility remains Linux 4.4/MIPS/uClibc/GNU89. Local target firmware build and physical-router testing are not claimed; hardware L4 is NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and enumerate push Actions for that exact SHA. Inspect the AI handoff and Wireless radio state workflows first, then the XY-C1 Firmware Validation run. Confirm the WDS selector regression passes and all three Build/TRX/artifact steps succeed on the exact production source SHA. If main has advanced, reconcile only the delta and never attach unrelated-SHA green runs to this source slice.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and exact-head CI before ending. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit. Do not create a no-op commit merely to add a timestamp.

# Cross-session execution mandate

This repository is one continuous cross-conversation development effort. Recover once, then execute. Use Git data APIs to create all blobs, one complete tree and one atomic main commit per logical task. Move main only with a non-forced expected-SHA compare-and-swap. Do not alter the frozen backup. Do not ask the user what to do next.

Before context exhaustion, finish the current safe slice, commit it, inspect exact-SHA Actions and leave the next GPT a concrete first action, commit SHA, test result and CI boundary.
