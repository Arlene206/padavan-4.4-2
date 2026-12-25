# SESSION HANDOFF — 2026-12-25

## Latest checkpoint — Repair the DHCP lease-duration checker false negative

- Production fix: `3a9b067943cfad7616dcc9e6613302b723dd6fb6` (direct child of `8fc3e0ec53e487c732c62001799effd58bb8019a`) corrected `udhcpc_renew()` so omitted DHCP option 51 publishes BusyBox's effective 3600-second default instead of preserving stale `wanN_lease`; malformed present values now fail closed through the shared duration helper.
- Exact WAN DHCP callback run `51711627853` on `3a9b067...` failed only in `scripts/check_wan_dhcp_lease_duration.py:64`: the checker compacted whitespace but asserted the spaced token `return nvram_status;`. The C policy tests, WAN interface bounds, USB modem identity, LAN DHCP policies and preceding checker steps passed. `SESSION_HANDOFF` AI contract run `51711627938` on `3a9b067...` passed. This commit corrects only the checker token to `returnnvram_status;`; new exact-SHA validation remains pending.
- The new DHCP C test already verifies absent option 51 -> 3600 seconds and malformed values -> `EINVAL`. The corrected checker validates both initial bound and fast-renew paths and the grouped lease-state publication order.
- XY-C1 firmware run `51711628050` on production source SHA `3a9b067...` was still in progress at last poll (dependency installation; Build/TRX/artifact pending). It must not be called L3 until all three final gates pass on that SHA. Older run `51710420697` belongs to `1c109457...` and cannot certify `3a9b067...`.

# Cross-session execution mandate

Continue autonomous work across ChatGPT conversations. Preserve main's live advancement, use Git data APIs to create complete blobs, one tree, one commit, and update main using non-forced compare-and-swap. Never modify the frozen backup branch. Make one atomic main commit for each logical code or validation fix. Before context exhaustion, finish a safe slice, validate it, and leave an accurate next action.

## Current repository state

- The frozen backup branch `backup/pre-plugin-overhaul-2026-11-14` remains read-only and was last confirmed at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Do not update or force-push it.
- Main source checkpoint `3a9b067943cfad7616dcc9e6613302b723dd6fb6` contains the DHCP fast-renew correction; THIS COMMIT is its direct checker/docs child. The previous docs-only checkpoint `8fc3e0e` restored the AI validator contract. Re-fetch live main before any further write.
- Startup protocol has already been restored once during this continuous workflow. Re-fetch main and backup at session start; do not repeat completed audits.
- All Git writes must use complete blobs, one full tree and one commit, then `update_ref(force=false, expected_sha=<live main>)`.

## Active task

1. Fetch exact-head WAN DHCP callback Actions for THIS COMMIT and confirm the compacted return-token correction passes with the policy C test. Inspect the run log if it fails.
2. Poll XY-C1 run `51711628050` for production source SHA `3a9b067943cfad7616dcc9e6613302b723dd6fb6`; separately require Build, TRX verification and artifact upload success before L3. Continue independent work while pending.
3. The older XY-C1 `51710420697` on `1c109457...` remains a separate source build and must not certify the newer SHA.
4. Continue a distinct caller-backed P1 service lifecycle or network/router-state issue from the live roadmap; do not reopen the closed wireless rollback or L2TP audits without new evidence.

## Verification boundary

- Source SHA `1c109457ee20c0348849998d82e3e110679104bc`: VPN lifecycle `51710420680` PASS; Process lifecycle inventory `51710420720` PASS; Process inventory/fail-closed `51710420695` PASS; NVRAM boundary `51710420775` PASS; WAN route `51710420736` PASS; HTTPD security `51710420837` PASS; 802.1x event-loop `51710420706` PASS; checked consumers `51710421011` PASS; the MiniUPnP parser/datagram/select/NFQUEUE/SSDP suites also passed.
- AI handoff docs run `51710420874` failed on the abbreviated parent handoff. The repair commit `8fc3e0ec53e487c732c62001799effd58bb8019a` restored the required checkpoint contract; its AI handoff run `51710803460` completed SUCCESS, as did its MiniUPnP and 802.1x path suites.
- XY-C1 run `51710420697` on SHA `1c109457...` remained IN_PROGRESS at last poll: Build active, TRX and artifact pending. That older SHA result cannot certify a later source descendant.
- `3a9b067...` exact WAN DHCP callback run `51711627853` FAILED only on the checker whitespace mismatch described above; the corrected checker in THIS COMMIT needs exact-head rerun. Its exact AI handoff check `51711627938` passed. Exact XY-C1 `51711628050` was IN_PROGRESS at dependency installation; no Build/TRX/artifact completion yet. No local compiler, L3 or hardware L4 claim.
- No local compiler invocation, firmware artifact result, physical-router L4, or hardware test is claimed beyond exact Actions evidence. The full XY-C1 L3 gate requires Build, TRX verification, and artifact upload to succeed on one exact production source SHA; physical L4 remains separate.

## Exact first action for the next GPT

1. Re-fetch live main and frozen backup; confirm the frozen branch remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
2. Resolve THIS COMMIT and inspect its exact push-event WAN DHCP callback run; if it fails, fetch the exact job log before changing the checker again.
3. Poll XY-C1 `51711628050` on `3a9b067...`; require Build, TRX and upload all pass before L3. The older `51710420697` is not interchangeable.
4. Continue an independent P1 investigation while unrelated runs are pending; preserve atomic commits and non-forced expected-SHA updates.

## Mandatory handoff checkpoint

Mandatory handoff checkpoint: Every session MUST inspect the live repository state, main and frozen backup refs, relevant exact-head Actions, and the accuracy of this handoff before ending. The checkpoint is mandatory; a document edit is conditional. When a relevant exact-head Action changes from PENDING to PASS or FAIL, update the active task and verification boundary if that change affects the next action. If all checkpoint facts and the first action remain accurate, explicitly conclude the check with no file change and no commit.
