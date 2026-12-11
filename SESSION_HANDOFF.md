<!-- SESSION-UPDATE-2026-12-11-R10 -->
# 2026-12-11 会话接力更新（R10；当前权威状态）

# Cross-session execution mandate
- This repository is one continuous cross-session development effort. Recover once, then execute; do not restart broad audits already closed in prior handoffs.
- Each source slice must use one atomic main commit containing the complete Git tree. Use a non-forced compare-and-swap update; never create partial per-file commits or force-push.
- Before context exhaustion, finish the current safe slice, record exact commit and CI state, and leave the first concrete next action. Do not ask the user what to do next.

## Mandatory handoff checkpoint
- Every session must finish by checking whether this handoff, roadmap, and exact-head CI state remain accurate.
- The checkpoint is mandatory; a document edit is conditional.
- Update documentation only when facts or next actions have materially changed; do not create no-op commits.

## Current repository state
- Repository: `Arlene206/padavan-4.4-2`.
- Latest main HEAD: `af8eb692a1e57d1bb517827f2db576b67b09583e` (documentation checkpoint commit). Latest product-source SHA: `647d114af7ef5a402d7c311f09250da8e13b20da` (`fix(rc): preserve firewall gate for MiniUPnP rollback`). The documentation commit does not alter firmware source.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Unmodified; do not move, rewrite or force-push it.
- Startup protocol was completed once in this conversation: handoff, development protocol, bootstrap prompt, and main/backup status were read. The next session should only verify current refs and the exact-head runs below, not repeat the full startup audit.

## Active task
The active source slice hardens `full_restart_lan()` so LAN bridge teardown does not continue after an incomplete daemon stop:
- `9b1d69e27cc2b7b81be9517cfaa9d9c60e416448`: require successful DNSMasq stop and a complete process scan proving ABSENT before interface teardown.
- `6337774573d42958e4543ecee855af48c634bde8`, `0b495ed62771d455b30bd637dbe43697885c243f`: fix source-check scopes exposed by the new early abort branch and the WAN teardown rollback.
- `cfb0b0fcc75b5e6b66b45484651ebc5fc000c627`: abort before DNSMasq/bridge teardown if MiniUPnP stop is not confirmed.
- `038102f6eb6819dfc7ccd1e6423efc753f906112`: fail closed on logger (only when remote syslog is stopped), LLTD, infosvr or networkmap stop errors; add `lan_restart_policy.h` and GNU89/ASan/UBSan policy tests.
- `a1fed90c3e41fda951036c2963905d32c86771a6`: ensure the DNSMasq-stop rollback uses the established VPN/firewall/UPnP restart path.
- `9c75490a9b6fd5cc0b31cac2ae7082d84735a096`: scope Process lifecycle checker restoration lookup to the original LAN teardown rollback.
- `647d114af7ef5a402d7c311f09250da8e13b20da`: remove a redundant direct `start_upnp()`. `restart_vpn_server()` already calls `restart_firewall_with_upnp_lifecycle_lock_status()`, which gates UPnP start on successful firewall update. Do not add an unconditional UPnP start that bypasses this gate.

## Verification boundary
Exact-head Actions on product SHA `647d114af7ef5a402d7c311f09250da8e13b20da`:
- DNSMasq lifecycle #48738812030: PASS, including ancillary stop policy compile/run and LAN DNSMasq stop-gate source checker.
- Process inventory #48738812337: PASS.
- Process lifecycle fail-closed #48738812281: PASS.
- NVRAM transaction audit #48738812217: PASS.
- WAN DHCP #48738811943, WAN route #48738811878, HTTPD #48738811927, Firewall Startup #48738812203, Wireless radio #48738812379, AP/router #48738811929, IPv6 service-type #48738811945, LAN bridge/wireless wait #48738812011, manual LAN resolver #48738812169, RTL8367 VLAN #48738811951, Switch CLI #48738812207, watchdog #48738812008, detect_link #48738812360, detect_internet #48738812145 and Samba #48738812474: PASS.
- XY-C1 #48738811886: as of the latest poll, steps 52–54 PASS, Build step 55 IN_PROGRESS, TRX verification step 56 and artifact upload step 57 PENDING. No artifact was yet recorded. Do not claim L3 until Build, TRX and artifact upload all PASS on the same production-source SHA.
- No local MIPS/uClibc build environment or physical router was used. L4 hardware verification is NOT performed.

## Exact first action for the next GPT
1. Poll XY-C1 #48738811886 and confirm its head_sha is `647d114af7ef5a402d7c311f09250da8e13b20da`. If Build, TRX verification and artifact upload all PASS, record artifact ID, bytes and SHA-256, then mark L3 only for this source SHA. If any step fails, fetch its logs and fix the root cause.
2. Confirm the documentation commit `af8eb692a1e57d1bb517827f2db576b67b09583e` exact-head AI handoff documentation and workflow-size guard results. Correct any reported contract failure before selecting another source task.
3. Continue P1 RC/PID 1 startup-result propagation or service-lifecycle review only when a distinct caller-backed failure is found. This session checked `init_main_loop()` setsid/session validation, `init_console()` failure propagation, and major `start_services_once()` status aggregation; no new defect was established. Avoid repeating that pass.
4. For every new logical fix: source change, regression test, one atomic Git tree/commit, expected-SHA non-forced main update, and exact-SHA Actions validation. Independent work may proceed while another run is PENDING.

## Whole-repository module status
- The only newly modified production slice in this session is RC/LAN restart lifecycle. Wireless WDS/APCLI/DBDC, WAN DHCP route cleanup, IPv6 teardown and PID 1 session prerequisites were inspected only as needed; no new defect was established in those follow-up checks.
- Keep all previously closed roadmap items closed unless new evidence appears.
