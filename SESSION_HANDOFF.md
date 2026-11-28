# Session Handoff

## 2026-11-28 — Bind network discovery replies to the queried endpoint

- Repository: `Arlene206/padavan-4.4-2`; continue on `main` only. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify it.
- Parent source SHA: `ca99caf48c5594545c8ad4889fccfa57756fb8a1`. This atomic commit binds ASUS IBOX and NBNS UDP responses to the exact queried peer; fetch the resulting main head before later writes.
- Preceding Networkmap snapshot-symlink correction `00cb9c3239b3ace33c68226cbc5080e442833845`: all five C/ASan/UBSan test steps passed; its Python gate failed only because new files were omitted from the PR path filter. The follow-up `ca99caf48c5594545c8ad4889fccfa57756fb8a1` added both PR paths; exact-SHA Networkmap #46200412079 and AI handoff #46200412040 both PASS.
- The prior RAETH RX ownership fix `3b07b2f56e4b648b6f81468e129b16b94c262813` had exact-SHA Switch CLI #46199616459 and AI #46199616450 PASS. XY-C1 #46200306991 was still building at ccache before Build/TRX/artifact; NVRAM audit #46200306935 was still performing the raw ioctl/API audit at last observation.
- The only fully proven same-SHA L3 checkpoint remains `9a89a0dd330593e611fe0a6086195bfd04d608bc` (Build + TRX + artifact `15283731502`). Do not transfer L3 to later SHAs.

## Current repository state

- ASUS discovery in `trunk/user/networkmap/src/function.c` previously called `recv()` on a wildcard-bound UDP socket and trusted any response with an IBOX-shaped header, allowing another LAN host to spoof the queried ASUS device identity.
- NBNS already used `recvfrom()`, but checked only the source IP and omitted source service-port validation.
- Both protocols now capture the peer address and use `networkmap_discovery_peer_matches()` to require a complete IPv4 sockaddr, exact queried IPv4 address and exact destination service port before inspecting response fields or applying device metadata.
- `networkmap_peer_policy.h` and its GNU89 host test cover accepted peers, foreign addresses, wrong ports/families, malformed sockaddr lengths and NULL inputs. `scripts/check_networkmap_signals.py` verifies both production receive paths and new test inventory; `networkmap-signal-stability.yml` compiles/runs the new ASan/UBSan test and includes both paths in push and pull-request filters.
- The immediately preceding symlink-safe output work is verified on exact SHA `ca99caf48c5594545c8ad4889fccfa57756fb8a1`: Networkmap #46200412079 PASS and AI handoff #46200412040 PASS. The new source SHA requires its own reruns.
- Root `dev_log.md` has 79 newest-first dated entries, below the 120-entry rotation threshold. The Networkmap roadmap row is updated.

## Active task

- Validate this exact commit through Networkmap signal/stability, AI handoff, Process lifecycle/inventory and XY-C1 Firmware Validation; inspect only runs whose `head_sha` exactly matches the new commit.
- If the peer test or source contract fails, inspect the job log and correct the implementation/assertion without weakening address-and-port binding.
- If XY-C1 is pending, continue an independent source task; do not claim L3 until Build, TRX verification and artifact upload all pass on this same SHA.
- Afterwards choose a distinct stability/security defect outside the recently completed Networkmap peer/output paths, RAETH RX/QDMA, LAN DHCP, SmartDNS, AdGuardHome and process-identity slices.

## Verification boundary

- L1: production code, peer policy/test, source contract and workflow integration are committed here; exact-SHA results must be fetched.
- L2: the preceding ca99 SHA passed Networkmap and AI handoff; 00cb9's C tests passed but its source filter contract failed and was corrected on ca99.
- L3: only `9a89a0dd330593e611fe0a6086195bfd04d608bc` has full same-SHA Build + TRX + artifact PASS.
- L4: no physical LAN spoofing test, target firmware runtime test or router-side capture is claimed.

## Exact first action for the next GPT

1. Fetch live `main` and exact-SHA Actions for this peer-binding commit; inspect Networkmap, AI, Process and XY-C1 conclusions.
2. Diagnose any actual FAIL from the relevant job logs; PENDING firmware does not block independent work.
3. Continue the next distinct security/stability defect, then refresh this handoff with exact SHA and verified statuses.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state and compare it with this handoff. Verify source baseline, active task, exact-head Actions, validation boundary, blockers and exact first action. If those facts are already accurate, do not make a documentation-only commit.

## Cross-session execution mandate

The execution rule is one atomic main commit per logical task: create all changed blobs, one complete Git tree and one commit, then update main with force:false and the expected parent SHA. Never publish partial per-file commits. Preserve the frozen backup and executable file modes.

Before context exhaustion, finish a safe bounded source slice, publish the atomic commit, inspect Actions for that exact SHA and leave the next GPT an accurate first action. PASS continues; FAIL requires causal diagnosis and repair; PENDING permits independent work without waiting. Never fabricate tests, commits, Actions results, firmware artifacts, target builds or physical-device checks.
