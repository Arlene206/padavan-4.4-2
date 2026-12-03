# Current session handoff — 2026-12-03

# Cross-session execution mandate

Continue the same main-only engineering job. For each logical slice, create all required blobs and one complete Git tree, then create one atomic main commit. Advance main only with a non-forced compare-and-swap using the exact parent SHA. Never force-push, create branches or PRs, and never modify the frozen backup. Inspect Actions by exact head SHA. While an Action is pending, continue independent work.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Before context exhaustion, inspect live repository state, exact-head Actions, active task, validation limits, blockers and the precise first action for the next session.
If checkpoint facts and first action remain accurate, explicitly conclude the check with no file change and no commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`.
- Current main SHA: `489865e722c6d11bfa6d55b25ae636dff2200f45` (`test(init): align MDEV deferred retry contract`). Always refresh live main and expected parent immediately before the next write.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable. Legacy PR #1 remains closed/unmerged; do not resume it.
- Current product source includes PID 1 SIGUSR1 fail-closed change at `67218c29a15e98cf6a9b81f1e4a1f4410486fbc6`. Descendant commits `6749608`, `c4755ea`, `008dcb9`, `07d9dee`, and `489865e` changed checker/workflow/handoff files only, not firmware source.
- L3 is verified for product-source SHA `67218c29a15e98cf6a9b81f1e4a1f4410486fbc6` by XY-C1 run #47170529315: Build XY-C1, TRX verification and artifact upload all PASS. Artifact `XY-C1-firmware-67218c29a15e98cf6a9b81f1e4a1f4410486fbc6` was available and nonexpired. This does not prove physical-router L4.
- Physical-router L4 remains NOT VERIFIED.

## Active completed slice

### PID 1 SIGUSR1 fail-closed initialization

- PID 1 blocks SIGUSR1 before installing handlers, captures the SIGUSR1 handler-install result independently, and only unblocks when both block and handler installation succeeded. Deferred MDEV retry alarm scheduling is gated on successful signal setup.
- Regression coverage includes success, handler failure, block failure and combined failure. The production policy tests compile under GNU89 with ASan/UBSan in MDEV Actions.
- Source commit: `67218c29a15e98cf6a9b81f1e4a1f4410486fbc6`. Checker integrations and follow-ups: `674960819ea0332a78d47e7498f8a35cd7dfc4b1`, `c4755ea7f163010edfc1b4e56902b0df797aeedb`, `008dcb9822bd55cfe519055dab6b4098e89e9652`, `07d9deeae90ae67974797b52ecbabd2b2e69adc4`, `489865e722c6d11bfa6d55b25ae636dff2200f45`.

## Verification boundary

- Current-head MDEV run #47172767060 on `489865e` completed SUCCESS.
- Current-head XY-C1 workflow #47172767071 completed SUCCESS; its Build/TRX/upload steps were SKIPPED because this head changed checker/workflow/documentation paths, not product sources. The full product-source validation is the successful #47170529315 run on SHA `67218c`.
- Other current-head runs on `489865e` completed SUCCESS: MiniUPnP NFQUEUE/UDP/select, 802.1x event-loop safety, AI handoff documentation and workflow size guard.
- Follow-up validations on their exact relevant checker heads also completed SUCCESS: Process #47172447214 and HTTPD #47172447386 on `07d9dee`; NVRAM transaction-boundary #47171875870 on `c4755ea`.
- No local checkout/build or physical device was available in this execution. Do not claim local compilation or L4.

## Current investigation and next task

- Reviewed the current `init_router()` boot status aggregation, `init_bridge()` operation/status recording and switch-WAN readiness gate, `start_services_once()` service status aggregation, `init_ipv6()` global configuration result aggregation, and the DNSMasq guards in `full_restart_ipv6()`. The DNSMasq start helper itself checks process presence and refuses to start when state is UNKNOWN/RUNNING. No new source defect was sufficiently established in that pass.
- Next targeted task: trace `is_upnp_run()` used by `start_services_once()` before `start_upnp()`. Determine whether it has an error-aware RUNNING/ABSENT/UNKNOWN contract or collapses inventory/read errors into false. Trace `start_upnp()` as well; only change code if a real duplicate-start or fail-open path is proven, then add a policy regression and exact-head CI.

## Exact first action for the next GPT

Fetch the live main ref and current Actions for its exact SHA. Then locate and inspect the definition of `is_upnp_run()` and the `start_upnp()` start path (including process inventory helpers). Verify how UNKNOWN/probe errors are handled before any launch. If a defect is confirmed, implement a small source+test slice, run relevant checks, create one complete Git tree and one commit, then advance main with `force:false` and `expected_sha` set to the exact fetched parent. Keep the frozen backup unchanged and preserve the SIGUSR1 fail-closed invariants.

