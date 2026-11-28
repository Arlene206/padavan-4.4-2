# Session Handoff

## 2026-11-28 持续开发接力

- 更新前 `main`：`7de99acf5ed63f50553460a8af2095800ca2c96a`；备份分支 `backup/pre-plugin-overhaul-2026-11-14`：`72f4f157a084f8184b9597ca5bf334b8080e5807`（本轮未移动备份分支）。
- 本轮处理重点：QMI start-network 的失败回滚顺序。先前 workflow 仍按旧实现要求直接清理已发布 PDH，导致静态合约断言抛出 `ValueError`；已将 `.github/workflows/usb-modem-identity-stability.yml` 的合约调整为检查凭据清理失败和 ambiguous start 都先调用 `qmi_control_network_rollback_start(device_path)`，之后才清理 PDH，并纳入新的回归用例。
- 最近原子提交：`0f309ac8c7bf595db7e045caf30a96e71fff4290`（`test(modem): align QMI workflow with rollback-before-return`）。该提交以更新前 main 为父提交；后续接手时以当前远端 main 为准。
- 相关 Actions（按精确 SHA 查询）：
- 0f309ac8c7bf595db7e045caf30a96e71fff4290: #46185449819 USB modem WDM/NDIS physical identity stability=completed/success; #46185449781 AI handoff documentation contract=completed/success
- e2cab37716fe124fa144aeeba088d86c88396d48: #46184646657 Firewall Startup Stability Regression=completed/success; #46184646684 USB modem WDM/NDIS physical identity stability=completed/success; #46184646660 MiniDLNA configuration snapshot and INI safety regression=completed/success; #46184646859 vsftpd configuration publication stability regression=completed/success; #46184646763 NFS daemon start and reload lifecycle regression=completed/success; #46184646662 libdisk share-list output safety=completed/success; #46184646664 IPv6 service-type checked-read regression=completed/success; #46184646677 Storage application checked enable snapshot regression=completed/success; #46184646686 Firefly configuration credential and INI safety regression=completed/success; #46184646704 Process lifecycle inventory - e2cab37716fe124fa144aeeba088d86c88396d48=completed/success; #46184646887 Samba share configuration stability regression=completed/success; #46184646732 NVRAM transaction boundary audit=completed/success; #46184646827 USB storage hotplug stability regression=completed/success; #46184646738 HTTPD Authentication and Security Regression=completed/failure; #46184646857 Process inventory and lifecycle fail-closed regression=completed/failure; #46184646699 XY-C1 Firmware Validation=completed/success
- 8f4e5d897f2e78a3082955954447bd42b19ced49: #46182678708 Process lifecycle inventory - 8f4e5d897f2e78a3082955954447bd42b19ced49=completed/cancelled; #46182678650 XY-C1 Firmware Validation=completed/success; #46182678641 NVRAM transaction boundary audit=completed/cancelled; #46182678734 USB modem WDM/NDIS physical identity stability=completed/success
- f0abdefbe753684abcd17e2c1e799c25446e2755: #46182940056 OpenVPN client credential staging regression=completed/success
- 之前已确认的验证：QMI credential cleanup retry 对应 USB modem workflow `#46183834729` PASS；Samba private passdb cleanup 对应 workflow `#46184646887` PASS；OpenVPN bounded secret unlink 对应 workflow `#46182940056` PASS。以上为各自提交 SHA 的结果，不代表当前 HEAD 的整体 CI 已全部通过。
- 本轮没有进行真实路由器硬件运行；没有把未在 CI 中出现的结果标记为 PASS。
- 下一项：检查当前 `main` 对应的 USB modem WDM/NDIS workflow（尤其本轮 QMI rollback 合约变更后的精确 SHA 运行）；若 PASS，转到路线图中的 USB storage hotplug 独立缺陷继续源码修复和回归测试；若 FAIL，先根据失败日志修正，不回退到旧的直接 unlink/PDH 清理合约。


## Current repository state — 2026-11-28

- Repository: `Arlene206/padavan-4.4-2`
- Active branch: `main`
- Main HEAD at this handoff: `05f7252d2205daae2b778dc390dee8ffedf91053`
- Backup branch: `backup/pre-plugin-overhaul-2026-11-14` remains frozen; do not modify it.
- This continuation followed the established startup protocol once. Do not repeat the completed startup audit.
- Preserve the repository's commit discipline: each logical task is one atomic main commit, built from one complete Git tree and committed with the inspected parent; update `main` non-force with `expected_sha`. Never force-push.

