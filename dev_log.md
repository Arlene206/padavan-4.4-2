## 2027-01-01 — Check DNS Forwarder replacement executable before restart teardown

- Parent main: `b48de3068b3aaab6878b7ab5ef06668a54159163`. Review of the new NVRAM-snapshot restart transaction found it still validated the enable/bind/port/server settings before stopping, but did not verify `/usr/bin/dns-forwarder` remained executable. A removed or permission-damaged binary would still be discovered only after the old daemon had been stopped.
- Added executable preflight inside `dns_forwarder_prepare_start_config()`, before configuration capture and before restart's stop. The lifecycle test removes execute permission while a verified old process is present and asserts status 127, no PID-scoped signal, no replacement launch, and restoration of the test binary's executable mode.
- Updated the source-contract checker for the executable check's ordering and the new regression marker. No local shell/Python execution is available; verify on exact-SHA GitHub Actions.
- Result: THIS COMMIT.

---

## 2027-01-01 — Preflight DNS Forwarder restart configuration before stopping the daemon

- Parent main: `9da84ad127119d2732ac0c47fd6f2ae1d9ebe368`. The locked restart path validated only the enable selector before calling `func_stop()`. `func_start()` then read the bind address, port and upstream server, so a transient checked-NVRAM failure could leave a working DNS Forwarder daemon stopped without a replacement.
- Split the launch path into `dns_forwarder_prepare_start_config()`, `dns_forwarder_launch_prepared()`, and the `func_start()` wrapper. Enabled restart now captures all three settings before teardown; the prepared launch reuses the immutable snapshot, and the wrapper clears cached settings on every launch outcome. If stop fails, restart clears the snapshot and returns the stop status.
- Added active-daemon restart fault injection for enable/bind/port/server NVRAM reads. Each case requires no PID signal and no launch. A successful restart asserts exactly one checked read per selector. Updated `scripts/check_dns_forwarder_launch.py` to enforce source order and rollback wiring.
- Static patch consistency review only; no local checkout or shell/Python runner is available. Exact DNS Forwarder launch-path Actions must validate POSIX syntax, shell tests, Python source checker, and GNU89/ASan/UBSan regressions. No firmware/TRX or physical-router L4 claim.
- Result: THIS COMMIT.

---
