## Current slice — Recheck FTP absence before aggregate storage firewall/UPnP refresh

- Parent main SHA: `d0f3e6f66d18165b9bc9cfbd50eb0cb6cacc11a1`. `stop_stor_apps()` trusted the immediate post-stop FTP absence sample, although other storage-daemon stops occur before the aggregate firewall/UPnP rebuild.
- The aggregate stop now samples `is_ftp_run()` immediately before `restart_firewall()`. RUNNING, UNKNOWN or invalid FTP state blocks refresh and fails storage stop, causing hotplug/safe-eject callers to abort unmount and invoke existing rollback. UNKNOWN preserves procfs probe errno; first stop/firewall errno is retained.
- FTP policy host regression and `vsftpd-stability.yml` source contract cover final-state classification, errno forwarding and recheck order. The previous parent rotated 101 old dev-log records into part-063; root retained 20 records, and this milestone adds the 21st.
- Source/test/workflow/handoff/roadmap/log changes are one atomic commit. THIS COMMIT exact-head Actions pending; physical router L4 NOT VERIFIED.

## Previous slice — Preserve unrelated symlinks during home-link restoration

- Parent: 53d3c0a71c350cfe4a173835160ce608ccb44de5; includes bounded unlink retry for home-link cleanup and corrected storage/process rollback source assertions.
- The lstat gate still accepted every symlink at /home/admin. A dangling or file-target symlink to an unrelated path could be removed during USB eject cleanup.
- The new guard reads the symlink target and permits replacement only for the exact /home/root target or a confirmed-missing path. Other symlinks and non-symlink entries are refused; readlink errors and oversized targets fail closed.
- Regression covers exact target, unrelated targets, readlink EACCES/ENOENT/ENAMETOOLONG, missing paths and lstat errors. Source checker/workflow require lstat -> readlink -> exact target -> policy -> EINTR-safe unlink -> symlink order.
- Exact-head Storage sanitizer/source contract and XY-C1 Build/TRX/artifact are pending. Physical router L4 NOT VERIFIED.

## Previous slice — Align storage safety checker with EINTR-safe rollback

- Parent `5aef70821db4177b10182770b5fac35eb61e4686` contains the managed `/home/admin` cleanup change and its injected path-unlink regression. Before that, parent `8f2e66c8a5246717670a34f54c45c59e1e1fadeb` routed incomplete-`/proc/mounts` rollback through `config_file_unlink_staged_at()` / `config_file_unlink_staged()`.
- Exact 8f storage #47678548459 FAILED only at `scripts/check_storage_safe_remove.py`'s stale assertion, which still required raw `unlink(link_path)`; all preceding compile/regression steps and the large source-graph contract passed. This is a checker expectation mismatch caused by the safe helper migration, not a C test failure.
- This commit changes that checker to require both EINTR-safe helper calls, reject raw `unlinkat()`/`unlink()`, and retain first-error propagation.
- Exact 5a actions at last poll: storage-hotplug #47678807270 in progress before config-file sync regression; workflow syntax #47678807265 in progress; XY-C1 #47678807252 queued; NVRAM #47678807313 in progress. No completion/L3## Current repository state

