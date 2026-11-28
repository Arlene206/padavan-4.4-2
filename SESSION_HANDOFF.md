# Session Handoff

## 2026-11-29 — Preserve QMI WDS stop identity during WDM hotplug

- Repository: `Arlene206/padavan-4.4-2`; continue on `main` only. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify it.
- Parent SHA: `ab5afa9e9dab5a26e800a9dbf26a5227bfd3a9d1`. The OpenVPN follow-up source SHA `931cc3032b8637f0fa33077f47f13acc8f81234e` passed OpenVPN key-permissions #46202106161 and VPN server stability #46202106110. Its AI contract initially failed due a missing literal heading; docs-only follow-up `ab5afa9e9dab5a26e800a9dbf26a5227bfd3a9d1` passed AI handoff #46202233485.
- XY-C1 run #46201627592 still targets `74fa07c1c98a633660a453e15d4a6b40ee233606`; Build was in progress and TRX/artifact remained pending at last inspection. This is not same-SHA validation of current main.
- Defect: `mdev_wdm_main()` unlinked global `QMI_CLIENT_ID` on every WDM add/remove event, even when `QMI_HANDLE_PDH` represented a live or ambiguous packet-data session. QMI stop requires the persisted WDS CID that owns that PDH; a PDH-only state fails stop preflight with `EIO` and cannot allocate a replacement CID.
- This source slice checks the PDH marker through `modem_qmi_status_file_read()` before cleanup. It unlinks the CID only when the PDH read returns `ENOENT`; a valid, pending/malformed or unreadable PDH state preserves the CID. The host policy test covers absent, present and error states. This deliberately fails closed; it does not yet bind global QMI markers to a physical `portid/devnum`, so stale-PDH reconciliation across replacement by a different modem remains a follow-up.
- Fetch the resulting live main SHA and exact-SHA USB modem workflow before claiming this fix verified.

## Current repository state

- OpenVPN certificate generation defaults to RSA-2048 and DH-2048, requires SHA-256, rejects reused RSA keys whose strength cannot be verified or is below 2048 bits, and atomically upgrades weak legacy DH material.
- On `931cc3032b8637f0fa33077f47f13acc8f81234e`, OpenVPN key-permissions and VPN server lifecycle checks passed. The handoff documentation contract passed on docs-only `ab5afa9e9dab5a26e800a9dbf26a5227bfd3a9d1`.
- QMI WDS start/stop still uses the persisted WDS CID and checked PDH status. The new WDM hotplug guard preserves that stop authority whenever PDH is present or cannot be inspected.
- The QMI owner markers remain global rather than explicitly bound to USB port/devnum. Any later cleanup of a stale PDH after physical removal must be identity-aware; do not remove PDH merely to unblock a new modem.

## Active task

- Run and inspect the exact-SHA USB modem identity stability workflow triggered by this commit. Confirm GNU89/Werror/ASan policy regression, source contract and workflow path filters.
- If it fails, inspect the exact job log and fix the cause without weakening fail-closed QMI status semantics.
- After the QMI guard passes, the next independent slice should consider persisting a QMI WDS owner identity (`portid` + `devnum`) so a removed/replaced modem can be reconciled without ever using another modem's WDS CID.
- If XY-C1 remains PENDING, continue independent work; do not wait or claim L3.

## Verification boundary

- Parent validation: OpenVPN key permissions and VPN server stability PASS on `931cc3032b8637f0fa33077f47f13acc8f81234e`; AI handoff PASS on `ab5afa9e9dab5a26e800a9dbf26a5227bfd3a9d1`. Process inventory PASS only on `74fa07c1c98a633660a453e15d4a6b40ee233606`; NVRAM audit PASS only on `7fb2debe1c946e2673113646c1a6a51b7f4f001f`.
- Current QMI source change: host policy and workflow regression are committed in this slice; exact-SHA CI result is pending until the run completes. No physical USB/QMI modem hotplug validation is claimed.
- L3: only `9a89a0dd330593e611fe0a6086195bfd04d608bc` has same-SHA Build + TRX + artifact PASS. Do not transfer L3 to later SHAs.
- L4: no physical router, multi-modem hub, live QMI WDS session, MIPS/uClibc runtime or hardware WAN test is claimed.

## Exact first action for the next GPT

1. Fetch live `main` and the exact-`head_sha` USB modem identity stability run for the new QMI guard; inspect failures from job logs.
2. Confirm the AI handoff documentation contract on the new main SHA, then inspect any triggered OpenVPN/VPN/Process/NVRAM workflows without transferring results from prior SHAs.
3. Poll XY-C1 #46201627592 but treat it as a run for `74fa07c1c98a633660a453e15d4a6b40ee233606`, not the new source SHA.
4. After the guard passes, start the QMI owner-identity follow-up; keep physical-hardware claims out of the handoff until actually tested.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state and compare it with this handoff. Verify source baseline, active task, exact-head Actions, validation boundary, blockers and exact first action. If those facts are already accurate, do not make a documentation-only commit.

## Cross-session execution mandate

The execution rule is one atomic main commit per logical task: create all changed blobs, one complete Git tree and one commit, then update main with force:false and the expected parent SHA. Never publish partial per-file commits. Preserve the frozen backup and executable file modes.

Before context exhaustion, finish a safe bounded source slice, publish the atomic commit, inspect Actions for that exact SHA and leave the next GPT an accurate first action. PASS continues; FAIL requires causal diagnosis and repair; PENDING permits independent work without waiting. Never fabricate tests, commits, Actions results, firmware artifacts, target builds or physical-device checks.
