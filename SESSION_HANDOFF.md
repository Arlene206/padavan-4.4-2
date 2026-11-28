## Current repository state

- Repository: Arlene206/padavan-4.4-2; active branch: main. Main HEAD at this handoff: 3485a58681667a7b48d84179141731ce32c2ea25. Production/source baseline: a3d886abb7a8283c54f7d4af86208e4d38de9c01; descendants 94eade28 and 3485a586 change only handoff/log documentation. Always fetch the live branch/tree before the next write.
- Frozen archive branch backup/pre-plugin-overhaul-2026-11-14 remains at 72f4f157a084f8184b9597ca5bf334b8080e5807; read-only.
- PR #1 remains closed and unmerged. Do not revive it or change the backup branch.
- WAN DHCP retry-intent fix is in d3f2df55 and descendants through c1cf294e. NVRAM profile restore allowlist fix is in ece26900, corrected in cc4a1f0e, and included in the complete current tree a3d886ab.
- QMI/WMS parser hardening and SmartDNS redirect reconciliation are earlier completed slices; do not repeat those source audits without new evidence.

## Active task

- NVRAM profile restore previously matched table defaults with strstr(), allowing unrelated names containing a table key to enter the restore allowlist. The matcher now accepts only an exact table key or an exact prefix followed exclusively by decimal digits. Regression cases reject leading/trailing substring matches, malformed suffixes, signs, spaces and null inputs.
- WAN DHCP bound callbacks now latch all retry dimensions before changing the interface/routes. If preflight marker publication fails, the callback aborts before network mutation; successful application later publishes actual results.
- The first NVRAM implementation commit had an over-escaped C NUL literal and its exact-SHA compile check failed. This was diagnosed from Actions, corrected, and the complete repository tree was restored in a descendant commit. The corrected source is what main currently contains. Exact AI documentation validation passed after changing the atomic-commit rule to the validator's required lowercase wording; run #46170541291 is SUCCESS on 3485a586.
- During that recovery, the intermediate cc4a1f0e tree omitted the base tree. It was immediately repaired by a3d886ab, whose tree was rebuilt from the full pre-change tree with only the two corrected file blobs overlaid. Compare ece26900...a3d886ab confirms only scripts/check_nvram_transaction_boundary.py and trunk/user/nvram/src/nvram_cli_policy.h differ; the root tree and executable mode of trunk/user/uqmi/data/gen-code.pl were verified present. Do not repeat or conceal this recovery.

## Exact-head Actions checkpoint

- Current source SHA a3d886abb7a8283c54f7d4af86208e4d38de9c01:
  - NVRAM transaction boundary #46169863993: SUCCESS, including the checked-get CLI compilation and new table-key allowlist regression.
  - NVRAM profile file durability #46169863880: SUCCESS.
  - HTTPD Authentication/Security #46169863888: SUCCESS.
  - USB modem WDM/NDIS and QMI/WMS suite #46169862694: SUCCESS; all QMI parser, frame, response-arena, credential, WDS/WMS/NAS and command-queue steps passed.
  - WAN DHCP callback #46169862583: SUCCESS.
  - Process lifecycle inventory #46169862509: SUCCESS.
  - AI handoff contract #46169862597: SUCCESS on source SHA a3d886ab; latest exact-doc rerun #46170541291: SUCCESS on documentation SHA 3485a586.
  - XY-C1 Firmware Validation #46169863881: IN_PROGRESS at last poll. All firmware prerequisites/host checks passed; Build XY-C1 was running; TRX verification and artifact upload were still pending. Do not claim L3 until all three complete successfully on this SHA.
- Additional earlier exact source checks: WAN-fix XY-C1 run #46168950571 SUCCESS, including Build XY-C1, TRX and artifact upload; SmartDNS-source XY-C1 run #46167232588 SUCCESS. DNSMasq lifecycle #46167655699 and AI handoff #46167655697 both SUCCESS on descendant 9e6c3df539604df9ac41905486b50a9c39724370.
- The initial NVRAM attempt failed in NVRAM transaction #46169563996 and HTTPD #46169564038 due the malformed C character literal; those are superseded by the corrected current-SHA SUCCESS results above.

## Verification boundary

- L1: NVRAM restore substring-allowlist bypass fixed; WAN retry intent latched before network state changes.
- L2: exact-head NVRAM transaction/profile, HTTPD security, WAN DHCP, USB modem/QMI/WMS, process inventory and AI-handoff regressions PASS on a3d886ab.
- L3: XY-C1 Build/TRX/artifact for a3d886ab still PENDING at last check; the older WAN-source and SmartDNS-source firmware checkpoints passed on their exact SHAs.
- L4: physical-router WAN/DHCP transitions, modem traffic and live SmartDNS DNS traffic remain NOT VERIFIED. This session used GitHub connector/API only; no local checkout/build was run.

## Exact first action for the next GPT

1. Poll XY-C1 run #46169863881 for a3d886abb7a8283c54f7d4af86208e4d38de9c01. Require Build XY-C1, Verify TRX output, and artifact upload all SUCCESS before recording L3. If it fails, inspect the failing step/log and repair; do not inherit a stale result.
2. Then continue a fresh, evidence-based stability/security source slice across Padavan userland. The LAN DHCP leasefail/renew/NAK/deconfig follow-up remains a candidate only after proving a concrete state-transition defect; the advisory leasefail behavior was previously intentional and should not be changed speculatively.
3. Do not repeat the completed NVRAM/QMI/WMS/SmartDNS/WAN fixes absent new regression evidence. Continue other independent work while Actions are pending.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before ending, inspect live refs, current main, exact-head Actions, verification limits and the first action. If the handoff facts are still accurate, do not create a no-op commit.

## Cross-session execution mandate

Before context exhaustion, finish the current bounded source slice, commit atomically, inspect Actions for that exact SHA, and leave the next GPT an accurate first action.

- The mandatory execution rule is one atomic main commit per logical task: create all blobs, one complete Git tree and one commit, then update main with force:false and the expected parent SHA. Always provide base_tree_sha; preserve executable file modes.
- PASS continues; FAIL requires causal diagnosis and repair; PENDING permits independent work without waiting.
- Never fabricate tests, commits, Build/TRX/artifact results or physical-device checks. L4 remains NOT VERIFIED without hardware evidence.
