# Session handoff — 2026-12-06 UTC

## Repository state

- Current main parent before this handoff update: `65f8a621620de088e711873a9a510fbedb6d3a14`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; untouched.
- This session added the WAN static-MAN MTU failure-state fix and repaired HTTPD CI source contracts that incorrectly expected literal file paths despite directory-glob triggers.
- No physical-router test was performed. Hardware L4 remains NOT VERIFIED.

## Completed source fix

- `8cb7a2c11c9c4c9c62bcf00eff1f29c66a2e93a0` (`fix(wan): publish MAN MTU failures in wanx status`) sets `man_err = 1` when the static MAN MTU ioctl fails. Previously the launch status recorded the failure, but the published `wanx_err` state could remain false.
- The regression covers both failure and success states and verifies that address and route setup still proceed after an MTU failure.
- Exact-SHA WAN route run #47589212830: SUCCESS; the “physical WAN initial MTU status and static override” step passed.

## Exact-head CI and firmware validation

- Current code-bearing production tree: `8cb7a2c11c9c4c9c62bcf00eff1f29c66a2e93a0`.
- Exact-SHA XY-C1 run #47589213043: SUCCESS. Production-input detector, `Build XY-C1`, TRX verification, and artifact upload all passed.
- Current CI-only head before this handoff update: `65f8a621620de088e711873a9a510fbedb6d3a14`.
- Compare confirms the nine commits from `8cb7a2c` to `65f8a62` changed only `.github/workflows/httpd-security.yml` and three HTTPD CI checker scripts; no production source changed after the successful XY-C1 build.
- Exact-SHA current-head HTTPD security run #47590475595: SUCCESS, including NFS inventory, shared NVRAM transaction, bounded stdio write and read regressions.
- Exact-SHA AI handoff contract #47590475628: SUCCESS.
- Exact-SHA workflow-size guard #47590475619: SUCCESS.

## CI repairs made in this session

- Restored a malformed HTTPD security workflow block and removed duplicate/corrupt fragments.
- Changed source-contract path checks to understand the actual workflow directory globs. Follow-up failures were each traced to stale exact-path assumptions (NVRAM, HTTPD request-line, netdev, trusted-interface, NFS, shared NVRAM, and stdio retry checks); the corresponding matchers were corrected without weakening the production assertions.
- Corrected a stale Makefile assertion that assumed fixed whitespace before `:=`.

## First task for the next session

Continue a source audit of wireless radio state transitions in `trunk/user/rc/src/net_wifi.c`. Trace every use of the legacy boolean `is_radio_on_wl()` / `is_radio_on_rt()` and verify that state-changing callers use the status-bearing `wireless_radio_power_status()` path rather than treating an UNKNOWN interface probe as “off”. Existing LED callers appear display-only; do not change them unless a real state-changing bypass is found. If a concrete defect exists, add a focused GNU89 regression and source contract, run the tests, make one atomic commit, and verify that commit’s Actions.

## Cross-session execution mandate

Use one complete Git tree/commit per logical task, then update `main` with a non-forced compare-and-swap using the exact expected parent SHA; one atomic main commit per multi-file slice. Never touch the frozen backup. Before context exhaustion, update this handoff with exact SHA, test and CI state.

## Mandatory handoff checkpoint

Before context exhaustion or every normal session end, compare live main, active task, exact-head Actions, validation boundary, blockers and the exact first action for the next GPT.