## 2026-12-02 — Restore mandatory AI handoff accuracy checkpoint

- Parent main SHA: `85700d4f96bc4485d862fe41a34eb264a55599f4`.
- Exact-SHA SkipDBv2 #46842657650 PASS: Configure, full build and CTest 59/59, including the append-cache storage regression.
- Exact-SHA 802.1x #46842657731 and MiniUPnP select/NFQUEUE/UDP #46842657618/#46842657732/#46842657785 PASS.
- Exact-SHA AI handoff #46842657768 FAILED because the prior handoff refresh had truncated the archived `## Verification boundary` and `## Mandatory handoff checkpoint` sections, including the required sentence `The checkpoint is mandatory; a document edit is conditional.`.
- Restored the complete historical handoff section from the pre-truncation revision and reinstated the required end-of-session accuracy checkpoint. No production source/test changes in this repair.
- Exact `85700d4` has no NVRAM or XY-C1 run in the Actions list; do not claim L3 for it. Exact-head AI documentation revalidation pending.

---

## 2026-12-02 — Repair append-cache checker and handoff contract

- Parent main SHA: `4db6a9dd6af4f6a0bf63bf8bbb545c1e1ffa3ebf`.
- Exact-SHA SkipDBv2 #46842337802 FAILED in the source-contract preflight because the new append checker searched for a literal backslash-n marker instead of the actual newline before `failed:`; Configure/build/CTest did not run.
- Exact-SHA AI handoff #46842337792 FAILED because the refreshed final mandate omitted the required literal phrase `Before context exhaustion`. The handoff validator identified this exact missing rule.
- Other completed checks on `4db6a9d`: Process #46842337773, 802.1x #46842337847, MiniUPnP select/NFQUEUE/UDP #46842337789/#46842337871/#46842337813 PASS. NVRAM #46842337803 and XY-C1 #46842338000 were still IN_PROGRESS at last poll.
- Fixed the Python newline search and restored the literal handoff checkpoint phrase while keeping a single final cross-session mandate. Production source/test changes from `4db6a9d` are unchanged; exact-head rerun pending.

---

## 2026-12-02 — Clear stale UDB record cache after successful append

- Parent main SHA: `54e82d352d80353a4e26d832126012d33370b5b0`.
- Exact-SHA `54e82d3`: SkipDBv2 #46840986771, NVRAM #46840986226, AI handoff #46840986288, Process #46840986808, 802.1x #46840986244, MiniUPnP select/NFQUEUE/UDP #46840986188/#46840986396/#46840986266 PASS. XY-C1 #46840986723 remained at Build XY-C1; TRX/artifact were pending at last poll. No L3 claim for this SHA.
- `UDBRecords_newRecord()` reuses the shared record cursor at EOF. If that object previously loaded a different row, `UDBRecord_saveWithDatum_()` overwrote its header and appended the new payload but left its old non-empty `data` cache intact.
- Clear the cache only after the new payload has been fully written. Failed writes retain the old cache/rollback state. The regression loads row A, appends row B through the same cursor, checks the cache is empty, commits, and verifies row B can be read back.
- Exact-head checker, build and CTest pending.

---

## 2026-12-02 — Preserve caller-owned payload snapshots during UDB relative cursor traversal

- Parent main SHA: `04915486952a71ad2d4e58600513b30c4b42b45f`.
- `UDBRecords_recordAfter_()` shallow-copied a caller-supplied record, then its private relative-position probe called `UDBRecord_readHeaderAtKnownPosition_()` on that copy. If the supplied row had since become EMPTY, tombstone invalidation cleared the aliased caller-owned `UArray` even though the traversal only needed persisted PID/extent metadata.
- Set the private `persisted_record.data` pointer to NULL before probing. Added a storage regression that clones and loads a live row, removes that same persisted row, traverses to the next live row, and verifies the caller's detached snapshot bytes/metadata were not mutated. Added checker expectations for both the source guard and regression call.
- Exact predecessor host SkipDBv2 #46839734314 passed CTest 59/59; exact-fit follow-up base `0491548` SkipDBv2 #46840666983 was still running at dependency setup, and XY-C1 #46840667029 was still in pre-build setup. AI handoff #46840667038 passed. No local build result; this commit's exact-head Actions pending.
- L3/L4 are not claimed for this change.

---

## 2026-12-02 — Synchronize the exact-fit compaction tombstone cursor

- Parent main SHA: `123df21eb0eeca67143a3e9725a27ac9adeb62fb`.
- Exact-SHA `123df21` SkipDBv2 #46839734314 PASS (integration contract, Configure, full build and CTest); NVRAM #46839734746 PASS; AI handoff #46839734415, Process #46839734316, 802.1x #46839734328, and MiniUPnP select/NFQUEUE/UDP #46839734674/#46839734513/#46839734780 PASS.
- XY-C1 #46839734349 remained in `Build XY-C1` at the last poll; TRX verification and artifact upload were pending. No L3 claim for `123df21`; hardware L4 remains unverified.
- Exact-fit compaction writes the source tombstone through `firstEmptyRecord`, but `UDBRecords.record` still points to the source `record` object. After the PID-map update, its cached header was still NORMAL and its data buffer still contained the moved row's bytes, even though that source position is now EMPTY on disk.
- After the PID-map update, synchronize the reusable source cursor header from `firstEmptyRecord` and clear its cached bytes. A same-sized two-row regression checks tag/PID/extent/cache and verifies the moved PID still reads correctly. Exact-head Actions pending.

---

## 2026-12-02 — Invalidate tombstone payloads in every successful header-write path

- Parent main SHA: `c956feaa9add5b511feb849750f032e2c27b8d40`.
- Exact-SHA SkipDBv2 run #46839031526 passed integration contracts and entered CMake Configure; build/CTest were pending at last poll. Same-SHA AI handoff, 802.1x and MiniUPnP select/NFQUEUE/UDP passed.
- Audit found compaction writes a source row's EMPTY header through `UDBRecord_saveHeaderAtKnownPosition_()` directly, bypassing the cache clear in `UDBRecord_remove()`. Public `UDBRecord_saveHeader()` uses the same helper and had the same gap.
- Centralized invalidation in the successful known-position header writer: after header persistence succeeds, clear cached bytes when the new tag is EMPTY. This covers removal, public header saves and compaction tombstones; failed writes preserve cache.
- Added regression checks for the retained compaction cursor after a larger-hole move and public header-only tombstoning using an intentionally aborted transaction. Exact-head CI pending.

---

## 2026-12-02 — Update UDB tombstone integration contract for split C statements

- Parent main SHA: `afbef6a77558de87de39a2c2a6f589876fdedc7a`.
- Exact-SHA SkipDBv2 run #46838694014 failed in the workflow's pre-build integration contract check: it expected the removal cache clear to appear on one C source line, but `UDBRecordWrite.c` intentionally uses a two-line NULL guard and buffer-clear call.
- Updated the integration source contract to require both actual statements independently. The source-level ordered contract introduced in the preceding checker repair still verifies that persistence succeeds before the cache clear and success return.
- Configure/build/CTest were skipped on that failed run. Exact-head rerun pending; same-SHA AI handoff, 802.1x and MiniUPnP select/NFQUEUE/UDP passed. No L3/L4 claim.

---

## 2026-12-02 — Correct escaped newline in UDB removal source contract

- Parent main SHA: `32811557803941e20eb2ed4a4001d9ac51ced069`.
- Exact-SHA SkipDBv2 run #46838404586 failed before Configure. The previous static-contract repair still searched for the literal two-character sequence `\\n` because its Python source contained a double-escaped newline marker; consequently the remove-function range was empty.
- Corrected the Python literal to `"\n// save"` (one source backslash, interpreted as a newline) while retaining ordered checks for persisted header write → data NULL guard → buffer clear → success return.
- No production or regression-test files changed in this checker-only repair. Exact-head CI pending; no L3/L4 claim.

---

## 2026-12-02 — Align tombstone-removal checker with C formatting

- Parent main SHA: `2e93e0d4e12682e5c72cb7ea0bc0df3e94c314e7`; tombstone cache invalidation source and runtime regression are committed in `65298a00ef4b505fa7d10ea0fab160e40e80a43b`.
- Exact-SHA SkipDBv2 run #46837426046 failed during the Python source-contract precheck, before Configure/build/tests. The contract expected a one-line `if (self->data != NULL) UArray_setSize_(...)`, while the C source uses separate guard and call lines.
- Replaced the formatting-sensitive substring with ordered structural checks: removal write precedes the NULL guard, clear call and success return. Runtime regression remains responsible for payload invalidation behavior.
- Exact-head rerun pending. Host documentation and MiniUPnP/802.1x actions passed on `2e93e0d`; no L3/L4 claim.

---

## 2026-12-02 — Repair SkipDBv2 tombstone-cache regression contract

- Parent main SHA: `65298a00ef4b505fa7d10ea0fab160e40e80a43b`; source cache invalidation slice committed as `65298a00ef4b505fa7d10ea0fab160e40e80a43b`.
- Exact-SHA SkipDBv2 run #46837057640 failed before Configure because Python reported an unterminated string literal at checker line 935. The job log identified the malformed `UDBRecord_setPosToEnd(NULL);` assertion.
- Repaired checker syntax, aligned the tombstone diagnostic matcher with the updated regression, and corrected expected clear-helper counts for successful EMPTY-header paths (known-position reader 3, public reader 2).
- Exact-SHA revalidation pending. Same-SHA AI handoff, Process, 802.1x, and MiniUPnP select/NFQUEUE/UDP passed; NVRAM and XY-C1 remained in progress at last poll. XY-C1 had not reached Build.
- No production source change in this repair; no L3/L4 claim.

---

## 2026-12-02 — Invalidate UDB payload caches when rows become tombstones

