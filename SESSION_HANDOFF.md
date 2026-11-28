# Session Handoff

## 2026-11-29 — Repair OpenVPN crypto validation regressions

- Repository: `Arlene206/padavan-4.4-2`; continue on `main` only. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify it.
- Source parent: `74fa07c1c98a633660a453e15d4a6b40ee233606` (`fix(openvpn): raise certificate and DH cryptographic strength`). The production crypto change remains unchanged: RSA/DH defaults 2048, mandatory SHA-256, reused RSA strength checks and atomic weak-DH upgrade.
- On the parent exact SHA, OpenVPN certificate permissions run #46201627639 failed because the shell regression contained an unterminated DH grep quote and an accidentally duplicated tail; production script syntax passed. VPN lifecycle run #46201627589 failed only because its source checker expected the old four-argument CCD publish call. The current implementation passes `&ccf_dir_fd` to the staged-file publisher for directory durability, so the checker assertion was stale.
- Parent exact-SHA AI handoff run #46201627590 PASS and Process lifecycle run #46201627641 PASS. XY-C1 run #46201627592 was still building; TRX verification and artifact upload were not complete at last observation. The prior NVRAM PASS on `7fb2debe1c946e2673113646c1a6a51b7f4f001f` is not transferable to newer SHAs.
- This atomic follow-up restores the default DH-2048, SHA-256/no-SHA-1 and 0600 key assertions; removes the duplicated script tail; and updates the CCD checker to require the directory-fd argument. Fetch live `main` and exact-SHA Actions to obtain the new commit's validation state.

## Current repository state

- OpenVPN certificate generation now defaults to RSA-2048 and DH-2048, requires SHA-256, rejects unsupported/weak numeric RSA sizes and refuses to reuse an RSA key whose strength cannot be verified or is below 2048 bits.
- Existing DH parameters are parsed; weak legacy material is regenerated to a same-directory temporary file, verified before atomic replacement, and kept under the compatibility filename `dh1024.pem`.
- The OpenVPN key-permissions regression uses disposable fake OpenSSL/OpenVPN executables and temporary storage. Its shell syntax check had passed on the parent; the execution test had been blocked by a malformed test-script splice. The follow-up restores the missing assertions and removes duplicated trailing content.
- VPN's CCD generator uses a complete transactional ACL snapshot and publishes each staged CCD file with its opened parent-directory fd. The checker now matches that actual durability-aware API.

## Active task

- First action: fetch live `main` and exact-`head_sha` results for OpenVPN certificate key permissions, VPN server stability, AI handoff, Process lifecycle, NVRAM audit and XY-C1.
- Diagnose any new exact-SHA FAIL from its job log. Do not weaken the 2048-bit RSA/DH floor or SHA-256 requirement to make a test pass.
- If XY-C1 is PENDING, continue an independent security/stability fix. Do not claim L3 until Build, TRX verification and artifact upload pass on the same SHA.

## Verification boundary

- Parent SHA `74fa07c1c98a633660a453e15d4a6b40ee233606`: AI handoff and Process PASS; OpenVPN key-permissions and VPN lifecycle FAIL for the two test/contract defects above; XY-C1 Build IN_PROGRESS, TRX/artifact PENDING at last observation.
- This follow-up has restored the failing test and corrected the checker; exact-SHA execution results are pending until workflows run on its resulting SHA.
- L3: only `9a89a0dd330593e611fe0a6086195bfd04d608bc` has a same-SHA Build + TRX + artifact PASS. Do not transfer L3 to later SHAs.
- L4: no physical router crypto validation, MIPS/uClibc runtime test, live VPN handshake or hardware modem/storage test is claimed.

## Exact first action for the next GPT

1. Fetch live `main` and inspect the AI handoff documentation run for the latest documentation-only commit; confirm the required heading/first-action contract now passes.
2. Retain the OpenVPN source-validation evidence on `931cc3032b8637f0fa33077f47f13acc8f81234e`: certificate key-permissions #46202106161 PASS and VPN server lifecycle #46202106110 PASS. Re-check only if relevant source files change.
3. Poll XY-C1 run #46201627592, which still targets `74fa07c1c98a633660a453e15d4a6b40ee233606`; its Build was in progress and TRX/artifact were pending. Do not transfer its result to later SHAs.
4. Continue the next independent stability/security issue while firmware remains pending; QMI WDM marker ownership is a candidate for investigation, not yet a confirmed fix.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state and compare it with this handoff. Verify source baseline, active task, exact-head Actions, validation boundary, blockers and exact first action. If those facts are already accurate, do not make a documentation-only commit.

## Cross-session execution mandate

The execution rule is one atomic main commit per logical task: create all changed blobs, one complete Git tree and one commit, then update main with force:false and the expected parent SHA. Never publish partial per-file commits. Preserve the frozen backup and executable file modes.

Before context exhaustion, finish a safe bounded source slice, publish the atomic commit, inspect Actions for that exact SHA and leave the next GPT an accurate first action. PASS continues; FAIL requires causal diagnosis and repair; PENDING permits independent work without waiting. Never fabricate tests, commits, Actions results, firmware artifacts, target builds or physical-device checks.
