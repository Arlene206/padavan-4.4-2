# SESSION HANDOFF — 2026-12-25 (latest checkpoint: xl2tpd config framing)

> This checkpoint supersedes older notes below. The startup protocol and protected backup branch were already checked earlier in this workstream; do not repeat broad recovery/audits unless new evidence shows inconsistency.

## Git checkpoint

- Repository: `Arlene206/padavan-4.4-2`
- Source/test checkpoint before this handoff: `f6daf1fce63f97d2925e6bf78088b6a4401caca1`.
- This handoff is a documentation-only child of that checkpoint; resolve the live `main` ref before any source edit.
- Protected branch `backup/pre-plugin-overhaul-2026-11-14` remains untouched. Never write it or force-push.
- Changes in this session were published as complete Git trees and moved to `main` with `force:false` and `expected_sha`.

## Latest implemented source/test work

- `353ec7b322e0ed365b8bbac9b0ce15eb560f418f` and `6c5ffc9753195838516b97fc259f42c6506fa347`: bounded xl2tpd fixed-size string copies and corrected diagnostics.
- `8540ea4fa7964ae78ebee5ebce038d11b3472ca0` and `034237298b1b2c2304c2bade054c78432552d291`: hardened auth/LNS/LAC fixed fields and removed stack overflow/one-past-end access in abbreviated IPv4 range parsing; repaired the negative test fixture.
- `a21144832f6e739bf3389d31f3de987490f16ef4` and `b049525407d5268ce8dc212191964c5a5abc1022`: added bounded physical-line parsing for the primary xl2tpd config reader and corrected the leading-NUL test assertion.
- `5963852ed2b9776f6466a726ec1972cfacf3cf30`: applied the same bounded reader to live default-LNS reload parsing.
- `5651046e5767c05616e6ab0150e8a0e38ed17622`: preserved valid exact-capacity options followed immediately by a trailing comment; added boundary test.
- `f6daf1fce63f97d2925e6bf78088b6a4401caca1`: corrected that boundary test fixture to use actual C newline escapes. The production reader logic is the parent change; this commit fixes only the regression fixture and log.
- Other VPN/PPP source-contract and workflow updates are recorded in the archived checkpoints and commit history; do not recreate or duplicate them.

## Verification

- Local GNU89 `-Wall -Wextra -Werror` ASan/UBSan regressions previously passed for bounded string-copy and IPv4 suffix handling.
- The primary and live-reload config-line reader tests passed before the exact-capacity-comment test was added.
- Exact-head VPN run `51785611146` on `5651046e5767c05616e6ab0150e8a0e38ed17622` failed only because the new test fixture encoded literal backslash-n characters. That fixture was corrected in `f6daf1fce63f97d2925e6bf78088b6a4401caca1`; the descendant's exact-SHA results must be checked below before claiming a full PASS.
- Run 51785827868 — Process lifecycle inventory - f6daf1fce63f97d2925e6bf78088b6a4401caca1: success
- Run 51785827894 — AI handoff documentation contract: success
- Run 51785827840 — VPN server lifecycle stability regression: success
- Run 51785827913 — NVRAM transaction boundary audit: success
- Run 51785827900 — XY-C1 Firmware Validation: success
- A skipped/conditional XY-C1 job is not a firmware build: require completed Build XY-C1, TRX verification and artifact upload steps before claiming firmware validation.
- Physical-router runtime/L4 has not been established by host tests or Actions.

## First task for the next developer

Continue the modem local-control review, specifically the dial-number bounds and PPP options filename/path construction identified by the previous handoff. Start with `trunk/user/rc/src/usb_modem.c`, `scripts/check_modem_wan_start_status.py`, and the modem/PPP lifecycle tests; trace the actual dial-number source and all path callers before changing code. The RAS-start path currently uses small `call_file`/`call_path` buffers, so validate unit range and every `snprintf` result rather than assuming truncation is harmless. Add a focused helper/regression and wire it into the corresponding checker/workflow. Make one atomic source+test+checker/workflow commit, then inspect exact-SHA Actions.

Do not rerun completed startup recovery, do not ask the user what to do next, and keep the next slice focused.

---

## Archived checkpoint notes
