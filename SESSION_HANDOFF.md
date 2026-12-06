# Session handoff — 2026-12-06 UTC

## Current repository state

- Current production-source baseline: `49155286e9b10d2c4d38f2c2a6a1d4019bbb7623`. Recent OpenVPN certificate-generation hardening is committed on `main`; exact OpenVPN host workflow #47607787517 completed SUCCESS on this SHA.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only and preserved.
- Development remains main-only. No force push, development branch, PR or backup mutation. Multi-file tasks use one complete Git tree and commit, then non-forced compare-and-swap update with the expected parent SHA.
- No local repository checkout or target firmware toolchain is available here. Host regression and firmware claims are based on exact-head GitHub Actions only; actual router L4 is unverified. The live main SHA must be fetched again on each takeover because this checkpoint may be followed by documentation-only commits.

## Completed prior task — tri-state WAN status and WAN LED retry

The WAN IPv4/AP-client/LED reliability slice is complete through exact XY-C1 Build, TRX verification and artifact upload on production source SHA `0c9c04834245c1a243f012d7c0e53eeed37a5132`.

- Production commit `989fad8452dde124751d49d9f3b3231e7a87992c` introduces checked WAN IPv4 address/gateway status. It prevents NVRAM/interface lookup errors from being collapsed into “no IP” in Internet detection and WAN LED state. Unknown WAN IP returns from the Internet probe before per-host state is modified.
- Production commit `fbc48580291b2996312ed47d24def1fb41e93e23` introduces checked AP-client association status around `SIOCGIWAP`, preserving negative errno failures rather than reporting disconnected. WISP status propagates AP-client query errors.
- Production commit `dc4f7c9b35942256fb685046fce6dc75a867de30` updates the AP-client wait loop to use the checked query and abort promptly on ioctl failure instead of converting it to a timeout.
- Production commit `0c9c04834245c1a243f012d7c0e53eeed37a5132` makes WAN LED reporting fail closed on unknown modem/WISP/gateway/IP state and retries the checked snapshot on later timer cycles. It fixes the first implementation’s stale-LED edge case: an UNKNOWN result could previously preserve the old LED indefinitely if link state did not change. The retry latch is cleared when a complete known snapshot returns, including known link-down.
- Test-contract follow-ups: `73cf0d6aa296b1807120e10225365ff2810a8d69` fixes USB modem identity assertions after the LED logic stopped guessing non-modem on an identity read failure; `915db104331a4ea90361f0dd6604ee0a1254589b` updates the WAN route contract for checked AP-client status; `71e8c033147f59fe4fe01d71adced7687c8a6063` updates the HTTPD-embedded contract to inspect the checked Ralink ioctl caller; `63a03a834d87c9f623dbd7fcfc7249636d5cb957` updates the USB modem LED contract to follow the new shared retry helper. These are test-only commits.
- The WAN IPv4 regression covers absent versus UNKNOWN address/gateway states and verifies that transient errors do not overwrite the WAN LED or per-host Internet result. The AP-client regression covers zero/nonzero peer MAC, errno mapping, invalid arguments and `INT_MIN`; source contracts verify error propagation through the WISP and wait paths.
- The checked WAN getter intentionally treats a missing NVRAM key as an empty value (the existing `rc_wan_nvram_copy_value()` contract), not as a backend error. Only checked-read failures remain UNKNOWN.


## Active task

Complete exact-source validation of the OpenVPN certificate-generation hardening and continue only with distinct caller-backed defects.

- `openvpn-cert.sh` now validates the direct shell `-d` lifetime as a canonical positive decimal in the supported 1–36500 range before creating storage or invoking crypto commands.
- `make_cert()` and `make_ta_tc2()` preserve reused private/TLS keys when chmod or RSA inspection fails; newly generated untrusted/weak keys are removed. CSR and certificate output is generated in private staging and published only after successful validation, preserving an existing last-good certificate on failures.
- `make_dh()` stages generated DH parameters, checks the target's original identity, and revalidates before publication. When the destination was absent, `mv -nT` plus a stage postcondition prevents a raced regular file from being overwritten. Existing weak parameters are replaced only if the original inode identity is unchanged.
- Relevant commits: `c7c127bbf1fae3782d78a81c764c08fe4e299e70`, `c1d8c93fbc5d456022233609acb16d25b70fe888`, `73827698fe1ec112457196ec9399c26678d9b943`, `580bbb615e7e00a7e81e0102c5f8c5dda9d5a8f5`, `e7b424fc63117337188c68f6f6499ec25a1ab476`, `1dfd05041d46b825b4c1e097df02a8df5450e1ae`, and syntax/test repair `49155286e9b10d2c4d38f2c2a6a1d4019bbb7623`.
- Exact OpenVPN host workflow #47607787517 is PASS. Keep the exact-head XY-C1 result as a separate L3 gate; do not infer firmware success from host tests.



## Verification boundary

