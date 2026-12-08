# Padavan 4.4 — SESSION HANDOFF

## Current repository state

- Parent main for the active ZeroTier planet-import integrity slice: `328d0c3165cc74977b7aedae4fc2c8f2bc2eb6d7`.
- Frozen archive `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable. PR #1 remains closed and unmerged. Develop on `main` only.
- Recent production fixes include checked static IPTV gateway preflight, DHCP 6rd provider-global-unicast validation, and USB modeswitch message/embedded/file-config bounds plus embedded-NUL rejection.
- USB parser compatibility was repaired in `328d0c3165cc74977b7aedae4fc2c8f2bc2eb6d7`: the byte-counted reader now retains LF/CRLF bytes where capacity permits, matching the existing `fgets()` consumer. Exact-head USB #48007157210 PASS; Process inventory #48007157081 and AI docs #48007157106 PASS.

## Active task

Harden `zerotier_import_planet_file()` against a torn private snapshot:
- Before this slice, the importer captured the upload's MD5 digest and compared the source again after `cp`, but did not verify the bytes written to the private `planet.new`.
- A same-inode writer could transiently change bytes while `cp` runs, then restore the source before its post-copy digest. The source would appear unchanged while the private stage contains a mixed snapshot.
- The fix hashes the stage and requires it to equal the initial source digest before Base64 encoding or publication.
- A caller regression simulates a torn same-length stage while restoring the source inode/content, and checks that the importer fails without changing the upload, last-good planet file or NVRAM and cleans its private directory.

## Verification boundary

- Parent SHA `328d0c3165cc74977b7aedae4fc2c8f2bc2eb6d7`: USB modeswitch regression #48007157210 PASS; AI handoff #48007157106 PASS; Process inventory #48007157081 PASS.
- Parent XY-C1 #48007157160 was still at ccache setup; Build XY-C1, TRX verification and artifact upload were pending. Parent NVRAM transaction audit #48007157027 remained in progress.
- The ZeroTier lifecycle workflow was not triggered by the parent because its paths were unchanged. This commit changes its production script, test and checker, so exact-head ZeroTier host/contract validation and XY-C1 Build/TRX/artifact validation are required.
- No full local repository shell test or firmware build is claimed. Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live main and inspect exact-head `event=push` Actions. Require the ZeroTier lifecycle regression and static checker to pass; inspect the first failure log and fix any real defect.
2. Require XY-C1 Build, TRX verification and artifact upload on the same production-input SHA before claiming firmware L3. The workflow path filter includes `trunk/user/zerotier/**`.
3. Poll NVRAM #48007157027 and XY-C1 #48007157160 only as exact-parent checks; do not reuse their results for a later production tree.
4. Continue a distinct caller-backed unfinished task. Do not repeat the completed USB NUL-boundary, startup recovery, or 6rd checks. L4 remains unverified.

## Verification boundary

- L1: ZeroTier planet import now rejects a private stage whose digest differs from the captured upload digest; regression and exact Actions pending.
- L2: USB parser exact-head host regression, Process inventory and AI docs passed on parent `328d0c3165cc74977b7aedae4fc2c8f2bc2eb6d7`; new ZeroTier L2 pending.
- L3: parent XY-C1 had not reached Build. Require current exact production SHA Build/TRX/artifact before claiming L3.
- L4: NOT VERIFIED; no physical router was flashed or tested.

## Mandatory handoff checkpoint

Before ending, compare live main, source baseline, exact-head Actions, verification boundary, blockers and first next action. Update this file only when a next-session-critical fact materially changes; otherwise do not create a no-op commit.

## Cross-session execution mandate

This repository is one continuous development effort across conversations. Recover once, then execute. Use one atomic main commit per logical source/test slice: create all blobs, one complete tree, one commit, then update main by non-forced compare-and-swap with the exact expected parent. A PENDING Action does not block independent work. Before context exhaustion, finish the safe current slice and leave an accurate checkpoint.
