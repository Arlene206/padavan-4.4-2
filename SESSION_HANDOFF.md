# Session Handoff

## 2026-11-28 — Tighten USB port-id validation after QMI owner helper CI failures

- Repository: `Arlene206/padavan-4.4-2`; work on `main` only. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Parent helper commit: `eb8bb17bc142fe5a8f07b99fe920ade664bd528b`. Exact-SHA USB modem run #46203889090 and HTTPD security run #46203888993 both failed in the shared metadata regression because `modem_qmi_owner_file_write(directory, "invalid/port", 7)` succeeded. Root cause: `modem_node_usb_identity_is_valid()` accepted any non-empty string, although the secure metadata parser already restricts port IDs to ASCII alphanumeric, hyphen, dot and underscore.
- This follow-up makes the shared identity validator enforce the same 1–63 character allowlist, adds slash/control/space/overlong regression coverage, uses the root-managed `/tmp/modem` directory for the permanent QMI flock inode, and makes owner removal idempotent on ENOENT.
- Prior helper commit's AI/Process/NVRAM/XY action results are not assumed; fetch exact results before transferring any status. The helper still is not wired into production QMI start/stop.

## Current repository state

- `modem_node_file_read_identity()` securely returns USB portid + devnum from one root-managed record. The common validator now matches the parser's restricted character set, so metadata writers cannot create values the reader would reject.
- `modem_qmi_owner_file.h` provides owner record I/O, a persistent no-follow flock lock and a stable lock path under `/tmp/modem`. The owner policy is tested but not yet consumed by production QMI paths.
- WDM hotplug's current behavior preserves the global CID when PDH is present or ambiguous. A later integration must remove its CID-unlink race entirely and serialize all QMI allocation/stop with hotplug.
- Networkmap validates LAN MAC/IP/netmask parse status, unicast MAC identity and contiguous CIDR netmask. Prior exact-SHA test evidence is in `dev_log.md`.
- XY-C1 L3 remains confirmed only for `74fa07c1c98a633660a453e15d4a6a51b7f4f001f` via #46201627592 and artifact #15285754424. No descendant inherits it.

## Active task

- First verify this validation/idempotency follow-up on exact SHA: USB identity and HTTPD security host regression plus AI documentation contract.
- If it passes, integrate the QMI physical owner policy into start/stop and WDM hotplug under the persistent global lock. Do not let another device start or stop a saved WDS CID.
- Ownerless legacy state with any CID/PDH marker must fail closed; malformed/unreadable owner or marker data must be retained.
- Continue independent source work while XY-C1 is pending; no firmware status transfer across SHAs.

## Verification boundary

- Parent `eb8bb17bc142fe5a8f07b99fe920ade664bd528b`: USB modem #46203889090 FAIL and HTTPD #46203888993 FAIL on invalid-port writer assertion; these share the root cause above. No PASS is claimed for the helper commit.
- Current fix adds host tests and source contracts; exact-SHA Actions pending.
- No physical QMI/WDS, multi-modem hub, MIPS/uClibc, live router or L4 test is claimed.
- L3 only on `74fa07c1c98a633660a453e15d4a6a51b7f4f001f`; do not transfer.

## Exact first action for the next GPT

1. Fetch live `main` and exact-head USB modem / HTTPD / AI handoff Actions for the strict port-id validator change.
2. Inspect any failed logs and repair the cause; ensure the same allowlist remains enforced by both parser and all writer APIs.
3. Once helper CI passes, integrate the QMI owner policy and one shared `/tmp/modem/qmi-session.lock` critical section into start/stop/hotplug; add source-order assertions and regression tests.
4. Keep the backup branch frozen; every logical change is one complete tree/commit with expected-SHA non-force main update.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state and compare it with this handoff. Verify source baseline, active task, exact-head Actions, validation boundary, blockers and exact first action. If those facts are already accurate, do not make a documentation-only commit.

## Cross-session execution mandate

The execution rule is one atomic main commit per logical task: create all changed blobs, one complete Git tree and one commit, then update main with force:false and the expected parent SHA. Never publish partial per-file commits. Preserve the frozen backup and executable file modes.

Before context exhaustion, finish a safe bounded source slice, publish the atomic commit, inspect Actions for that exact SHA and leave the next GPT an accurate first action. PASS continues; FAIL requires causal diagnosis and repair; PENDING permits independent work without waiting. Never fabricate tests, commits, Actions results, firmware artifacts, target builds or physical-device checks.
