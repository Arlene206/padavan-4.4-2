# Current session handoff — 2026-12-05 UTC

## Current repository state

- Current main: `4e12621855715df828c85366e325d12f1072bb70` (`style(openvpn): clarify interface probe policy checks`). Product-source baseline before this session's OpenVPN work: `c96e2e828c2890b7723b752b50ddd95d68596802`; the source delta on main now includes fail-closed OpenVPN TUN/TAP presence handling plus its focused policy header/test and source contract.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`, untouched and read-only.
- Development remains main-only, one complete Git tree/commit per logical task, followed by a non-forced exact-parent SHA compare-and-swap. Never create development branches, PRs, or force-push.
- IPv6 tri-state interface-presence changes remain on the source baseline; WAN-route checker follow-up `eed687fe0bca5ff8b97507c46df0775283b3052b` corrected a stale inline assertion without changing product source.
- OpenVPN TUN/TAP follow-up: `b0f704f808fe0feb0d2f695bbe7c6888258b9808` added tri-state behavior; its VPN workflow first failed on a formatting-sensitive checker assertion. `4e12621855715df828c85366e325d12f1072bb70` reformatted production/checker contracts and strengthened stop-order checks.
- Exact-head Actions on `4e12621855715df828c85366e325d12f1072bb70`: VPN server lifecycle #47578338274 PASS (including OpenVPN startup rollback, TUN/TAP presence regression, and lifecycle serialization); OpenVPN client credential staging #47578338213 PASS; Process inventory #47578338214 PASS; AP/router checked-consumer #47578338175 PASS; HTTPD security #47578338204 PASS; IPv6 service-type #47578338205 PASS; NVRAM transaction audit #47578338167 PASS.
- Exact-head XY-C1 #47578338244 was IN_PROGRESS at the last poll: input detector PASS, `Build XY-C1` IN_PROGRESS, TRX verification and artifact upload PENDING. Do not claim firmware L3 until Build, TRX and artifact all PASS on a source-containing commit.
- Hardware/router runtime L4 remains NOT VERIFIED. Fetch live main before every write.

## Active task

- First poll exact-head XY-C1 run #47578338244 for `4e12621855715df828c85366e325d12f1072bb70`. Record detector, Build, TRX and artifact outcomes separately; only a full same-SHA Build/TRX/artifact success supports L3.
- Then resume the next concrete source slice, starting with the AliyunDrive WebDAV PID-generation/UID-reuse lifecycle path called out in the roadmap. Inspect the current shell implementation, persistent counter fixtures and exact-SHA workflow before changing anything; preserve fail-closed UNKNOWN semantics and do not assume a roadmap note proves a current defect.
- Keep main-only atomic commits and continue independent source work while Actions are pending.

## Previous exact-head validation

- Bridge cleanup errno fix `c194189617dd45dda94e1992ef70759da3a67193`: Interface IRQ focused workflow #47574508742 PASS.
- Bridge membership retry-errno fix `5e708565afac5b994e4318e2872d1267b167051a`: Interface IRQ focused workflow #47574790891 PASS.
- Handoff/process matcher correction `a27e02b3a1986dbf011ab2c016c90824fa6fd98b`: docs #47574984934, process lifecycle #47574984892, workflow size #47574984889 PASS.
- Ifconfig errno source `31d9dcff3b70b864d1535c9f65b69c5f9e0f2d24` plus matcher correction `e1adc23622f5e20cd5903f57020e64319debebae`: Interface IRQ #47575671941, docs #47575671925 and workflow size #47575672038 PASS.
- iNIC UNKNOWN-probe fix `21e7c497d440022946b81c77cefa27659cd39c6c`: LAN bridge #47575902136, wireless radio #47575902230, IPv6 service-type #47575902192, docs #47575902042, process inventory #47575902039, process fail-closed #47575902047, NVRAM audit #47575902137 and XY-C1 #47575902097 all PASS.
- IPv6 tri-state interface-presence fix `c96e2e828c2890b7723b752b50ddd95d68596802`: exact IPv6 service-type #47576697017 PASS; XY-C1 reached the checker mismatch above and skipped firmware build.

## Current source slice

