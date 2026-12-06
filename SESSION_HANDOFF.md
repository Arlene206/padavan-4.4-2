## Current repository state

- Active main parent for the AliDDNS regression-fixture correction: `ae68adcf725df08ef18308fc9a492b960291e317`. The source fix is commit `ae68adcf725df08ef18308fc9a492b960291e317` (parent `eede25a60aae20a18e6605ffe145a4ad7e2aa97f`). Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only.
- Source fix separates config fingerprint comparison from commit. `aliddns_check()` now stops the previous keeper before persisting the new fingerprint and launches only after checked NVRAM persistence. Close failure leaves the old fingerprint so later checks retry; NVRAM read/close/write errors propagate.
- Exact-head AliDDNS run #47667866431 on `ae68adcf`: shell syntax, signed API, IPv4, WAN IPv6, DNS lookup and custom-script tests PASS; lifecycle script reaches the new regression, which PASSes its fingerprint comparison, close/write retry and event-order checks, but later fails at the existing symlink retry-lock fixture. Cause: the new integration test overrides `aliddns_restart` and `aliddns_close` in the shared test shell; those stubs leak into subsequent lock tests. THIS COMMIT wraps the integration case in a subshell, isolating the overrides. This is a test fixture correction, not a production-code rollback.
- Exact-head AI docs #47667866475 is recorded separately and must be inspected. XY-C1 #47667866384 is running against source SHA `ae68adcf`; require firmware detector, Build, TRX and artifact upload results before L3.
- On previous product source SHA `d1d1abbdbcb2368921c83f97a8aae5dfd417c186`, XY-C1 #47663976954 passed Build/TRX/artifact. That does not cover ae68adcf or its AliDDNS source change. Physical-router L4 remains NOT VERIFIED.
- Wireless regression is exact-head PASS on ancestor `eede25a60aae20a18e6605ffe145a4ad7e2aa97f`; full run #47666770866. Host regressions and workflow-size guard on that SHA also PASS.
- AliyunDrive WebDAV source at `a67b4cb0d1dba9899ea5fada914f25140d9b50d7` passed lifecycle #47642662402 and process inventory #47642662399; main is a descendant.
- Legacy PR #1 CLOSED/unmerged; 13 paths reviewed. CA bootstrap/OpenSSL 3 EVP_MAC HMAC-SHA1 work already exists in main from ancestor `74b66ff960457379518d13c723c44a3515e6a228`; nothing missing to port. Old branch untouched.

## Active task

1. Inspect THIS COMMIT's exact-head AliDDNS lifecycle/transport Actions. Require lifecycle regression and Python source checker to PASS after subshell fixture isolation.
2. Inspect the matching XY-C1 run for source SHA `ae68adcf`: detector, Build, TRX and artifact upload. L3 only if all stages PASS on the same source SHA.
3. Continue another caller-backed reliability fix while Actions are pending; no backup mutation, no PR reopening.

## Verification boundary

- `ae68adcf725df08ef18308fc9a492b960291e317`: source syntax PASS; API transport PASS; IPv4 discovery PASS; WAN IPv6 discovery PASS; DNS lookup lifecycle PASS; custom-script lifecycle PASS; AliDDNS lifecycle fails after new tests because temporary test overrides leaked into subsequent lock tests. Corrected test isolation is THIS COMMIT; exact rerun pending.
- Parent `eede25a`: Wireless, AI docs, HTTPD, 802.1x, NFQUEUE, UDP, select and workflow-size PASS. XY-C1 #47666770941 was host-only; firmware stages SKIPPED.
- XY-C1 #47667866384 for the AliDDNS source commit was in progress when captured; no L3 result inferred.
- Previous AliDDNS firmware L3 remains only on `d1d1abb... ` (#47663976954); current source L3 is pending. Physical L4 NOT VERIFIED.
- PR #1 preservation review complete; no remaining port required.

## Exact first action for the next GPT

Fetch live main and resolve THIS COMMIT. Inspect exact-head AliDDNS lifecycle run and source checker; verify the isolated test no longer contaminates retry-lock cases. Poll XY-C1 for `ae68adcf` through detector, Build, TRX and artifact upload. Fix any first causal failure in an atomic main commit, then continue the next independent caller-backed defect.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform a handoff checkpoint before ending.
A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

Each logical task must be one atomic main commit: create all blobs, one complete Git tree, one commit parented by the immediately observed main SHA, then update main non-forcibly with expected-SHA compare-and-swap. Never split multi-file work into partial commits, force-push, modify the frozen backup, or create a development branch or PR.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result and CI status.
