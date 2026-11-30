## 2026-11-30 — Correct FRP staging PID uniqueness, checker and firmware trigger

- FRP exact-SHA #46502556895 on `e620dbe49f37f185e0a3ac9d5e8a409d574b4793` passed every shell syntax/runtime regression but failed the Python contract because the crontab source check still required the removed `mktemp` call.
- Correct both staging allocators and their collision fixtures to use POSIX `${$}` for per-process names; the committed draft otherwise emitted a literal dollar and could cause unrelated invocations to contend on the same predictable names. Pin the new token in the source checker.
- Add the deployed runtime scripts to the XY-C1 push path filter and test that both are classified as production inputs, forcing same-SHA firmware/TRX/artifact checks on their changes.
- Parent `57c9bc9216270df853d70b65a127ba77709ddef5` also has a separate COMGT host regression failure in long diagnostic append bounds; captured in SESSION_HANDOFF for independent follow-up. No current FRP pass or new L3/L4 claim.

---