## Completed implementation in this continuation

1. Fixed stale DHCP NVRAM tuple rollback: capture the exact post-compensation tuple under the original NVRAM transaction, then compare the entire tuple before a recovery restore. Updated LAN DHCP, PPP WAN IP-up, WAN DHCP and IPTV paths, regression tests, and source-contract checks. Commits:
   - `767cf5d87860707bed5ce44388f9c189ffcd4fbc`
   - `3aeda2750fcf92c519b61c5b742ea0df05c7bda3` (restored shared lease-policy helpers accidentally omitted by the first patch)
   - `efbd8b93ed6101605d012ad9605ebf78c1cc82b0` (candidate NULL-validation regression).
2. Fixed udhcpc behavior when a failed bound/renew/rebind script runs past the active lease expiry: invalidate the old lease, run deconfig, and resume discovery (or defer discovery if deconfig fails). Added wrap-safe deadline edge tests and source assertions. Commit: `8268d331f8b001b7750b3a653f2a626a5f9ef42d`.
3. Corrected source checker expectations for REQUESTING retry call sites and the ARP conflict path. Commit: `7673fcd2967ef0400b258fc599440b6fa02894ce`.
4. Updated the storage hotplug workflow's udhcpc retry-call-site count after the implementation expanded to twelve occurrences. Commit: `b8dba3024bc8a002d24d9536abc059aeed0c6890`.
5. Fixed a C compile blocker in `trunk/user/rc/src/net_wan.c`: the DHCP bound-snapshot helper had two identical definitions after an earlier block splice. Removed the duplicate and added an explicit single-definition assertion to `scripts/check_lan_dhcp_deconfig.py`. Commit: `05f7252d2205daae2b778dc390dee8ffedf91053`.

## Exact-SHA CI observations

Current main SHA: `05f7252d2205daae2b778dc390dee8ffedf91053`