- Parent main SHA: `213d15b68b091e595e2835c22d65af77cf357d77`; rejected-header cache invalidation is committed there.
- A valid EMPTY/tombstone header still left a previous NORMAL row's bytes in `UDBRecord.data` when callers used either header-only reader. Successful `UDBRecord_remove()` also retained its prior payload in the same object.
- Clear cached payload bytes after a successful tombstone write and whenever public or trusted header reads accept an EMPTY header. Failed writes preserve the old cache; closed streams remain non-mutating.
- Extended the low-level storage regression using deep clones: removal clears the live object's buffer, public and trusted header reads clear cloned stale payloads, and persisted PID/extent metadata remains unchanged.
- Exact-head CI is pending; prior exact `4bccb49` XY-C1 Build/TRX/artifact passed (artifact #15582102022, 12,900,220 bytes). No L4 claim.

---

## 2026-12-02 — Clear stale UDB metadata on rejected header reads

- Parent main SHA: `4bccb49bd1c5660bcdddbbfa0b6d04a16e75276d`; failed payload-buffer clearing landed in that parent.
- Public `UDBRecord_readHeader()` and the trusted known-position header reader reset invalid headers without clearing an earlier payload retained in the caller-owned buffer. The public `UDBRecord_readDatum()` boundary-rejection path also retained stale cached PID/size metadata.
- Clear payload bytes on readable header-extent/boundary failures and invalidate public metadata on an externally supplied non-boundary position. Closed/unavailable streams still return before mutation.
- Regression repopulates a real payload before each failed public data/header and trusted truncated-header read; it requires empty bytes and invalid metadata. PID-index internal lookups remain O(1).
- Exact-head validation is pending. No L3/L4 claim.

---

## 2026-12-02 — Clear stale payload buffers after failed record reads

- Parent main SHA: `2cd215de301b1e098eb07576af613d14e5ef4134`; tombstoned-source relocation guard committed as `2cd215de301b1e098eb07576af613d14e5ef4134`.
- Public `UDBRecord_readDatum()` returned an empty Datum for an invalid physical offset but left an earlier successful payload in the caller-owned `UDBRecord.data` buffer. The known-position payload reader also retained old bytes on malformed-header/extent failures.
- Added a shared buffer-clear helper and clear cached bytes on failed boundary/header/payload reads and tombstones. Closed or unavailable streams return before mutation, preserving the existing closed-stream contract.
- Added a regression that clones a record with a populated payload buffer, points the clone into the owning payload, calls the public reader, and requires an empty Datum plus an empty cached buffer.
- Exact `2cd215d`: SkipDBv2 build + CTest 59/59 PASS; NVRAM, AI handoff, Process, 802.1x and MiniUPnP select/NFQUEUE/UDP PASS. XY-C1 firmware build was still in progress; TRX/artifact pending.
- Exact-head validation of this failed-read-buffer fix is pending. L3/L4 are not claimed.

---

## 2026-12-02 — Reject relocation from a tombstoned UDB record

- Parent main SHA: `971571138f88a9ebafcbe0540ab49ca37a3a3e50`; geometry-before-journal ordering committed as `971571138f88a9ebafcbe0540ab49ca37a3a3e50`.
- The low-level compaction copy stage validated source boundary and destination hole capacity, but did not require the source header tag to be NORMAL. A direct caller with a pending journal could copy an EMPTY tombstone over another hole.
- Added a live-source requirement after destination geometry validation and before the journal gate/buffer read. Compaction already skips empty rows and remains compatible.
- Added a regression with a larger destination hole and a later tombstoned source. It prepares metadata in the journal, confirms the helper rejects without extra journal bytes or physical changes, then closes/reopens to verify the uncommitted metadata is discarded and both PIDs remain absent.
- Exact `9715711` SkipDBv2 #46833090118 PASS (source integration, Configure, full build, CTest 59/59); NVRAM #46833090151 PASS; AI handoff #46833090050, Process #46833090267, 802.1x #46833090071 and MiniUPnP select/NFQUEUE/UDP #46833090261/#46833090159/#46833090062 PASS. XY-C1 #46833090041 was still cross-building; TRX/artifact steps pending.
- This source guard requires exact-head revalidation. L3/L4 are not claimed.

---

## 2026-12-02 — Preserve UDB relocation geometry checks before journal gating

- Parent main SHA: `28c757b862409ef3a341a64ed9804a77b108a09d`; readiness-count checker fix committed as `28c757b862409ef3a341a64ed9804a77b108a09d`.
- Exact #46832613312 on `90157f2` failed before Configure because the checker expected 8 readiness-helper occurrences while the truncation helper brought the source count to 9. The checker was corrected, and exact #46832793330 on `28c757b` then passed the source contracts, Configure, full build and CTest 59/59.
- Review of the relocation guard found that checking `JFile_needsSync()` in the initial argument condition caused invalid-destination tests to short-circuit before the physical boundary/extent checks. The guard is now after source/destination geometry validation and before buffer acquisition or journal I/O.
- Added a static source-order assertion for destination validation < journal guard < buffer mutation. The existing valid clean-journal regression still verifies rejection without appending a journal record.
- This ordering adjustment requires new exact-head source/build/CTest validation. L3/L4 remain NOT VERIFIED.

---

## 2026-12-02 — Correct the SkipDBv2 readiness-call checker count

- Parent main SHA: `90157f253a998c5e072a1c7b2d1995ea9172de95`; UDB truncation and relocation guards are in `948f2e60f402971bf5d001ff634f2701144a2292` and `90157f253a998c5e072a1c7b2d1995ea9172de95`.
- Exact SkipDBv2 run #46832003969 on `948f2e6` failed in the Python source-contract step with `UDB record and journal stream readiness is not centralized`. The source now has 9 matches: one helper definition plus eight call sites; the checker still expected 8.
- Updated the centralized-readiness contract to the actual count of 9. The failure occurred before Configure, compilation or CTest; it was not a C implementation/test failure.
- On exact `90157f2`, SkipDBv2 #46832613312 was still installing dependencies/source validation had not started at last poll. AI handoff #46832613462, Process #46832613415, 802.1x #46832613221 and MiniUPnP select/NFQUEUE/UDP #46832613222/#46832613469/#46832613372 passed; NVRAM #46832613262 and XY-C1 #46832613243 were running.
- New exact-head SkipDBv2, NVRAM and XY-C1 checks are required. No L3/L4 claim.

---

## 2026-12-02 — Require a prepared journal before UDB record relocation

- Parent main SHA: `948f2e60f402971bf5d001ff634f2701144a2292`; UDB truncation safety guard committed as `948f2e60f402971bf5d001ff634f2701144a2292`.
- `UDBRecord_moveToPos_()` is a compaction copy stage: it only writes the destination; the caller must manage source tombstoning and PID-index relocation. The helper was exposed in the record header but could append a copy to the journal without any prepared transaction state.
- The helper now refuses relocation unless the JFile journal is dirty/prepared. Compaction already journals the new first-empty pointer before invoking it, so the production path retains its ordering.
- A regression builds a large empty hole plus a smaller live source, commits/removes to create a clean-journal fixture, then proves an unjournaled copy is rejected with no new journal bytes, no source change and no destination change.
- Exact `948f2e6` runs at last poll: AI handoff #46832004048, Process #46832003931, 802.1x #46832004573, MiniUPnP select/NFQUEUE/UDP #46832004052/#46832004105/#46832003973 PASS; SkipDBv2 #46832003969, NVRAM #46832004024 and XY-C1 #46832004311 IN_PROGRESS.
- This move-guard slice requires exact-head SkipDBv2, NVRAM and XY-C1 validation. L3/L4 are not claimed.

---

## 2026-12-02 — Restrict UDB truncation to unreferenced empty tails

- Parent main SHA: `a071c0b22b2df9d8c5803ebe29ac79033e419563`; tombstone-read guard committed as `a071c0b22b2df9d8c5803ebe29ac79033e419563`.
- Public `UDBRecords_truncate_()` accepted any nonnegative size, including offsets inside records or the start of a live tail row, and could discard the persisted first-empty pointer or race an uncommitted journal.
- The truncation path now verifies the metadata header, walks the full physical chain, requires an exact record boundary, rejects live rows in the discarded suffix, rejects a persisted free-list pointer in that suffix, and refuses a dirty journal. Compaction's clear-pointer/commit-then-truncate tail path remains supported.
- Regression covers live-tail rejection, interior-offset rejection, dangling free-list pointer rejection, uncommitted-metadata rejection, successful cleared-empty-tail truncation, and reopen integrity.
- On parent `a071c0b`, AI handoff #46831096876 and Process #46831096826, 802.1x #46831096729, MiniUPnP select/NFQUEUE/UDP #46831096557/#46831096721/#46831096791 passed; SkipDBv2 #46831096753, NVRAM #46831096799 and XY-C1 #46831096717 were still running at last poll.
- Exact-head SkipDBv2, NVRAM and XY-C1 validation for this slice is pending. L3/L4 are not claimed.

---

## 2026-12-02 — Reject payload reads from tombstoned UDB records

- Parent main SHA: `1cd7433ea07dbe8b3ef12328714ce076075b1fd8`; free-list-cache/compaction work is committed in `f32f4f4` and `1cd7433`.
- API audit found both public `UDBRecord_readDatum()` and its private known-position reader could return old payload bytes after a row was marked `RECORD_TAG_EMPTY`.
- Both readers now reject tombstones and clear a retained payload buffer. The public path also refreshes the cached header from persisted metadata before returning.
- Regression retains a record object and populated buffer across removal, then requires an empty Datum, EMPTY cached header, zero cached-buffer length, and an open DB.
- Exact predecessor `1cd7433`: SkipDBv2 #46830461260 PASS (full build, CTest 59/59); AI handoff #46830460511 PASS; NVRAM #46830461303 PASS; Process #46830460504 PASS; 802.1x #46830460520 PASS; MiniUPnP select/NFQUEUE/UDP #46830460497/#46830460488/#46830460459 PASS. XY-C1 #46830460537 was host-only PASS; firmware build, TRX verification and artifact upload were skipped, so L3 is NOT VERIFIED. Hardware L4 is NOT VERIFIED.
- This tombstone fix requires new exact-head SkipDBv2 and documentation validation.

---

## 2026-12-02 — Add compaction preflight regression and restore roadmap size headroom

- Parent main SHA: `1bf634c161754f496abe458ea9bba0672a77a424`; public free-list cache implementation is in `f32f4f4f9f55995b9c449a9ca61f520d422a597f`.
- Exact SkipDBv2 #46829950279 on `1bf634c161754f496abe458ea9bba0672a77a424` passed source checks, full build and CTest 59/59. Process inventory #46829950067, 802.1x #46829950114 and MiniUPnP select/NFQUEUE/UDP #46829950237/#46829950210/#46829950303 passed.
- Exact AI handoff #46829950126 failed only because the UTF-8 size of `REFACTOR_ROADMAP.md` was 131,351 bytes, 279 above its 131,072-byte hard limit. Consolidated the four newest duplicate roadmap checkpoints into one accurate status entry; preserved the historical module dashboard and priority queue.
- Added a regression that forges `firstEmptyPos` to a payload-interior EMPTY header and enters through public `UDB_compactStep()`. It must return zero work, clear the cache, keep the DB open, and preserve the record.
- NVRAM #46829950291 and XY-C1 #46829950172 were in progress at the last poll. No L3 claim without same-SHA Build/TRX/artifact PASS; hardware L4 remains NOT VERIFIED.
- New exact-head SkipDBv2 and AI handoff checks are pending.

---

## 2026-12-02 — Exercise compaction against a forged in-memory free-list cache

- Parent main SHA: `6196f3365af0b73952fbcfe8c06574e961bfe111`; free-list cache implementation `f32f4f4f9f55995b9c449a9ca61f520d422a597f`, checker syntax repair `b19605d1ff69f93735d5e346448b23009c6d15bc`, and checker count adjustment `6196f3365af0b73952fbcfe8c06574e961bfe111`.
- Exact SkipDBv2 #46828997972 on `f32f4f4` initially stopped at a Python syntax error (missing quote at line 695). Exact #46829252893 on `b19605d` then stopped at a semantic checker count: the new preflight added one call to the centralized stream-readiness helper. The subsequent checker-only adjustment expected the fourth occurrence.
- Exact SkipDBv2 #46829646909 on `6196f33` now PASS: source checker, configure, full build, and CTest 59/59. This validates the cache fix and direct forged-cache regression.
- Extended the regression once more to forge `firstEmptyPos` and invoke public `UDB_compactStep()`; this verifies the compaction preflight cannot consume a header-shaped payload offset. Expected outcome is zero compaction steps, cache cleared, DB still open and payload intact.
- Exact `b19605d` NVRAM #46828997906 has since completed PASS. XY-C1 #46828997908 remained in progress at last poll; no L3 claim without same-SHA Build/TRX/artifact PASS. L4 remains NOT VERIFIED.
- This new test-path commit triggers another exact-head SkipDBv2 run.

---

## 2026-12-02 — Fix the free-list checker literal and rerun exact-head validation

- Parent main SHA: `f32f4f4f9f55995b9c449a9ca61f520d422a597f`; the free-list implementation/test slice is committed as `f32f4f4f9f55995b9c449a9ca61f520d422a597f`.
- Exact SkipDBv2 #46828997972 failed before the source-contract checks ran: `scripts/check_skipdbv2_regression.py` contained a missing closing quote in the UDBCompact source-map string for the one-time free-list preflight. The Python parser reported an unterminated string literal at line 695. Configure/build/CTest were skipped; no C source or regression failed.
- This checker-only follow-up closes that string literal. The underlying cache validation, in-memory payload-interior regression, and bounded compaction fast-path code are unchanged.
- On exact SHA `f32f4f4`: Process inventory #46828997933 passed; AI handoff #46828997922, MiniUPnP NFQUEUE #46828997837, UDP #46828997860, select-FD #46828997995, and 802.1x #46828998117 passed. NVRAM #46828997906 and XY-C1 #46828997908 were still running at last observation.
- A corrected exact-head SkipDBv2 run must pass source checks, full build and CTest 59/59 before this slice is complete. L3 is not claimed without same-SHA Build/TRX/artifact PASS; L4 remains NOT VERIFIED.

---

## 2026-12-02 — Validate the public in-memory UDB free-list cache

- Parent main SHA: `9cfff547b6365813bd95f00c8e69c0f9b84c8246`; frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Public `UDBRecords_firstEmptyRecord()` previously trusted the exposed in-memory `firstEmptyPos` and parsed it using the raw known-position reader. A caller could point the cache into a live record payload containing a valid-looking EMPTY header, causing it to be returned as free space.
- The public accessor now validates the cache with `UDBRecord_headerAtBoundary_()`, requires the persisted tag to be EMPTY, and falls back to the validated sequential scan when stale. A private known-position helper is reserved for compaction after the public cache validation.
- Compaction performs this full-chain cache check once at the beginning of each bounded time slice; inner iterations use the private helper, so it does not add a full-file scan per moved row.
- Added a regression that directly forges the in-memory `firstEmptyPos` to an EMPTY header embedded in a live payload, then verifies rejection, cache clearing, database openness, and intact payload. The source checker enforces both public validation and the compaction fast-path split.
- Predecessor exact-head SkipDBv2 #46828744262 on `9cfff547` passed the full workflow (all 59 CTest cases); Process inventory #46828744401 passed. NVRAM #46828744377 and XY-C1 #46828744276 were still in progress at last observation. No L3 claim without same-SHA Build/TRX/artifact PASS; L4 remains NOT VERIFIED.
- Current free-list slice requires a new exact-head SkipDBv2 build/CTest before it can be called complete.

---

## 2026-12-02 — Validate public UDB record headers at physical boundaries

- Main parent for this slice: `7ef2bfa2fb57dceb524f1bfcf37c4a7ced68ab8c`; frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Public `UDBRecord_readHeader()` previously parsed any syntactically valid header at the caller's byte offset, including a fake header embedded in a live record payload. It now verifies the complete physical record chain before publishing the persisted header; invalid payload-interior offsets fail closed.
- Moved the raw parser behind `UDBRecordInternal.h` and switched the chain walker, trusted cursor, payload, and free-list paths to that helper. PID-indexed record access remains on the trusted O(1) path; only untrusted public offsets pay for boundary validation.
- Added real-boundary acceptance and payload-interior rejection regressions, including JFile cursor preservation; extended the SkipDBv2 source checker for public/private reader separation.
- Predecessor exact-head SkipDBv2 #46826252122 passed build and all 59/59 CTest cases. The earlier #46826018605 failed because its regression fixture reused the real row offset instead of restoring the payload-interior offset; this was corrected before #46826252122. New slice Actions are pending until the resulting main SHA is checked.
- L3 is not claimed without same-SHA Build/TRX/artifact PASS; hardware/router L4 remains NOT VERIFIED.

---

## 2026-12-02 — Public relative-cursor header trust boundary

- Source checkpoint: `b42798e0d5466e2f30322cfb027f0b8b14057530` (`unknown`); backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Hardened public `UDBRecords_recordAfter_()`: after validating the caller's position against the physical chain, it copies the persisted header into a temporary record before deriving the next position. This prevents a forged cached `header.size` on an otherwise genuine record boundary from advancing into payload bytes.
- Regression added: `UDBRecords_recordAfter_ trusted a forged cached header size`; checker contract updated.
- Implementation/test/checker markers: implementation present / regression present / checker present.
- Exact source-SHA Actions:
- SkipDBv2 Regression #46826018605: completed/failure (linux-regression=failure)
- Next: inspect the exact-SHA SkipDBv2 result and continue auditing public record-pointer entry points. L3 requires same-SHA Build/TRX/artifact; L4 remains NOT VERIFIED.

---

## 2026-12-02 — Startup PID-index reconciliation checkpoint

- Source checkpoint: `123dca840734a646f4a368b5548820941d1a255a` (`unknown`); frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Startup validation was added in `ed68179` to enforce a bijection between live physical records and nonzero PID-index slots, detecting persisted index offsets into payload interiors without adding runtime O(n) work.
- The first exact-head regression run for `ed68179` exposed two compatibility failures: the low-level record-storage test reopens a manually written PID 77 row without an index entry, and empty-index startup must accept `pid_count == 0`. The follow-up patch is reflected as `not present` on the source checkpoint.
- Exact-head workflow states:
- SkipDBv2 Regression #46825063189: in_progress/PENDING
- Next: inspect exact source-SHA regression logs, ensure validation uses a temporary cursor and restores file positions, then proceed with the next independent UDB consistency issue. Do not claim L3 until same-SHA Build/TRX/artifact are PASS; L4 remains NOT VERIFIED.

---

## 2026-12-02 UTC — Close JFile rollback/dirty-state and UDB free-list boundary gaps

- Main parent at start of this slice: `95c364e81a7a0f87476305b553030542b88b2935`; frozen backup remained `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- `f6ae7755`: when a failed journal write cannot be flushed, `JFile_fwrite` now closes the stream rather than truncating/reusing a possibly buffered stream. Linux/GNU link-wrapper regression injects payload fwrite + rollback fflush failures and verifies reopen discards the incomplete tail.
- `8e65e9f`: `JFile_needsSync` now reports a failed `ftell` as pending/dirty; wrapped-ftell regression verifies the fail-closed state.
- `b6b49a7`: public `UDBRecords_firstEmptyRecordPos_()` split from an internal trusted setter; public path verifies actual physical record boundaries. Its first exact SkipDBv2 run failed only because the implementation callers omitted `UDBRecordsInternal.h`.
- `31b60ba`: fixed those two includes and made the source checker require them. Exact SkipDBv2 #46820748773: integration checker, Configure, all targets and tests PASS.
- `c458ed2`: persisted first-empty offsets are now validated against the physical extent chain and EMPTY tag before being trusted; added a payload-interior fake-header regression. Exact SkipDBv2 #46820930173: PASS.
- `145ab84`: public free-list setter now also rejects a real but live record boundary; regression verifies both live-record and payload-interior rejection leave the journal unchanged. Exact SkipDBv2 #46821066939: integration checker, Configure, full build and CTest PASS; Process inventory #46821066979 PASS.
- Exact current XY-C1 #46821067015 and NVRAM audit #46821067064 were IN_PROGRESS at checkpoint. Do not claim current L3 until same-SHA Build/TRX/artifact are all green. Hardware/router L4 remains NOT VERIFIED.
- Resulting documentation checkpoint: THIS COMMIT.

---

## 2026-12-02 UTC — Guard public UDB header writes with physical boundaries

- Parent main SHA: `95c364e81a7a0f87476305b553030542b88b2935`; frozen backup unchanged at `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- `UDBRecord_saveHeader()` was a remaining arbitrary-offset write path. A caller could forge a UDBRecord with an offset inside a payload, set its cached header, and journal new header bytes over user data.
- Split out `UDBRecord_saveHeaderAtKnownPosition_()` in a private internal header for callers that already validate or construct a physical extent. Public saves validate existing offsets through the persisted extent chain, preserve PID/payload size and permit only NORMAL→EMPTY tag changes. EOF append remains supported.
- Updated removal, append and all four compaction header writes to use the internal helper. Compaction's residual-hole split cannot use a disk-only boundary check because the new residual boundary is constructed inside the previous empty extent during the transaction.
- Extended the forged payload-header regression to attempt a public header save and assert rejection with zero journal bytes before testing direct/wrapper removal rejection and owner payload preservation. Static checker verifies trusted helper is internal-only and the call sites are wired.
- Parent SkipDBv2 #46817933291 on `95c364e`: checker, Configure, full build and regression tests PASS. Parent NVRAM #46817933372: PASS. Parent XY-C1 #46817933346: host-only PASS; Build/TRX/artifact skipped because no firmware inputs changed.
- Resulting commit: THIS COMMIT.

---

## 2026-12-02 UTC — Fix UDB payload-boundary test API usage

- Parent main SHA: 856aec4cf060646ccdc80c2c680eeac9d824be76; frozen backup remains 72f4f157a084f8184b9597ca5bf334b8080e5807.
- SkipDBv2 #46817720021 passed source checker and CMake configure, then failed compiling udb_record_storage.c because the new test called private UDB_recordAtPid_ without including UDBInternal.h. This was test-source API misuse, not a production compile failure.
- The fixture creates a fresh database containing exactly one row, so it now obtains that row using the public UDBRecords_firstRecord() API and verifies its PID before constructing the forged interior offset.
- No production code changed. Resulting commit: THIS COMMIT.

---

## 2026-12-02 UTC — Repair SkipDBv2 source checker syntax

- Parent main SHA: 3d3d724bdac1e02c4cacd31db8ec3649dc4981f8; frozen backup remains 72f4f157a084f8184b9597ca5bf334b8080e5807.
- SkipDBv2 #46817518649 on 3d3d724 failed in Python parsing before source checks: the updated source contract omitted a closing quote and comma for the exported UDBRecord_headerAtBoundary_ matcher. Fixed the exact list entry.
- The checker continues to require removal to use the shared physical-boundary helper and the helper definition to be externally visible. No production or test source changed.
- On prior SHA 977ddee, AI handoff, UDP, select, 802.1x, NFQUEUE, Process inventory and NVRAM checks passed; XY-C1 was still pending.
- Resulting commit: THIS COMMIT.

---

## 2026-12-02 UTC — Align UDB boundary checker with shared helper

- Parent main SHA: `977ddee7bfce00e1027638ceedad5d4b3aedc334`; frozen backup: `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Exact SkipDBv2 #46817202789 failed before configure/build/CTest: the source-contract list expected the old `UDBRecord_readHeader(self)` body and required the boundary helper to remain static. The production change intentionally exports that helper and has removal consume the validated on-disk header.
- Updated both stale source-checker expectations and zero-initialized the fake embedded record header before copying it into the payload, including structure padding.
- Exact SHA AI handoff #46817202761, MiniUPnP UDP #46817202756, select #46817202810, 802.1x #46817202865, NFQUEUE #46817202902 and Process inventory #46817202930 PASS. NVRAM #46817202864 and XY-C1 #46817202814 remained in progress at last poll.
- Resulting commit: THIS COMMIT.

---

## 2026-12-02 UTC — Reject UDB removal offsets inside record payloads

- Parent main SHA: `084f73d1d849a37b0fbbb2bbae658e1d543233bc`; frozen backup: `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Confirmed integrity bug: `UDBRecord_remove()` read and accepted any valid-looking `UDBRecordHeader` at caller-supplied `self->pos`; it did not prove that the offset was a real record boundary. The public record struct and `UDBRecords_removeRecord_()` therefore allowed a crafted payload containing header-shaped bytes to be modified as a fake tombstone.
- Reused the existing physical extent-chain validator from `UDBRecordMove.c` as a shared function, declared it in `UDBRecord.h`, and made removal validate the actual on-disk header only after the complete record chain confirms the position is a boundary.
- Added `udb_record_storage_test` fixture that embeds a valid-looking header one byte into a real payload, verifies direct and wrapper removal both reject it, asserts no journal records were emitted, commits the empty transaction, and checks the owning payload remains byte-for-byte unchanged.
- Updated `check_skipdbv2_regression.py` with boundary-helper wiring and regression-presence contracts. Existing CMake target and SkipDBv2 workflow already include this test file; no workflow changes needed.
- Exact MTD #46816500555 on `084f73d` PASS; NVRAM audit #46816500567 PASS; XY-C1 #46816500823 on `084f73d` was still in progress at last poll. No router L4.
- Resulting commit: THIS COMMIT.

---

## 2026-12-02 UTC — Bound MTD writes to remaining physical capacity

- Parent main SHA: 6e702be0fcf7ef9ea173fadb5c0039423573f3a6; frozen backup: 72f4f157a084f8184b9597ca5bf334b8080e5807.
- The no-erase path bypasses the erase/rollover loop, which previously contained the only partition-exhaustion check. A no-erase image could therefore attempt writes beyond the remaining physical MTD window.
- Added overflow-safe capacity accounting for already-written bytes, skipped bad blocks and the next buffered chunk. The guard runs before every MTD write, protecting no-erase mode and reinforcing the erased-write invariant.
- Extended the existing GNU89/Werror/ASan/UBSan offset test with exact-fit, overrun, skipped-block and SIZE_MAX arithmetic cases; static source checker asserts the guard is wired into mtd_write().
- Exact MTD #46816275803 on `6e702be0` PASS, including all shell/C regressions and Python checker. Exact AI handoff #46816275633, UDP #46816275585, 802.1x #46816275602, NFQUEUE #46816275581 and select #46816275616 PASS. NVRAM #46815861080 on production SHA `bd76518` PASS; XY-C1 #46815861172 was still building.
- Resulting commit: THIS COMMIT.

---

## 2026-12-02 UTC — Correct Python regex escaping in MTD offset checker

- Parent main SHA: e53832541cc96adcde400a42c4d085ef42c308c2; frozen backup remains 72f4f157a084f8184b9597ca5bf334b8080e5807.
- The MTD workflow on `893a078` passed all shell/C regressions; its checker then failed because two newly added source-range assertions were whitespace-sensitive. Commit `e5383254` converted them to regex but emitted two literal backslashes in Python raw strings, which would miscompile the patterns.
- Replaced the malformed patterns with correct single-escaped raw regexes. No production C code or tests changed.
- Same ancestor AI handoff #46816029167, UDP #46816029169, 802.1x #46816029177, NFQUEUE #46816029208 and select #46816029238 PASS. XY-C1 #46815861172 and NVRAM #46815861080 still needed final status.
- Resulting commit: THIS COMMIT.

---

## 2026-12-02 UTC — Make MTD offset checker tolerate wrapped helper arguments

- Parent main SHA: 893a0789f398339d93548e964f6995cb4227eade; frozen backup unchanged at 72f4f157a084f8184b9597ca5bf334b8080e5807.
- MTD #46816029228 on checker parent `893a0789` completed all shell and C regressions successfully but failed at source checker line 484 because the new offset policy call wraps its arguments across source lines.
- Replaced two literal argument-substring assertions with whitespace-tolerant regular expressions for the preflight and per-open offset window calls. No production source or C tests changed.
- Same SHA AI handoff #46816029167, UDP #46816029169, 802.1x #46816029177, NFQUEUE #46816029208 and select #46816029238 all PASS. XY-C1 #46815861172 and NVRAM #46815861080 on production source SHA `bd76518` remained in progress at last poll.
- Resulting commit: THIS COMMIT.

---

## 2026-12-02 UTC — Align MTD offset checker with physical-address paths

- Parent main SHA: bd76518c73785d35c9a56a8d075e1ff0152b2bf3; frozen backup: 72f4f157a084f8184b9597ca5bf334b8080e5807.
- Exact MTD run #46815861316 on production SHA `bd76518c73785d35c9a56a8d075e1ff0152b2bf3` passed every shell and C regression, including the new offset-mapping test. The final static checker failed only because its rollover slice still searched for the old relative boundary and bad-block call; it also expected the old relative JFFS2 argument.
- Updated the slice to track the new remaining-capacity condition and absolute bad-block query, and updated the JFFS2 call contract to require the translated physical offset. No production code or test changes in this follow-up.
- Same SHA AI handoff #46815861111, Process inventory #46815861181 and workflow-size guard #46815861306 PASS. NVRAM #46815861080 and XY-C1 #46815861172 were still running at the last poll.
- Resulting commit: THIS COMMIT.

---

## 2026-12-02 UTC — Bind MTD rollover checks to the physical-boundary source region

- Parent main SHA: ac099690b9429b20c30f782da28a737bbb3fe7cf.
- Exact-SHA MTD #46814855062 passed all shell and GNU89/ASan/UBSan C regressions but failed at checker line 191: `mtd_rollover_partition_progress_valid()` executes before the descriptor-close helper, not inside the close helper's source slice.
- Moved that assertion to the end-of-partition-to-bad-block-query region and replaced the remaining single-line `mtd_rollover_is_partition_exhausted((size_t)mtdsize...)` match with stable function/argument-fragment checks. Added assertions for saved ENOSPC cleanup in the final-partition branch.
- Exact SHA handoff #46814855021, NFQUEUE #46814855052, select #46814855065 and 802.1x #46814855032 queued/in progress; UDP #46814854897 in progress. Production XY-C1 #46814739578 on `898f3a5` remained at Build XY-C1 at last poll.
- Resulting commit: THIS COMMIT.

---

## 2026-12-02 UTC — Make rollover checker robust to wrapped function arguments

- Parent main SHA: a9f35192057a72e14315f1ce6f9bd580820bd715.
- Exact-SHA MTD #46814495387 on `898f3a50ab5d9d6caa1e711cb5c40a9ad9b7fa5b` passed all shell and C tests but failed at checker line 188 because the five-argument close cleanup call wraps across lines.
- Split the assertion into stable function-prefix and trailing-argument checks and bind it to the progress-validation portion of the rollover block. This is a checker-only repair.
- On parent `898f3a5`, AI handoff #46814495390, process inventory #46814495427, MiniUPnP select/UDP/NFQUEUE #46814495456/#46814495481/#46814495534 and 802.1x #46814495500 PASS. NVRAM #46814495688 and XY-C1 #46814495421 were still running.
- Resulting commit: THIS COMMIT.

---

## 2026-12-02 UTC — Fix MTD rollover checker whitespace and preserve final ENOSPC

- Parent main SHA: 898f3a50ab5d9d6caa1e711cb5c40a9ad9b7fa5b.
- Exact-SHA MTD run #46814495387 ran all shell checks and C regressions successfully, including buffer capacity, close error, geometry and JFFS2 tests; the final Python checker failed at line 188 because its one-line literal did not match the production call's wrapped arguments.
- Replaced the whitespace-sensitive assertion with separate call-prefix and trailing-argument assertions. Also saved ENOSPC before `fprintf()` in the no-next-partition path, so logging cannot accidentally replace the error returned to the caller.
- Exact-SHA AI handoff #46814495390 PASS; process inventory #46814495427 PASS; MiniUPnP select/UDP/NFQUEUE #46814495456/#46814495481/#46814495534 PASS. NVRAM #46814495688 and 802.1x #46814495500 were pending; XY-C1 #46814495421 was at Build XY-C1. No firmware L3/L4 claim.
- Exact Actions on this corrected head are authoritative.
- Resulting commit: THIS COMMIT.

---

## 2026-12-02 UTC — Correct NAND bad-block accounting and reject incompatible MTD erase geometry

- Parent main SHA: b2207921e9c59ac07f8ce9a319a4f7cd63f16048.
- Rollover queried `MEMGETBADBLOCK` at `e == mtdsize`, an out-of-range offset that can abort before the next partition opens. It also treated `e - w` (skipped NAND bad-block bytes after partition exhaustion) as a tail to write beyond the partition, advanced a buffer offset beyond valid data, and did not reset `skip_bad_blocks`.
- Rollover now detects physical partition end before bad-block/erase ioctls, validates `written_bytes == partition_size - skipped_bad_bytes` and erase alignment, closes the old descriptor without a bogus tail, then resets `w`, `e`, and `skip_bad_blocks`. The final partition reports ENOSPC without an out-of-range bad-block query; the invalid buffer offset is removed.
- Preflight rejects non-erase-aligned partition sizes and mixed erase sizes in a colon-separated image stream before any flash write. The current writer consumes erase-sized blocks and cannot safely carry a differently sized block to the next partition.
- Added regression cases for equal/different erase geometry, partition-size alignment, zero/one/multiple bad blocks, premature rollover, overshoot and unaligned progress. Existing MTD workflow compiles these tests with GNU89 and sanitizer flags.
- Parent exact-SHA MTD #46813411652 PASS and AI handoff #46813411669 PASS on `b2207921e9c59ac07f8ce9a319a4f7cd63f16048`; parent NVRAM #46813136821 PASS. Parent XY-C1 #46813136595 on `37114a42` remained in Build XY-C1 and does not validate this production update.
- Local test/ASan results to be recorded after execution. No physical-router L4 claim.
- Resulting commit: THIS COMMIT.

---

## 2026-12-02 UTC — Repair the MTD buffer-capacity checker after allocation refactor

- Parent main SHA: 37114a42d7aa66fc6750956f852c313cbe3635dd.
- Exact MTD workflow #46813136669 passed all shell regressions and every C test, including the new ASan/UBSan mixed-partition buffer-capacity regression. It failed only at the final `check_mtd_storage_save.py` assertion expecting the removed `if (!buf)` allocation pattern inside `mtd_check()`.
- Updated the static contract to require `mtd_buffer_reserve(realloc, &buf, &buf_capacity, ...)` in the actual preflight body, the global capacity tracker, and ENOMEM fallback in the new policy. No production code changed.
- Parent exact-SHA AI handoff #46813136580, workflow-size #46813136576, MiniUPnP #46813136603/#46813136636/#46813136651, 802.1x #46813136579, process inventory #46813136679 and process-lifecycle regression #46813136655 PASS. XY-C1 #46813136595 remained in Build XY-C1; NVRAM audit #46813136821 remained in raw ioctl/kernel caller audit. No firmware L3 or hardware L4 claim.
- Local Python checker source assertions reviewed against current integration; exact Actions rerun on this new commit is the authoritative validation.
- Resulting commit: THIS COMMIT.

---

## 2026-12-02 UTC — Size the MTD image buffer for every partition in a target list

- Parent main SHA: ac2c857fa2ce25ae374b5fa5295f8c85d6e33e84.
- `mtd_check()` allocated the global image buffer using only the first partition's erase size. A later colon-separated partition can expose a larger erase size; on rollover, `mtd_check_open()` updates global `erasesize`, then `mtd_image_read_block()` could overrun the smaller first-partition allocation.
- Added `mtd_buffer_reserve()` and a tracked capacity. Preflight grows the reusable buffer for every partition without shrinking it; successful `realloc` preserves already-read image-prefix bytes, and allocation failure leaves the old pointer/capacity intact and maps a missing allocator errno to ENOMEM.
- Added a sanitizer-enabled regression for 4 KiB → 16 KiB partition growth, no shrink on smaller later partitions, content preservation, allocation failure/errno precedence and missing callback validation. MTD workflow filters/build step and XY-C1 production-input detector include the new header.
- Local validation: GNU89 `-Wall -Wextra -Werror`, AddressSanitizer, UndefinedBehaviorSanitizer and leak detection — PASS.
- Parent exact-SHA MTD #46812679657 and AI handoff #46812679659 PASS on `ac2c857fa2ce25ae374b5fa5295f8c85d6e33e84`. XY-C1 #46812679658 was still at `Build XY-C1`; NVRAM #46812679606 was auditing raw ioctl paths. This production-header change should trigger a new exact-SHA target build; no Build/TRX/artifact result is claimed.
- No physical-router L4 claim.
- Resulting commit: THIS COMMIT.

---

## 2026-12-02 UTC — Propagate MTD preflight descriptor close failures

- Parent main SHA: 7ee93aaab405d4e1993dc8123ed45137569469be.
- `mtd_check()` opened every partition for preflight and then discarded `close(fd)` results. A close error could therefore be reported as a successful write-target preflight.
- Successful preflight now passes the close result through the shared `mtd_close_result()` policy. A failed close logs the affected partition, frees the colon-list copy, restores the close errno and rejects the target before any write begins. The earlier allocation-failure path continues to preserve its primary ENOMEM.
- The close-result regression now names the preflight case explicitly, while the static checker binds this policy call to `mtd_check()`.
- Local validation: existing close-result helper regression under GNU89 `-Wall -Wextra -Werror`, ASan/UBSan and leak detection — PASS.
- Parent exact-SHA MTD #46812485125 and AI handoff #46812485188 PASS on `7ee93aaab405d4e1993dc8123ed45137569469be`. XY-C1 #46812485111 and NVRAM #46812485055 were still running at last poll; no target Build/TRX/artifact claim.
- No physical-router L4 claim.
- Resulting commit: THIS COMMIT.

---

## 2026-12-02 UTC — Return MTD unlock-open failures to the caller

- Parent main SHA: 681ff09d16f471690c67d529940eb3a9b62e9eb1.
- `mtd_unlock()` was a status-returning helper but called `exit(1)` when `mtd_check_open()` failed. This bypassed its own string cleanup and prevented callers from receiving the failure result.
- Open failures now record a normalized errno, mark the operation failed, and continue to independent partitions in a colon-separated request. The helper returns the first error after freeing the duplicated device list. MEMUNLOCK/close failures use the same first-error policy.
- Extended the existing unlock regression to verify first-error retention, later-error precedence and EIO fallback when the open callback reports no errno. The source checker now rejects process exit from `mtd_unlock()` and binds the return/continue path.
- Local validation: GNU89 `-Wall -Wextra -Werror`, AddressSanitizer, UndefinedBehaviorSanitizer and leak detection — PASS.
- Parent exact-SHA MTD workflow #46811993317 on `681ff09d16f471690c67d529940eb3a9b62e9eb1` PASS, including rollover, close-result and all existing writer regressions. AI handoff #46811993332 PASS; process inventory #46811993383 and MiniUPnP/802.1x suites #46811993156/#46811993189/#46811993237/#46811993241 PASS. XY-C1 #46811993257 was still in Build XY-C1 on the parent SHA; its Build/TRX/artifact result is not claimed.
- No physical-router L4 claim.
- Resulting commit: THIS COMMIT.

---

## 2026-12-02 UTC — Complete MTD partition rollover tail writes and refresh checker contracts

- Parent main SHA: 55942bf43be7ea0fe1396fb1ffe9ea3766480a9a.
- Review found that the rollover helper treated a legal positive short `write()` as fatal and did not retry `EINTR`. The MTD tail must be fully written before the old partition is closed and the next partition is selected.
- Updated `mtd_rollover_finish_partition()` with an offset-aware completion loop, EINTR retry, zero-progress and over-report rejection, exactly-once close, and primary-write-error preservation when close also fails. Invalid tail input closes a supplied descriptor before returning `EINVAL`.
- Expanded the GNU89 regression for partial-write completion, interruption, partial-write-then-`ENOSPC`, close-error precedence, zero progress, over-reporting, empty-tail and invalid-input cleanup. Updated the source checker to require those cases and to match the new `mtd_close_result()` erase-close aggregation rather than the removed inline close check.
- Local validation: GNU89 `-Wall -Wextra -Werror`, AddressSanitizer, UndefinedBehaviorSanitizer and leak detection — PASS.
- Exact parent MTD run #46811738729 on `55942bf43be7ea0fe1396fb1ffe9ea3766480a9a` failed only in the stale source checker assertion for the newly factored close-result policy. All preceding shell and MTD tests passed, including the new close-error precedence regression. Checker-only fix is included in this slice.
- XY-C1 run #46811738869 on parent SHA `55942bf43be7ea0fe1396fb1ffe9ea3766480a9a` was IN_PROGRESS at last poll; this new production header change should trigger a new exact-source target build. No physical-router L4 claim.
- Resulting commit: THIS COMMIT.

---

## 2026-12-02 UTC — Restore fail-closed MTD dump and writing-status helpers

- Parent main SHA: 7a147265531dd5ae1eb0e44f8a3b714e0547afd7.
- XY-C1 link diagnostics showed two preexisting references in mtd.c without definitions: indicate_writing() and mtd_dump(). Restored the status helper and a checked MTD dump implementation.
- mtd_dump_policy.h provides injectable range-copy logic: exact start seek, bad-block boundary detection/skipping, EINTR/short-read completion, full stdout writes, explicit requested-length checks and partition-bound validation. mtd_dump() preserves errno through cleanup and reports close errors; CMD_DUMP now propagates failure to the CLI result.
- mtd_block_is_bad() now returns MEMGETBADBLOCK ioctl errors instead of terminating the process. Image-write and dump callers handle negative query results distinctly from bad blocks.
- Added sanitizer-enabled MTD regression for default/explicit ranges, bad-block skip, unaligned offset, EINTR, short read/write, hard read/write, early EOF, bad-block seek and query errors. Workflow filters and XY-C1 input detector include the new production header.
- Exact new-SHA tests/target Build/TRX/artifact pending. Parent SHA 7a147... MTD workflow #46806940394 PASS including JFFS2 input regression. No router L4 claim.
- Resulting commit: THIS COMMIT.

---

## 2026-12-02 UTC — Repair JFFS2 input regression declaration order

- Parent: 19de43398f5c837f55089adb041789ccd6cb8564.
- Exact MTD Actions #46806723322 caught a C test harness issue before executing the new input cases: reset() initialized callback-state globals declared later, so GNU89 compilation failed with undeclared identifiers. All earlier MTD host regressions in the same job passed; the new JFFS2 test and final static checker were skipped.
- Moved the mock open/fstat/read/close state declarations above reset(); no production code changed in this repair.
- Exact-SHA rerun is pending. Do not report the JFFS2 source-input callback test as passing until it compiles and executes.
- Separate XY-C1 run #46806723280 was still in progress; its previous source SHA link failure on missing indicate_writing/mtd_dump requires investigation.

---

## 2026-12-02 UTC — JFFS2 source input errors fail closed

- Parent: 02bb4fb424f17003d409eafa76e373bd8d14c903 (docs-only descendant of JFFS2 output source SHA 5a44929ce4288bc3919e962bc5d68ad7301fd5f4).
- The JFFS2 source-file path now opens once and fstats the same read-only descriptor; source sizes are checked against the unsigned 32-bit inode field. Open/read retry EINTR; hard errors and missing errno are not treated as EOF; streamed bytes must match the fstat size; close is always attempted and cannot overwrite a primary error.
- Both embedded and standalone append paths require add_file() success. Buffer-construction helpers stop after an output error, preventing additional directory/inode nodes from being generated after a failed flush.
- The MTD host workflow already compiles the expanded callback regression with GNU89/Werror/ASan/UBSan. Tests cover open retry/failure, fstat error and UINT32 size bound, read EINTR/EOF/hard error, and close/primary-error precedence.
- This callback regression has not been run locally; exact new-SHA MTD Actions are pending. Previous output-flush SHA 5a44929... MTD Actions #46805186099 passed. XY-C1 on that source SHA failed at link because mtd.c references missing indicate_writing() and mtd_dump(); no TRX/artifact was produced.
- Next: inspect exact current Actions, then repair those two missing mtd.c routines and rerun XY-C1. No target build or hardware L4 claim.

---

## 2026-12-02 UTC — JFFS2 read/seek/close hardening checkpoint

- Parent: `03b144154373fa71272de94094531b83475eebd5`.
- JFFS2 append command now propagates `mtd_write_jffs2()` status to the CLI. `add_file()` rejects stat/open/read/close failures and distinguishes clean EOF from hard read errors; both callers propagate its failure.
- Append output seek uses checked absolute-seek policy. Output MTD descriptor close sites are guarded; source checker enforces the no-unchecked-output-close contract.
- The MTD workflow and XY-C1 production-input detector track JFFS2 source and its read-policy header. Exact-head Actions above must be read as pending or concluded; docs-only handoff update does not itself validate firmware.
- Next: audit JFFS2 buffered-output `prep_eraseblock()`, `pad()`, and `pad_jffs2()` for erase/write/seek failure propagation. No MIPS/uClibc or physical router L4 claim.

---

## 2026-12-02 UTC — JFFS2 append/read/seek failure propagation checkpoint

- Parent: 5a44929ce4288bc3919e962bc5d68ad7301fd5f4.
- Prior MTD writer slices now represented in main include explicit unlock result handling, JFFS2 command status propagation, JFFS2 source input read/close handling, and a checked absolute seek before appending to the MTD output.
- JFFS2 input read policy distinguishes positive short reads, clean EOF and hard errors; retries EINTR only. Regression covers partial data followed by EIO, EINTR then data, clean EOF, impossible over-reported length and invalid callback. Local GNU89 -Wall -Wextra -Werror build was run for the helper test.
- The JFFS2 input helper is included in the MTD workflow and its header/source are XY-C1 production inputs. Exact-head Actions state is captured above in SESSION_HANDOFF; do not infer a firmware build from host-test completion.
- Still open: JFFS2 pad/pad_jffs2/prep_eraseblock output write/erase error propagation. Next source task is to fail closed if those buffered output operations fail.

---

## 2026-12-02 11:40 CST (UTC+8) — Fail closed on JFFS2 MTD output errors

- Parent main SHA: 37ef23d25b0b5fd851b35a017ccb105100574d5a; this follows the separate caller fix that makes CMD_JFFS2WRITE propagate the generator's return status.
- Root cause: JFFS2 pad()/pad_jffs2() ignored bad-block skip seeks, erase results, page/raw writes and did not return failure to mtd_write_jffs2(). A failed flash operation could still advance the logical partition offset and later return success; embedded-image JFFS2 append also ignored its helper's negative result.
- Added a shared checked eraseblock flush policy, bounding bad-block scans before the next marker, preserving NAND page-write/skip layout, completing short writes, checking erase/write/seek results, retaining the first output error and checking the final seek/close. Embedded JFFS2 append now propagates the relevant output failure.
- Regression injects erase EIO, hard write ENOSPC, partial-then-EIO, zero-progress write, NAND-page seek ESPIPE and invalid page geometry. Local GNU89/Werror/ASan/UBSan helper regression: PASS.
- Added exact production paths to XY-C1 input detection and a sanitizer-enabled MTD workflow step/source contract. Exact new-SHA MTD/XY-C1 Actions are pending after publish.
- Remaining: source-file stat/open/read/close failures and target-specific trx_fixup return semantics are not yet audited. No MIPS/uClibc build or physical-router L4 claim.
- Resulting commit: THIS COMMIT.

---

## 2026-12-02 UTC — Propagate JFFS2 append result to CLI status

- Parent: e1ec49fcf7dde6d3ce44a4a8a4e34270ed8e93f5.
- Root cause: mtd_write_jffs2() already returns -1 on allocation/no-space/open failures, but CMD_JFFS2WRITE discarded the int and the CLI returned command_status unchanged.
- Changed command dispatch to set command_status=1 on mtd_write_jffs2() failure; reboot is already gated on command_status==0.
- Added source-contract assertion in check_mtd_storage_save.py. Existing MTD workflow watches mtd.c and will re-run the full MTD host regression set for this commit.
- Unlock helper host test passed. MTD workflow #46803980113 passed shell syntax/save/load/backup and all image-read/seek/erase/rollover/buffer/unlock C regression steps, then failed only at Python checker selector; the current main commit fixed its escaped-newline boundary.
- Next: audit internal jffs2.c source read/write/erase/seek/close failure paths; caller status propagation alone does not imply every internal failure is detected.

---

## 2026-12-02 UTC — Propagate explicit MTD unlock failures

- Parent: 9393fb0d72d4647ffc5e6d806256b93b3114b07c.
- Root cause: mtd_unlock() ignored ioctl(fd, MEMUNLOCK, ...) and close(fd), then returned 0. The explicit CMD_UNLOCK caller also discarded its result, reporting success after a failed unlock.
- Added a GNU89 policy helper that requires MEMUNLOCK and close to succeed, always attempts close even after ioctl failure, and preserves the first errno. mtd_unlock() now aggregates failures over colon-separated devices, handles strdup allocation failure, and emits per-device diagnostics.
- Only explicit CMD_UNLOCK promotes unlock failure to process failure. Automatic pre-erase/pre-write unlock remains best effort because later erase/write operations have independent checked statuses.
- Host fault injection covers success, ENOTTY with close still required, EBADF close failure, dual errors preserving ioctl errno, and invalid callback. Local cc -std=gnu89 -Wall -Wextra -Werror passed: MTD unlock failure propagation regression: PASS.
- MTD workflow and XY-C1 path detector include the policy header/test. Exact-SHA MTD/XY-C1 Actions pending after this commit.
- Prior MTD checkpoints: 9cf72a3 checks seek errors; 90b691c introduced erase-result propagation; 3717946 added rollover tail-write/close checks; 49049fa repaired checker source boundaries; f7855df fixed erase diagnostics; 9393fb0 checks exported buffer writes. MTD CI #46802902253 passed after checker repair and #46803243840 passed through buffer-write tests.
- Next: audit mtd_write_jffs2() and CMD_JFFS2WRITE result propagation.

---

## 2026-12-02 11:19:16 CST (UTC+8) — Propagate MTD image read failures to storage save status

- Parent checkpoint: `eef8cc7d2c64c5f19bd82183272997e91ba5044a` (the preceding concurrent commit added shared fail-closed save-lock creation to restore/erase/reset).
- Root cause: `mtd_write()` retried only EINTR/EAGAIN but, after any other image-file `read()` error, broke the inner loop and padded the incomplete block with `0xff`. The partial block could be written and the utility could return success, allowing `mtd_storage.sh::func_save()` to publish a hash for an incomplete archive.
- Added a GNU89-compatible image-block reader policy with explicit full-block / clean-EOF / hard-error results. Hard errors preserve partial bytes without padding; short final blocks retain legacy `0xff` padding. `CMD_WRITE` now propagates failure to process exit status, suppresses reboot on failure, and checks final MTD close.
- Regression covers partial read then EIO without padding, immediate EIO, EINTR/EAGAIN retry followed by a short clean EOF, and empty EOF. Isolated local `cc -std=gnu89 -Wall -Wextra -Werror` run: **MTD image read failure propagation regression: PASS**.
- Added the test to the MTD workflow and registered `mtd.c` plus its policy header in XY-C1 production-input paths; the firmware path-detector test now protects that registration.
- Parent `eef8cc7` exact-head CI: MTD shell #46801256904, Process #46801256887, USB storage #46801256857, GPIO #46801256943 and HTTPD security #46801256858 PASS. XY-C1 #46801256849 host checks passed, but Build XY-C1 was still IN_PROGRESS at this checkpoint; TRX/artifact pending.
- The writer-read source/test/checker/workflow/doc tree is an atomic commit rebased on `eef8cc7`; verify its new exact-SHA MTD and XY-C1 runs. No MIPS/uClibc target build or router L4 result is claimed.
- Next: audit remaining unchecked MTD seek/ioctl/erase/write and multi-partition rollover errors, starting with `lseek` and `MEMUNLOCK`.

---

## 2026-12-02 — Require full-sync durability at the UDB commit boundary

- `8500272920b6fed7fc27cd856a2313f22e1123a2` closes a crash-consistency gap: UDB's two-file commit marker now requires journaling and full-sync durability on both index and record streams. The guard is checked before marker or data/log opens, and rejects a stream whose public `JFile.fullSync` mode is disabled.
- The initial exact generic regression run #46796752362 exposed a checker/source-contract mismatch (not a CTest failure). Concurrent checker correction `48f6a207a641296f9e8084838f36542476262a63` passed exact generic run #46796922844.
- `cf9ab7ba186b8252c3c28b69a8ace3b18b8bba69` adds lifecycle regressions for disabling fullSync on each stream before open and midway through a transaction. Both index and records downgrade paths must reject the commit and preserve the last durable value across reopen.
- Exact `cf9ab7b` checks: Schedule Restore #46797312826 PASS (**59/59 CTest**, including `udb_transaction_lifecycle_test`); Generic SkipDBv2 #46797312831 PASS; Process inventory #46797312825 PASS; NVRAM transaction boundary #46797312839 PASS. XY-C1 workflow #46797312872 passed host/integration checks, but Build XY-C1, TRX verification and artifact upload were skipped because the firmware production-input detector found no production changes. No new firmware image or router L4 result is claimed.
- Adjacent RC review confirmed `start_lan()` hostname publication failure is retried fail-closed by DNSMasq preparation via `update_hosts_ap()`. Next source task: locate and audit the complete `write_storage_to_mtd()` implementation/caller chain for atomic publication and durability boundary gaps.

---

## 2026-12-02 — Close SkipDBv2 dirty-queue OOM propagation gaps

- `fa5aed26a7a776caeacfcd8043792877f4f98706` adds explicit byte-span prefix APIs so a binary prefix ending in NUL is not truncated; cursor and callback regressions cover neighboring keys.
- `2285629ed524c68bcc328f832c6803c6270626d8` makes insert/update/replace report dirty-queue allocation failures. The first exact regression exposed a Python `const` typo in the checker; `8a626f968db74679d024047c1a925f0083b3f335` corrects the checker.
- A further review found root creation could leave `SkipDB_open()` returning a nonzero PID after dirty-queue OOM closed UDB. `ebe114472c5d41e67cd1cffeb68bd9f4e2e7b700` checks UDB immediately after root loading and injects the same realloc failure during fresh-database open.
- Exact `ebe1144` schedule-restore #46794627919 PASS: build succeeded and CTest passed **59/59**, including the expanded dirty-queue OOM regression. Process inventory #46794627981, AI handoff #46794627816 and NVRAM audit #46794627791 PASS. Exact XY-C1 #46794627827 remained IN_PROGRESS at Build XY-C1; TRX/artifact pending. No L3 claim yet; physical-router L4 unverified.
- Generic `.github/workflows/skipdbv2-regression.yml` #46794624826 ended FAILURE with zero jobs; the dedicated CTest workflow passed, so the no-job anomaly remains separate and unexplained.
- Next: close exact XY-C1 Build/TRX/artifact on `ebe1144`; in parallel audit UDB write/storage/recovery error propagation for a concrete defect.

---

## 2026-12-02 — Checked AP-mode consumers, LAN logger state and VPN reapply build repair

- Checked AP/router-mode consumers were migrated from the lossy Boolean API: watchdog timer (#5c6623b), router-only sysctl refresh (#7957ea0), and WAN GPIO disconnect/reconnect/toggle (#76a57fc). Added a static scan over every C source under RC/shared; exact scanner #46780729257 and AI handoff #46780725752 PASS. Watchdog workflow fix #4b07cf6 has exact watchdog regression #46780198516 PASS.
- `9c7a3c6` replaces the lossy LAN restart `log_ipaddr` lookup with checked NVRAM read, immediate local copy and conservative remote-logger restart on read error. Two initial WAN callback runs failed only on whitespace-sensitive checker assertions; final correction is `0cdef41`. Exact WAN callback #46781547688 passed all steps, including checked remote logger regression and LAN source contract.
- Exact XY-C1 builds for `5c6623b`, `7957ea0` and `76a57fc` exposed a real compile error in VPN server reapply: local `ap_mode` and `should_run_router_service` were undeclared. `998eeec` declares and initializes them and strengthens the checker; exact VPN server lifecycle #46781467297 PASS. Firmware build #46781467301 on exact `998eeec` was IN_PROGRESS at Build; no L3 claim yet.
- Earlier exact L3 closures confirmed: watchdog wireless `ea68cca` (#46770973779, artifact #15552522689), ZeroTier ownership `64b6766` (#46776169631, artifact #15554158638), timezone guard `ac6de3a` (#46776563945, artifact #15555521494). Each exact SHA passed Build/TRX/artifact upload. Hardware L4 remains unverified.

---

## 2026-12-02 — Gate watchdog kernel-timezone updates on checked TZ refresh

- `watchdog_on_timer()` previously called `setkernel_tz()` directly. Since the kernel offset is derived from `localtime_r()`, a failed `time_zone_x` NVRAM read or TZ environment update could leave libc using stale inherited timezone state and publish the wrong kernel offset.
- Production commit `ac6de3a26ccf4c8c25049d4e33e44f2dc845dddb` now refreshes TZ with `setenv_tz()` and gates `setkernel_tz` through `rc_timezone_kernel_update_after_env()`; failures preserve the previous kernel offset. The dedicated timezone workflow now watches `watchdog.c` and checks the new caller contract.
- The GNU89/ASan/UBSan timezone policy binary passed on the first run; its source checker initially failed on multiline whitespace and was corrected in `cf5ebc53b677000e702e986ef2a039b1ab9921d9`. Exact timezone run #46776730980 PASS. Watchdog source/order run #46776611580 and AI handoff #46776611572 PASS. Exact XY-C1 #46776563945 for `ac6de3a` remains IN_PROGRESS; no L3 claim for this timezone change yet.

---

## 2026-12-02 — Persist ZeroTier route ownership across rollback retries

- Commit `64b6766221bad274ccc7bb3382eafff86adfda15` retries durable pending-to-owned route-state publication during same-process rollback and retains a durable owned-route manifest when deletion fails, allowing later cleanup to retry safely. Added regression coverage for ownership publication retry, failed deletion and subsequent cleanup.
- Exact ZeroTier #46776169753, Process inventory #46776169489 and WAN route #46776169629 PASS. XY-C1 #46776169631 remains IN_PROGRESS; L3 is pending until the exact Build/TRX/artifact sequence succeeds.

---

## 2026-12-02 — Fix watchdog Wi-Fi startup selector race and NTP result propagation

- Commit `c2fffd93078c60a92c1c427f4b17e0c2df1cdfca` resets and checks the shared Wi-Fi band selector before publishing the watchdog PID file; the previous order allowed PID 1 to publish a selector that startup later overwrote. Failed NVRAM writes now abort readiness and preserve the backend errno. Added GNU89 policy regression for error normalization.
- Commit `0e81729969eb7bbe19cfe8749a4718161c73d5af` aggregates the NTP counter and readiness publication statuses, returning the first failed write while still attempting readiness publication after a completed clock step.
- Follow-up watchdog checker fixes: `b5847577c80a9a9df0598fa6a6b1a7ed096a3348` normalizes multiline whitespace; `ce1519277e79543a382c1bc2606ec5951f938891` corrects the policy/test variable names. Exact watchdog #46774962230 PASS; NVRAM audit #46774857387 PASS; exact XY-C1 #46774857319 passed Build, TRX verification and artifact #15555485429 (12,894,231 bytes). Both source slices L3 VERIFIED; physical-router L4 remains unverified.

---

## 2026-12-02 — Repair ZeroTier shell-function source-contract extraction

- The checker used a C-style brace parser against shell function `zero_route()`, which has shell grouping/expansions and caused an unterminated-function failure. `ef2d9de59cb70d431f5df6f6317eb28e081ac331` used over-escaped delimiters; corrected commit `23d38c0a8b0c6ba8b4a6e83692078412c88ae169` splits on literal newline-delimited shell function boundaries.
- Exact ZeroTier regression #46775264463 PASS on `23d38c0`. The earlier runtime fixture failure was also corrected in `1e75bb2db3e0e22b5ab52790f7be6f318189214e`; Process inventory #46774913749 and WAN route #46774913618 passed on that SHA.

---

## 2026-12-02 07:44 CST (UTC+8) — Repair roadmap byte-limit regression

- AI handoff validation #46771549111 failed on documentation-only SHA b0d743cc08affe9c720e533ef8892fc94cf26c12 because the roadmap occupied 132,070 bytes, 998 bytes above the 128 KiB limit. The failure was a hard-size limit, not an archive index/hash or Markdown content error.
- Reduced duplicated historical P1 narratives and removed the superseded 2026-11-25 checkpoint, preserving the current module dashboard and priority queue. Revised roadmap is 125,348 bytes, providing over 5 KiB headroom.
- This commit reruns the exact AI handoff validation; inspect that run. The production watchdog XY-C1 #46770973779 is independent and remains IN_PROGRESS at Build, with TRX/artifact pending.

---
## 2026-12-02 07:35 CST (UTC+8) — Fail closed on watchdog wireless reload-marker read errors

- Production SHA e6bb9353c9321c896ce2f9a98ce7dd4ced8ec723 replaces the watchdog's lossy radio-enable and guest-schedule getters with checked status-bearing APIs. Radio/guest NVRAM or clock errors preserve cached state; guest-read failures do not synthesize an ON notification, and rc.c skips guest control when the checked schedule target is unavailable.
- The first exact watchdog run #46770333682 failed only because the legacy NTP lifecycle checker still expected four inline radio/guest notifications inside svc_timecheck(). Checker-only SHA d4f945496828e6b4c4bd1879b4a7c0de1cec1c88 updated it to inspect the extracted per-band helper; exact watchdog #46770713831 PASS.
- A follow-up review found reload_svc_wl/rt still used lossy nvram_match(). Latest production SHA ea68cca2d211c0edba5694b0312503c51e1b0f56 now reads the marker with watchdog_nvram_read_int_status(), rejects non-boolean values and preserves the cache/marker on any read error. Added GNU89/ASan/UBSan regression coverage for EIO, EACCES and invalid marker values; strengthened the watchdog and NTP source contracts.
- Exact ea68 Actions PASS: watchdog #46770973809 (all policy binaries + fail-closed source integration), NVRAM #46770973896, Process inventory #46770973909, Process umbrella #46770973901, DNSMasq #46770973752, HTTPD authentication #46770973808 and AI docs #46770973827. Exact XY-C1 #46770973779 detected production changes and was still building at last poll; Build in progress, TRX and artifact pending. L3 is not yet claimed.
- Earlier completed validations: WAN GPIO production SHA 80877f2e07f699e9ebfd52d95ebf81832bce968c passed GPIO #46766447922, NVRAM #46766447952, Process inventory #46766448254 and XY-C1 #46766447773 Build/TRX/artifact. Wireless manual guest checker fix #46770483141 PASS.
- Next action: inspect exact XY-C1 #46770973779 to completion; require Build, TRX and artifact success on the same ea68 SHA, then continue remaining watchdog NVRAM/status consumers outside the checked scheduler path. No local build or physical-router L4 claim.

---
## 2026-12-02 07:12 CST (UTC+8) — Repair stale manual guest toggle source contract

- Exact Wireless run #46766185687 on SHA `86e6eea7f50df51b31fda8df84ebbaa26090c556` passed the compiled C regressions, AP-client probe contract, radio aggregate checks and other earlier assertions, then failed in the standalone manual guest NVRAM step. That step still expected the old `wireless_radio_nvram_flag_change_status()` helper and omitted the now-required `guest_on = target_guest_on` assignment and unified checked wrapper result.
- Updated the standalone guest contract to assert the target-resolving helper, read-error return, resolved toggle value, no-op gate, checked persistence and both band-specific control paths. Production `net_wifi.c` and policy code are unchanged.
- On WAN GPIO production commit `80877f2e07f699e9ebfd52d95ebf81832bce968c`, GPIO regression #46766447922 passed all steps, including the new GNU89/ASan/UBSan WAN toggle policy and source-order contract. Exact XY-C1 #46766447773 remains IN_PROGRESS; Build/TRX/artifact are pending.
- The corrected Wireless run for THIS COMMIT is pending; no new Wireless PASS is claimed. Frozen backup is unchanged.
- Resulting commit: THIS COMMIT.

---

## 2026-12-02 07:05 CST (UTC+8) — Fail closed on WAN GPIO toggle probe errors

- `btn_action.c:ez_action_wan_toggle()` used lossy `is_interface_up()`; socket/ioctl failures collapsed to DOWN and could trigger a WAN restart instead of preserving the current state. It now uses `get_interface_flags()` and a small decision policy: ENODEV/ENXIO retain the legacy absent-interface reconnect behavior; EACCES/EPERM/EIO and errno-less failures return before either WAN action.
- Added GNU89/Werror/ASan/UBSan regression cases for UP/DOWN, absent interface, permission/I/O failures, errno-less failure and invalid output. GPIO Actions compile/run the test and assert the error gate precedes both stop/restart calls. XY-C1 path filtering now includes the changed button source and policy header, forcing actual firmware validation.
- Existing AP-client reconnect SHA `84f450f355b6c03b616cd256ab420d6a18f1f3eb` XY-C1 #46760219051 passed Build/TRX/artifact upload (artifact #15548222800, 12,893,277 bytes). IPTV VLAN SHA `252aa079b12d67bba5f71b4c7fee57bec8b49632` XY-C1 #46759704137 passed (artifact #15547328276, 12,893,321 bytes). VgaClamp SHA `5c553b15f9a1bb4275df221db645335055af0c7a` XY-C1 #46764164552 now also passed Build/TRX/artifact upload.
- Host and firmware checks for this WAN-toggle slice are pending on its new exact SHA; no L2/L3 or physical-router L4 claim yet.
- Resulting commit: THIS COMMIT.

---

## 2026-12-01 — Stabilize manual guest wrapper regression assertion

- Exact Wireless #46765496872 failed at a wrapper source assertion after earlier C policy and firmware host regression steps passed. The wrapper checker used a brace parser that was brittle across the 5GHz preprocessor branch.
- Replaced the wrapper-body parse with exact assertions that both public functions return the shared checked helper with the correct band argument. This is a checker-only repair.
- Exact a846 XY-C1 #46765496862 was SUCCESS with host-only validation; the workflow explicitly skipped Build, TRX and artifact because no production inputs changed in that checker SHA.

---

## 2026-12-01 — Fix guest wrapper contract parser

- Exact Wireless #46765496872 reached the checked guest manual transaction source assertions and failed on the wrapper delegation loop. Its function-body extractor matched the public wrapper signature but, due to preprocessor-guarded neighboring definitions, selected the wrong subsequent brace when parsing one wrapper.
- Replaced the fragile function parser with direct source assertions for both exact delegating return statements. No production C changed.
- Exact a846 XY-C1 #46765496862 completed SUCCESS with host-only validation; firmware Build/TRX/artifact steps were skipped because this checker-only commit only changes docs/workflow. AI handoff #46765496918, MiniUPnP UDP/NFQUEUE/select #46765497047/#46765496887/#46765496845, and 802.1x #46765496897 PASS.

---

## 2026-12-01 — Align workflow checks with checked GPIO toggle targets

- Exact Wireless #46764952509 passed the compiled policy regressions and preceding wireless/Ralink/bridge/guest tests, then failed in the embedded source contract because it still expected the guest transaction's old flag-change helper and radio no-op equality check.
- Updated the source contract to require wireless_radio_nvram_flag_target_status(), the resolved guest target assignment, and the new read → target → error → no-op → watchdog → checked write → hardware ordering for guest and radio changes. No production source changed in this checker repair.
- The appended GPIO source-contract step will run after the embedded contract passes; exact-SHA Actions for the production toggle commit remain pending.

---

## 2026-12-01 — Route GPIO wireless toggles through checked state helpers

- Button handlers for radio runtime toggles, persisted radio enable toggles and guest AP toggles used lossy getters and direct NVRAM writes before invoking control/restart functions.
- Routed all six actions through the checked manual radio/guest helpers. Added negative-target toggle handling to the shared radio/guest transaction so the opposite state is calculated only from a successfully read NVRAM snapshot.
- Persistent changes still follow checked read → target resolution → watchdog wait when enabling → checked NVRAM write → hardware control. Runtime-only radio toggles use checked live-state and configured-enable snapshots.
- Added pure policy regressions for failed reads, both toggle directions, explicit targets and invalid outputs; added a Wireless workflow source contract for button routing and transactional ordering.
- Inherited VgaClamp exact Wireless #46764164699 PASS; exact XY-C1 #46764164552 remained in progress at last poll before Build/TRX/artifact. Current GPIO toggle slice needs exact-SHA Actions.

---

## 2026-12-01 — Preserve VgaClamp configuration on NVRAM read errors

- The 5GHz and 2.4GHz VgaClamp update routines used lossy nvram_wlan_get_int() and could send a false zero to iwpriv when the NVRAM backend failed.
- Both now read wl_VgaClamp/rt_VgaClamp using wireless_nvram_get_int_status(), log and skip the driver update on read errors, and report iwpriv command failures rather than silently ignoring them.
- Added a Wireless source-contract step for checked read ordering and driver-result handling. Exact inherited Wireless #46763888188 PASS for the prior guest/M2U slice; exact XY-C1 #46763579776 remains in progress at Build.

---

## 2026-12-01 — Update guest isolation checker for checked M2U configuration

- Exact Wireless #46763579831 failed in scripts/check_guest_lan_isolation_status.py at the obsolete assertion requiring a raw nvram_wlan_get_int result to be passed directly to brport_set_m2u.
- Updated the checker to verify the band-specific key is read with wireless_nvram_get_int_status(), a failed read returns before mutation, and only then brport_set_m2u receives the normalized value. This is a validation-contract repair; production M2U logic is unchanged.

---

## 2026-12-01 — Correct bridge M2U regression contract

- Replaced the lossy M2U NVRAM read with checked rt_IgmpSnEnable/wl_IgmpSnEnable state before bridge mutation.
- Fixed a malformed new workflow assertion block before relying on its result: removed repeated contradictory statements and retained a single source-order check requiring read → error return → brport_set_m2u. No production code changed in this correction.

---

## 2026-12-01 — Preserve multicast-to-unicast configuration probe errors

- The shared AP/guest startup path called wif_control_m2u(), which previously used nvram_wlan_get_int() and silently converted NVRAM failures into a default-off bridge-port setting.
- The helper now resolves the band-specific rt_IgmpSnEnable/wl_IgmpSnEnable keys through wireless_nvram_get_int_status(), returns the errno on failure, and applies brport_set_m2u() only after a valid configuration snapshot.
- Existing startup and guest status aggregators already propagate wif_control_m2u() failures. Added a workflow source-contract assertion for checked read/error gate before bridge M2U mutation.
- The current parent guest-manual toggle commit 668de4a has compiled C policy tests passing, but exact Wireless run #46762865700 failed in an outdated checker; checker refresh 3e1a5d3 aligns the test with the shared helper implementation. XY-C1 #46762865681 and NVRAM audit #46762866113 were still in progress.

---

## 2026-12-01 — Align guest manual-toggle contract with shared implementation

- Exact Wireless #46762865700 compiled the host policy binary and guest isolation regression successfully, then failed in a legacy source checker that still searched manual_change_guest_rt/wl wrappers for watchdog calls and prefixed NVRAM setters.
- Those wrappers now delegate to manual_change_guest_status(); the shared helper owns checked read, no-op decision, watchdog settling, checked persistent write and control_guest_* call. Updated the older checker to validate that helper's ordering and both wrapper delegates. No production source or policy behavior changed in this checker-only correction.
- Exact AI handoff #46762865726 PASS; Process lifecycle #46762865750 PASS. Exact XY-C1 #46762865681 and NVRAM audit #46762866113 were still in progress at last poll.

---

## 2026-12-01 — Fail closed on manual guest AP NVRAM transitions

- Replaced raw guest-enable no-op checks with checked reads of rt_guest_enable/wl_guest_enable through wireless_nvram_get_int_status().
- A failed or malformed read now aborts before treating a requested OFF state as already complete. The state decision is normalized to boolean and covered by a host policy regression.
- Guest activation waits for watchdog settling only after a checked read proves a real transition is needed. Persistent state uses checked nvram_set_int(); a write failure returns before guest VIF/bridge mutation. The exact workflow source contract enforces read → gate → checked write → write-error gate → hardware control ordering.
- Inherited exact 5b Wireless #46762198784 PASS; exact XY-C1 #46762198425 remained IN_PROGRESS at Build, with TRX/artifact pending. This guest AP change requires fresh exact-SHA validation.

---

## 2026-12-01 — Guard board-specific radio-state aggregation

- The non-IWPRIV VIF snapshot helper and static interface arrays are now compiled only for boards that use those fallback branches. IWPRIV and RT3352 MII builds do not carry unused static arrays/helpers under strict warning flags.
- Added a Wireless workflow source contract for the board guards. The preceding test fixture correction models ENODEV as the successful absent/down snapshot returned by the checked probe; exact follow-up Wireless/XY Actions remain pending.

---

## 2026-12-01 — Correct absent-interface aggregation regression fixture

- Wireless regression #46761690740 failed in the compiled policy binary before its new source-contract step ran. The added fixture incorrectly represented ENODEV/ENXIO as negative statuses; the actual checked interface probe normalizes only ENODEV into a successful down/absent snapshot.
- Corrected the host fixture to represent the checked result (status 0, is_up 0) for absent/down VIFs. The production tri-state aggregation algorithm is unchanged; exact follow-up Wireless validation is required.

---

## 2026-12-01 — Preserve virtual-interface probe errors in radio control snapshots

- Non-IWPRIV `wireless_radio_power_status()` used legacy `is_radio_on_wl/rt()` boolean accessors. Those accessors reduce interface ioctl failures to "down", so a control request could issue an unnecessary radio transition after an indeterminate snapshot.
- Added a checked tri-state aggregation policy for each band's main, guest, AP-client and WDS interfaces. Any known-UP VIF conclusively means ON; OFF is returned only when every VIF is known down or absent (ENODEV/ENXIO); otherwise the first probe error is returned.
- Both non-IWPRIV control fallbacks now use checked snapshots; legacy boolean accessors remain unchanged for display compatibility. Added GNU89 policy regression cases and a Wireless workflow source-contract gate.
- Exact inherited `e207791` host Actions PASS: Wireless #46760919550, AI handoff #46760919451, HTTPD #46760919312, Process inventory/lifecycle #46760919423/#46760919384, USB modem identity #46760919389, 802.1x #46760919419, MiniUPnP UDP/NFQUEUE/select #46760919333/#46760919367/#46760919571, iNIC lifecycle #46760919378, watchdog #46760919359, wireless restart-marker #46760919719 and NVRAM audit #46760919957. Exact XY-C1 #46760919527 remains IN_PROGRESS at Build; no L3 claim.

---

## 2026-12-01 — Preserve checked interface-probe errors across WAN6, radio and firewall transitions

- WAN6 production SHA `5f68b9ff10a2d61f366ff65ea7d1174215302b42` adds checked SIT/previous-interface presence reads: only ENODEV/ENXIO are absence; permission, socket and ioctl failures abort teardown before destructive cleanup. Exact XY-C1 #46756667916 passed Build/TRX/artifact; IPv6 source contract #46757526630, WAN route #46758159360 and WAN DHCP callback #46759182566 passed on their exact validation SHAs.
- Wireless radio production SHA `7387a6676551140383cfe2913eb915f0d69b7852` preserves interface probe errors in radio-state snapshots; only ENODEV means optional absence. Exact XY-C1 #46755811690 passed Build/TRX/artifact. The dedicated older radio-state run #46755811930 remained pending at checkout; do not treat it as a pass.
- Firewall IPTV TTL production SHA `f46b6f44ec0bcd81c038f7025ede462169fa9923` aborts rule generation when a configured IPTV interface cannot be verified. Exact XY-C1 #46757364062 passed Build/TRX/artifact; corrected Firewall source contract #46758236846 passed.
- IPTV proxy production SHA `252aa079b12d67bba5f71b4c7fee57bec8b49632` uses checked VLAN presence before stop/start/restart side effects. Checker correction `781fed5cde5d3f2e485fb61bc74dac44ca164515` fixed the EACCES regression expectation; Firewall #46759839901, WAN DHCP #46759840066 and WAN route #46759839875 passed on that corrected validation SHA. Production-source XY-C1 #46759704137 remains IN_PROGRESS at Build; TRX/artifact pending, so L3 is not claimed.

---

## 2026-12-01 — Preserve AP-client reconnect interface probe errors

- Production SHA `84f450f355b6c03b616cd256ab420d6a18f1f3eb` replaces `reconnect_apcli()`'s error-collapsing boolean interface check with `get_interface_flags()` plus `wireless_radio_interface_state()`. Only ENODEV is treated as optional absence; EACCES/EPERM/socket/ioctl errors are returned with errno restored before NVRAM mode reads or `iwpriv` mutation.
- Wireless #46760219579, Process inventory #46760219152, Process lifecycle #46760219593, NVRAM #46760219607 and HTTPD #46760219309 PASS on the exact SHA. XY-C1 #46760219051 remains IN_PROGRESS at Build; TRX/artifact pending. AI handoff #46760219298 exposed a missing required protocol marker; this handoff update restores it and requires a fresh exact-SHA docs check. No APCLI L3 or hardware L4 claim yet.

---

## 2026-12-01 — Fail closed on AP-client reconnect configuration read errors

- Completed the AP-client reconnect preflight: band-specific `mode_x` and `sta_auto` are now read through `wireless_nvram_get_int_status()`. A failed mode or AutoConnect read returns an error before the reconnect command path. The RT3352 MII 2.4GHz branch still skips unsupported AutoConnect configuration.
- Extended the Wireless workflow source regression to require checked link presence, checked mode and AutoConnect reads, and their error gates before any `iwpriv` command.
- The same atomic documentation update restores the required `# Cross-session execution mandate` handoff marker after the previous AI handoff check reported it missing. The current commit's exact-SHA Actions remain pending.

---

## 2026-12-01 — Preserve AP-client reconnect interface probe errors

- `reconnect_apcli()` used `is_interface_up()` to decide whether to reconnect. That boolean helper maps every socket/ioctl failure to “down”, so a transient EACCES/EIO could incorrectly produce a successful no-op and suppress the requested reconnect.
- Replaced the gate with `get_interface_flags()` plus `wireless_radio_interface_state()`: ENODEV remains an optional-interface absence, while other probe errors are returned with errno restored before any mode read or `iwpriv` command.
- Added a Wireless workflow source regression for checked-probe/error/absent-gate ordering. The existing compiled policy suite already covers UP/DOWN, ENODEV, EACCES, EPERM, EIO and missing errno.
- Exact-SHA evidence for `84f450f`: Wireless regression #46760219579 PASS. AI handoff #46760219298 initially failed because the cross-session mandate marker was missing and is corrected in this follow-up. XY-C1 #46760219051 was still IN_PROGRESS at last poll; no L3 or hardware result is claimed.

---

## 2026-12-01 — Preserve errno classification in bridge interface lookup

- `br_add_del_if_internal()` previously mapped every `SIOCGIFINDEX` failure to `-ENODEV`; guest rollback could then swallow EACCES/EPERM/EIO as an absent optional VIF. Added `bridge_ifindex_lookup_status()` so only actual ENODEV is the absent-interface code, while other failures remain errors and preserve errno.
- Added GNU89 regression cases for success, ENODEV, EACCES, EPERM, EIO and EBUSY. Fixed the test diagnostic newline and initialized the bridge test source in the workflow's embedded source contract.
- Commits: `4d43104`, `8ea6933`, `d7863d3`. Exact Wireless #46752836963 and AI handoff #46752836745 PASS on `d7863d3`; XY-C1 #46752589828 for production SHA `4d43104` was still IN_PROGRESS at Build, so L3 remains pending for this fix.

---

## 2026-12-01 — Fail closed on WISP AP-client bridge membership

- Production commit `1fcf3db9d2a5af7fdf651c1840207d6d0f979145` replaced the unsafe `!is_wisp || get_ap_mode()` LAN-bridge selector in 5GHz and non-iNIC 2.4GHz AP-client startup. Router-mode WISP AP-clients remain WAN-only; verified AP mode may bridge; an unknown mode now aborts and rolls back before interface-up. Non-WISP AP-clients keep their normal LAN attachment.
- Added `wireless_apcli_bridge_attach_status()` pure-policy tests for non-WISP, AP mode, router mode, EIO/EACCES and invalid output. Wireless workflow source assertions verify checked-read/resolve/error/rollback/ifup ordering. A malformed checker newline in the first workflow attempt was fixed in `72cb43858efb18a5b75658a6e73468527a10bea5`; exact Wireless run #46742468794 passed.
- XY-C1 #46742468774 on `72cb4385` found a stale legacy bridge assertion in `scripts/check_modem_wan_start_status.py`. Commit `6ed77cd292013db22099d3649e2b1982047bebac` updated both bands' source contracts and cleanup-order assertions.
- On exact `6ed77cd`: WAN route #46742942051, Firewall #46742941734, Process lifecycle/inventory #46742941895 and USB modem identity #46742941903 passed. XY-C1 #46742941907 passed Build, TRX verification and artifact upload; WISP AP-client bridge fix L3 VERIFIED. Physical router L4 remains unverified.

---

## 2026-12-01 — Firefly parser and process lifecycle host validation

- Exact host run #46738111860 on `94e72b1b38468d6d7796dffd01222d4dfd44a156` passed the Firefly publisher regression, escaped-hash parser regression and source contract after the retry fixture follow-up.
- AI handoff #46738111875 passed on the same exact SHA. Process lifecycle regression #46738111921 and process inventory #46738112225 also passed; ttyd lifecycle coverage is included in the process suite.
- Production XY-C1 #46737868879 on `${firefly}` completed Build, TRX verification and artifact upload; artifact #15538086319 (12,892,185 bytes). Firefly L3 is VERIFIED; hardware L4 is not.

---
## 2026-12-01 — Keep Firefly credential stable across fsync retry

- Exact Firefly config run #46737868717 on `be0c593e3db48c9a587e5e13c8f28482bd2b8e0f` compiled the publisher test but failed its runtime assertion for final `runas`: the fixture first published `media#user`, then its fsync-retry case published `media-user`, while the assertion expected the escaped first value.
- The follow-up keeps `media#user` in the second publication too. Production code is unchanged; this isolates the retry behavior from the credential round-trip assertion. Exact-head rerun pending.

---
## 2026-12-01 — Preserve literal hashes in Firefly-generated credentials

- Firefly publication writes router username/password into mt-daapd INI keys runas/admin_pw, but bundled conf.c stripped the first # on every line before parsing. Credentials containing literal # were silently truncated.
- Add credential-only reversible backslash/hash escaping: writer doubles backslashes and escapes hashes only when a credential contains a hash; parser honors and decodes these escapes only for runas/admin_pw. Other keys retain legacy comment semantics, and unescaped legacy values retain their backslash bytes.
- Added GNU89/Werror/ASan/UBSan parser-policy regression and expanded Firefly publisher tests for existing runas and default runas/admin_pw. Follow-up Firefly host #46738111860 and production XY-C1 #46737868879 passed; artifact #15538086319 (12,892,185 bytes).

---
## 2026-12-01 — Verify mdev pinned-parent publication CI

- Exact mdev-security run #46735051774 on 3ab4709fcc1baf46e3900ca07d6cb92c336ac404 passed all 11 steps, including descriptor-pinned stage publication and parent-path-swap regression.
- AI handoff #46735051817 failed only because REFACTOR_ROADMAP.md measured 131544 bytes, 472 bytes over the 131072-byte hard limit. This commit compacts redundant historical roadmap notes.
- Production XY-C1 #46734467082 for SHA `1cd3c230cca7dcdf20806812d0f557143f828f5b` completed Build, TRX verification and artifact upload; artifact #15536376872 (12,892,581 bytes). The docs/checker-only SHA 3ab4709fcc1baf46e3900ca07d6cb92c336ac404 run #46735051845 was host-only with Build/TRX/artifact skipped.

---
---

## 2026-12-01 — Align mdev security source contract with pinned-dirfd publication

- Exact mdev-security run #46734467583 on SHA 1cd3c230cca7dcdf20806812d0f557143f828f5b compiled and ran the GNU89/Werror/ASan/UBSan C regression, including parent-path-swap, but failed the later Python source contract at the obsolete mkstemp assertion.
- The production helper now deliberately uses no-follow parent directory descriptors, openat stage creation, renameat publication and directory-fd fsync. The checker still required the removed pathname-based implementation.
- The checker-only follow-up replaced stale pathname assertions with descriptor ownership, O_EXCL|O_NOFOLLOW, pinned rename/fsync and path-swap isolation assertions. Exact mdev-security run #46735051774 on 3ab4709fcc1baf46e3900ca07d6cb92c336ac404 passed all 11 steps.

---
## 2026-12-01 — Pin PID 1 mdev config staging and publication to one parent dirfd

- Exact prior main `709d2d054c379a7290aefe98f8574857781e66a9`: Process inventory/lifecycle #46731751123 PASS (120/120), AI handoff #46731751029 PASS (7/7), 802.1x PASS and MiniUPnP UDP/select/NFQUEUE PASS.
- Found a privileged publication TOCTOU in `init_mdev_config_file.h`: stage creation and rename followed pathnames, while the parent was reopened for fsync only after rename. Replacing a parent path during the transaction could redirect PID 1's configuration write.
- Migrate mdev staging to `config_file_open_parent_dir` + `config_file_create_staged_at`, retain the directory descriptor, publish with `renameat`, and fsync that same directory fd. The host regression swaps the original parent pathname for a symlink while the transaction remains open and verifies the external target is unchanged.
- Exact-head mdev-security / Process / AI Actions pending. No local checkout or local test claim. No firmware artifact or hardware L4 claim.

---

## 2026-12-01 — Convert MentoHUST lifecycle checker to PID-scoped process fixture

- Source review found `check_mentohust()` retained a name-wide `killall` test double although production uses shared `pl_stop_named`. Its synthetic PID 456 had no procfs stat record, so the helper correctly fails closed before signalling.
- Replace the obsolete mock with the real helper, isolated PID 1/456 procfs records (with actual newline terminators) and a test-only `pl_signal_pid()` hook. Assert TERM:456 on normal stop and late-child rollback, TERM:456 then KILL:456 for stubborn rollback, and no signal for UNKNOWN. Both race scenarios place the child on pidof call 11, the first rollback snapshot.
- Test/checker/docs-only update; exact-head Process and AI Actions pending. Firmware inputs unchanged; XY-C1 Build/TRX/artifact evidence remains tied to SHA `0042a66227d3cb9510f2d2b8bd8809fbe38e8474`.

---

## 2026-12-01 — Fix VLMCSd lifecycle fixture line breaks

- Exact Process run #46730428550 on SHA `4b120b548822e13f183aa99f2138f0cc204273ab` reached the optional-daemon integration check and failed at `check_vlmcsd()` line 320 before exercising the new PID-scoped stop cases.
- Root cause: the Python fixture wrote a literal `\\n` into the generated shell wrapper, concatenating the helper source and `pl_signal_pid()`; `/bin/sh` rejected the function declaration. The synthetic PID 1 stat record similarly lacked a real newline.
- This correction changes only the test fixture's two Python string escapes; it does not modify production firmware inputs. Exact-head Process validation is pending.

---

## 2026-12-01 — Replace VLMCSd killall mock with PID-scoped lifecycle fixture

- Process #46729095828 on exact SHA `9d08221fecb0c2ff799f9f2459fb3f5bde2b4519` passed the SCUTClient lifecycle tests after the call-11 snapshot corrections, then failed in `check_vlmcsd()` at the stop postcondition.
- VLMCSd production already calls shared `pl_stop_named`, but its checker mocked name-wide `killall` and supplied PID 123 without a matching procfs record. The helper correctly refused to signal an identity it could not verify.
- This test-only repair uses the real lifecycle helper with private synthetic procfs records and a test-only `pl_signal_pid()` override. It asserts stop sends TERM only to PID 123 and a stubborn restart sends TERM then KILL to that same captured PID. Exact-head Process validation pending; production firmware inputs unchanged and XY-C1 Build/TRX/artifact evidence remains bound to SHA `0042a66227d3cb9510f2d2b8bd8809fbe38e8474`.

---

## 2026-12-01 — Align stubborn-process rollback fixture with PID snapshot boundary

- Exact Process run #46728482808 on `232a38c4960d4b13ea0eb44af128c50641ea7fb3` progressed past the late-child ABSENT assertion fixed in its parent, then failed in the subsequent stubborn-process rollback assertion (expected incomplete rollback log).
- The stubborn-process case still scheduled the synthetic process on pidof call 12. Calls 1–2 perform the initial process-state probe/post-scan; calls 3–10 are four readiness probes with post-scans. The child must be present on call 11 to be captured and identity-checked before TERM/KILL.
- Move the second trigger to call 11. The regression continues to assert TERM then KILL against PID 123 and an incomplete rollback while the stubborn process remains RUNNING. Exact-head Process rerun pending; production firmware inputs unchanged and existing XY-C1 Build/TRX/artifact evidence remains bound to SHA `0042a66227d3cb9510f2d2b8bd8809fbe38e8474`.

---

## 2026-12-01 — Correct SCUT late-child appearance boundary in lifecycle regression

- Exact SHA `f578507f20442960c937b81d2d7c8f7b99e6280b`: AI docs #46727823816, SCUT watchdog #46727297597 and legacy-wrapper #46727297165 passed; Process umbrella #46727823499 failed at the SCUT late-child rollback ABSENT assertion. The prior attempt to reset TERM/KILL mock outcomes did not fix it.
- Root cause was an off-by-one in the fixture's pidof call schedule, not leaked signal state. Initial state lookup consumes calls 1–2; four readiness probes consume calls 3–10; rollback's first PID snapshot is call 11. Triggering the child on call 12 allowed it to appear only during the helper's post-miss UNKNOWN verification, correctly preventing a signal to a process absent from the captured snapshot.
- Move the test trigger to call 11 so the late child is captured before PID/start-time revalidation and TERM. Exact-head Process rerun is pending. Existing production-input XY-C1 #46725281871 remains Build/TRX/artifact PASS for SHA `0042a66227d3cb9510f2d2b8bd8809fbe38e8474`; no hardware L4 claim.

---

## 2026-12-01 — Reset SCUT lifecycle mock state between rollback scenarios

- Exact main `59330344bf90c3404f2d4363d3e3685ca1f1f41e`: SCUT watchdog #46727297597, legacy-wrapper #46727297165 and AI handoff #46727296996 PASS. Process umbrella #46727296771 passed the inventory, bridge initialization, private password staging and account database transaction steps, then failed at the SCUT late-child ABSENT assertion.
- Cause: the prior stubborn-process scenario intentionally left TERM/KILL outcomes as RUNNING; the subsequent late-child fixture reused those values, so the PID-scoped test signal correctly preserved the process. Reset both outcomes to ABSENT before the late-child case. Production code is unchanged.
- Exact-head Process rerun is pending. Existing XY-C1 #46725281871 passed Build, TRX verification and artifact upload on production-input SHA `0042a66227d3cb9510f2d2b8bd8809fbe38e8474`; no hardware L4 claim.

---

## 2026-12-01 — Align SCUT stop regression with PID-scoped lifecycle helper

- Process umbrella validation showed `check_scutclient()` still used a name-wide `killall` mock and supplied no synthetic `/proc/123/stat`; the shared helper correctly refused to signal an unverifiable process identity.
- The regression now sources the real lifecycle library through a wrapper that overrides only `pl_signal_pid`, maintains synthetic init/client procfs stat entries with complete fields 3–22, and asserts TERM/KILL target PID 123.
- SCUT watchdog and legacy-wrapper each retained a malformed expected string `status.$.$tmp_attempt`; both now assert the actual `status.$$.$tmp_attempt` same-directory private staging path.
- Exact-head Process, SCUT watchdog, legacy-wrapper and AI results are pending. No firmware L3 or hardware L4 claim.

---

## 2026-12-01 — Align SCUT status-path contracts and restore handoff byte budget

- Exact-head CI on `0042a66227d3cb9510f2d2b8bd8809fbe38e8474` passed Process inventory and 802.1x, but SCUT watchdog and legacy-wrapper static checks still expected the previous `${status_file}.tmp` staging name. The production writer now safely creates a unique hidden file within the validated destination directory; both checks now assert that actual contract.
- Process umbrella #46725281878 reached the shared lifecycle static check and found the stale `stubborn process`/name-wide killall token; commit `45d34d28faaa3011c9c04edb042d8b57d67efc3b` updates that contract to the existing PID-scoped kill assertion.
- AI handoff rejected the roadmap at 131327 bytes, 255 above the 131072-byte limit; removed the redundant SCUT roadmap note while retaining active task and failure details in SESSION_HANDOFF.md and dev_log.md.
- Exact-head SCUT/Process/legacy-wrapper/AI and XY-C1 firmware Build/TRX/artifact validation remain pending after this commit.

---

## 2026-12-01 — Align shared process lifecycle static checker with PID-scoped test contract

- Process umbrella #46723226774 failed because `scripts/check_optional_app_start_status.py` still required the old phrase `stubborn process` and name-wide `killall -q -9 test-daemon` command.
- The shared regression `trunk/user/shared/tests/process_lifecycle.sh` already models the stubborn daemon and asserts exactly one `KILL:123` for the captured process identity. This checker-only follow-up updates the required tokens to those current PID-scoped assertions; production behavior and tests are unchanged.
- Exact-head Process umbrella revalidation is pending.

---

## 2026-12-01 — Harden SCUTClient MKTEMP-free private staging and repair exact-head regressions

- Parent SHA `edcb7658268d5ed2b122759d07abff000fb160fb` removed the optional BusyBox `mktemp` dependency, but exact-head tests exposed that the failure stub also broke MentoHUST's independent temp-file path, the auth-status script lacked its executable bit, and the legacy-wrapper checker still expected the removed SCUTClient command.
- This follow-up scopes the stub to SCUT tests, fixes literal-escaped shell-variable expansion, validates sticky shared-parent permissions, preserves same-directory atomic status rename, and makes credential cleanup failure trigger checked process rollback.
- Static contracts now verify bounded exclusive staging and no-MKTEMP runtime paths; XY-C1 is also triggered by status-hook changes. Exact-head Process/SCUT/legacy-wrapper/AI and firmware Build/TRX/artifact results are pending; hardware L4 is not claimed.

---

## 2026-12-01 — Align ttyd lifecycle regression with PID-scoped signals

- The exact Process umbrella run #46721814863 on parent `12e2b4b4e69379ab62e7aaee54ce9d7ab5b957ad` passed all steps through the ttyd check, then failed because its old test double expected name-wide `killall` and lacked the synthetic `/proc/123/stat` identity required by the new `pl_stop_named()`.
- The regression now sources the real shared lifecycle helper, injects only its PID-scoped signal primitive, and models PID 1/ttyd procfs stat records. The first adapted run #46722781254 correctly exposed that each synthetic stat line stopped at field 21; this follow-up adds the required field-22 start-time token.
- Process inventory #46722781559 and AI handoff #46722781394 passed on the immediately preceding SHA. Exact-head Process umbrella/inventory and AI revalidation are pending; no hardware L4 claim.

---

## 2026-12-01 — Bind shared process stop signals to verified PID identities

- `pl_stop_named()` inventoried a process name then used name-wide `killall` for TERM and KILL. A same-name replacement could be signalled although it never belonged to the verified target set.
- Replaced name-wide signalling with a fixed PID/start-time snapshot, exact comm/start-time revalidation before each PID-scoped TERM/KILL, and no replacement-PID escalation. Regression models replacement, PID reuse and changed comm between signals.
- Preceding mdev SHA `b51fedea960d839c8e1dc107ab5ac21b47fce568` passed PID1 #46716276595, Process inventory #46716276600, full Process lifecycle #46716276440, AI #46716276488 and XY-C1 #46716276635 (Build/TRX/artifact #15525232049). This commit's exact-head Actions are pending. No hardware L4 claim.

---

## 2026-12-01 — Propagate PID 1 mdev failure into degraded boot status

- Confirmed `init_main_loop()` logged and deferred-retried failed `init_mdev()` setup but never merged `mdev_status` into the router result; boot could be reported READY while the kernel hotplug handler was unavailable.
- THIS COMMIT adds a generic optional boot-component result merge, preserves the sysctl compatibility wrapper and FATAL/unknown states, and degrades READY when initial mdev setup fails. The deferred retry and PID 1 event handling remain active.
- Added GNU89/Werror/ASan/UBSan policy cases, source-checker ordering assertions, and push/PR triggers plus execution in the focused mdev workflow. No local checkout was available; exact-head host/Process/AI/XY-C1 Actions are pending. No hardware L4 claim.
- AP relay production SHA `a04f747aa7e3fa5e0afc26a5eb4f78631e0a1af2` is now confirmed L3 VERIFIED by XY-C1 #46711849261 (Build, TRX, artifact) plus Process inventory #46711848854; physical-router L4 remains unverified.

---

## 2026-12-01 — Repair mandatory handoff checkpoint and USB modem section

- AI handoff documentation run #46712787787 on SHA `81d2a71822f38ea1d0539ad72460258e78576c10` failed because the preceding handoff edit had removed the required `## Mandatory handoff checkpoint` section and its exact contract sentence. Restored the section with the mandatory end-of-session accuracy rule and exact-SHA/CI/verification requirements.
- Also repaired a truncated USB modem physical-identity subsection left by an earlier handoff replacement; restored its L3 evidence and the ENOENT-only fallback/UNKNOWN semantics from the recorded test results.
- Parent 81d Process inventory/lifecycle #46712787705 and MiniUPnP UDP #46712787732, select #46712787749 and NFQUEUE #46712787699 PASS. AP production-source XY-C1 #46711849261 on `a04f747aa7e3fa5e0afc26a5eb4f78631e0a1af2` remained IN_PROGRESS at Build XY-C1; TRX/artifact are not claimed yet. Exact AI rerun pending.

---

## 2026-12-01 — Align AP lifecycle checker with atomic refresh

- Exact Process umbrella run #46711849145 on AP source SHA `a04f747aa7e3fa5e0afc26a5eb4f78631e0a1af2` failed in `scripts/check_process_lifecycle_integration.py` line 3050 because the static contract still required hard-link `ln` publication, while the corrected publisher intentionally uses same-filesystem atomic `mv -f`. The AP host test in the same run passed, including repeated existing-target refresh and injected move failure with last-good preservation.
- Updated the static contract to require both duplicated publishers to use atomic move, reject symlink/non-regular destinations before publication, and cover refreshed content, injected failure and the renamed regression success message. No production source changed in this follow-up.
- On the a04 source commit Process inventory #46711848854 passed; XY-C1 #46711849261 was still building when recorded. Follow-up exact-head Process/XY-C1 status pending.

---

## 2026-12-01 — Fix AP relay daemon refresh of existing config

- The embedded `sh_apauto` loop republishes `/tmp/ap2g5g` every 15 seconds, but `ap_publish_tmp_config()` previously refused every existing destination. Therefore, after initial safe publication, the daemon's first refresh failed and terminated the reconnect monitor; re-running setup could also fail when its sample already existed.
- Both publisher copies now stage mode-0600 content in a private same-filesystem directory and atomically move it over an existing regular non-symlink destination. Symlinks, directories and special files remain rejected; injected move failure keeps the previous profile intact.
- Expanded `trunk/user/scripts/tests/ap_script_lock_cleanup.sh` to cover successful repeat refresh, a failed move with last-good preservation and stage cleanup, while retaining prior symlink/directory rejection. Process lifecycle path filters already include the source and test. Exact-head Process/XY-C1 results pending.

---

## 2026-12-01 — Correct anti-AD caller regression sentinel newline

- Exact Adbyby run #46708470541 on test SHA `012fa8b94e2b3683835228aa15314ae8d54013ab` passed shell syntax and all earlier Adbyby regressions, then failed at the new symlink-target content assertion. The fixture format string contained two backslashes before `n`, so `printf` wrote literal backslash-n characters instead of a line terminator; this was a test-fixture false failure, not evidence that production cleanup followed the symlink.
- Replaced the doubled escape with the normal single `\\n` printf newline. No production source changed. Exact corrected-head Adbyby/Process/AI Actions are pending.

---

## 2026-12-01 — Cover Adbyby caller abort on anti-AD cleanup failure

- `anti_ad()` may fail when the persistent conf-dir include cannot be unlinked. The `add_dns()` caller must not continue publishing unrelated DNSMasq fragments while a symlink or unexpected directory remains at that include path.
- Extended `trunk/user/adbyby/tests/dnsmasq_output_publication.sh` to execute the actual caller with injected optional anti-AD failure and both leftover types. The regression requires `add_dns()` to fail before touching the top-level DNSMasq config or publishing escaped, blacklist, Douyin or WAN fragments; it also checks symlink-target preservation and that unexpected directories remain untouched.
- Test-only SHA `ed6ca09462d8876f4e44c5510086acf5eb35ad1c` separately covers rollback after removal of an existing Douyin fragment and preserves an originally absent fragment. On production SHA `31c2119a6cdcd7a3c16cc1e6f17f20f3b11877f2`, Adbyby #46706984692, DNSMasq #46706984649, HTTPD #46706984498, Process inventory #46706984688, USB storage #46706984618 and Process umbrella #46706984470 PASS; XY-C1 #46706984560 remained IN_PROGRESS. The Adbyby #46708177439 and Process inventory #46708177385 runs on ed6 were also IN_PROGRESS. Exact-head results for this caller-regression follow-up are pending. Hardware L4 NOT VERIFIED.

---

## 2026-12-01 — Match PPPD quoted option boundaries and preserve key=value rejection

- Code review of PPPD 2.4.7 `getword()` found the serialized-text scanner was still too shell-like: it opened quote delimiters in the middle of unquoted words and concatenated characters after a closing quote. PPPD treats embedded quotes literally, but a matching quote at the start of a word ends that word immediately; therefore `"ipparam"attacker` is parsed as first word `ipparam` followed by a second word. The former scanner missed that protected first token.
- Updated `ppp_option_text_reject_ipparam()` to only open quotes at token start, break at the matching quote, and parse any adjacent suffix as a new token. Added regression for the adjacent-suffix bypass, and compatibility fixtures for embedded quotes and serializer-escaped single quotes.
- Exact run on `41adb360561eaa6d8f3f2a8a2636850a02b32267` failed in PPP value regressions because the rewrite had omitted the legacy `ipparam=attacker` delimiter. Restored `=` as an unquoted token boundary in `6652aac33d0a48981c09771b34a3e8a59de5a7cc`. Exact 6652 WAN #46704265224, VPN #46704265127, HTTPD #46704265119 and Process inventory #46704265091 PASS; Process umbrella #46704265452, NVRAM #46704265102 and XY-C1 #46704265107 were pending at checkpoint. Firmware Build/TRX/artifact and hardware L4 are not yet verified.

---

## 2026-12-01 — Validate PPP reserved options after final serialization

- Rechecked the full writer path: \`ppp_options_write_text()\` calls \`ppp_option_text_escape()\`, and \`ppp_option_escape_internal()\` doubles user backslashes and escapes single quotes before the text reaches pppd. Thus raw inputs such as \`\\151pparam\` are literal data after serialization, not active octal escapes; the previous pre-serialization guard caused false-positive rejection. The pppd token parser must inspect the serialized bytes.
- \`ppp_option_text_escape()\` now serializes first and then applies the PPPD 2.4.7 \`getword()\`-compatible protected-key check to the exact emitted text. Direct/double-quoted/concatenated \`ipparam\` options remain rejected. GNU89 regressions expect literal octal, hexadecimal and NUL-looking backslash sequences to survive with doubled slashes in output.
- WAN route #46701227508 and VPN server #46701227298 passed on test-corrected SHA \`2170de5a38593a170ca074f4e98a75e0efc563bb\`. Exact reruns on this follow-up are pending. This entry supersedes the earlier raw-escape bypass interpretation.

---

## 2026-12-01 — Decode PPPD option escapes before blocking RC-owned ipparam

- PPPD 2.4.7 \`getword()\` decodes octal (\`\\ddd\`) and hexadecimal (\`\\xhh\`) escapes in option names after removing quotes. The RC custom PPP option preflight only copied the next byte after backslash; this allowed a user option such as \`\\151pparam attacker\` (or \`\\x69pparam attacker\`) to be interpreted by pppd as the reserved \`ipparam\` option after passing validation.
- The parser now mirrors PPPD 2.4.7 escape decoding for C escapes, octal/hex values and backslash-newline continuation while comparing the option token. Added regression cases for both encoded forms and mixed literal/encoded tokens. Existing WAN route and VPN server workflows compile this test with sanitizers.
- Exact WAN-route, VPN-server, AI, Process and XY-C1 Actions on the resulting source SHA are pending; no L3 claim yet.

---

## 2026-12-01 — Align HTTPD modem staging checker with shared metadata reader

- USB modem WDM/NDIS workflow #46697595606 passed on source SHA `66acf84a3035812be001469ae00a4689887365f5`, including GNU89/ASan/UBSan tests and the updated USB identity source contract. WAN DHCP callback #46697595475, Process inventory #46697595159 and AI handoff #46697595217 also passed on that exact SHA.
- HTTPD security run #46697595183 failed at step 22 after its independent inline checker still required `fopen(node_fname, "r")` in `usb_modem.c`. The same step's C metadata regression and source contract had already passed. This is a stale checker expectation from the now-removed stdio bypass, not a product-source test failure.
- Updated the HTTPD checker to require the common hardened `modem_node_file_read_identity_ex()` API and explicitly prohibit the old stdio reader; it also checks the unknown-key regression. Exact-head rerun pending. Process umbrella #46697595296 and NVRAM #46697595208 were still running, and XY-C1 #46697595444 was in progress at last poll.

---

## 2026-12-01 — Route USB modem identity discovery through the hardened metadata reader

- `find_modem_node_by_usb_identity()` had a second `fopen()/fgets()` parser despite `modem_node_file_read_identity_ex()` already providing descriptor-relative `openat(O_NOFOLLOW|O_NONBLOCK)`, directory/file identity checks, a 127-byte cap, strict schema validation and bounded EINTR retries. This duplicate path could follow a link, block on a FIFO, or consume unbounded metadata; it also swallowed corrupt-record errors and allowed the preferred-to-fallback scan to continue.
- WDM/TTY discovery now reuses the bounded reader, skips only confirmed `ENOENT`, returns UNKNOWN (`-2`) for unsafe or malformed files, and keeps manual-index scanning pinned. Huawei NCM rejects an unknown WDM identity. A GNU89 regression now asserts unknown metadata keys fail and clear all outputs; the existing fixture continues to cover symlink/hard-link/FIFO/mode/owner and EINTR handling.
- Exact USB modem/Process/NVRAM Actions and production-source XY-C1 Build/TRX/artifact are pending on this commit. No local checkout or physical router validation is available.

---

## 2026-12-01 — Bound DHCPv6 callback generation-file EINTR retries; verify Networkmap L3

- Found unbounded `read()` and `write()` EINTR retry loops in `dhcp6c_callback_session_lock()` and `dhcp6c_callback_session_write()`. Persistent signal interruption could indefinitely delay a WAN DHCPv6 callback while the generation-state lock was held.
- `d17f699bb181febcd3f0642915e1a7e5eadcebdd` added injectable operations and an eight-consecutive-EINTR policy with exhaustion and partial-progress reset fixtures. Its exact DHCPv6 Actions run #46692491706 FAILED: outer session loops retried the helper's exhausted EINTR and reset the bounded helper on the next call. Corrected in `47ddd727504b8cf1a425ada7e8b9ef01f4131aaa`: exhausted read interruption now follows locked cleanup, and exhausted write interruption returns directly; the helper is the sole EINTR retry layer.
- Exact DHCPv6 IA regression #46692706361 PASS on SHA `47ddd727504b8cf1a425ada7e8b9ef01f4131aaa`, including GNU89/-Werror/ASan/UBSan callback regression and source checker. Process inventory #46692706100 PASS. WAN DHCP callback stability #46692706090 and NVRAM #46692706448 are IN_PROGRESS; XY-C1 #46692706261 is IN_PROGRESS, so DHCPv6 L3 is pending.
- Networkmap lease-line fix `3039157fa8972b480400eddc46863f357b5f9501` is L3 VERIFIED: Networkmap host/source #46690143777 and NVRAM #46690143794 PASS; XY-C1 #46690143852 passed Build, TRX verification and artifact upload on that exact production SHA. Artifact size 12,890,790 bytes. ttyd L3 remains verified; physical-router L4 remains unverified.

---

## 2026-12-01 — Reject truncated Networkmap DHCP lease records; close ttyd L3 verification

- Found a bounded-input defect in `networkmap.c:lookup_dhcp_list()`: `fgets(buff, 256)` fragments an overlong physical dnsmasq lease row, but the parser treated each fragment as a complete record. `sscanf` width limits could independently truncate a field and accept its prefix.
- Commit `3039157fa8972b480400eddc46863f357b5f9501` adds an eight-interruption-bounded complete-line reader. Overlong records are drained to newline and skipped; the following record stays aligned. A final unterminated row is accepted only when it fits. Parsed lease fields that fill their scan width are rejected. The GNU89/ASan/UBSan regression covers overlong-row draining, following-row preservation, unterminated EOF, invalid arguments, and the existing symlink/FIFO/regular-file checks.
- Exact Networkmap workflow #46690143777 PASS and NVRAM transaction audit #46690143794 PASS on this SHA. Exact XY-C1 #46690143852 is IN_PROGRESS at Build XY-C1; TRX/artifact remain pending. Networkmap L3 is not yet claimed.
- Also closed the prior ttyd slice: Process lifecycle umbrella #46688427649 PASS on descendant fixture SHA `d8f9c95e78c9e0ef712fc7489c354864a79423e9`; production-source XY-C1 #46686358116 PASS on exact source `7638c3e328c91c106e0aeb945b69a3c7f3b36910`, including Build, TRX verification and artifact upload (12,890,676 bytes). ttyd L3 VERIFIED; physical-router L4 remains NOT VERIFIED.

---

## 2026-12-01 — Correct ttyd one-shot sleep counter formatting

- The first one-shot fixture rerun (#46687591971) reached the ttyd test but failed at the KILL escalation assertion. Its logs showed the counter file contained a literal backslash-n sequence (for example `0\\n`), because the generated `printf` format had been over-escaped. The mock's numeric comparison therefore rejected the counter before it could reach the intended one-shot branch.
- Corrected both counter writes to use the shell format `printf '%s\n'` with exactly one backslash. The sleep mock now has a numeric counter and can fail only the first readiness wait while allowing TERM/KILL observation waits to proceed.
- No production source changed; ttyd rollback remains `7638c3e328c91c106e0aeb945b69a3c7f3b36910`. Exact Process rerun pending.

---

## 2026-12-01 — Make ttyd rollback timeout regression deterministic

- Exact Process lifecycle run #46686357568 on production source SHA `7638c3e328c91c106e0aeb945b69a3c7f3b36910` failed only in the new ttyd regression: the mock made every `sleep` fail, so the cleanup helper exited UNKNOWN before reaching its bounded KILL stage. The source rollback itself and the independent inventory check were not implicated.
- Updated the test fixture to inject only the first readiness-sleep failure and then allow subsequent stop-wait sleeps to run. This distinguishes a readiness interruption from cleanup timeout, lets a stubborn child exercise TERM and KILL, and verifies that the original readiness status is preserved when cleanup times out.
- Production rollback remains `7638c3e328c91c106e0aeb945b69a3c7f3b36910`; this is a test-only follow-up. Exact Process lifecycle rerun pending. Original exact-source XY-C1 run #46686358116 was still building at last poll.

---

## 2026-12-01 — Roll back ttyd when detached startup never becomes ready

- Found a lifecycle leak in `trunk/user/ttyd/ttyd.sh`: after `start-stop-daemon -S -b` succeeded, a failed `pl_wait_started` returned an error immediately without stopping a child that could already exist or appear late. This left a failed startup partially active and made a retry hit the duplicate-process guard.
- The failure path now calls the existing tri-state `pl_stop_named ttyd 3 2` helper. It only signals a confirmed RUNNING process, requires a fresh confirmed ABSENT postcondition, and reports incomplete cleanup separately while preserving the original readiness status.
- The existing process-lifecycle regression now covers a live child plus interrupted readiness (successful rollback), and a stubborn child whose TERM/KILL cleanup fails (primary status preserved, incomplete rollback logged). Existing no-child, UNKNOWN, NVRAM and restart cases remain. The process-lifecycle workflow already executes this harness, and XY-C1 path filters already include `ttyd.sh`; exact Actions pending.
- Parent main `061e65e3895e3510c0832a4858b928bbec00f262`: storage checker #46685028018 PASS, AI docs #46685028159 PASS; MiniUPnP select/UDP/NFQUEUE and 802.1x checks #46685028061/#46685028175/#46685028214/#46685028075 PASS. XY-C1 #46685028095 was running but skipped Build/TRX/artifact because the parent change was checker/docs-only. MTD source `e91678b` and UDPXY source `cd228372` separately have exact Build/TRX/artifact PASS.

---

## 2026-12-01 — Fix storage checker syntax and close MTD restore validation

- Storage run #46683242822 on checker/docs SHA `b1976ad86535be605ad7c44df06be72d36ce324e` failed at the final Python checker before evaluating contracts: the newly added shell-fixture assertion had unescaped nested double quotes and caused a Python `SyntaxError` at line 1398. Corrected the matcher to use a single-quoted Python literal; this is test-harness-only.
- The HTTPD archive safety contract update passed: HTTPD security #46684572654 completed SUCCESS on exact workflow/docs SHA `c8fa4f14a09e0cc39d773b715df6cb519a9c41b3`, including the new private-stage, 8 MiB expansion bound, size-gate, bounded extraction and pre-service-stop ordering assertions.
- MTD production SHA `e91678b7c2a2b768f93dc40b552d8ead21268fd4` passed storage host + firmware BusyBox restore tests (run #46682276258 step 23), AI #46682276139, Process #46682276143 and XY-C1 #46682276231 Build/TRX/artifact. MTD source L3 VERIFIED. UDPXY production SHA `cd228372b84c18b3ac50a2e3f5bdff9a67b1f32c` passed XY-C1 #46680927680 Build/TRX/artifact; together with checker/docs #46681521777 and AI #46681522746, UDPXY L3 VERIFIED.
- Exact-head storage regression is retriggered by this checker correction; its outcome is pending. No production source is changed in this test-harness correction.

---

## 2026-12-01 — Refresh HTTPD BusyBox MTD restore security contract

- MTD restore production source SHA `e91678b7c2a2b768f93dc40b552d8ead21268fd4` passed the host and firmware BusyBox restore transaction regression (including the <64 KiB compressed archive expanding to 9 MiB and injected `bzcat` failure) at step 23 of storage run #46682276258. Process #46682276143 and AI handoff #46682276139 also passed.
- Storage run #46682276258 then failed only because `scripts/check_storage_safe_remove.py` still expected the removed direct `tar xjf "$rtbz"` path; that matcher was corrected in `b1976ad86535be605ad7c44df06be72d36ce324e`. HTTPD security #46682276023 separately failed in the BusyBox archive safety contract for the same obsolete extraction command at Python line 880. The underlying BusyBox symlink-parent safety assertions ran before that point and passed.
- Updated `.github/workflows/httpd-security.yml` to validate the bounded path: private decompression stage, 8 MiB POSIX file-size limit, expanded-size check, bounded `tar xf`, and ordering before service stop, plus cleanup and startup-script symlink guards. Exact-head storage/HTTPD reruns pending. XY-C1 #46683243194 on b197 was still running at last poll.

---

## 2026-12-01 — Bind the MTD restore checker to bounded decompression

- Exact source SHA `e91678b7c2a2b768f93dc40b552d8ead21268fd4` passed the host and firmware BusyBox restore transaction regressions, including the <64 KiB compressed fixture expanding to 9 MiB and injected `bzcat` failure (storage workflow step 23). Process inventory #46682276143 and AI handoff #46682276139 also passed.
- Storage-hotplug #46682276258 failed only in its final Python source contract: `scripts/check_storage_safe_remove.py` still required the removed direct `tar xjf "$rtbz"` path. Updated the checker to require the private expanded archive, 8 MiB POSIX file-size limit around both decompression and extraction, explicit decompressed-size validation, and guard ordering before `func_stop_apps()`; it also pins the bomb/failure/cleanup fixture.
- Exact-head storage-hotplug rerun is pending. XY-C1 #46682276231 for production SHA `e91678b7c2a2b768f93dc40b552d8ead21268fd4` was still building at last poll. HTTPD security run #46682276023 on the same SHA separately failed in its auth/route-access source checker and must be diagnosed independently.

---

## 2026-12-01 — Bound MTD restore BZ2 expansion before extraction

- `func_restore()` validated the uploaded compressed archive against flash-partition size, then called `tar xjf` into RAM-backed `/tmp` with no bound on decompressed bytes. A sub-64 KiB BZ2 upload could therefore force multi-megabyte expansion before the service-stop/rollback gate.
- Added exclusive private mode-0600 same-directory decompressed-archive staging, POSIX `RLIMIT_FSIZE` at 16,384 512-byte blocks (8 MiB), an explicit output-size check, and the same per-file limit during tar extraction. Error paths remove the staged tar and extraction scratch while preserving the uploaded archive and live storage tree.
- Extended `mtd_storage_restore_transaction.sh` with a <64 KiB archive expanding to 9 MiB plus an injected bzcat failure; assertions require no rstats stop, no live-tree change and no stage leak. Storage workflow now runs the test with host tools and the firmware BusyBox ash/tar/bzcat. Exact-head Actions pending.
- Parent main `d5e68248fe86a10ed192be307fad3e54bf80b004` has UDPXY host/source contract #46681521777 and AI docs #46681522746 PASS; production-source XY-C1 #46680927680 on `cd228372b84c18b3ac50a2e3f5bdff9a67b1f32c` was IN_PROGRESS at last check. RStats L3 confirmed by #46677863274; MTK L3 by #46676527195.

---

