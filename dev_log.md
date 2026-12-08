## 2026-12-08 — Revalidate Dropbear PID generations after complete procfs scan

- Dropbear already fenced each candidate PID with comm, start_time and executable inode/path checks, but its inventory published the candidate list while the /proc walk was still inspecting later entries. A later executable lookup could recycle an earlier accepted PID; an UNKNOWN return could also leave a partial public list populated.
- The inventory now accumulates private PID:start_time candidates, revalidates every original generation after the complete scan, drops only candidates whose proc directory vanished, and returns UNKNOWN with the public list empty if an extant candidate changed or became unreadable. It rechecks the configured binary inode and canonical path before publishing the complete snapshot.
- Added a deterministic race: stat of PID 124's executable changes PID 123's start_time. The regression requires the trigger, changed stat record, UNKNOWN state, and an empty public snapshot. Existing Dropbear lifecycle workflow already gates the source and full test on push/PR.
- Aria2 identity #48014349140 passed on 8bab74ad328665c37a6ca66d387c35d13f1220c7; Transmission identity #48014765047 and Process inventory #48014764980 passed on 42e8e6a89532fd302146f92c6d5ddaa7b1f61b8b. AI docs #48014764887 failed only because the previous handoff omitted the literal "Before context exhaustion"; this checkpoint restores it. Process fail-closed #48014764917 and XY-C1 #48014764790 were still in progress at last poll.
- Parent main: 42e8e6a89532fd302146f92c6d5ddaa7b1f61b8b. No local shell, target MIPS runtime or firmware build claimed; physical-router L4 remains NOT VERIFIED.

---

## 2026-12-08 — Revalidate Transmission PID generations after complete procfs scan

- Transmission's inventory accumulated PID:start_time candidates during the /proc walk and immediately exposed the list. A later daemon's executable lookup could recycle an earlier PID after its identity had been accepted.
- The scanner now keeps initial matches private, revalidates each saved PID/start_time after complete enumeration, drops only vanished proc directories, and returns UNKNOWN with an empty public PID list if an extant candidate changed or became unreadable. It confirms the installed daemon executable inode again before publishing the verified snapshot.
- Added a deterministic race: inspection of PID 124's executable changes PID 123's start_time; the completed scan must return UNKNOWN, verify the trigger/replacement fixture, and publish no partial PID list. The Python source contract pins the ordering and the focused workflow already includes source, test and checker in both push and pull_request filters.
- Also restored the canonical handoff headings and cross-session mandate after exact AI docs run #48014349133 failed on the missing "# Cross-session execution mandate". Aria2 identity regression #48014349140 passed on 8bab74ad328665c37a6ca66d387c35d13f1220c7; Process inventory/umbrella and XY-C1 were still in progress at last poll. This Transmission source slice's exact-head checks are pending. No local shell or firmware build claimed.

---

## 2026-12-08 — Revalidate Aria2 PID generations after complete procfs scan

- Aria2's inventory captured each matching PID:start_time while walking /proc, but published those entries immediately. A later PID's executable check could race with reuse of an earlier PID, leaving an obsolete identity in the process snapshot used by duplicate-start and signal control.
- The scanner now accumulates private candidates, revalidates every saved generation after the full walk with the existing executable/comm/start-time identity gate, drops only candidates whose proc directory vanished, and returns UNKNOWN with the public PID list empty for any extant changed/unreadable identity. It also rechecks the installed executable inode and canonical path before publication.
- Added deterministic test injection: inspection of PID 124's executable changes PID 123's start_time; the completed scan must return UNKNOWN and expose no partial list. The static source contract pins scan → recheck → binary/path fence → publication order.
- Product source, regression and checker are committed atomically in the Aria2 commit. Exact-head Aria2 lifecycle passed (#48014349140 on 8bab74ad328665c37a6ca66d387c35d13f1220c7); exact-head Process inventory #48014764980 and Process fail-closed #48014764917 and XY-C1 #48014764790 need to be interpreted only on their recorded SHA. No local shell or firmware build claimed.

---

