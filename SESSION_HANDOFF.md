# Cross-session execution mandate

## Current repository state

- Live development branch: `main` = `b3c3d6dc0f837868e498fe9aba20ff2a50433b1c`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only.
- Latest production-source fix: `539f8b473c79980d35666f814065aa0bc33681e4` — `fix(wan): snapshot DNS mode inputs transactionally`.
- Follow-up checker-only commits on top: `4dd9abfd13c30fcf9d5790f872691b297dc03dbc`, `995d49748df091a0ba1c91fea93788cd36ff2f4d`, `078db645156792a43ab23d7f6d21399a8358b4f6`, and `b3c3d6dc0f837868e498fe9aba20ff2a50433b1c`. The last commit refreshes the WAN DNS protocol source contract after the earlier checker update.
- Existing EAPOL rollback identity fix remains in the history: `96a94d0daaa49b73c9a97dad193703c0ed49fdba`.
- `trunk/user/scripts/files/sbin/dev_init.sh` remains tracked executable mode `100755`.
- The active P1 queue in `REFACTOR_ROADMAP.md` remains the source of truth. Avoid broad roadmap edits during routine development.
- No local checkout, target cross-toolchain, or physical router was available. Do not claim local target compilation, artifact verification, or hardware validation.

## Active task completed in this session

- Confirmed a WAN DNS mode torn-generation defect in `get_wan_dns_static_status()`: it separately sampled `wan0_modem_dev`, `wan0_proto`, `wan0_dnsenable_x`, and (for USB modem WAN) `modem_dnsa`. A WAN switch during those reads could mix wired/modem identity and DNS settings from different NVRAM generations.
- Commit `539f8b473c79980d35666f814065aa0bc33681e4` adds `wan_dns_static_snapshot_policy.h` and changes the caller to obtain modem ownership, protocol, DNS mode, and the modem-specific DNS selector in one NVRAM transaction. The non-USB build takes only protocol and DNS mode; the USB build also captures and parses `wan%d_modem_dev`, and reads `modem_dnsa` in the same transaction for modem WAN.
- Added GNU89 host regression coverage for wired DHCP, static protocol, USB-modem DNS selection, transaction generation changes, read/close/begin failures, unknown protocol, malformed DNS integer and modem-device overflow. The dedicated workflow compiles and runs both non-USB and `USE_USB_SUPPORT` variants with `-Werror`, ASan and UBSan.
- Checker-only follow-ups aligned the DNS static-mode, USB modem identity, and WAN DNS read-status source contracts with the new transaction implementation. These were not product-code changes.
- A separate review of `get_wan_ifname()` noticed it reads interface type, modem identity/type, protocol and manual interface in separate operations. No change was made: first prove whether that path can produce a harmful cross-generation result and preserve its conditional-read semantics before implementing a transaction.

## Verification boundary

Production source SHA `539f8b473c79980d35666f814065aa0bc33681e4`:
- PASS: WAN DNS static-mode snapshot regression #53150781940 (the dedicated host test ran in default and `USE_USB_SUPPORT` configurations; the source checker passed after its contract correction).
- PASS: USB modem identity stability #53150912202 after its stale source assertion was updated for the new snapshot policy.
- PASS: WAN IPv4 connectivity, WAN DHCP callback, WAN interface teardown, EAPOL configuration, LAN-auth snapshot, DNSMasq split-DNS, WAN sysfs counters, Firewall startup, wireless radio state, and several other focused regression workflows were reported PASS for this source SHA.
- WAN route operation status had a checker-only failure on the preceding source-contract version. Its remaining stale protocol assertion was corrected in `b3c3d6d`; replacement run #53151196355 was IN_PROGRESS at the last successful poll.
- XY-C1 Firmware Validation #53150575324 was IN_PROGRESS at the last successful poll on this exact product-source SHA. Host validation had completed and the XY-C1 Build step was running. Continue polling; do not claim L3 unless Build, TRX verification and artifact upload all PASS on this same SHA.
- HTTPD Authentication/Security #53151196301 was IN_PROGRESS at the last successful poll on current HEAD `b3c3d6dc0f837868e498fe9aba20ff2a50433b1c`.
- No physical-router L4 result is claimed.

## Exact first action for the next GPT

1. Refresh `main` and the frozen backup. Poll WAN route operation status #53151196355 and HTTPD security #53151196301 for exact HEAD `b3c3d6dc0f837868e498fe9aba20ff2a50433b1c`; poll XY-C1 #53150575324 for product-source SHA `539f8b4...`. Inspect complete logs for any FAIL before changing code.
2. Continue a distinct P1 network/RC caller only after confirming a concrete cross-generation or rollback defect. Candidate for careful reproduction: `get_wan_ifname()` performs multiple NVRAM reads around modem/interface/protocol selection. Preserve legacy defaults and do not broaden reads unnecessarily.
3. For a confirmed defect, update production code, deterministic host regression, workflow/source contract, run the available tests, create one complete Git tree and one atomic main commit using expected-SHA non-forced ref update, then inspect Actions attached to that exact SHA.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live `main`, the frozen backup, exact-head Actions, source baseline, verification boundary and exact next task before ending.

## Continuous execution rules

- Develop only on `main`. Each logical slice uses one atomic main commit: create all blobs, create one complete tree, create one commit, then update main with the expected parent SHA and a non-forced compare-and-swap. No per-file intermediate commits, force-pushes, feature branches or PRs.
- For Git Data API writes, preserve every unchanged sibling entry in every changed directory. Do not assume `base_tree_sha` merges omitted entries; build nested trees bottom-up and compare the resulting commit's changed-file list before accepting it.
- PENDING is not a blocker for independent work. On FAIL, inspect the full job log before changing code or a checker. Never transfer a result between different SHAs.
- Finish safe source/test slices before context exhaustion, inspect exact-SHA Actions, and leave an accurate handoff. Do not start work that cannot be safely completed.
- Do not request repeated authorization or ask what to do next. Do not create no-op commits or claim unperformed tests, builds, firmware artifacts or hardware checks.
- Recover old handoff history from Git history; preserve existing archives/indexes byte-for-byte. Do not create routine snapshots.
