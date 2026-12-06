## Current repository state

- Active main parent for this AliDDNS lifecycle slice: `eede25a60aae20a18e6605ffe145a4ad7e2aa97f`. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only.
- Wireless manual radio/guest NVRAM setter-error reconciliation is complete. On exact SHA `eede25a60aae20a18e6605ffe145a4ad7e2aa97f`, Wireless #47666770866, AI docs #47666770897, HTTPD #47666770882, 802.1x #47666770936, NFQUEUE #47666770922, UDP #47666770904, select-bounds #47666770923 and workflow-size #47666770944 all PASS. XY-C1 #47666770941 succeeded as host-only: Build, TRX verification and artifact upload were SKIPPED because no firmware-source paths changed; this is not a new L3 result.
- Prior firmware L3 remains tied to exact product-source SHA `d1d1abbdbcb2368921c83f97a8aae5dfd417c186`, XY-C1 #47663976954, with Build/TRX/artifact all PASS. Physical-router L4 remains NOT VERIFIED.
- AliyunDrive WebDAV procfs lifecycle source at `a67b4cb0d1dba9899ea5fada914f25140d9b50d7` passed lifecycle #47642662402 and process inventory #47642662399; main is a descendant. It enumerates executable inode + UID + generation without comm filtering and skips kernel-thread/zombie entries before executable lookup.
- Legacy PR #1 is CLOSED/unmerged. Its 13 paths were reviewed against current main; its CA bootstrap and OpenSSL 3 EVP_MAC HMAC-SHA1 work was already ported by ancestor main commit `74b66ff960457379518d13c723c44a3515e6a228`, with all 13 paths touched in the superseding import. No valid missing code remains to port; old branch and PR remain untouched.
- Defect being fixed: `aliddns_get_status()` persisted a new config fingerprint before `aliddns_check()` closed the previous keeper. If close failed, later checks saw a matching fingerprint and stopped retrying the reconfiguration. `aliddns_check` also masked NVRAM read status.

## Active task

1. This commit separates fingerprint comparison from persistence; it persists only after `aliddns_close` succeeds in enabled and disabled reconfiguration paths, and propagates read/close/write statuses. Lifecycle tests cover close failure leaving the old fingerprint, failed NVRAM write blocking launch, and subsequent retry in close → write → start order.
2. Inspect exact-head AliDDNS lifecycle/transport workflow and source checker. Fix any causal failure without weakening behavior.
3. Inspect matching XY-C1 detector, Build, TRX and artifact stages for this source SHA. Require Build/TRX/artifact all PASS on the same SHA before claiming L3.
4. Continue an independent caller-backed reliability task while Actions are pending; do not touch the frozen backup or reopen PR #1.

## Verification boundary

- Parent `eede25a60aae20a18e6605ffe145a4ad7e2aa97f`: Wireless #47666770866, AI docs #47666770897, HTTPD #47666770882, 802.1x #47666770936, NFQUEUE #47666770922, UDP #47666770904, select #47666770923 and workflow-size #47666770944 PASS; XY-C1 #47666770941 host-only SUCCESS with firmware Build/TRX/artifact SKIPPED.
- This commit changes AliDDNS firmware shell source, its lifecycle test, source checker and roadmap. Exact-head AliDDNS Actions and product build are pending at publication.
- Prior AliDDNS lifecycle #47653083753 and target BusyBox mv `-T` #47654665763 passed on ancestors; fresh exact-head validation required.
- Firmware L3 is confirmed only on `d1d1abbdbcb2368921c83f97a8aae5dfd417c186` (#47663976954), not this source SHA. Physical-router L4 remains NOT VERIFIED.
- PR #1 preservation review is complete; main import ancestor `74b66ff960457379518d13c723c44a3515e6a228` contains the validated CA/HMAC work.

## Exact first action for the next GPT

Fetch live main and resolve THIS COMMIT. Inspect the exact-head AliDDNS signed API transport/lifecycle run and job logs, then matching XY-C1 input detection, Build, TRX and artifact-upload stages. Require all tests and firmware stages to pass on this exact source SHA; fix any first causal failure in another atomic main commit. Continue a separate caller-backed defect after validation starts.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform a handoff checkpoint before ending.
A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

Each logical task must be one atomic main commit: create all blobs, one complete Git tree, one commit parented by the immediately observed main SHA, then update main non-forcibly with expected-SHA compare-and-swap. Never split multi-file work into partial commits, force-push, modify the frozen backup, or create a development branch or PR.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result and CI status.
