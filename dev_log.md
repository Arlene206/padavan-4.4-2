## 2026-12-05 UTC — Align SSH lifecycle consumers with locked public wrappers

- Exact SSHD lifecycle lock/rollback workflow #47527501117 passed on implementation SHA 63b0f8d1783c95b2d9cf38cd9eacf2a0de08119b, including the new ASan/UBSan cross-process lock regression.
- The broader Process lifecycle run #47527501121 and Firewall Startup run #47527501039 exposed stale source-contract consumers after the SSH implementation was correctly split into public lock-owning wrappers and internal unlocked helpers. The failed checks expected the previous function bodies to remain under `int restart_sshd(void)`.
- Updated `check_sshd_firewall_status.py` to inspect `restart_sshd_unlocked()`, `stop_sshd_unlocked()` and `start_sshd_unlocked()`, and additionally assert all public wrappers acquire/release the lock. Updated `check_modem_wan_start_status.py` to inspect the unlocked restart body and separately validate the public lock wrapper.
- XY-C1 run #47527501148 failed before the firmware build because the modem checker hit the same stale symbol contract; Build/TRX/artifact were skipped. Checker-sync exact-head Firewall/Process/AI/XY validations are pending.

---

