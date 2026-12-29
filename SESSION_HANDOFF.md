## 2026-12-29 continuation checkpoint — wireless and PID 1 regression repairs

## Current repository state

- Production fixes: `a5a1481b923a222265fd33bd75d41432bfb7491e` restores errno around PID 1 `start_lan()` logging and feeds the failure into first-error boot aggregation; `d09260ecb80a51c4eb5d9b75eff45f7626c14a3b` preserves watchdog NTP refresh errno across logged aborts and the final `ntpd` diagnostic; `65364afbb103b91cbb57d007c3def9a24bbf76c7` restores errno after eight logged wireless AP startup preflight failures.
- Test/doc repairs: `8272ca206995dc591e3319eb2b550a023accbb43` fixes LAN checker assert style; `e7faa7ff5c30d560a4215e27bf3577a1690a14b1` brings Roadmap under the unchanged 128 KiB cap; `f3907fe806ced60a2698852c76495f4d95e685b9` restores mandatory handoff-checkpoint text.
- Exact d092 watchdog signal/lifecycle #52476802407 PASS and the d092 AI handoff, DNSMasq, AP/router mode, HTTPD Auth/daemon, MiniUPnP, UDP, NFQUEUE, network/lease, select bounds, 802.1x and timezone NVRAM checks PASS. Process inventory #52476802397 and NVRAM audit #52476802336 also completed PASS. XY-C1 #52476802331 and Wireless DBDC build #52476802301 were still in progress at last poll; do not claim L3.
- Wireless radio state #52477381204 on `65364af` FAILED only in the new Python checker: source was whitespace-compacted but diagnostic lookup was not. Its C policy/sanitizer tests and preceding source assertions passed. This commit normalizes the expected text.
- Process lifecycle #52476802299 on `d09260e` FAILED at a stale inline assertion expecting the old LAN caller signature and errno-unaware aggregator. This commit updates the source contract to validate the current errno-aware PID 1 implementation; the old test did not reflect the production change.
- Frozen branch `backup/pre-plugin-overhaul-2026-11-14` remains immutable at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify/delete it. Do not develop on auxiliary `work/*` refs.

## Active task

Verify the corrected Wireless radio state checker and Process lifecycle source contract on their exact new SHAs. Inspect and repair any remaining source-checker or C regression failures. Poll the d092 XY-C1 and Wireless DBDC builds; continue a separate P1 production task while pending checks execute.

## Verification boundary

- NTP refresh fix on d092 is verified by exact-SHA watchdog run #52476802407 PASS. Wireless production fix on 65364 requires its corrected exact-head Wireless radio state workflow to PASS.
- LAN caller production fix is at a5a1481; d092 process regression failed on its outdated expected source shape and is being corrected. The updated process workflow must pass on its own exact SHA.
- L3 requires same-SHA firmware Build, TRX verification and artifact upload PASS. Historical L3 evidence does not transfer. Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live `main`, inspect exact-head Wireless radio state and Process lifecycle runs for this checker repair, and fix any remaining failure from its log. Poll d092 XY-C1 and Wireless DBDC cross-build. Continue another separately confirmed P1 source slice if checks are pending; do not wait. Startup recovery has already been completed once; do not repeat it or touch the frozen backup branch.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and exact-head Actions before ending. Record material changes to CI conclusions, the engineering baseline, active task, validation boundary and exact first action. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

One logical task, one atomic main commit: use Git data APIs to create all blobs, one tree and one commit, then update `main` with non-forced compare-and-swap against the expected parent SHA. Before context exhaustion, finish the safe source/test slice, inspect its exact-SHA Actions, and update this handoff when material facts change. Never force-push or expose partial multi-file commits. Do not ask the user what to do next.
