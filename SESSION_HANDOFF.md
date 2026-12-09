# SESSION HANDOFF — Padavan 4.4

Updated: 2026-12-09 (America/New_York)

## Startup state

- Repository: https://github.com/Arlene206/padavan-4.4-2
- Main head: `0bb2e925f95c1a141c5a5e5a7da8734b437f55b0`
- Latest main commit: fix(802.1x): correlate RADIUS replies with stations and BSS
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Do not rewrite or move this branch.
- The startup restore for this session is complete. Do not repeat broad startup audits unless the branch head or handoff changes materially.

## Work completed in this development session

The primary active workstream was 802.1x / RADIUS reliability and fail-closed behavior. Main now contains the following fixes and regression coverage (with interleaved independent commits also present):

- RADIUS message finalization validates the complete 16-bit wire length before appending the optional Message-Authenticator, checks append failure, and prevents transmission of an unfinished packet.
- RADIUS attribute-buffer growth captures validated offsets before realloc and reconstructs pointers from the new base. Offset validation avoids undefined pointer subtraction and uses uintptr_t bounds.
- RADIUS response authentication always checks the Response-Authenticator. Message-Authenticator is optional only where permitted; EAP-bearing responses require it, and present values are checked for uniqueness, exact length and HMAC.
- RADIUS server failover no longer loops with sleep() inside an eloop callback. Active-server state changes only after UDP connect succeeds; timer re-arm failure flushes otherwise stranded queued requests.
- Response handling does not acknowledge/free a pending RADIUS request merely because an unauthenticated datagram guessed its Identifier. The request is detached while handlers run, consumed only on PROCESSED/QUEUED, and requeued on UNKNOWN.
- MULTIPLE_RADIUS responses are bound to the expected BSS request socket / ApIdx; retry queue counts use saturating decrement logic.
- RADIUS User-Password input validation rejects invalid message/data/secret pointer combinations before memory copies or MD5.
- MPPE key debug output no longer reads a fixed 24 bytes from potentially shorter decrypted keys and no longer writes PMK bytes into logs. Both ioctl-error exits release the decrypted key buffers.
- Source-level invariants and focused GNU89 Werror ASan/UBSan C policy regressions were added to the 802.1x workflow. Earlier exact-head 802.1x runs confirmed PASS for the RADIUS finalization, Response-Authenticator, pointer-offset and failover slices. Latest MPPE key-log/cleanup checker fix is the current top-of-tree validation target.

## Exact-head Actions status

The following is the Actions state returned for `0bb2e925f95c1a141c5a5e5a7da8734b437f55b0` at handoff generation time:
- No push-triggered workflow run was returned for this exact SHA at handoff time.

Interpret states literally: completed/success is PASS; completed/failure is FAIL and must be investigated from the failing job logs; queued/in_progress is PENDING. A workflow absent from the returned list is not proof of PASS. Do not claim physical-router validation from hosted CI.

## First task for the next session

1. Check the exact-main SHA above and this handoff commit's 802.1x workflow. Confirm the MPPE key source-checker now visits both early ioctl error returns and verifies `free(keys->send)`, `free(keys->recv)`, and `free(keys)` before each return. Fix any real CI failure in a small test-only commit; then continue with a focused RADIUS/EAPOL source task.
2. Review the MPPE decryptor/caller contract for accepted key lengths and ownership. Preserve legacy WEP compatibility; do not impose a new 32-byte-only restriction without proving the driver/protocol contract.
3. Keep main updates atomic: fetch the live SHA, create all blobs, one full tree, one commit, then update main non-force with expected_sha. Never force-push.

## Validation boundaries

- GitHub Actions and host-side ASan/UBSan policy tests are L2/L3 evidence only. Physical XY-C1 hardware / actual router boot and 802.1x station authentication are not claimed unless a fresh device run is recorded.
- If a workflow is PENDING, proceed with independent work; do not wait idle. If FAIL, inspect exact job logs, fix the cause, and rerun against the new SHA.
- Preserve firmware/toolchain compatibility (GNU89 where existing CI requires it), wire-protocol behavior, security invariants, and targeted regression coverage.
- Keep `dev_log.md` and this file factual. Do not duplicate already completed audits or claim tests that were not run.

