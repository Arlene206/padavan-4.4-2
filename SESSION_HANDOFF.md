# SESSION HANDOFF — 2026-12-25 (handoff contract repair)

# Cross-session execution mandate

Continue the same repository workstream across conversations. Do not repeat completed startup recovery or broad audits without new drift evidence. For every logical source/test task, modify source, test it, create all blobs and one complete Git tree, then publish one atomic main commit with the expected current main SHA as its sole parent and advance `main` using `force=false` and `expected_sha`. Check Actions for the exact commit SHA. PASS → continue; FAIL → inspect logs and fix; PENDING → work on an independent task instead of waiting. Never force-push or publish partial multi-file commits. Before context exhaustion, finish the active safe slice, commit and verify it, and leave an accurate handoff with the exact first next action.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Engineering/source baseline: `7669389c446c5f042cd79b04ef2e482de4d97599` — `fix(rc): fail closed on unknown router mode`.
- The immediate parent of this handoff-contract repair is `86316c36bee3f8e5c26406df84671260d7e32b10`. That later documentation checkpoint changed the section structure and accidentally dropped the mandatory validator phrases. This commit restores the required live handoff sections and end-of-session checkpoint.
- Protected backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; it remains untouched and must remain untouched.
- Startup/bootstrap recovery, protocol review and branch inventory have already been completed. Do not repeat broad recovery.

## Active task

### USB modem RAS dial-number and APN boundaries

- Six dynamic RAS consumers validate `modem_dialnum` as 1–32 ASCII digits, `*` or `#` before ATD/ATDT.
- Generic, TD-SCDMA and T0 require APNs to be 1–32 ASCII letters/digits/dot/hyphen. Sierra and NCM preserve legacy optional-empty behavior, while non-empty APNs use the same alphabet and 32-byte bound.
- The web UI validates the matching grammars; COMGT runtime checks remain the security boundary.
- COMGT pseudo-modem Actions `51792431888` on `554cd9389f2a2819a7710c84e4d5f623c5983180` passed the full dial/APN runtime suite, including Sierra/NCM empty APNs and invalid/boundary cases.

### Unknown router mode must not open wildcard listeners

- `init_router()` can deliberately continue with AP-safe bridge setup when `get_ap_mode_status()` fails, skipping the router WAN/firewall path. A plain AP-mode flag previously then granted the protected-listener AP exception even though mode and firewall state were unknown.
- `firewall_startup_policy_protected_listeners_boot_allowed_checked(ap_mode_read_status, is_ap_mode, firewall_startup_status)` now denies protected listeners when the AP/router-mode read fails; confirmed AP mode remains allowed without the router firewall, and confirmed router mode still requires firewall startup success.
- `rc.c` uses the checked policy and retains the mode-read error in boot status. GNU89 ASan/UBSan policy tests and the workflow source contract cover the unknown-mode fail-closed path.

## Verification boundary

### Latest documentation-check failure

- On exact SHA `86316c36bee3f8e5c26406df84671260d7e32b10`, AI handoff workflow `51793456143` failed with: `current handoff does not require an end-of-session accuracy checkpoint`. The job completed checkout and the validator itself; its failure was the missing required handoff section/phrase, not a source regression.
- Other path-filtered checks on `86316c36...` passed: MiniUPnP network/lease text input `51793456061`, 802.1x event loop/descriptor/RADIUS `51793456162`, SSDP M-SEARCH bounds `51793456116`, select descriptor bounds `51793456098`, MiniUPnP options parser `51793456083`, NFQUEUE/SSDP framing `51793456095`, and UDP datagram receive framing `51793456103`.
- This commit restores all exact handoff headings and the checkpoint language required by `scripts/check_ai_handoff_docs.py`. The new commit's exact-head AI workflow must still be checked; do not infer PASS from this source edit.

### Relevant source-SHA checks

- On source SHA `7669389c446c5f042cd79b04ef2e482de4d97599`, Firewall Startup Stability Regression `51793282680` PASS; AP/router mode checked-consumer regression `51793282615` PASS; Process lifecycle inventory `51793282672` PASS; Router mode NVRAM update failure `51793282556` PASS; Workflow File Size Guard `51793282686` PASS; AI handoff docs `51793282726` PASS.
- On that same `7669389c...` SHA, XY-C1 Firmware Validation `51793282701` was still in progress at the last check: Build XY-C1 in progress, TRX verification and artifact upload pending. Wireless DBDC production cross-build `51793282889` was also still in progress. Refresh both; do not wait before doing independent work.
- On modem source SHA `554cd9389f2a2819a7710c84e4d5f623c5983180`, the COMGT full regression `51792431888` PASS. XY-C1 run `51792431907` completed successfully with Build XY-C1, TRX output verification and artifact upload all successful on that same SHA; this is that commit's firmware build/artifact evidence only, not evidence for later source SHAs.
- Firmware L3 for any later source SHA requires Build, TRX verification and artifact upload all to PASS on that same exact production SHA. No physical-router/hardware L4 test has been performed.

## Exact first action for the next GPT

1. Verify the AI handoff documentation workflow for the latest handoff contract fix (run `51794147089` was the previous exact-head failure for missing the literal `Before context exhaustion`). The new SHA must pass the complete validator; inspect the exact job log and repair any remaining requirement in one atomic commit.
2. Refresh XY-C1 run `51793282701` and Wireless DBDC cross-build `51793282889` on `7669389c...`; for XY-C1 inspect Build, TRX output verification and artifact upload separately.
3. Continue with a distinct caller-backed P1 source defect, not another broad audit. The previously inspected PID1 signal/reap, service wait/lifecycle, RC startup status aggregation and wireless restart paths did not yield a new reproducible defect. Search narrowly for an observable source issue, implement its fix plus regression, and keep exact-SHA Actions moving.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and compare it with `SESSION_HANDOFF.md` before ending or handing off. Verify the engineering/source baseline, active task, relevant exact-head Actions, validation boundary, blockers, and the exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information: record it when it changes the active validation gate or next action. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit. If information is missing, stale or materially changed, update the handoff. Never create a no-op commit or claim a test, commit, build, firmware artifact or hardware check that was not actually performed.
