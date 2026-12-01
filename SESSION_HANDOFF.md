# Current handoff — 2026-11-30

## Branch and CI state
- Main baseline before this documentation commit: `d3d7e3a5547e1f962cb7203f493d91211c1e1ee3`.
- Backup ref `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807` (left untouched).
- Current-main exact-SHA Actions: MiniUPnP UDP datagram receive framing regression=completed/success (#46544765749); AI handoff documentation contract=completed/success (#46544765842); MiniUPnP NFQUEUE SSDP packet framing regression=completed/success (#46544765898); MiniUPnP select descriptor bounds regression=completed/success (#46544765772); 802.1x event-loop signal and descriptor safety=completed/success (#46544765766).
- PPP options-file cleanup: `2eea63178aaca2070bf92a405d94e9fe8c5e26aa` — FAIL; NVRAM transaction boundary audit: in_progress (#46544518017); WAN interface teardown stability regression: completed/success (#46544517866); XY-C1 Firmware Validation: in_progress (#46544518014); detect_link signal lifecycle stability regression: completed/success (#46544517971); VPN server lifecycle stability regression: completed/success (#46544517924); Firewall Startup Stability Regression: completed/success (#46544517935); USB modem WDM/NDIS physical identity stability: completed/success (#46544517945); PPP options file stability: completed/success (#46544517939); AI handoff documentation contract: completed/success (#46544517903); WAN route operation status regression: completed/success (#46544518192); WAN DHCP callback state stability regression: completed/success (#46544518073); Process lifecycle inventory - 2eea63178aaca2070bf92a405d94e9fe8c5e26aa: completed/success (#46544517860); OpenVPN client credential staging regression: completed/success (#46544517944); DNSMasq lifecycle stability regression: completed/success (#46544518258); HTTPD Authentication and Security Regression: completed/success (#46544518021); Process inventory and lifecycle fail-closed regression: completed/failure (#46544518008).

## Completed reliability changes
- Firewall and Adbyby temporary rule/snapshot cleanup ownership, transaction reset fail-closed behavior and fixed-size pathname bounds (`19c4ea1958`, `63c57b5220`, `0da2a33c24`, plus follow-up checker/contract commits).
- FTP configuration staging cleanup path retention and retry (`3416b302b6` and follow-ups; final retention commit `075fb2189d`).
- DNSMasq static-host rollback transient retry (`dbc006b351`).
- MiniUPnP configuration stage ownership transfer and retry (`54bb812522`).
- Inadyn hard-link snapshot cleanup retention/retry (`c0f2c05a32`).
- mdev PID 1 staged configuration cleanup retries (`bc471737bf`).
- OpenVPN credential staging cleanup ownership transfer (path plus pinned parent dirfd), caller retry, EACCES injection and contract fixes (`ea87ab2663`, `7b82f66b33`, `8b301d0f38`); later concurrent scope correction `3b6ec55e96`.
- PPP options helper/caller retry and regression candidate: `2eea63178aaca2070bf92a405d94e9fe8c5e26aa` (FAIL).

## Recent exact-SHA workflow observations
```
FTP stage cleanup (075fb2189dfc): no branch run visible
DNSMasq rollback retry (dbc006b35114): no branch run visible
MiniUPnP stage cleanup (54bb812522ca): no branch run visible
Inadyn backup cleanup (c0f2c05a3211): Manual DDNS hostname result failure regression=completed/success (#46541330444); Samba share configuration stability regression=completed/success (#46541330421)
mdev stage cleanup (bc471737bf1e): HTTPD Authentication and Security Regression=completed/success (#46541781998); AI handoff documentation contract=completed/success (#46541782018); PID 1 notification queue stability regression=completed/success (#46541782027); RC timezone environment NVRAM failure regression=completed/success (#46541781967); PID 1 mdev hotplug configuration security regression=completed/success (#46541782247); DNS Forwarder launch path stability regression=completed/success (#46541782032); Process lifecycle inventory - bc471737bf1e2ef1c5b0a5795146d598e0c5389a=completed/success (#46541782082); DNSMasq lifecycle stability regression=completed/success (#46541782043); Process inventory and lifecycle fail-closed regression=completed/success (#46541781926); USB storage hotplug stability regression=completed/success (#46541782090); NVRAM transaction boundary audit=completed/success (#46541781944); XY-C1 Firmware Validation=completed/success (#46541782035)
OpenVPN credential cleanup (8b301d0f3840): OpenVPN client credential staging regression=completed/success (#46543191833)
Concurrent OpenVPN scope follow-up (3b6ec55e9641): NVRAM transaction boundary audit=completed/cancelled (#46543920851); XY-C1 Firmware Validation=in_progress (#46543920911); OpenVPN client credential staging regression=completed/success (#46543921052); MiniUPnP NFQUEUE SSDP packet framing regression=completed/success (#46543920802); MiniUPnP UDP datagram receive framing regression=completed/success (#46543920814); VPN server lifecycle stability regression=completed/success (#46543920768); IPv6 service-type checked-read regression=completed/success (#46543920842); MiniUPnP select descriptor bounds regression=completed/success (#46543920948); 802.1x event-loop signal and descriptor safety=completed/success (#46543920879); AI handoff documentation contract=completed/success (#46543920913); Process lifecycle inventory - 3b6ec55e96417e9acf4cabc2768016bb534f19ed=completed/success (#46543920797); HTTPD Authentication and Security Regression=completed/success (#46543921003)
```
No local firmware compile or local C tests are claimed. Only the GitHub Actions states above are recorded.

## First task for the next GPT
1. Fetch the live main SHA and its exact-SHA Actions. Do not reuse the pre-documentation baseline blindly.
2. Resolve any failure/pending state for PPP commit `2eea63178aaca2070bf92a405d94e9fe8c5e26aa`; its workflow state at this handoff is FAIL.
3. After that CI is green, continue with the next clearly evidenced stability/security defect elsewhere in Padavan userland.
4. Keep each source/test change in a complete atomic Git tree and commit, update main with expected_sha and force=false, then inspect Actions for that exact SHA.
5. Update SESSION_HANDOFF.md and dev_log.md together before the next handoff.

## Constraints
Startup recovery has already been performed in this ongoing project. Do not repeat the broad audit. Do not force-push. PENDING means continue independent work. Never claim local tests, firmware builds or CI results unless actually observed.

---


## Current repository state
- main baseline before this handoff commit: `2eea63178aaca2070bf92a405d94e9fe8c5e26aa`
- backup branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807` (not modified in this session)
- This is a continuation of the existing Padavan maintenance effort. Startup recovery and handoff reading were completed once at the start of the work; do not repeat broad completed audits.

## Work completed in this session
- Firewall / Adbyby: made failed temporary rule-file cleanup retain transaction ownership, blocked transaction reset when cleanup ownership cannot be tracked, and rejected temporary paths that exceed fixed transaction storage. Follow-up commits aligned the firewall, HTTPD and static checker contracts.
- FTP: preserved failed PPP/FTP configuration staging paths after unlink errors, added retryable cleanup and regression coverage.
- DNSMasq: switched static-host rollback to the transient-failure retry helper and added a directory-sync fault-injection regression.
- MiniUPnP: transferred failed temporary configuration cleanup ownership to the caller and added cleanup retry plus EACCES fault injection.
- Inadyn: retained hard-link backup ownership when failed snapshot creation cannot unlink its rollback link; both callers retry and report unresolved cleanup.
- mdev: added retryable staged-file removal for PID 1 configuration and fault-injection coverage for fchmod/unlink failures.
- OpenVPN: transferred failed credential staging path plus pinned parent directory descriptor to an explicit cleanup owner; caller retry and EACCES regression coverage were added. The follow-up checker and VPN NVRAM static assertions were aligned to the updated API.
- PPP options cleanup candidate: committed as `2eea63178aaca2070bf92a405d94e9fe8c5e26aa`; exact-SHA Actions: NVRAM transaction boundary audit: in_progress (#46544518017); WAN interface teardown stability regression: completed/success (#46544517866); XY-C1 Firmware Validation: in_progress (#46544518014); detect_link signal lifecycle stability regression: completed/success (#46544517971); VPN server lifecycle stability regression: completed/success (#46544517924); Firewall Startup Stability Regression: completed/success (#46544517935); USB modem WDM/NDIS physical identity stability: completed/success (#46544517945); PPP options file stability: completed/success (#46544517939); AI handoff documentation contract: completed/success (#46544517903); WAN route operation status regression: completed/success (#46544518192); WAN DHCP callback state stability regression: completed/success (#46544518073); Process lifecycle inventory - 2eea63178aaca2070bf92a405d94e9fe8c5e26aa: completed/success (#46544517860); OpenVPN client credential staging regression: completed/success (#46544517944); DNSMasq lifecycle stability regression: completed/success (#46544518258); HTTPD Authentication and Security Regression: completed/success (#46544518021); Process inventory and lifecycle fail-closed regression: completed/failure (#46544518008).

## Exact-SHA CI snapshot
The entries below are the workflow runs visible on main at the time of capture; only listed statuses are asserted:
```
19c4ea1958: No exact-SHA Actions run visible at handoff capture.
63c57b5220: No exact-SHA Actions run visible at handoff capture.
0da2a33c24: No exact-SHA Actions run visible at handoff capture.
075fb2189d: No exact-SHA Actions run visible at handoff capture.
dbc006b351: No exact-SHA Actions run visible at handoff capture.
54bb812522: No exact-SHA Actions run visible at handoff capture.
c0f2c05a32: Manual DDNS hostname result failure regression: completed/success (#46541330444); Samba share configuration stability regression: completed/success (#46541330421); Inadyn fail-closed lifecycle regression: completed/success (#46541330805); WAN DHCP callback state stability regression: completed/success (#46541330713); miniupnpd atomic configuration publication regression: completed/success (#46541330522); Process lifecycle inventory - c0f2c05a32118e3054af5d77ec840365cd99f4c0: completed/success (#46541330496); DNSMasq lifecycle stability regression: completed/success (#46541330539)
bc471737bf: HTTPD Authentication and Security Regression: completed/success (#46541781998); AI handoff documentation contract: completed/success (#46541782018); PID 1 notification queue stability regression: completed/success (#46541782027); RC timezone environment NVRAM failure regression: completed/success (#46541781967); PID 1 mdev hotplug configuration security regression: completed/success (#46541782247); DNS Forwarder launch path stability regression: completed/success (#46541782032); Process lifecycle inventory - bc471737bf1e2ef1c5b0a5795146d598e0c5389a: completed/success (#46541782082); DNSMasq lifecycle stability regression: completed/success (#46541782043); Process inventory and lifecycle fail-closed regression: completed/success (#46541781926); USB storage hotplug stability regression: completed/success (#46541782090); NVRAM transaction boundary audit: completed/success (#46541781944); XY-C1 Firmware Validation: completed/success (#46541782035)
ea87ab2663: HTTPD Authentication and Security Regression: completed/success (#46542755377); NVRAM transaction boundary audit: completed/cancelled (#46542755403); IPv6 service-type checked-read regression: completed/failure (#46542755374); OpenVPN client credential staging regression: completed/failure (#46542755420); VPN server lifecycle stability regression: completed/failure (#46542755298); Process lifecycle inventory - ea87ab2663d5b36083b2c6af89356437b91bc381: completed/success (#46542755612); XY-C1 Firmware Validation: completed/failure (#46542755436)
7b82f66b33: OpenVPN client credential staging regression: completed/failure (#46543007327); Process lifecycle inventory - 7b82f66b33972583a6e33c4551bc21c49650bd7e: completed/success (#46543007302); VPN server lifecycle stability regression: completed/success (#46543007563); NVRAM transaction boundary audit: completed/success (#46543007606)
8b301d0f38: OpenVPN client credential staging regression: completed/success (#46543191833)
3b6ec55e96: XY-C1 Firmware Validation: in_progress (#46543920911); OpenVPN client credential staging regression: completed/success (#46543921052); MiniUPnP NFQUEUE SSDP packet framing regression: completed/success (#46543920802); MiniUPnP UDP datagram receive framing regression: completed/success (#46543920814); VPN server lifecycle stability regression: completed/success (#46543920768); IPv6 service-type checked-read regression: completed/success (#46543920842); MiniUPnP select descriptor bounds regression: completed/success (#46543920948); 802.1x event-loop signal and descriptor safety: completed/success (#46543920879); AI handoff documentation contract: completed/success (#46543920913); Process lifecycle inventory - 3b6ec55e96417e9acf4cabc2768016bb534f19ed: completed/success (#46543920797); HTTPD Authentication and Security Regression: completed/success (#46543921003); NVRAM transaction boundary audit: completed/cancelled (#46543920851)
```
Current main exact-SHA Actions: NVRAM transaction boundary audit: in_progress (#46544518017); WAN interface teardown stability regression: completed/success (#46544517866); XY-C1 Firmware Validation: in_progress (#46544518014); detect_link signal lifecycle stability regression: completed/success (#46544517971); VPN server lifecycle stability regression: completed/success (#46544517924); Firewall Startup Stability Regression: completed/success (#46544517935); USB modem WDM/NDIS physical identity stability: completed/success (#46544517945); PPP options file stability: completed/success (#46544517939); AI handoff documentation contract: completed/success (#46544517903); WAN route operation status regression: completed/success (#46544518192); WAN DHCP callback state stability regression: completed/success (#46544518073); Process lifecycle inventory - 2eea63178aaca2070bf92a405d94e9fe8c5e26aa: completed/success (#46544517860); OpenVPN client credential staging regression: completed/success (#46544517944); DNSMasq lifecycle stability regression: completed/success (#46544518258); HTTPD Authentication and Security Regression: completed/success (#46544518021); Process inventory and lifecycle fail-closed regression: completed/failure (#46544518008)
PPP candidate exact-SHA Actions: NVRAM transaction boundary audit: in_progress (#46544518017); WAN interface teardown stability regression: completed/success (#46544517866); XY-C1 Firmware Validation: in_progress (#46544518014); detect_link signal lifecycle stability regression: completed/success (#46544517971); VPN server lifecycle stability regression: completed/success (#46544517924); Firewall Startup Stability Regression: completed/success (#46544517935); USB modem WDM/NDIS physical identity stability: completed/success (#46544517945); PPP options file stability: completed/success (#46544517939); AI handoff documentation contract: completed/success (#46544517903); WAN route operation status regression: completed/success (#46544518192); WAN DHCP callback state stability regression: completed/success (#46544518073); Process lifecycle inventory - 2eea63178aaca2070bf92a405d94e9fe8c5e26aa: completed/success (#46544517860); OpenVPN client credential staging regression: completed/success (#46544517944); DNSMasq lifecycle stability regression: completed/success (#46544518258); HTTPD Authentication and Security Regression: completed/success (#46544518021); Process inventory and lifecycle fail-closed regression: completed/failure (#46544518008)
No local firmware compile or local C test execution is claimed. CI results above are from GitHub Actions only.

## First task for the next GPT
1. Fetch the current main ref and the exact-SHA Actions state. Do not assume this handoff's pre-documentation SHA is still HEAD.
2. Resolve any pending or failed workflow for the PPP options cleanup commit if it exists. Confirm that the production VPN client/server and USB modem callers preserve the failed path and log unresolved cleanup before their stack-owned path leaves scope.
3. After CI is green, continue with one clearly evidenced stability/security bug elsewhere in Padavan userland; make an atomic source+regression commit and verify the corresponding SHA.
4. Before handing off again, update this file and dev_log.md in one complete Git tree/commit, using expected_sha and no force push.

## Operating constraints
Keep the source/test/atomic-commit/exact-SHA-Actions loop. PENDING is not a reason to wait: work on an independent issue. Do not repeat the startup audit, do not force-push, and do not claim tests or CI that were not observed.

---


## Current repository state

- Repository: `Arlene206/padavan-4.4-2`. Main at checkpoint preparation: `c727298df00473a348a7c07558f4eb52ef663249`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; keep it read-only.
- Startup protocol and handoff recovery were completed once. Do not repeat bootstrap or audits already marked PASS.
- Multi-file work is published as one complete Git tree/commit parented to refreshed main, then a non-force update with `expected_sha`.

## Active task

1. **BusyBox TAR size and PAX parser hardening.** Negative/unrepresentable TAR member sizes are bounded against `OFF_T_MAX`; PAX record lengths are checked before pointer arithmetic. Storage runs #46529490827 and #46530587423 PASS. Exact descendant XY-C1 runs #46529788102 (TAR) and #46530587338 (PAX) passed Build/TRX/artifact.
2. **BusyBox archive symlink validation.** Commit `7eb408bcc434adc0edd215473e0510b879002ef9` rejects NULL/empty symbolic-link targets before filesystem operations or invalid `%s` diagnostics. Storage #46532494245 PASS; AI handoff #46532494251 PASS; same-SHA XY-C1 #46532494287 Build/TRX/artifact PASS (artifact `15432697604`, 12,878,002 bytes). Process inventory/fail-closed and HTTPD auth checks passed. NVRAM audit #46532494318 was CANCELLED, not PASS.
3. **NAND MTD bad-block mapping.** Commit `2292f137b361b126a74818ac5d16ff173ab57090` with source checker follow-up `cc2073a68a71d06fc8dbb7d038a8e6a99e4602c3` passed MTD policy #46531024831 and XY-C1 #46530757464 Build/TRX/artifact (artifact `15431282825`, 12,877,987 bytes). Physical flash L4 is not verified.
4. **RAETH P1 DMA/RX.** Exact source/policy run #46397762008 PASS on `4cc61a9`; same-SHA XY-C1 #46397761981 Build/TRX/artifact PASS (artifact `15368303062`, 12,872,723 bytes). GE2 target fail-closed, RX length/budget guards, pseudo-netdev RTNL teardown and RX_2B_OFFSET alignment are host-verified/build-verified; MIPS/physical GE2 L4 remains open.
5. **infosvr P1.** Production source `90c515943df91b7acea6e444354be63c5b04f7bd` has same-SHA XY-C1 #46477370694 Build/TRX/artifact PASS (artifact `15406412430`, 12,876,018 bytes). The packet test's file-scope insertion error was corrected in `65bf4a7`; a stale PASS-message assertion was then corrected in `0014f12`. Exact infosvr workflow #46478006970 PASS. Live broadcast/uClibc/physical L4 remains open.
6. **Latest main change.** `c727298df00473a348a7c07558f4eb52ef663249` is a networkmap source-checker-only commit; it does not modify the above production slices.

## Verification boundary

- BusyBox TAR size: Storage #46529490827 PASS; descendant XY-C1 #46529788102 Build/TRX/artifact PASS. PAX span: Storage #46530587423 PASS; exact XY-C1 #46530587338 Build/TRX/artifact PASS.
- BusyBox empty symlink: Storage #46532494245 PASS; AI handoff #46532494251 PASS; exact XY-C1 #46532494287 Build/TRX/artifact PASS; artifact `15432697604`. NVRAM #46532494318 CANCELLED; do not infer a pass.
- RAETH: exact RX source/policy #46397762008 PASS; XY-C1 #46397761981 Build/TRX/artifact PASS; artifact `15368303062`.
- infosvr: production XY-C1 #46477370694 Build/TRX/artifact PASS; artifact `15406412430`. Corrected exact packet/source contract #46478006970 PASS on checker/test follow-up `0014f12`. Earlier #46477370721 and #46477576334 failed on test placement and a stale checker assertion respectively; both were superseded by corrected exact passes.
- MTD bad-block mapping: #46531024831 PASS; XY-C1 #46530757464 Build/TRX/artifact PASS; artifact `15431282825`.
- No physical-router, flash-operation hardware, MIPS/uClibc runtime or other L4 result is claimed.

## Exact first action for the next GPT

1. Continue the P1 Firewall/NAT transaction path: inspect current source, tests and its exact-SHA actions for a concrete rollback/status-propagation gap. Make a source change only when a reproducible defect is identified; add a focused regression and run exact-SHA tests.
2. Keep the backup branch frozen. Refresh main and every touched path before writing; create all blobs and one complete Git tree/commit, then update with `force:false` and `expected_sha`.
3. Pending Actions do not block unrelated work. Do not repeat the bootstrap or audits already recorded as PASS.

## Mandatory handoff checkpoint

Preserve the historical ledger and full `dev_log.md`. Handoff/log updates are conditional on material progress; do not create documentation-only no-op commits.

# Cross-session execution mandate

Continue the same implementation stream: implement a focused source fix, add regression coverage, verify complete diffs, and create one atomic main commit per logical slice directly on `main`. For multi-file changes, create all blobs, one complete tree based on the current main tree, one commit parented to the exact main SHA, then advance main with `force:false` and `expected_sha`. Never force-push, create development branches, or use PRs.

For each resulting SHA, inspect corresponding Actions. PASS continues, FAIL is diagnosed and fixed, PENDING does not block independent work. Before context exhaustion, finish a safe slice and leave an accurate checkpoint. Do not repeat completed audits.

## Verified source milestones

- `20a8025eedd6e5ca2b290ecbefb65b4d1cdf2119`: RAETH pseudo-netdev unregister was moved out of `ndo_uninit` to avoid recursive RTNL locking. Dedicated RAETH workflow #46366406596 and AI docs #46366406665 PASS on `77ed2987`; exact-main switch CLI #46366854796 PASS on `2f17f8c`. XY-C1 #46365914516 completed `Build XY-C1`, `Verify TRX output` and artifact upload successfully on this exact production SHA. L3 is verified; physical-router L4 remains unverified.
- `9b5412af9300837cb90592c74150cc88bc27e0ba`: DHCPv6 DUID generation now fails closed when no usable hardware identity is discovered. `gethwid()` preserves SIOCGIFCONF errors and returns ENODEV for an empty Ethernet/IEEE802 inventory; `get_duid()` refuses to publish a zero-length DUID. The GNU89/ASan/UBSan DUID policy regression and complete DHCPv6 IA publication workflow #46353404347 PASS; DHCPv6 callback retry #46353404062 and AI handoff #46353404400 PASS. XY-C1 #46353404129 is IN_PROGRESS; no Build/TRX/artifact or target-runtime claim yet.
- `4505bfc4fd97e7b7179d8d5bede228018e99f851`: corrected the IGMPproxy source checker so the zero-upstream VIF assertions are defined before use, and restored the exact handoff phrase expected by the documentation contract. IGMPproxy workflow #46353316448 and AI handoff #46353316402 PASS. Target multicast/hardware L4 remains unverified.

- `acef1caec22e5a865b30e529e08a9107f9af6005`: repaired IGMPproxy patch/apply source alignment and VIF call-site source contract; exact IGMPproxy workflow #46352425112 PASS. This commit adds explicit fail-closed zero-upstream behavior.

- `8b5ce630c578b19879b61548a64e652a08cad649`: FRP archive fetch now retains TLS CA verification, validates a private staged tar archive and publishes atomically; exact fake-Wget regression is committed (new exact-host Actions should be checked if applicable).
- `bb7a04e26bd98360f61349c55f24e873c0f03b60`: Dropbear host-key transaction staging no longer relies on BusyBox mktemp, which is disabled in this firmware. Private staging allocation uses bounded exclusive mkdir attempts. Exact Process lifecycle regression #46350972560 and Process lifecycle inventory #46350972512 PASS; same-SHA XY-C1 #46350972529 was still building at the last check.
- `63736e7c264e18996d374a7b31c000fec9db2f6c`: Networkmap NBNS discovery now rejects responses unless transaction ID matches outbound query 0x8796 and opcode is a response, in addition to peer address/port and complete-name bounds. Process inventory #46350776803 PASS; initial exact Networkmap run #46350776854 hit a stale source-check assertion, then checker was corrected in 079fefaa and its exact rerun PASS.
- `fb6ea6100b1ec110d33c55f396d39fa0720dcbf9`: Dropbear host-key rotation now stages and validates the complete replacement set before publication and records state to roll back or recover an interrupted rename transaction. Exact Process lifecycle regression #46350577837 and inventory #46350577799 PASS; same-SHA XY-C1 #46350577844 was still building at the last observation.

- `4a195731f7d3417122ab5d8482df85406d9fdb24`: MTD save-failure/retry and Python source/CLI status contracts PASS (#46344413835); AI docs #46344413891, MiniUPnP UDP #46344413922, NFQUEUE #46344413845, 802.1x #46344413858 and MiniUPnP select #46344413837 PASS. TTYD XY-C1 #46343099111 finished with Build, TRX and artifact upload PASS. MTD XY-C1 #46344246991 on product-source ancestor `e5e3c06f` remains IN_PROGRESS at Build.
- `b8a84562180d73d5859e275e08ea54700eb5a7b6`: added the isolated MTD save retry test to a dedicated host workflow and initial helper status contract. First exact run #46344059589 exposed that local-only status did not update the script-level `result` consumed by `exit $result`; its MTD failure injection correctly rejected the false-success exit. The helper is corrected to retain global first-error state and return the same status, with a per-process hash staging suffix enforced by the checker; exact rerun pending.
- `8c24cdf7309af5199f5a4984ab648b60b2ff6927`: atomic Redsocks country-zone download publication with partial-transfer cleanup/retry and exact runtime/source-contract verification. Redsocks #46343680221, AI docs #46343680242, MiniUPnP UDP #46343680215, select #46343680230, NFQUEUE #46343680231 and 802.1x #46343680323 PASS. The preceding `e8298628` CI failure was a malformed generated shell test line 514; corrected test fixture and checker passed on this exact SHA.
- `da116f0f86743a45d120bcb10061b1a7b7b4b590`: ttyd rejects zero/zero-padded-zero service ports; exact Process checked-NVRAM regression #46343098960 and AI docs #46343098943 PASS; XY-C1 #46343099111 remains in progress at Build with TRX/artifact pending.
- `da116f0f86743a45d120bcb10061b1a7b7b4b590`: `ttyd_normalize_port()` now rejects zero and zero-padded zero after decimal normalization. Exact Process lifecycle/ttyd regression #46343098960 PASS; AI docs #46343098943 PASS; Process inventory #46343099026 PASS; MiniUPnP UDP #46343099041, select #46343099017, NFQUEUE #46343099014 and 802.1x #46343098933 PASS. Exact XY-C1 #46343099111 still IN_PROGRESS at Build when last polled; TRX/artifact pending.
- `3807d16db9ea767a8dda76a14927b74ebe957fd5`: infosvr transaction-ID source contract correction; exact infosvr #46342800168 and AI docs #46342800173 PASS.
- `3807d16db9ea767a8dda76a14927b74ebe957fd5`: corrected the infosvr checker to expect the updated transaction-ID regression PASS message after #46342670100 exposed that single stale assertion. Exact infosvr #46342800168, AI docs #46342800173, MiniUPnP UDP #46342800220, select #46342800159, NFQUEUE #46342800178 and 802.1x #46342800188 PASS. XY-C1 #46342800162 skipped Build/TRX/artifact because no additional product-source input changed in this checker/docs correction; production infosvr SHA `1a9294e6` XY-C1 #46342670269 remains IN_PROGRESS at Build when last polled.
- `1a9294e6cab31b57e54ff34d1045bf78096ebdee`: infosvr GETINFO / GETINFO_MANU response headers now echo the request transaction `Info` field; exact GNU89/Werror ASan/UBSan policy binaries PASS, source contract initially failed only on obsolete test output text and was corrected in `3807d16d`.
- `0bf77ae4503decb7f00a37b53164cf039153f8f4`: Networkmap DHCP lease-file missing-path cleanup uses a bare return matching the helper's void signature; exact Networkmap signal stability #46342459519 PASS.
- `0bf77ae4503decb7f00a37b53164cf039153f8f4`: Networkmap `lookup_dhcp_list()` now uses a bare return when the DHCP lease file is unavailable and removes unused locals/counter. Exact networkmap signal-stability workflow #46342459519 is IN_PROGRESS; its source contract has not yet completed.
- `06d866fb4e6e2b1933cabfde961d552e4130d73d`: p910nd lock metadata requires a regular, single-link inode owned by the effective daemon UID and not group/other writable; new lock files use mode 0600. Exact p910nd SIGPIPE/lock regression #46341985986 PASS.
- `14a27188866996859a58273240ac6102f1c76e6f`: LPRng zero ACK is sent as one binary byte using the MSG_NOSIGNAL socket-send adapter; exact LPRng regression #46341408412 PASS.
- ff64b194ad733fcdc33f3cf24fca068614fcac48: MiniUPnP NAT-PMP/PCP/SSDP truncated UDP datagrams rejected before parser dispatch; exact SHA UDP #46319682115 PASS.
- 781fd47760a0de67e261eaea59cd4fe65a4d62df: optional NFQUEUE IPv4/UDP frame validation and netlink truncation check; exact #46320510093 PASS; optional MIPS runtime NOT VERIFIED.
- cc0f0e6148e526a10b978b2819ea054b303a7b23: 802.1x async signal callback deferral and select fd bounds; checker correction e4346a622d168025917fc246579e3e48c3dffc3c validated #46321407336 SUCCESS.
- 1dac74697dea701007d0d284cfd128a1790dcd57: self-contained vsftpd privsock policy header; exact #46321572307 PASS and companion MiniUPnP/NFQUEUE/802.1x/select/Process checks PASS.
- fbf1122aebef6f410387ad0cbc3c2350df812048: lossless development-log rotation; exact AI docs #46322437605 PASS.
- cddcefce736bab8f39a7cabd62f7e775d9bc47f6: manual DDNS hostname result-publication failure propagated to PID 1 notification result.
- 126a33768b143be8558dedd3d941145f5a819227: wireless restart proceeds with AP/WDS/AP-client startup after reload-marker NVRAM publication failure, while preserving the first error in aggregate status.
- 69c19bb204c4ec8094817bcd8b5f3ac7bf7f8ae8: Process inventory checker aligned with sticky wireless restart status; exact #46324959835 PASS.
- 883d91a44222bdd00cc05a1516fd145f994a6755: NTP client and server receive paths pass input MSG_TRUNC, allowing exact 48-/68-byte checks to reject oversized truncated datagrams. Exact NTP regression #46325720777 PASS; AI docs #46325720775 PASS; Process inventory #46325720792 and lifecycle inventory #46325720819 PASS; MiniUPnP UDP #46325721053 PASS. Matching-SHA XY-C1 #46325720763 remained IN_PROGRESS at last check.
- 78d1443ccf49716fa617225f9ed412592e002503: manual LAN startup refuses to publish new resolver contents if adding the configured gateway route fails; route failure preserves the previous resolver and propagates errno. First exact XY-C1 #46325853424 and WAN callback #46325853435 failed only because net_lan.c appeared twice in XY path registration; the duplicate was removed in the following path-filter correction.
- 9ecc97824c72e0e6bcf940568ef8a3194ae20aac: LAN DHCP deconfig defers static resolver publication until DHCP route removal, static interface restoration and configured static gateway route setup all succeed; the regression covers success and each fail-closed condition. Exact-head checks were still running at checkpoint.
- dbe054d231bc5eeb094b12625759d3e16b242149: corrected the XY-C1 path detector registration for manual LAN resolver inputs. Exact WAN DHCP callback #46325986520 PASS, Process inventory #46325986532 PASS, AI handoff docs #46325986551 PASS. Matching-source XY-C1 #46325986518 was IN_PROGRESS at last check. The following 078ad763... commit has the same tree but no file changes; do not claim an exact-SHA run for that no-op commit.
- a9a04c065b38d645385bc13e67443772d5cf2666: static-ARP rollback validates the saved snapshot and attempts every previous binding while retaining successful restores. Exact DNSMasq lifecycle #46327219237, AI handoff #46327219268, Process inventory #46327219378, Process regression #46327219352 and XY-C1 #46327219359 PASS. XY-C1 Build, TRX verification and artifact upload all PASS on this exact SHA; L4 remains NOT VERIFIED.## Historical task record — superseded by the active checkpoint above

### Networkmap AF_PACKET bind errno propagation

- Parent main SHA: 132e3da6c9208cc4c5de97f0debefc0001cf29f6.
- iface_bind() queried SO_ERROR correctly but discarded a positive optval error and returned -2 without setting errno. Its caller create_socket() then captured stale errno instead of the kernel's actual socket failure.
- The new networkmap_arp_socket_error_status() validates the getsockopt output length, maps positive SO_ERROR values directly to errno, and maps malformed/negative values to EPROTO/EIO. The link-address rejection also reports EAFNOSUPPORT.
- Regression coverage is in networkmap_arp_policy.c and runs through the existing GNU89/Werror/ASan/UBSan Networkmap workflow. check_networkmap_signals.py pins both production call sites and policy semantics.
- Exact current-SHA Networkmap, AI handoff and same-source XY-C1 Build/TRX/artifact results remain pending at commit creation.

## Verification boundary

- Exact parent main SHA 132e3da6c9208cc4c5de97f0debefc0001cf29f6: LPRng #46391682563, AI handoff #46391682520, 802.1x #46391682636, MiniUPnP UDP #46391682631, select #46391682555 and NFQUEUE #46391682551 PASS.
- Networkmap predecessor source validation #46388827865 and AI handoff #46388827887 passed on dd2626a501ae12cb763d37d9e87692adebf25c4d; this source slice adds a new bind-error policy and is not verified until its own exact-head workflow passes.
- XY-C1 run #46391213410 was last observed at Cross-build in progress for product-source SHA ff59d55a167f173b709320d2fff4cf84a2b22ad6; TRX/artifact were not confirmed. It is not a current full-SHA verification result.
- Require Build, TRX verification and artifact upload all to PASS on the same production-source SHA before claiming firmware L3. No router/USB printer hardware L4 result is claimed.
- Frozen backup remains 72f4f157a084f8184b9597ca5bf334b8080e5807.

## Historical first-action record — superseded by the active checkpoint above

1. Fetch live main; inspect this commit's exact-SHA Networkmap workflow and AI handoff documentation check. Diagnose any failed step from its job log.
2. Poll the XY-C1 run on the matching production-source SHA; require Build, TRX verification and artifact upload all PASS before claiming L3.
3. Continue an independent userland stability/security source slice without waiting on PENDING checks.
4. Keep the frozen backup branch unchanged.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST perform a handoff checkpoint before ending. Inspect the live repository state, source/test/build baseline, exact-head Actions, unresolved blockers, validation boundary and exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

## Mandatory end-of-session handoff checkpoint

Every session MUST perform a handoff checkpoint before ending and leave an accurate first action for the next GPT. If the current handoff remains accurate, leave it untouched; do not create a no-op commit merely to synchronize SHA strings.