- IPv6 checked interface-presence work remains in `net6.c`; unknown probe failures propagate and only confirmed absence is skipped. The WAN-route inline checker was synchronized in `eed687fe0bca5ff8b97507c46df0775283b3052b`.
- OpenVPN TUN/TAP start and stop now share `openvpn_interface_presence_read()`, backed by `openvpn_interface_presence_status()`: only ENODEV/ENXIO mean confirmed absence; EACCES/EPERM/EIO/EINTR, zero index and errno-less failure fail closed. Start calls `--mktun` only after confirmed absence, and stop skips only confirmed absence; interface teardown failures propagate.
- Added `openvpn_interface_presence_policy.h` and a GNU89/Wall/Wextra/Werror/ASan/UBSan regression. VPN lifecycle source checker validates helper/error ordering, create gating, TAP bridge cleanup and TUN/TAP `--rmtun` ordering.
- Exact SHA `4e12621855715df828c85366e325d12f1072bb70`: VPN server lifecycle #47578338274 PASS; its OpenVPN TUN/TAP policy regression and lifecycle/source checker passed. Its predecessor b0 had a formatting-sensitive source-check failure; 4e corrected it and the exact-head suite is green.
- Remaining verification boundary: XY-C1 #47578338244 was still building; no firmware L3 or hardware L4 claim.

## Exact first action for the next GPT

1. Poll XY-C1 #47578338244 on exact SHA `4e12621855715df828c85366e325d12f1072bb70`; require Build XY-C1, TRX verification and artifact upload all PASS before recording firmware L3. NVRAM #47578338167 and the focused VPN/process/client checks already PASS on this SHA.
2. Inspect AliyunDrive WebDAV launcher `trunk/user/aliyundrive-webdav/aliyundrive-webdav.sh`, lifecycle fixture `trunk/user/aliyundrive-webdav/tests/aliyundrive_webdav_lifecycle.sh`, and checker `scripts/check_aliyundrive_webdav_lifecycle.py`; validate the recently added PID starttime/UID bracketing against current source and the exact workflow run. Fix only a demonstrated race or contract gap, then test → atomic commit → exact-SHA Actions.
3. Do not touch the frozen backup branch. Keep firmware L3 separate from host/ACTIONS checks and hardware/router L4.

## Verification boundary

- `eed687fe0bca5ff8b97507c46df0775283b3052b` corrected the stale WAN-route IPv6 cleanup assertion. Its XY-C1 run #47577546119 passed the detector but skipped Build/TRX/artifact because it was a checker/docs-only descendant; no L3 claim.
- `b0f704f808fe0feb0d2f695bbe7c6888258b9808` introduced the OpenVPN TUN/TAP policy; its first VPN workflow failed solely at a whitespace-sensitive checker token after the compiled policy regression passed. `4e12621855715df828c85366e325d12f1072bb70` aligned the source contract and strengthened teardown checks.
- Exact 4e verification: VPN lifecycle #47578338274, OpenVPN client credentials #47578338213, Process inventory #47578338214, AP/router #47578338175, HTTPD #47578338204, IPv6 service-type #47578338205 and NVRAM #47578338167 all PASS. XY-C1 #47578338244 remained at Build; TRX and artifact pending.
- Earlier XY-C1 L3 success on `21e7c497d440022946b81c77cefa27659cd39c6c` does not validate later product-source descendants.
- Physical router L4 remains NOT VERIFIED.

# Cross-session execution mandate

This repository is one continuous development effort across GPT conversations. Make one atomic main commit per logical engineering task. Build all changed blobs and the complete tree before creating the commit, then move `main` with a non-forced compare-and-swap update using the exact expected parent SHA. Do not create development branches or pull requests, do not force-push, and do not split multi-file changes into intermediate commits. Continue independent tasks while Actions are pending. Before context exhaustion, leave the exact source SHA, completed tests, exact-head Action state, validation boundary and next concrete action accurate in this handoff.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion and before every normal session end, compare live main, active engineering task, relevant exact-head Actions, validation boundary, blockers and exact first action against this file. When these facts are accurate, conclude the checkpoint without creating a no-op documentation commit. Update this handoff only when a material fact changes.
