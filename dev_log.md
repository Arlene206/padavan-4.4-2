## 2026-11-30 — Correct UDPXY RTP extension regression fixture

- Parent main SHA: 58166de6e56de6ac0fa9ff3e8427e215625556be; only the new RTP regression fixture and the handoff/dev log are changed in this atomic follow-up.
- Exact-head UDPXY run #46340387317 compiled the request parser and new RTP regression with GNU89/-Werror/ASan/UBSan. The request parser passed; the RTP process stopped at test line 69 because the no-CSRC test fixture mistakenly placed the extension profile at offsets 14-15 rather than the profile's RFC 3550 offsets 12-13. Consequently those bytes were read as a large extension word count.
- Corrected the test data: profile at bytes 12-13, one-word extension length at bytes 14-15. The CSRC+extension fixture already places profile/length fields correctly. No sanitizer/compiler fault was reported.
- Parent exact-head checks that passed: NVRAM #46340387326, Process inventory #46340387270, AI docs #46340387277, 802.1x #46340387264, MiniUPnP select #46340387396, UDP #46340387333 and NFQUEUE #46340387274. XY-C1 #46340387342 remained at Build XY-C1 with TRX/artifact pending.
- New exact-SHA UDPXY run after this fixture correction is pending; no local or hardware test is claimed.
- Next: inspect the corrected UDPXY ASan/UBSan/source-contract and XY-C1 Build/TRX/artifact results.

---

