## 2026-12-06 — Clear unowned XUPnPD tempfile paths after mkstemp failure

- Source tracing found an ownership mismatch: xupnpd_config_tempfile_open() returned when mkstemp() failed but left its mutable template buffer nonempty. start_xupnpd_locked() then entered common prepare-failure cleanup and passed every nonempty common_stage/runtime_stage path to dnsmasq_file_discard(). A failed allocator must not cause callers to unlink a path it never created.
- Added an injectable XUPNPD_CONFIG_MKSTEMP seam. The helper now clears its output buffer on invalid setup/formatting and allocator failure while preserving the allocator errno. Successful allocation and later fchmod cleanup ownership are unchanged.
- Added a GNU89 regression which simulates a failed allocator mutating the output to a pre-existing sentinel pathname and returning EEXIST. It verifies the path is cleared, the caller's nonempty-path cleanup guard skips unlink, the sentinel remains unchanged, and the last-good Lua file is preserved. Extended the XUPnPD security workflow and Process lifecycle source contract.
- At parent SHA cf27828082bdc5618c3d3023416e3e30b9106cb9, Process lifecycle #47713909950 was still IN_PROGRESS at the IGMPproxy atomic publication test; later XUPnPD and integration checks were pending. AI handoff #47713909851 PASS. Parent evidence does not validate this source change. No local checkout, so GNU89/ASan/UBSan NOT RUN locally. Physical router L4 NOT VERIFIED.

---

