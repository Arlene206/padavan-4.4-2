# SESSION HANDOFF — Padavan 4.4

Updated: 2026-12-09 (America/New_York)

## Current repository state

- Repository: https://github.com/Arlene206/padavan-4.4-2
- Development branch: `main`; current source/test base before this commit: `6c007cc6f12566f52ff27246d4e75a259d6d573b`; this change is a single atomic source/test/checker/workflow/log/handoff slice.
- Recent main source changes: RADIUS station/BSS response correlation (`0bb2e92`); partial MPPE key cleanup (`2d234f4`); bounded MPPE receive-key installation (`bcf3417`); MPPE regression compile correction (`a829e1f`); 802.1x source-checker update (`ee636bf`); station session-timeout cancellation before freeing station context (`d7c2ed9`); and deauthentication-buffer release on session-timeout ioctl failure (`d3c3715`).
- Frozen archival branch: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Immutable: never modify, move, delete, merge, or use for development.
- Legacy PR #1 (`fix(aliddns): verify CA trust-store bootstrap completion`) is closed, not merged. Its head is `ba48e22609e0c81ad757b06756fe91d05f39cbf6`; it is 17 commits ahead and 11,067 behind current main, with 13 changed files concerning AliDDNS CA bootstrap/HMAC helper/tests/docs. Do not merge the obsolete branch or assume every change is missing; compare the current-main files individually before deciding whether still-valid work needs a direct, reviewed port to main.
- Mandatory startup recovery (protocol, live main, handoff, roadmap, newest 20 log entries, log index, branch inventory and legacy PR inventory) has been performed for this session. Do not repeat the broad audit absent a material repository change.

## Active task

Recent 802.1x fixes address these lifetime/bounds defects:

- `ieee802_1x_get_keys()` previously advertised the full decrypted MPPE receive-key length in `NDIS_802_11_KEY.KeyLength`, but copied only one byte for every non-32-byte key, without checking the 64-byte `KeyMaterial` capacity. Commit `bcf3417d882374e4c02c4dfa24edae34ca16efda` now accepts non-null receive keys only when length is 1..64 and copies the complete key. This retains short dynamic-WEP keys (including 5 and 13 bytes), rather than imposing an unjustified 32-byte-only restriction.
- Combining WPA send/receive halves now requires non-null pointers and exactly 32 bytes per half. Regression coverage checks receive lengths 1, 5, 13, 32 and 64; rejects zero, 65, null pointer and zero capacity; and tests incomplete/invalid pairs.
- `Ap_free_sta()` now cancels `Ap_handle_session_timer` using the exact `(apd, sta)` timeout context before station hash/list removal and freeing. This prevents a registered callback from dereferencing freed station state.
- `Ap_handle_session_timer()` now frees its allocated deauthentication frame when the driver `RT_ioctl()` fails. The 802.1x source contract checks both lifetime fixes.
- `decrypt_ms_key()` / `Radius_msg_get_ms_keys()` now validate the request authenticator and shared-secret pointer/length, support a null pointer only for the zero-length secret (normalized before MD5), require RFC 2548 salt and ciphertext framing, reject empty keys or more than 15 padding octets, and guard malformed VSA attribute-array metadata. A GNU89 Werror ASan/UBSan regression and production source contract were added. Review exact-head Actions for this commit; if green, move to a distinct high-priority userland stability task rather than continuing 802.1x polishing. Preserve valid short WEP receive keys.

## Verification boundary

Exact-head GitHub Actions evidence:

- 802.1x workflow on `d3c371528c154d7de456b67c6354cd0f300a362c`: [run #48376369867](https://github.com/Arlene206/padavan-4.4-2/actions/runs/48376369867), completed/success. GNU89 Werror host policy tests with ASan/UBSan and the 802.1x production source contract passed.
- MPPE decrypt-input, salt and plaintext-padding policy test plus updated source checker are added in this commit; exact-head 802.1x Actions and related push checks are pending at commit creation.
- Process lifecycle inventory and the relevant MiniUPnP suites on the same SHA completed/success (run IDs #48376370045, #48376369863, #48376369808, #48376369745, #48376369685, #48376369711 and #48376369721).
- AI handoff documentation contract on this SHA is [run #48376369729](https://github.com/Arlene206/padavan-4.4-2/actions/runs/48376369729), in progress at checkpoint creation. The two preceding exact-head runs, #48375754735 on `ee636bf` and #48376157383 on `d7c2ed9`, failed for the same identified canonical-record defect: `SESSION_HANDOFF.md` did not contain the required mandatory end-of-session checkpoint wording and structural headings. This checkpoint corrects the handoff; inspect the new exact-head AI run.
- HTTPD Authentication/Security (#48376369824), NVRAM transaction audit (#48376369787) and XY-C1 Firmware Validation (#48376369855) were in progress at the last query. Do not mark them PASS without checking their exact-head outcomes.
- The early MPPE production/test run failed because the standalone regression omitted a declaration for `memset`; `a829e1f` replaced it with explicit field assignments. The subsequent run failed in the stale checker assertion for the removed receive-key guard; `ee636bf` aligned the checker, and the later exact-head 802.1x run passed. Do not count those failed predecessor runs as successful.

Evidence is L1/L2 source review, host policy tests and exact-head Actions only. No MIPS/uClibc full firmware/TRX artifact PASS is established for this product-source SHA, and no physical router boot or station authentication (L4) is claimed.

## Exact first action for the next GPT

1. Inspect Actions for this MPPE decrypt hardening commit on its exact main SHA. Require the 802.1x host regression/source-contract workflow to PASS; investigate the first failing job log if not. Check any other triggered exact-head workflows independently.
2. If validation is green, rotate to the next distinct high-priority userland stability item in `REFACTOR_ROADMAP.md`; do not keep polishing 802.1x while a more important unaudited module is due. Complete the file-by-file comparison of closed legacy PR #1 before porting any still-valid missing AliDDNS behavior directly to main.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before ending, compare live main, the active source/test baseline, relevant exact-head Actions, validation boundary, blockers and the exact first action with this file. If everything remains accurate, leave it untouched and create no no-op commit. Record only material changes. Never claim tests, target builds, artifacts or hardware checks that were not actually performed.

# Cross-session execution mandate

- Continue the same engineering task across GPT conversations using GitHub as the durable project state; recover once, then execute rather than repeating completed audits.
- Keep one logical slice in one atomic main commit: create all blobs, one complete tree and one commit, then use a non-forced compare-and-swap update with the expected parent SHA.
- Before context exhaustion, finish the safe current slice or leave an exact resumable checkpoint with the next source-level action, main SHA, tests, exact-head Actions state and remaining validation boundary.
- Do not ask the user what to do next; preserve the current engineering objective and continue with the next highest-priority independent task when a relevant check is pending.

## Working constraints

- Only `main` is authorized for development, commits and Actions validation. No development branches or PR-based validation.
- For a multi-file logical slice, create every blob, one complete tree, one commit and one non-forced main update with `expected_sha` set to the parent. Re-fetch main before each write; if it moves, inspect and rebuild against the new head. Never force-push.
- A relevant failed exact-head push check must be triaged. A pending check does not block independent work; record its exact run/SHA and continue.
- Preserve GNU89/toolchain, ABI, protocol, security and configuration compatibility. Host ASan/UBSan does not establish target or hardware behavior.
- Update `dev_log.md`, `SESSION_HANDOFF.md` and `REFACTOR_ROADMAP.md` only for facts that materially changed and belong in each record. Preserve historical archives.