- Parent main before this atomic slice: `d0f3e6f66d18165b9bc9cfbd50eb0cb6cacc11a1`; fetch live `main` on every takeover. Development remains main-only.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, unchanged/read-only.
- Main parent 65 corrected the WDM/NDIS and storage QMI source contracts to require `config_file_unlink_staged(QMI_CLIENT_ID)`, reject raw unlink and retain invalid-action ordering. Exact USB modem #47682585610 and storage hotplug #47682585574 were IN_PROGRESS at last poll; confirm exact-head PASS.
- Parent 828 USB modem run #47682245504 failed at inline checker line 356 on the stale raw-unlink matcher; earlier C policy/regression steps passed. The source-checker mismatch was corrected in 65 and awaits exact-head confirmation.
- Root dev log rolled to 20 recent records in parent d0f3; 101 complete older records were archived verbatim as `docs/dev-log/2026/12/part-063.md` and indexed. This slice adds one new entry without requiring another rotation.
- VPN source SHA `1866cc21304dbbae8bb2aab253b## Active task

1. Inspect exact pushed-main Actions for this FTP final-presence change, especially `vsftpd-stability.yml`, Process lifecycle and XY-C1 if triggered. Repair first-cause failures, not stale assertions.
2. Confirm parent-65 USB WDM/storage QMI checker corrections passed the exact-head runs #47682585610/#47682585574.
3. Continue with a distinct caller-backed P1/P2 item from the roadmap; do not repeat this FTP gate, VPN EINTR cleanup or completed `/home/admin` work.
4. Preserve GNU89/uClibc and legacy-board compatibility. Host/Actions L2 is not firmware L3; require Build/TRX/artifact on the exact production SHA. Router L4 is separate.
5. Use one complete Git tree/commit on `main`, updated non-forcibly with expected SHA. Never touch the frozen backup or create branches/PRs.

already on main. Its deleted branch has no unique patch to port.
- FTP aggregate storage-stop final-absence gate is this commit's active code change. Exact-head Actions are pending; no L3/L4 claim.

7680181343/#47680181401 and 802.1x #47680181338 PASS.
- Process lifecycle #47679813731 PASS (141 steps) on predecessor `2cef8971f28898c5c937567ad459478c8ebb575a`; do not attribute it to aea4. Physical router L4 remains NOT VERIFIED.

## Active task

1. Resume with one distinct caller-backed P1/P2 issue; do not repeat the completed home-link or checker audits.
2. For production changes, inspect exact-SHA host tests and XY-C1. Host-only success is not firmware L3.
3. Maintain main-only atomic commits with expected-SHA updates; leave backup untouched.

## Verification boundary
- Parent d0f3 is a log-only rotation commit; it did not change the FTP source. It followed parent-65 QMI checker repair, whose USB modem #47682585610 and storage #47682585574 exact-head runs were still pending at last poll.
- This FTP final-ABSENT aggregate gate is THIS COMMIT and awaits its exact-head Actions. No L3/L4 claim for this slice.

- `7f689b47e9e8fe8726726706e4e87fe906d781a3`: XY-C1 #47673931116 Build/TRX/artifact PASS; L3 only for that SHA.
- `1ee420a80e01dfab9fe6e04c12499b25c4fca767`: MAC #47675817187 PASS.
- `1e7ad965e9663b1cbb66fc77a44ecfca897d8dd3`: HTTPD auth/security #47676347673 PASS.
- `cf1ecf10cc25b0cff80f4f6fbfa926744b2af152`: Samba #47676668561, Storage #47676668648, Storage syntax #47676668628, Process #47676668787, HTTPD #47676668644, AI #47676668546 and NVRAM #47676668622 PASS; XY was not complete at that poll.
- `2d18855146fca807551208f8a36207bf24702c4e`: Samba #47677725454 and the listed host checks PASS; NVRAM/XY were running at the recorded time.
- `f06e5348fdd4673c5b488f3afb4a1f17861e9a44`: NFS #47678087103, Storage #47678086902, Storage enable #47678087078, Samba #47678086849 and NVRAM #47678087003 PASS; XY #47678086764 still in Build, TRX/artifact pending.
- `8f2e66c8a5246717670a34f54c45c59e1e1fadeb`: Storage #47678548459 FAIL only at stale raw-unlink source assertion; C compile/regression and earlier caller graph checks passed.
- `5aef70821db4177b10182770b5fac35eb61e4686`: Storage #47678807270 in progress; XY #47678807252 queued; NVRAM #47678807313 in progress. Home-link path unlink fault-injection test and updated safety checker still need exact-host PASS.
- This checker correction's exact-host and XY validation are pending. Physical router L4 NOT VERIFIED.

## Exact first action for the next GPT

Fetch live `main` and inspect exact-SHA push Actions. Close the FTP aggregate final-ABSENT host/source-contract gate first; also confirm the parent-65 QMI WDM/storage checker repairs passed. If XY-C1 was triggered, require Build/TRX/artifact on this production SHA. Then select a new caller-backed P1/P2 roadmap task.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform a handoff checkpoint before ending.
A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

Each logical task must be one atomic main commit: create all blobs, one complete Git tree, one commit parented by the immediately observed main SHA, then update main non-forcibly with expected-SHA compare-and-swap. Never split a multi-file work into partial commits, force-push, modify the frozen backup, or create a development branch or PR.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result and CI status.