- detect_internet signal lifecycle stability regression (#46179699949): SUCCESS — https://github.com/Arlene206/padavan-4.4-2/actions/runs/46179699949
- miniupnpd atomic configuration publication regression (#46179699928): SUCCESS — https://github.com/Arlene206/padavan-4.4-2/actions/runs/46179699928
- Router mode NVRAM update failure regression (#46179699913): SUCCESS — https://github.com/Arlene206/padavan-4.4-2/actions/runs/46179699913
- NVRAM transaction boundary audit (#46179699885): SUCCESS — https://github.com/Arlene206/padavan-4.4-2/actions/runs/46179699885
- VPN server lifecycle stability regression (#46179699874): SUCCESS — https://github.com/Arlene206/padavan-4.4-2/actions/runs/46179699874
- WAN route operation status regression (#46179699870): SUCCESS — https://github.com/Arlene206/padavan-4.4-2/actions/runs/46179699870
- WAN gateway ARP probe socket stability regression (#46179699848): SUCCESS — https://github.com/Arlene206/padavan-4.4-2/actions/runs/46179699848
- watchdog signal lifecycle stability regression (#46179699840): SUCCESS — https://github.com/Arlene206/padavan-4.4-2/actions/runs/46179699840
- XY-C1 Firmware Validation (#46179699827): IN_PROGRESS — https://github.com/Arlene206/padavan-4.4-2/actions/runs/46179699827
- Firewall Startup Stability Regression (#46179699826): SUCCESS — https://github.com/Arlene206/padavan-4.4-2/actions/runs/46179699826
- Process lifecycle inventory - 05f7252d2205daae2b778dc390dee8ffedf91053 (#46179699822): SUCCESS — https://github.com/Arlene206/padavan-4.4-2/actions/runs/46179699822
- Wireless radio state regression (#46179699821): SUCCESS — https://github.com/Arlene206/padavan-4.4-2/actions/runs/46179699821
- detect_link signal lifecycle stability regression (#46179699800): SUCCESS — https://github.com/Arlene206/padavan-4.4-2/actions/runs/46179699800
- IPv6 service-type checked-read regression (#46179699791): SUCCESS — https://github.com/Arlene206/padavan-4.4-2/actions/runs/46179699791
- USB modem WDM/NDIS physical identity stability (#46179699747): SUCCESS — https://github.com/Arlene206/padavan-4.4-2/actions/runs/46179699747
- WAN sysfs byte-counter status regression (#46179699744): SUCCESS — https://github.com/Arlene206/padavan-4.4-2/actions/runs/46179699744
- HTTPD Authentication and Security Regression (#46179699721): SUCCESS — https://github.com/Arlene206/padavan-4.4-2/actions/runs/46179699721
- Process inventory and lifecycle fail-closed regression (#46179699694): SUCCESS — https://github.com/Arlene206/padavan-4.4-2/actions/runs/46179699694
- WAN DHCP callback state stability regression (#46179699693): SUCCESS — https://github.com/Arlene206/padavan-4.4-2/actions/runs/46179699693
- DNSMasq lifecycle stability regression (#46179699687): SUCCESS — https://github.com/Arlene206/padavan-4.4-2/actions/runs/46179699687
- ZeroTier lifecycle stability regression (#46179699674): SUCCESS — https://github.com/Arlene206/padavan-4.4-2/actions/runs/46179699674
- WAN interface teardown stability regression (#46179699669): SUCCESS — https://github.com/Arlene206/padavan-4.4-2/actions/runs/46179699669

Previously observed:
- WAN DHCP callback stability and WAN deconfig/route checks passed on `3aeda2750fcf92c519b61c5b742ea0df05c7bda3`.
- udhcpc script-status stability passed on `8b0afa2ed8a5d2f5a54e1acce7cfa1a11458ee8d`; that result predates current main.
- The earlier XY-C1 firmware validation on `8268d331f8b001b7750b3a653f2a626a5f9ef42d` failed during compilation while the duplicate helper definition existed. The duplicate was removed in `05f7252d2205daae2b778dc390dee8ffedf91053`; confirm the new exact-SHA XY-C1 run before claiming the firmware build is green.
- Storage hotplug workflow result for `b8dba3024bc8a002d24d9536abc059aeed0c6890`: SUCCESS (run #46179078095).
- udhcpc source-check run for `8b0afa2ed8a5d2f5a54e1acce7cfa1a11458ee8d`: SUCCESS (run #46179304566).
- Pending/in-progress results are not failures; continue independent work rather than waiting.

## First task for the next GPT

1. Check the Actions runs for exact current main SHA `05f7252d2205daae2b778dc390dee8ffedf91053`, especially XY-C1 firmware validation and the WAN DHCP/storage regression workflows. If XY-C1 still fails, use its exact job log to diagnose and fix; do not assume the duplicate-definition fix resolved every build issue.
2. Then continue the QMI modem lifecycle review in `trunk/user/rc/src/usb_modem.c`, focusing on whether an ambiguous/successful `uqmi --start-network` followed by credential-file cleanup failure can leave a live PDH session while returning failure and preventing WAN interface configuration. Verify the actual return path and existing rollback tests before changing code.
3. Do not re-audit already-completed NVRAM tuple rollback or udhcpc expiry work unless new CI evidence shows a regression.

## Working rules

- Continue source fix → regression test → one atomic main commit → exact-SHA Actions verification.
- PASS: move to another independent bug. FAIL: diagnose from job logs and patch. PENDING: continue independent tasks.
- Keep documentation current without substituting documentation edits for implementation.
- Do not modify the frozen backup branch or use force-push.


---

## 2026-11-28 continuation checkpoint

Repository: `Arlene206/padavan-4.4-2`. The last verified main parent when this handoff update was prepared is `8b0afa2ed8a5d2f5a54e1acce7cfa1a11458ee8d` (`test(udhcp): assert T1 planner clears stale timeout`). The frozen backup remains `backup/pre-plugin-overhaul-2026-11-14`; do not update it.

### Completed source slice
- DHCPv4 BusyBox `udhcpc` now requests/parses RFC 2132 options 58/59, resolves valid T1/T2 defaults and server values, and schedules renewal/rebinding/expiry from absolute monotonic deadlines.
- Malformed ACKs during an active lease, ARP probe failures, and failed renew hooks retain the original T2/expiry retry budget through `udhcpc_active_lease_retry_plan()`.
- A follow-up defect was found in `udhcpc_lease_script_plan()`: after a callback completed at or beyond T1, the policy returned immediate-renew status but could leave caller-supplied stale timeout outputs unchanged. The policy now initializes both output values to zero on every valid call; a regression test seeds stale nonzero outputs before the after-T1 call.
- A source-checker assertion now explicitly requires the timeout output reset.

### Relevant commits already on main
- `20c39c089d2318b93f8e4c815e9f5b6836865673` — RFC T1/T2 option support and absolute lease deadlines.
- `24339de990ab6a4010f1b2f41504712ef861f0a1`, `faeeb2986c52ca52d2eb7df435492e86c46494bc`, `d3991e65adcaf609a13036ec0022cc4028d76364`, `e017ddb5cb5080232e3f54d6f20542f6fe1aba3c`, `d59af18fbba47b88fffcc8f033245f1c5f4c3cad`, `3b870a62443b7b8d7dc524e684e6f5e4a0937424` — regression/source-checker corrections.
- `d6fdd2f4b7e9c1f447da2c108fea3b1d165b9cee` — preserve active lease deadlines after malformed ACKs.
- `c8bfd72bb89ca30dd9ba526334bec33b71928510`, `b57efed3535a4888f8e34ceed877a73791e6202c` — correct retry-delay and wraparound test expectations.
- Concurrent mainline work also added failed-renew-hook expiry handling; retain it and do not revert unrelated changes.

### Source/test presence at the parent SHA
- T1 planner clears timeout: present
- T1 planner clears elapsed: present
- stale-output regression seed: MISSING
- active retry helper regression: present

### Exact-SHA CI snapshot
- BusyBox udhcpc event script status stability regression (run 46179304566): completed/success

Local firmware build and local host tests were not run in this environment. Do not describe them as passing. Earlier exact-SHA UDHCP CI failures were traced to bad test expectations (50s vs the 60s minimum; 16s vs a 32s remaining-deadline cap) and a stale source-checker comment anchor; follow-up commits corrected those conditions. Recheck the exact current main SHA's Actions before declaring this slice complete.

### First next task
Inspect the outstanding USB Storage Hotplug Stability failure first (historical run `46177943075`, failed job `141080793575`), confirm whether it reproduces on current `main`, and repair the underlying source/test defect if still present. Continue the one-task loop: source change, focused regression, one complete tree and **one atomic main commit**, expected-SHA non-force update, then check Actions for that exact SHA. Keep independent work moving while runs are pending.

## Current repository state

- Repository: Arlene206/padavan-4.4-2; active branch: main. Main HEAD at this handoff: 12fd0c29b2a596ecdc38af0e4dfcc4db6dc4ff53. Production/source baseline: a3d886abb7a8283c54f7d4af86208e4d38de9c01; descendants 94eade28, 3485a586 and 12fd0c29 change only handoff/log documentation. Always fetch the live branch/tree before the next write.
- Frozen archive branch backup/pre-plugin-overhaul-2026-11-14 remains at 72f4f157a084f8184b9597ca5bf334b8080e5807; read-only.
- PR #1 remains closed and unmerged. Do not revive it or change the backup branch.
- WAN DHCP retry-intent fix is in d3f2df55 and descendants through c1cf294e. NVRAM profile restore allowlist fix is in ece26900, corrected in cc4a1f0e, and included in the complete current tree a3d886ab.
- QMI/WMS parser hardening and SmartDNS redirect reconciliation are earlier completed slices; do not repeat those source audits without new evidence.

## Active task

- NVRAM profile restore previously matched table defaults with strstr(), allowing unrelated names containing a table key to enter the restore allowlist. The matcher now accepts only an exact table key or an exact prefix followed exclusively by decimal digits. Regression cases reject leading/trailing substring matches, malformed suffixes, signs, spaces and null inputs.
- WAN DHCP bound callbacks now latch all retry dimensions before changing the interface/routes. If preflight marker publication fails, the callback aborts before network mutation; successful application later publishes actual results.
- The first NVRAM implementation commit had an over-escaped C NUL literal and its exact-SHA compile check failed. This was diagnosed from Actions, corrected, and the complete repository tree was restored in a descendant commit. The corrected source is what main currently contains. Exact AI documentation validation passed after changing the atomic-commit rule to the validator's required lowercase wording: #46170541291 SUCCESS on 3485a586 and #46170671298 SUCCESS on 12fd0c29.
- During that recovery, the intermediate cc4a1f0e tree omitted the base tree. It was immediately repaired by a3d886ab, whose tree was rebuilt from the full pre-change tree with only the two corrected file blobs overlaid. Compare ece26900...a3d886ab confirms only scripts/check_nvram_transaction_boundary.py and trunk/user/nvram/src/nvram_cli_policy.h differ; the root tree and executable mode of trunk/user/uqmi/data/gen-code.pl were verified present. Do not repeat or conceal this recovery.

## Exact-head Actions checkpoint

- Current source SHA a3d886abb7a8283c54f7d4af86208e4d38de9c01:
  - NVRAM transaction boundary #46169863993: SUCCESS, including the checked-get CLI compilation and new table-key allowlist regression.
  - NVRAM profile file durability #46169863880: SUCCESS.
  - HTTPD Authentication/Security #46169863888: SUCCESS.
  - USB modem WDM/NDIS and QMI/WMS suite #46169862694: SUCCESS; all QMI parser, frame, response-arena, credential, WDS/WMS/NAS and command-queue steps passed.
  - WAN DHCP callback #46169862583: SUCCESS.
  - Process lifecycle inventory #46169862509: SUCCESS.
  - AI handoff contract #46169862597: SUCCESS on source SHA a3d886ab; latest exact-doc rerun #46170541291: SUCCESS on documentation SHA 3485a586.
  - XY-C1 Firmware Validation #46169863881: SUCCESS on production source SHA a3d886abb7a8283c54f7d4af86208e4d38de9c01. Build XY-C1, Verify TRX output and artifact upload all SUCCESS; L3 is closed for this source SHA.
- Additional earlier exact source checks: WAN-fix XY-C1 run #46168950571 SUCCESS, including Build XY-C1, TRX and artifact upload; SmartDNS-source XY-C1 run #46167232588 SUCCESS. DNSMasq lifecycle #46167655699 and AI handoff #46167655697 both SUCCESS on descendant 9e6c3df539604df9ac41905486b50a9c39724370.
- The initial NVRAM attempt failed in NVRAM transaction #46169563996 and HTTPD #46169564038 due the malformed C character literal; those are superseded by the corrected current-SHA SUCCESS results above.

## Verification boundary

- L1: NVRAM restore substring-allowlist bypass fixed; WAN retry intent latched before network state changes.
- L2: exact-head NVRAM transaction/profile, HTTPD security, WAN DHCP, USB modem/QMI/WMS, process inventory and AI-handoff regressions PASS on a3d886ab.
- L3: XY-C1 Build/TRX/artifact for a3d886ab PASS on exact SHA #46169863881. The older WAN-source and SmartDNS-source firmware checkpoints also passed on their exact SHAs.
- L4: physical-router WAN/DHCP transitions, modem traffic and live SmartDNS DNS traffic remain NOT VERIFIED. This session used GitHub connector/API only; no local checkout/build was run.

## Exact first action for the next GPT

1. L3 is now complete for source SHA a3d886abb7a8283c54f7d4af86208e4d38de9c01: Build XY-C1, TRX verification and artifact upload all passed in run #46169863881. Do not rerun this firmware build for documentation-only descendants.
2. Continue the LAN DHCP callback follow-up from net_lan.c::udhcpc_lan_bound and BusyBox dhcpc.c lease-timer/script-failure transitions. The leasefail and NAK callbacks just inspected are advisory/logging hooks; no defect was proven in those stubs, so do not change them speculatively. Add a fix/test only if a concrete state inconsistency is found.
3. Then pick the next unresolved high-priority cross-userland source defect. Do not repeat completed NVRAM/QMI/WMS/SmartDNS/WAN source fixes absent new regression evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before ending, inspect live refs, current main, exact-head Actions, verification limits and the first action. If the handoff facts are still accurate, do not create a no-op commit.

## Cross-session execution mandate

Before context exhaustion, finish the current bounded source slice, commit atomically, inspect Actions for that exact SHA, and leave the next GPT an accurate first action.

- The mandatory execution rule is one atomic main commit per logical task: create all blobs, one complete Git tree and one commit, then update main with force:false and the expected parent SHA. Always provide base_tree_sha; preserve executable file modes.
- PASS continues; FAIL requires causal diagnosis and repair; PENDING permits independent work without waiting.
- Never fabricate tests, commits, Build/TRX/artifact results or physical-device checks. L4 remains NOT VERIFIED without hardware evidence.
