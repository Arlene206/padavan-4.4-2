# Cross-session execution mandate

## Current repository state

- Last verified live `main` before this checkpoint: `8d6ca4d5120e5be09ed819f33537eff5ac745f2b`. This checkpoint is one consolidated documentation commit on top; fetch live refs at takeover and do not chase this documentation commit with another SHA-only edit.
- Current product-source baseline: `9ff2de1288b121b2bd2ad6636b2932dcaa62a9a7` — `fix(wan): snapshot MAN gateway route policy coherently`. Commits after that baseline through the pre-checkpoint main are validation/source-contract-only; no additional product-source file changed.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`; preserve it byte-for-byte and read-only.
- Other historical `work/*` refs are not development targets. Continue only on `main`; never create a feature branch or force-push.
- No local checkout, target cross-toolchain or physical router was available. Remote Actions can perform host tests and XY-C1 builds; do not claim local target compilation or hardware validation.

## Active task

### MAN gateway route snapshot and its validation

- Production commit `9ff2de1288b121b2bd2ad6636b2932dcaa62a9a7` added `wan_man_gateway_route_snapshot_read()`. It copies MAN gateway, WAN address/netmask, DNS, WAN protocol, modem identity and DNS mode under one NVRAM transaction, then parses/resolves option state after the transaction. `add_man_gateway_routes()` consumes that snapshot and returns early when required endpoint fields cannot be read.
- Added/retained policy coverage for coherent MAN DNS-route option resolution in `wan_teardown_policy.h` and `tests/wan_teardown_policy.c`.
- The follow-up checker-only sequence corrected wrapped C-signature matching, imported the regex dependency, and aligned `check_wan_dns_read_status.py` and the inline WAN route workflow with the transaction-based implementation: `047cf98c5aea691ea2b38127ec76ede80a473f97`, `d97c3e8224312f916ff9de656e686cf75c5cf6f2`, `ce55648344997c83a30ba76b4696bd3760cbecd6`, `43e02791b103eb64abdc34daff40abec2cf10c81`, `10344c9589745ba7569c73be18c21baf50357273`, and `a78682f53f60c815d08fdb593267802d4f39b2fb`.
- The concurrent follow-up `8d6ca4d5120e5be09ed819f33537eff5ac745f2b` also aligned USB modem identity and process-lifecycle source contracts. Its diff is checker/workflow-only; preserve it.
- No additional product-source change was made in this validation/continuity slice.

### Current checkpoint task

The AI handoff documentation workflow is failing because the canonical handoff lacked the exact required phrase `Before context exhaustion`, and its recorded main SHA and next task were stale. This is a real CI/continuity defect, not a routine SHA refresh. This consolidated checkpoint repairs the handoff and records the validation milestone in `dev_log.md`; it does not change `REFACTOR_ROADMAP.md` or historical archives.

## Verification boundary

### Exact route-validation SHA

For `a78682f53f60c815d08fdb593267802d4f39b2fb`:
- PASS: WAN route operation status #53160465176. Its source-contract and host regression steps completed successfully, including MAN route snapshot and WAN DNS-mode assertions.
- PASS: workflow file-size guard #53160465237.
- FAIL: AI handoff documentation #53160465180 because this handoff did not contain `Before context exhaustion`; this checkpoint addresses that exact defect.
- XY-C1 Firmware Validation #53160465224 was still IN_PROGRESS at last poll. It is an ancestor SHA of the current main, although product source is unchanged after the `9ff2de...` baseline. Do not transfer an artifact result to another SHA or claim L3 before Build, TRX verification and upload have all passed together.

### Exact pre-checkpoint main SHA

For `8d6ca4d5120e5be09ed819f33537eff5ac745f2b`:
- PASS: USB modem WDM/NDIS physical identity #53160578216.
- PASS: Service lifecycle ESRCH race #53160578211.
- PASS: LLTD daemon lifecycle #53160578259.
- PASS: workflow file-size guard #53160578492.
- IN_PROGRESS at last poll: Process inventory/lifecycle #53160578251 and HTTPD security #53160578363.
- FAIL: AI handoff documentation #53160578176 for the same missing handoff phrase; expect a new exact-head run after this checkpoint.
- No completed XY-C1 Build/TRX/artifact result on this exact pre-checkpoint main SHA was observed. No physical-router L4 result is claimed.

## Exact first action for the next GPT

1. Fetch live `main` and the frozen backup. Inspect Actions attached to the actual post-checkpoint `main` SHA: verify the new AI handoff documentation run, then reconcile Process inventory #53160578251 and HTTPD #53160578363. For each result, use its exact `head_sha`; inspect complete logs for any failure.
2. Check whether XY-C1 run #53160465224 completed on `a78682f...`. Claim L3 only if Build, TRX verification and artifact upload all pass for one exact production-input SHA. No L4 claim without an actual router test.
3. Resume the roadmap's highest remaining P1 caller-backed RC/PID 1, process-lifecycle or network consistency defect. Do not repeat the already completed `get_wan_ifname()` review or reopen the MAN snapshot task absent new evidence. When a concrete defect is proven, change production source, add a deterministic regression and required workflow contract, test, then publish one atomic main commit.

## Continuous execution rules

- Before context exhaustion, finish the current safe implementation slice, verify its resulting SHA and Actions, and leave this handoff accurate. Do not start work that cannot be completed safely.
- Each logical multi-file change must use Git Data APIs to create all blobs, one complete tree, and one commit, then update `main` using the expected parent SHA with a non-forced compare-and-swap. One atomic main commit per logical slice. Preserve unchanged tree entries; never create partial per-file commits.
- PENDING is not a blocker for independent work. FAIL requires full-log diagnosis. Never claim unperformed tests, CI, firmware artifacts or hardware checks.
- Recover once, then execute. Do not ask the user what to do next or request repeated authorization. Preserve existing handoff/roadmap archives byte-for-byte; do not create routine snapshots or chase documentation-only SHAs.
