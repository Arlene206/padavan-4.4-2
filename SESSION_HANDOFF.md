## Current repository state

- Main-only continuous development. Current parent is `c4a09193f28f619f6a8de1af1423ff47c3da9af8`; fetch live main and exact-head Actions before every write.
- Frozen backup branch backup/pre-plugin-overhaul-2026-11-14 remains 72f4f157a084f8184b9597ca5bf334b8080e5807, read-only.
- Storage media-link publication is descriptor-pinned and durable: no-follow /mnt directory descriptor, staged-link inode validation, renameat publication, identity-checked unlinkat cleanup and parent-directory fsync. Storage-hotplug #47650328960 PASS on 0b962481; process umbrella #47650026209 PASS on 8c9736b2.
- Ralink IAPP startup closes opened sockets and raw-driver pipe if wireless MAC discovery fails. Exact 46500bf: IAPP lifecycle #47651174791 PASS, signal safety #47651174833 PASS, process inventory #47651174767 PASS, AI handoff #47651174775 PASS and NVRAM audit #47651174843 PASS.
- Production commit 7b3086a adds bounded per-interface EINTR retries for the read-only SIOCGIFHWADDR DUID probe, preserves first hard errors and adds GNU89/ASan/UBSan regression tests. DHCPv6 publication #47651719420 PASS on docs-only child ea849288; the host tests and inline source-contract pass.
- Exact production-source XY-C1 #47651543775 FAILED before Build at step 11 because the staged-header checker expected the old single-shot errno call. Commit `5a54053b18d2931bc461e28e73efc5a302b12004` updates that checker to validate the bounded EINTR retry sequence, new policy constant and regression test names. Its XY-C1 run #47651914841 is IN_PROGRESS; the source-contract and firmware-input detector steps have not yet run. AI handoff check #47651914828 PASS, confirming the end-of-session checkpoint wording is restored.
- A fresh XY-C1 run is expected from this checker-script path change. It must pass the DUID staged-header contract before Build XY-C1, TRX verification and artifact upload can begin. Physical-router L4 remains NOT VERIFIED.

## Active task

1. Verify the AliDDNS atomic retry-lock publication regression on the new exact-head run. The c4a0919 attempt failed because the test fixture wrote a literal backslash-n into its victim sentinel; the production stage name also lost one dollar during GitHub text replacement. This repair fixes both and extends the source contract to require the PID component.
2. Finish XY-C1 #47652722159 for the c4a0919 production tree; Build XY-C1 was in progress, TRX verification and artifact upload pending. Also keep the earlier source run #47652060835 visible, but do not use it as the c4a source gate.
3. Continue independent source-backed reliability work while workflows run. Keep the frozen backup read-only.

## Verification boundary

- Exact c4a09193f28f619f6a8de1af1423ff47c3da9af8 AliDDNS workflow #47652722188: shell syntax, API transport, IPv4 lookup, IPv6 discovery, DNS lifecycle and custom-script lifecycle steps PASS; retry-lock lifecycle regression FAILED at the new raced-symlink fixture. The failure was a test-fixture false negative: its escaped printf format emitted a literal backslash-n, so comparing the sentinel failed even if the link target had not been touched. The current repair writes a real newline and fixes the PID-bearing stage name (the previous blob replacement collapsed $$ to $). The lock publisher is not yet declared verified.
- Exact c4a09193f28f619f6a8de1af1423ff47c3da9af8 XY-C1 #47652722159 is IN_PROGRESS at cache setup; Build/TRX/artifact pending. HTTPD #47652722138 PASS, process lifecycle inventory #47652722257 PASS, MiniUPnP NFQUEUE #47652722160 PASS, select #47652722275 PASS, UDP #47652722171 PASS, AI handoff #47652722150 PASS, 802.1x #47652722211 PASS. Process umbrella #47652722197 was still running.
- Previous source fc735a1632613805b12be5116b165ff39756b1ef XY-C1 #47652060835 remained IN_PROGRESS at Build; it is not the exact c4a source gate.
- Exact `fc735a1632613805b12be5116b165ff39756b1ef`: XY-C1 detector test and production-input detection PASS; Build XY-C1 is IN_PROGRESS in run #47652060835, with TRX verification and artifact upload pending. AI handoff #47652060823, HTTPD #47652060912, MiniUPnP select #47652060920, UDP #47652060846, NFQUEUE #47652060848 and 802.1x #47652060891 PASS.
- AliDDNS retry-cooldown lock writer previously checked a sticky world-writable parent and absent destination, then used `printf > live_path`; another user could create a symlink in that interval and make privileged redirection truncate its target. This commit replaces the live-path open with a 0700 same-filesystem stage and `mv -fT --` atomic entry replacement, preserving the existing sticky-directory support. The regression injects a symlink immediately before rename and checks the victim is unchanged.
- Exact production SHA 7b3086a DHCPv6 regression #47651543782 initially failed at a wrapped-line matcher; after whitespace-normalization in ea849288, DHCPv6 publication regression #47651719420 PASS, including all GNU89/ASan/UBSan DUID hardware-identity tests and the production source contract.
- Exact production SHA `7b3086a297748173c1d70e5790e1b394f95c8d04` XY-C1 #47651543775 FAILED at the DUID staged-header checker before the firmware detector/build. The checker repair in `5a54053b18d2931bc461e28e73efc5a302b12004` now verifies retry counter reset, errno clear, ioctl, bounded EINTR helper, final probe-error recording, both regression tests and the four-retry policy constant.
- Exact head `5a54053b18d2931bc461e28e73efc5a302b12004`: DUID staged-header contract #47651914841 PASS; the detector correctly reported host-only at that point, so Build/TRX/artifact were skipped. AI handoff #47651914828 PASS. The follow-up detector-policy commit `fc735a1632613805b12be5116b165ff39756b1ef` passes its detector test and exact production-input detection; XY-C1 #47652060835 is now IN_PROGRESS at `Build XY-C1`. TRX verification and artifact upload remain pending. No L3 is yet claimed.
- This commit adds `scripts/check_dhcp6c_duid_header_staging.py` to `FIRMWARE_VALIDATION_CHECKERS`; changing the checker must run the actual MIPS build because it controls shared-header staging and compilation contract. Its detector regression now requires that path to be build-triggering.
- Exact SHA ea849288 other completed workflows: HTTPD #47651719411 PASS, MiniUPnP select #47651719393 PASS, UDP #47651719487 PASS, NFQUEUE #47651719434 PASS, 802.1x #47651719437 PASS and workflow size guard #47651719528 PASS.
- Storage L3 remains validated on exact source f55e739 by XY-C1 #47649516572 (Build, TRX and artifact PASS); the newer Ralink and DUID source changes each require their own current same-source gate.
- Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and exact-head Actions. First inspect the repaired AliDDNS signed API transport run for lifecycle lock race PASS and the full source contract. Then poll XY-C1 #47652722159 for c4a09193f28f619f6a8de1af1423ff47c3da9af8; require Build, TRX verification and artifact upload all PASS before marking this production tree L3. Frozen backup remains read-only; physical-router L4 NOT VERIFIED.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform an end-of-session accuracy checkpoint against live main, branches and exact-SHA Actions before ending.
Every session MUST inspect the live repository state and exact-head Actions; record relevant PENDING to PASS/FAIL changes.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

Each logical task must produce one atomic main commit: create all blobs, one complete Git tree, one commit parented to the immediately observed main SHA, then update main with a non-forced expected-SHA compare-and-swap. Never split one logical change into per-file commits, never force-push and never modify the frozen backup.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result and CI boundary. Do not stop at analysis or ask the user to choose the next task.