- Production-source baseline under test: `49155286e9b10d2c4d38f2c2a6a1d4019bbb7623`.
- OpenVPN certificate private-key workflow #47607787517: `completed/success` on the exact source SHA. It includes `bash -n` and the fake-crypto fault-injection suite covering reused-key preservation, staged CSR/certificate failure, weak/new RSA-key cleanup and directory/regular-file DH destination races.
- XY-C1 firmware workflow #47607787549: exact `head_sha=49155286e9b10d2c4d38f2c2a6a1d4019bbb7623`; its latest state must be fetched live. L3 is NOT VERIFIED until Build XY-C1, TRX verification and artifact upload all pass on this exact production source SHA.
- The immediately preceding SHA `1dfd05041d46b825b4c1e097df02a8df5450e1ae` had a confirmed OpenVPN shell syntax failure at line 1148 (obsolete duplicate `else` branch); test-fixture line continuations were also corrected on descendant `49155286`. Do not count the failed intermediate run #47607685037 as validation of the repaired source.
- AI handoff docs run #47607787480 failed on `49155286` because root `dev_log.md` had 122 entries. This checkpoint batches the oldest 100 entries into `docs/dev-log/2026/12/part-061.md`, retains the newest 23 records including this repair entry, and updates the archive SHA/byte-count index. Exact-head documentation Actions for the resulting documentation commit must be checked.
- Prior RStats/WISP history hardening is complete: exact host workflow #47597354074 passed and XY-C1 #47597354052 completed SUCCESS on production source SHA `c688a25b2895ef018468e20a2b4ca79a9ff70b81`. No router was flashed; physical L4 remains NOT VERIFIED.



## This session’s commit sequence

- OpenVPN lifetime validation: `c7c127bbf1fae3782d78a81c764c08fe4e299e70`.
- Preserve reused private key on chmod failure: `c1d8c93fbc5d456022233609acb16d25b70fe888`.
- Preserve reused TLS keys on chmod failure: `73827698fe1ec112457196ec9399c26678d9b943`.
- Stage CSR and CA certificate generation: `580bbb615e7e00a7e81e0102c5f8c5dda9d5a8f5`.
- Remove newly generated RSA keys that fail metadata/strength validation: `e7b424fc63117337188c68f6f6499ec25a1ab476`.
- Protect DH destination against a regular file raced during generation: `1dfd05041d46b825b4c1e097df02a8df5450e1ae`.
- Remove obsolete DH publication error branch and repair race fixture command syntax: `49155286e9b10d2c4d38f2c2a6a1d4019bbb7623`.



## Exact-SHA validation

- SHA `49155286e9b10d2c4d38f2c2a6a1d4019bbb7623`: OpenVPN certificate private-key workflow #47607787517 PASS; exact XY-C1 workflow #47607787549 is the outstanding firmware L3 gate. AI handoff docs #47607787480 failed only because the root log had 122 records; the archive rotation and index repair are in this docs checkpoint.
- SHA `1dfd05041d46b825b4c1e097df02a8df5450e1ae`: OpenVPN workflow #47607685037 FAILED at `bash -n` because of a duplicate `else` at line 1148; the failure was corrected on `49155286`. AI docs #47607685191 likewise failed because the root log count was 121.
- SHA `c688a25b2895ef018468e20a2b4ca79a9ff70b81`: RStats host regression #47597354074 PASS; XY-C1 #47597354052 PASS (Build, TRX verification and artifact upload).
- No physical router validation was performed. L4 remains NOT VERIFIED.



## Exact first action for the next GPT

Fetch live `main` and inspect the exact push Actions for production source SHA `49155286e9b10d2c4d38f2c2a6a1d4019bbb7623`, especially XY-C1 run #47607787549. The OpenVPN host workflow #47607787517 already PASSes. If XY-C1 Build, TRX or artifact fails, inspect its first causal job log and repair the actual target compatibility issue with a focused regression and one atomic main commit. If the run remains pending, continue independent P1/P2 source-backed work from `REFACTOR_ROADMAP.md`, prioritizing unfinished storage/MTD/Optware transaction boundaries after checking the current exact-head Actions; do not repeat the completed RStats/WAN audits. Do not claim L3 until all three firmware steps pass on one production-source SHA.



## Mandatory handoff checkpoint

Every session MUST inspect the live repository state and checkpoint exact-head test/CI evidence before ending. The checkpoint is mandatory; a document edit is conditional. A relevant exact-head Action changing from PENDING to PASS or FAIL is checkpoint information that must be reflected in the next handoff. If the task, CI boundary and first action remain accurate, do not create a no-op commit merely to rewrite the handoff.

## Cross-session execution mandate

Continue source repair, targeted regression tests, and Git data API writes that create all blobs, one tree, one commit: one atomic main commit per logical task, followed by a non-forced compare-and-swap update using the expected live parent SHA. Never create half-file commits, force-push, create branches/PRs, or touch the frozen backup. Keep all CI evidence attached to its exact `head_sha`.

Before context exhaustion, finish the current safe slice, commit it, inspect the exact-SHA Actions state, and leave the next GPT the concrete first task, production SHA, test results and CI boundary.
