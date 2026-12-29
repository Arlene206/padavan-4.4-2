## 2026-12-29 continuation checkpoint — wireless AP startup errno

## Current repository state

- Production fixes: `a5a1481b923a222265fd33bd75d41432bfb7491e` restores errno around PID 1 `start_lan()` logging and feeds the failure into first-error boot aggregation; `d09260ecb80a51c4eb5d9b75eff45f7626c14a3b` preserves NTP refresh errno across all logged abort paths and the final `ntpd` diagnostic.
- Test/doc repairs: `8272ca206995dc591e3319eb2b550a023accbb43` fixes the LAN bridge checker to use native `assert`; `e7faa7ff5c30d560a4215e27bf3577a1690a14b1` reduces the roadmap below the unchanged 128 KiB limit; `f3907fe806ced60a2698852c76495f4d95e685b9` restores the mandatory checkpoint contract.
- Exact d092 Actions watchdog signal/lifecycle #52476802407 PASS (includes NTP stop/start and GNU89 sanitizer/source checks); AI handoff docs #52476802343 PASS; DNSMasq lifecycle #52476802256 PASS; AP/router mode #52476802282 PASS; HTTPD Auth/Security #52476802308 and daemon lifecycle #52476802340 PASS; MiniUPnP M-SEARCH #52476802490, UDP #52476802353, NFQUEUE #52476802326, options parser #52476802297, network/lease #52476802378, select bounds #52476802462 PASS; 802.1x #52476802385 and timezone NVRAM #52476802355 PASS. At last poll XY-C1 #52476802331, Process inventory #52476802397 and lifecycle #52476802299, Wireless DBDC build #52476802301, and NVRAM audit #52476802336 were still running. Poll them without waiting.
- New production slice: 5GHz/2.4GHz AP startup preflight in `start_wifi_ap_wl_internal()`/`start_wifi_ap_rt_internal()` assigned `errno` before `logmessage()` then returned negative errno-style values. Logging could clobber that cause before the caller observed the return. The current commit restores each of eight checked preflight causes after the diagnostic. `scripts/check_wireless_radio_control_error.py` asserts every log/restore/negative-return sequence.
- `.github/workflows/wireless-radio-state.yml` already path-filters `net_wifi.c` and runs the extended source checker plus radio policy regressions; no workflow edit needed. The common `rc_service_lifecycle_restore_errno()` diagnostic behavior is already exercised by `tests/service_start_status.c`.
- Frozen branch `backup/pre-plugin-overhaul-2026-11-14` remains immutable at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify/delete it. Do not develop on auxiliary `work/*` refs.

## Active task

Verify the eight wireless AP startup errno-restoration gates on exact-SHA Actions. Inspect the wireless radio state source checker and C policy suite; fix any test or workflow failure. Continue an independent P1 source defect while unrelated checks are pending.

## Verification boundary

- The NTP refresh fix on d092 is verified by exact-SHA watchdog signal/lifecycle run #52476802407 PASS. That PASS does not validate this newer `net_wifi.c` change.
- The wireless source/test slice must pass its own exact-head workflow. The firmware L3 threshold still requires same-SHA Build, TRX verification and artifact upload PASS. Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live `main`, inspect the exact-SHA Wireless radio state run for the AP startup errno change, and repair any failing source assertion or GNU89 policy regression. Poll the d092 XY-C1, Process inventory/lifecycle, Wireless DBDC and NVRAM audit runs. Continue a different caller-backed P1 source task without waiting. Startup recovery has already been completed once; do not repeat it or touch the frozen backup branch.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and exact-head Actions before ending. Record material changes to CI conclusions, the engineering baseline, active task, validation boundary and exact first action. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

One logical task, one atomic main commit: use Git data APIs to create all blobs, one tree and one commit, then update `main` with non-forced compare-and-swap against the expected parent SHA. Before context exhaustion, finish the safe source/test slice, inspect its exact-SHA Actions, and update this handoff when material facts change. Never force-push or expose partial multi-file commits. Do not ask the user what to do next.
