## 2026-11-29 — Fail closed on LPD printer status and write byte counts

- LPD ignored `LPGETSTATUS` failures, so an initialized zero status was interpreted as a ready printer. During writes, a failed `LPWRITEDATA` ioctl could return -1 and the retry path computed a 4097-byte remainder and `write_buf[-1]`; an oversized return could similarly push the next pointer beyond the chunk.
- Added an injectable status-query policy that clears stale status and accepts only a successful ioctl. The OPEN command now closes the printer descriptor and reports open failure on status-query errors, and closes it on an occupied printer response. Every write count is range-checked before advancing the per-chunk offset; failed/over-reported writes stop the transfer without unsafe pointer arithmetic.
- Added GNU89 ASan/UBSan coverage for status failures, errno-less and unexpected positive returns, invalid inputs, partial/zero/full writes, negative writes and oversized write counts. The exact-source checker and LPRng SIGCHLD workflow compile/run the new test.
- Exact-head LPRng, Process, AI, NVRAM and XY-C1 Build/TRX/artifact checks are required; no local firmware build, printer runtime or hardware L4 claim.

---

## 2026-11-29 — Fail closed on LPD printer status and write byte counts

- LPD ignored `LPGETSTATUS` failures, so an initialized zero status was interpreted as a ready printer. During writes, a failed `LPWRITEDATA` ioctl could return -1 and the retry path computed a 4097-byte remainder and `write_buf[-1]`; an oversized return could similarly push the next pointer beyond the chunk.
- Added an injectable status-query policy that clears stale status and accepts only a successful ioctl. The OPEN command now closes the printer descriptor and reports open failure on status-query errors, and closes it on an occupied printer response. Every write count is range-checked before advancing the per-chunk offset; failed/over-reported writes stop the transfer without unsafe pointer arithmetic.
- Added GNU89 ASan/UBSan coverage for status failures, errno-less and unexpected positive returns, invalid inputs, partial/zero/full writes, negative writes and oversized write counts. The exact-source checker and LPRng SIGCHLD workflow compile/run the new test.
- Exact-head LPRng, Process, AI, NVRAM and XY-C1 Build/TRX/artifact checks are required; no local firmware build, printer runtime or hardware L4 claim.

---

