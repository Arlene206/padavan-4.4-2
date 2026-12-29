## 2026-12-29 continuation checkpoint — current

## Current repository state

- Main parent for this RC errno slice: `46358fc093bfe4fae07df6ad91ec317c658da08b`; this commit restores 3 remaining RC helper errno values after diagnostics and extends the RC source checker.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14` remains immutable at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Startup recovery and backup audit are complete; do not repeat.
- Recent atomic fixes include: Infosvr `f131520b48de6ad5be5345cbdeeb550f5ad3dca8`; LAN/listener authorization `f8bdac52be4c810354d6869a6ebcbf206a051f65` / `ba27ffd84538ff5c9f5d6cae4f159b5cb9976b0b`; selector `000ade6212ae6abcc5f796f4ab28a7a6c0693978`; RStats `f0be6159bd31aed78128bce0459f4374b8dd0d9a`; klogd `953f4501df18840f5d21a4d9e796ee4b2f2b00f9`; crond `39ea6bf8db3ffe66c5814fb43a080ac823907467`; LLTD `c13d68bc8bc3f14f3fe0f667d0f6b89e0e6713cb`; logger `ba751b91c4d7600fd100496e56c385dddf512bd0`; ttyd `9aa22e9f36f29c1c6c98087c2c41194b95da0216` / `58f1ddf9c7636b4153ef9ddc4ec441ea5a6e7dca`; ss-tunnel `3493edd17bd6a62f386c98889ace6ac17649a0ae`; vlmcsd/iperf3 `ee69c98db776e07c7576438d7d630ed7c4afbeb4`; watchdog `e65daefedfea7b7bd00525fe81cafc628e080266`; timezone `7dc84e03aaf81e4c8a81486a680139795b380101`; EEPROM and RC LED follow-ups are recorded in the latest dev log.
- Parent `46358fc093bfe4fae07df6ad91ec317c658da08b`: 60 push Actions; 59 queued, 0 in progress, 0 completed at pre-commit poll.
- Last recorded same-SHA XY-C1 L3 PASS remains #52462359324 on older production SHA `21809c1a0d6c2b72981c3a9200c17fa7bbb76a9b`. All later production SHAs need Build, TRX verification and artifact upload PASS on one exact SHA.
- Backup stays untouched. Main-only work uses complete Git trees, one atomic commit per logical task and non-forced expected-parent updates. Never force push or create work branches/PRs.

## Active task

Preserve RC helper error status across syslog diagnostics.

- New scan found 3 functions with a captured errno followed by log then returning the same value: storage_load_time, storage_load_time, rc_led_nvram_read_enabled.
- Each now restores the saved errno immediately after the diagnostic; `scripts/check_timezone_env.py` asserts all affected function-level sequences.
- Existing timezone helper and RC LED errno fixes remain intact.

## Verification boundary

- Parent Actions were not all completed at last poll. New exact-head timezone/RC, Process and XY-C1 results are required.
- This production-source change needs same-SHA XY-C1 Build, TRX verification and artifact upload to claim L3. Physical-router L4 is NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main, poll exact-SHA timezone/RC, RC LED, EEPROM, Process, AI handoff and XY-C1 Actions. Inspect the new source assertions and any failures. Confirm same-SHA Build XY-C1, TRX verification and artifact upload. Continue another independent caller-backed lifecycle issue while Actions are pending; do not repeat startup recovery or completed backup/storage/wireless/firewall/IPv6/PPP audits.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state before ending. Update only when facts materially change; otherwise leave this file untouched and avoid a no-op commit.

# Cross-session execution mandate

Finish the current safe slice, commit it atomically, and inspect exact-SHA Actions before context exhaustion. Startup recovery is once only. Use one complete Git tree and one commit per logical task; update main non-forced with expected parent SHA. Never force push or expose partial multi-file commits. Do not ask the user what to do next.
