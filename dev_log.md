## 2026-12-01 — Install WireGuard route data with direct argv

- `ip_ro_line()` tokenizes kernel route output without evaluating it, but `ip_ro_add()` rebuilt destination/gateway/device/metric/table into `cmd "ip route add ..."`; `cmd()` executes that string with `eval`. A command-substitution-shaped route-device token therefore remained executable after parsing. The helper also discarded the caller's `-4`/`-6` family selector.
- Replace shell-string construction with a validated family selector and a positional argument list passed directly to `ip "$@"`. Keep destination, gateway, device, metric and table as separate arguments; reject invalid families and empty destinations before invoking `ip`.
- Extend the production-function regression to stub `ip()`, assert the full argv (including a shell-shaped device token), preserve both IPv4 and IPv6 selectors, and require the sentinel to remain absent. Invalid family/destination must fail before the stub is invoked.
- Parent SHA `f1078370f657fa5c662a40fbde413780759677be` exact Actions at last poll: #46591456775 XY-C1 Firmware Validation=in_progress; #46591456744 WireGuard private configuration staging security=completed/success; #46591456717 MiniUPnP select descriptor bounds regression=completed/success; #46591456696 802.1x event-loop signal and descriptor safety=completed/success; #46591456713 MiniUPnP NFQUEUE SSDP packet framing regression=completed/success; #46591456739 AI handoff documentation contract=completed/success; #46591456778 Process lifecycle inventory - f1078370f657fa5c662a40fbde413780759677be=completed/success; #46591457015 MiniUPnP UDP datagram receive framing regression=completed/success.
- Exact-head route host/Process/AI and XY-C1 Build/TRX/artifact verification for this follow-up is pending.

---

## 2026-12-01 — Initialize per-line resolver nameserver removal state

- A post-edit code review of the exact-token AWK filter found the nameserver branch tested `keep` without initializing it for each input record. AWK initializes an unseen variable to numeric zero, so the first unrelated nameserver line would be dropped even though its address did not match.
- Changed the branch to initialize `drop=0` for each `nameserver` record, set it only on exact address equality, and print when `!drop`. The overlap regression already requires unrelated `1.1.1.10` to survive removal of `1.1.1.1`.
- Parent SHA `487cbc6e19c8b53d22d5a2aae9f87fd1c5c9e66c` had WireGuard host #46591364980, Process #46591364905, AI #46591364921, other userland tests and XY-C1 all in progress at last poll. The corrected exact-head Actions are pending.

## 2026-12-01 — Remove only exact WireGuard DNS/search tokens on teardown

- `unset_dns()` used substring search for nameserver and search entries. Removing `1.1.1.1` could also remove the unrelated static resolver `1.1.1.10`; removing one configured search-domain substring discarded the complete search line, including unrelated domains.
- AWK now compares the nameserver's second field for exact equality and filters each domain token from `search` directives individually. Unrelated nameservers, search domains, options and other resolver lines remain.
- Extended the executable production-function regression with an overlapping nameserver and a combined search directive containing both configured and unrelated domains. Exact-head WireGuard/Process/AI checks are pending for this correction.
- Parent `ec97057843b6786b21504b9781aa03615deecc29`: WireGuard host #46591002769, Process #46591002748, AI #46591002825, MiniUPnP UDP/NFQUEUE/select #46591002977/#46591002863/#46591002830 and 802.1X #46591002828 PASS; XY-C1 #46591003110 remained IN_PROGRESS.

## 2026-12-01 — Remove WireGuard DNS command evaluation

- `parse_options()` classified DNS values with `if [ $? ]`; since both `[ "0" ]` and `[ "1" ]` are true, IPv4 servers, IPv6 servers and search domains were all placed in the nameserver list. The IPv4-only regular expression also misclassified IPv6.
- `set_dns()` interpolated config-derived values into `cmd()`, whose implementation is `eval`. A DNS/search field containing shell quotes and a semicolon could therefore execute a second root command during interface setup.
- Split comma-separated DNS values as data; classify colon-containing numeric/hex values as IPv6 servers, plain numeric/dot values as IPv4 servers, and domain-shaped values as search domains; reject characters outside these accepted forms. Publish resolver lines with fixed-format `printf` and quoted file redirection, returning the first write failure.
- Extend the extracted production regression to execute `set_dns()`, assert mixed IPv4/IPv6/search output and confirm a quote/semicolon/redirection payload remains inert. Parent SHA `006078b3f2d9e6b29b637a2993fffdba7b264fdb` exact Actions: #46590600712 MiniUPnP NFQUEUE SSDP packet framing regression=completed/success; #46590600670 Process lifecycle inventory - 006078b3f2d9e6b29b637a2993fffdba7b264fdb=completed/success; #46590600615 XY-C1 Firmware Validation=in_progress; #46590600652 MiniUPnP select descriptor bounds regression=completed/success; #46590600769 MiniUPnP UDP datagram receive framing regression=completed/success; #46590600563 AI handoff documentation contract=completed/success; #46590600506 802.1x event-loop signal and descriptor safety=completed/success; #46590600487 Redsocks lifecycle stability regression=completed/success.
- Exact-head WireGuard/AI/Process/XY-C1 checks for this security and compatibility slice are pending.

---

## 2026-12-01 — Correct the literal PID token in Redsocks staging path follow-up

- The first Redsocks fix commit attempt `8671dac2f21779de5850b9a49bfef3ba104a88f9` did not change source or checker: JavaScript's replacement-string semantics converted a replacement `$$` to a single `$`. The runtime test expected the same incorrect single-dollar path. This commit is explicitly superseded and is not considered a production fix.
- Rebuilt source, checker and the lifecycle test with callback replacements and asserted the literal `$$` token survives in all three files before commit. The corrected path is `.cn.zone.stage.$$.$attempt`.
- Exact Redsocks lifecycle/Process/AI checks are pending on the resulting SHA. No XY-C1 runtime coverage claim because the target disables Redsocks.

## 2026-12-01 — Include process identity in Redsocks country-zone staging names

- `redsocks_create_zone_stage()` used `.cn.zone.stage.$.$attempt`; the shell expands that to a literal dollar plus the retry number, not the process ID. Exclusive `mkdir` prevents symlink-following, but concurrent invocations and stale directories share one predictable 16-name namespace and can collide or exhaust bounded retries.
- Corrected the stage directory to `.cn.zone.stage.$$.$attempt`, retaining exclusive creation, restrictive umask and mode-0600 staging. Updated the checker so it no longer codifies the typo.
- Extended the actual lifecycle regression to capture both failed-download and successful-retry `wget -O` stage paths and require the current PID-qualified path. Existing checks still cover partial download cleanup, old firewall-policy preservation, retryability, no mktemp dependency and atomic cache publication.
- Parent SHA `77620e86b99aa8c064cb696ffeadb10459c2e7ec`: WireGuard host #46590145386, Process #46590145307 and AI #46590145312 PASS; XY-C1 #46590145324 IN_PROGRESS. Redsocks is disabled in the XY-C1 board config, so its script-level lifecycle workflow is the direct test.


## 2026-12-01 — Match WireGuard interface names exactly

- `is_wg_interface()` used unanchored, regex-based `grep $1`, but parser validation intentionally permits the upstream-supported `.` and `+` characters. A request for `wg.foo` could therefore match a different interface such as `wgXfoo`; `wg+1` could match `wgggg1`, and a substring could pass the existence gate.
- Fetch the interface inventory once, fail closed if `wg show interfaces` fails, normalize whitespace to line boundaries and use fixed-string exact-line matching. Extend the extracted production regression to assert positive exact matches, dot/plus false-positive rejection, substring rejection and an unavailable inventory.
- Parent SHA `fc90dc4216a9defe5bd4073c8599307132868fee` exact Actions at last poll: #46589898173 XY-C1 Firmware Validation=in_progress; #46589898036 AI handoff documentation contract=completed/success; #46589898172 MiniUPnP NFQUEUE SSDP packet framing regression=completed/success; #46589898160 WireGuard private configuration staging security=completed/success; #46589898082 Process lifecycle inventory - fc90dc4216a9defe5bd4073c8599307132868fee=completed/success; #46589898318 802.1x event-loop signal and descriptor safety=completed/success; #46589898155 MiniUPnP select descriptor bounds regression=completed/success; #46589898166 MiniUPnP UDP datagram receive framing regression=completed/success.
- Exact-head verification for this production and test change is pending; no XY-C1 result is inferred.

---

## 2026-12-01 — Preserve dots in valid WireGuard interface names

- `parse_options()` extracted the interface by piping the basename through `cut -d'.' -f1`. That truncated legal interface names such as `wg.foo` even though the filename validator explicitly permits internal dots and Linux permits them; the resulting interface did not match the requested config.
- Derive the interface from the resolved config path with shell parameter expansion and remove only the required trailing `.conf` suffix. Add an executable regression for `wg.foo.conf` and assert the resulting interface remains `wg.foo`.
- Parent SHA `dc63cbd985f79385e1d2cee8ee359865e72b55e3` exact push checks at last poll: #46589555866 XY-C1 Firmware Validation=in_progress; #46589555950 Process lifecycle inventory - dc63cbd985f79385e1d2cee8ee359865e72b55e3=completed/success; #46589555911 WireGuard private configuration staging security=completed/success; #46589555919 MiniUPnP UDP datagram receive framing regression=completed/success; #46589556040 802.1x event-loop signal and descriptor safety=completed/success; #46589555945 MiniUPnP NFQUEUE SSDP packet framing regression=completed/success; #46589556124 MiniUPnP select descriptor bounds regression=completed/success; #46589555893 AI handoff documentation contract=completed/success. WireGuard host, AI, Process and XY-C1 are being checked against that source SHA; Build/TRX/artifact remain unclaimed while XY-C1 is in progress.
- THIS commit is a focused source/test fix; exact-head host/AI/Process/XY-C1 verification is pending.

---

## 2026-12-01 — Quote WireGuard config-file redirection paths

- `parse_options()` quoted the config path in both existence checks but still used `done < $CONFIG_FILE` for the actual read. A valid `wg0.conf` under a parent directory containing spaces therefore undergoes shell word splitting/ambiguous redirection and cannot be loaded.
- Quote the loop redirection and add an executable production-parser regression which copies the same valid config beneath `config path with spaces`, resets parser state, and requires the interface, Address and SaveConfig values to remain unchanged. The test also pins the quoted redirection in the extracted source.
- Parent SHA `f6278635ddb64b44cf3d729ca51e8f3ea24da81d` exact push checks at last poll: #46589464780 MiniUPnP UDP datagram receive framing regression: in_progress; #46589464934 AI handoff documentation contract: in_progress; #46589465260 MiniUPnP NFQUEUE SSDP packet framing regression: completed/success; #46589464891 MiniUPnP select descriptor bounds regression: in_progress; #46589464936 802.1x event-loop signal and descriptor safety: completed/success; #46589464801 WireGuard private configuration staging security: completed/success; #46589464909 Process lifecycle inventory - f6278635ddb64b44cf3d729ca51e8f3ea24da81d: in_progress; prior production-source XY-C1 #46589088291 remained IN_PROGRESS at last observation.
- This follow-up has not yet run on an exact SHA; no new target-build or hardware result is claimed.

---

## 2026-12-01 — Extend WireGuard eval regression to every changed helper

- During correction of the failed route-parser workflow, extend the extracted source set beyond `parse_options()`, `read_bool()` and `ip_ro_line()` to include `get_min_rule_pref()`, `get_dev_ip()` and `get_ro_table_fwmark()`. Those fixed-variable helpers were also changed to remove eval, so checking only the route tokenizer would leave their safety contract unpinned.
- Make the AWK selector accept optional whitespace before each function brace, require exactly six complete production functions, and emit a direct extraction failure rather than falling through to a command-not-found/unset-variable error.
- Parent SHA `531719a1ef84789da6cf2396bb1b36c8a689d2d1` has the route-helper regression repair queued; exact host result is pending. This commit extends its static no-eval boundary across all six changed functions; no production source changed in this slice.

---

## 2026-12-01 — Fix WireGuard route-helper regression extraction

- The new production route parser is declared as `ip_ro_line(){` (without a space before the opening brace), while the test's AWK selector required exactly `ip_ro_line() {`. The extractor therefore collected only two functions and silently returned failure; because the test starts a separate Bash process, the workflow step's outer `set -e` did not make that failure fatal, and the first visible error was `ip_ro_line: command not found` followed by an unset `NET`.
- Make the selector accept optional whitespace and explicitly fail the test with a focused diagnostic unless all three production functions were extracted. This repairs the harness; it does not change route runtime behavior.
- Parent SHA `a72312dca0d8e0f60826e6b0d3a25390710be51b`: WireGuard host #46589088337 FAILED at the missing extracted route function; Process inventory #46589088426 PASS and AI handoff #46589088363 PASS. MiniUPnP select/NFQUEUE/UDP and 802.1x checks #46589088364/#46589088344/#46589088300/#46589088306 PASS. XY-C1 #46589088291 was IN_PROGRESS (Build/TRX/artifact not yet confirmed).
- Corrected exact-head WireGuard/AI/XY-C1 checks are pending; no L3/L4 result is claimed.

---

## 2026-12-01 — Remove remaining data-driven eval from wg-quick route helpers

- The WireGuard route-copy helper rebuilt positional fields as shell variables with `eval` (E2, E3, …), then used more eval to assign VIA/DEV/METRIC. The input comes from the routing table, so it should be parsed as data rather than reparsed by the shell.
- Replaced route parsing with bounded shell parameter extraction and literal assignments. Also removed eval-based writes to fixed internal variables WG_PREF, IP and TABLE; the only remaining eval in this script is the central command runner used to execute explicitly assembled operations and configured hooks.
- Added route parsing assertions for network/gateway/device/metric and a command-substitution-shaped device token. The test asserts the token is preserved literally and cannot create a sentinel file.
- Parent SHA `7818448bc5f81d6620102568a9c0e70d74b16e05`: WireGuard host #46588835130 PASS; Process #46588835202 PASS; AI #46588835023 PASS; XY-C1 #46588835015 IN_PROGRESS. Exact-head verification pending for this helper slice.

## 2026-12-01 — Validate WireGuard interface identifiers before command construction

- `wg-quick.sh` derives `INTERFACE` from the config filename, then interpolates it into privileged `cmd()` command strings that are evaluated by the shell. A crafted filename containing shell metacharacters could therefore become shell syntax; names outside Linux's 15-byte limit also produce invalid/ambiguous device operations.
- Parse the config extension with a shell case statement, quote filesystem existence checks, allow only conservative ASCII alphanumeric/underscore/dot/hyphen interface names, reject empty/dot aliases and leading dash, and enforce the 15-byte limit before config parsing or command execution.
- Extended the production parser regression with a `bad;touch.conf` filename and asserts that it is rejected while the earlier config-value sentinel stays intact. First host run #46588624681 failed because the test die() stub exited on this expected failure; the corrected fixture records the error instead. The allow-list was expanded to match upstream wg-quick `+`/`=` compatibility and an overlength-name case. Exact-head host/AI/XY-C1 verification is pending.
- Parent SHA `a5f2733f3fd8134a447811b41df5f89ac96305b9`: WireGuard host #46588422927 PASS, AI handoff #46588422919 PASS and Process inventory #46588422697 PASS; XY-C1 #46588423014 remained IN_PROGRESS.

## 2026-12-01 — Remove eval-based WireGuard config parser assignments

- `wg-quick.sh:parse_options()` evaluated config-controlled variable names and values to populate dynamic shell variables. These assignments were unused except by a commented diagnostic loop; config content is carried separately in `WG_CONFIG`. A crafted config value could close the generated assignment quote and execute shell commands as root.
- Removed the dynamic eval assignments and the dead eval-based variable dump. Config key/value extraction now uses quoted `printf`; the sole boolean caller sets fixed `SAVE_CONFIG` directly without eval. Normal Address, SaveConfig and peer passthrough behavior remain covered.
- Added an executable parser regression that injects shell redirection into an otherwise unknown peer setting, checks that a sentinel remains untouched, and verifies common settings/peer passthrough. Initial host run #46588014276 progressed past shell syntax but failed the parser fixture because the new grep-based value extractor was over-escaped and returned an empty SaveConfig value. Replaced the fragile regex with safe shell parameter expansion; corrected host/AI/XY-C1 results are pending.

## 2026-12-01 — Remove predictable resolver temporary file from wg-quick teardown

- `wg-quick.sh:unset_dns()` used root redirection into fixed `/tmp/resolv.tmp.conf`; a symlink planted in world-writable `/tmp` could redirect the resolver-cleanup write. DNS/search values were also concatenated into `eval` command strings and grep expressions.
- Use an exclusive PID-scoped directory under `umask 077`, mode 0700, and a private staged file. Filter all configured nameserver/search entries in one AWK pass with configuration values passed as data, then publish only after staging succeeds and remove the private directory.
- Added a regression that extracts and executes the production function, verifies filtering and preservation of unrelated resolver lines, tests a pre-planted symlink and confirms sentinel integrity, and checks that 32 occupied candidates fail closed with umask restoration. Added it to the dedicated WireGuard workflow.
- Parent SHA `6e7e9ca15d9711c1ba4b72495949bf172f6082ff`: Process lifecycle inventory #46587290016 PASS and AI handoff docs #46587290121 PASS; Process umbrella #46587289972 was IN_PROGRESS. Prior WireGuard host regression #46586639231 PASS on `8a7a1692ea5be220384592885bf81279e49d5dbd`. Resolver and current-source XY-C1 validation are pending on this commit.

## 2026-12-01 — Update WireGuard lifecycle fixture for mkdir-based key staging

- Process run #46586639411 failed at `wireguard_lifecycle.sh`: the production launcher had moved private-key staging from `mktemp` to a private directory allocated with `mkdir`, but the legacy lifecycle fixture still stubbed `mktemp` to capture the key path. This was a stale test harness, not a runtime source regression.
- Replaced the old mktemp stub with a narrow mkdir shim that records the candidate's `privatekey` child while delegating all other mkdir calls to `/bin/mkdir`. Existing lifecycle assertions continue to verify the file is removed after successful use and every rollback path.
- Exact parent SHA `8a7a1692ea5be220384592885bf81279e49d5dbd`: WireGuard host #46586639231, Process inventory #46586639324 and AI docs #46586639402 PASS; Process umbrella #46586639411 failed at the stale lifecycle fixture; XY-C1 #46586639335 was IN_PROGRESS. Rerun on this follow-up SHA required.

## 2026-12-01 — Remove unavailable mktemp dependency from WireGuard launcher

- `trunk/user/wireguard/wireguard.sh` required `mktemp` and invoked it to stage the private key, but the XY-C1 BusyBox board config has `# CONFIG_MKTEMP is not set`. This makes the configured target's WireGuard startup fail its required-command preflight when no external implementation is installed.
- Replaced the applet dependency with a bounded 32-slot PID-scoped exclusive-`mkdir` directory under `umask 077`; enforce directory 0700 and key file 0600, and remove both during normal cleanup and startup rollback. The caller now preflights `mkdir`/`rmdir`, not `mktemp`.
- Added a host regression which executes the production staging/cleanup functions, plants a symlink in the first candidate slot, checks modes and cleanup, and tests fail-closed exhaustion. Its first run #46586340641 reached the second test and exposed a candidate name using a literal dollar instead of the shell PID; corrected the production path to include `$`. Rerun on this follow-up is pending. The wg-quick test, Process inventory #46586340521 and AI handoff #46586340736 passed on parent SHA `8b8d26920fd211cc6a180c01b9aef344e3188e9e`; XY-C1 #46586340564 was IN_PROGRESS. No L3/L4 claim.
- Existing wg-quick private-config regression #46585986787, Process inventory #46585986777 and AI handoff #46585986848 PASS on parent SHA `61aa7b567144313495034f07230de2a0d2a884ff`; XY-C1 #46585986763 was IN_PROGRESS at last observation.

## 2026-12-01 — Protect WireGuard private-key staging from /tmp symlink and disclosure attacks

- `wg-quick.sh:set_config()` placed the complete stripped WireGuard configuration (including `PrivateKey`) at predictable `/tmp/${INTERFACE}.tmp.conf` with the inherited umask and truncating redirection. A permissive mode exposed private-key data to other local users; a pre-planted symlink in world-writable `/tmp` could redirect the root write.
- Target BusyBox disables `CONFIG_MKTEMP`. Use atomic PID-scoped `mkdir` candidates instead, under `umask 077`; enforce a 0700 directory and 0600 file, fail closed after 32 collisions, and remove staged data on both setconf success and failure.
- Added a shell regression that extracts and executes the actual production function, verifies symlink-collision handling, permissions, umask restoration, failure cleanup and exhaustion behavior. The first exact-head run #46585772773 failed before runtime assertions because the legacy-path grep matched a harmless comment mentioning the absent helper; narrowed the assertion to actual command syntax and removed that comment in this follow-up. Corrected host/Process/AI/XY-C1 results are pending on the follow-up SHA; no L3/L4 claim yet.
- IGMPproxy source compile correction remains separately tracked: exact host workflow #46584612451 PASS on `66936d135407f8c03bdcbdcc4fce07db37756472`; XY-C1 #46584612497 was IN_PROGRESS at last observation. AI handoff checkpoint #46584832918 PASS on docs descendant `7a7e2c429eca634b74fb93aa303d5b352c9da827`.

## 2026-12-01 — Correct IGMPproxy buildIfVc declaration and compile the patched daemon

- Exact XY-C1 run #46582206402 on `c786c0327c412a3d6a2588d434037778a33a4b98` failed in Build XY-C1: patch 101 added an `int buildIfVc(void)` declaration but left upstream's `void buildIfVc(void)`, producing conflicting declarations in `igmpproxy.h`; TRX and artifact steps were skipped. Later checker-only commits did not change this production patch.
- Replaced the upstream declaration instead of inserting a duplicate. Added a source-contract assertion that pins the exact `void`-to-`int` replacement and an actual checksum-pinned IGMPproxy 0.3 autoreconf/configure/production-source compile to the dedicated host workflow.
- Exact IGMPproxy run #46584612451 PASS on product-source SHA `66936d135407f8c03bdcbdcc4fce07db37756472`, including checksum-pinned patch application, autoreconf/configure, production daemon compilation, GNU89 ASan/UBSan boundary tests and source contract. AI handoff #46584612464 failed solely because the handoff heading did not contain the required contiguous literal `Mandatory handoff checkpoint`; the canonical heading is restored in this checkpoint follow-up. XY-C1 #46584612497 for the same product-source SHA remains IN_PROGRESS; Build/TRX/artifact are not yet claimed. FRP effective-UID slice is closed on descendant `06f05488fba4c02565909d2532a0be2a55e74d65`: FRP #46579807247, Process #46579807355 and AI #46579807012 PASS; XY-C1 #46579807194 Build/TRX/artifact PASS.

## 2026-12-01 — Restore mandatory handoff checkpoint heading literal

- On source commit `400af19517b7b1e60930e181c0c034972044a961`, FRP lifecycle #46576754870 and Process inventory #46576754770 PASS; MiniUPnP select #46576754776, UDP #46576754784, NFQUEUE #46576754810 and 802.1x #46576754754 PASS. XY-C1 #46576754756 was still IN_PROGRESS at last read.
- AI handoff #46576754818 failed because its checker specifically searches for the literal heading fragment `Mandatory handoff checkpoint`. The prior more explicit heading `Mandatory end-of-session handoff checkpoint` did not contain that exact adjacent phrase. Restored the required heading while preserving the exact sentence `The checkpoint is mandatory; a document edit is conditional.`; all other required section headings and cross-session phrases remain.
- This docs-only correction must be checked by a fresh AI handoff run; it does not alter the FRP source validated by #46576754870.

## 2026-12-01 — Align FRP handoff headings with end-of-session checker contract

- FRP source/lifecycle/Process exact-head validation on `400af19517b7b1e60930e181c0c034972044a961` passed: FRP #46576754870 PASS (all extraction, lifecycle, cron, boot, config, stop/identity, lock and source-contract steps); Process #46576754770 PASS. MiniUPnP select #46576754776, UDP #46576754784, NFQUEUE #46576754810 and 802.1x #46576754754 PASS. XY-C1 #46576754756 remained IN_PROGRESS.
- AI handoff #46576754818 failed only because the refreshed handoff had generalized required headings: its checker requires the exact `## Current repository state`, `## Verification boundary`, `## Exact first action for the next GPT`, and `## Mandatory end-of-session handoff checkpoint` headings and the exact sentence `The checkpoint is mandatory; a document edit is conditional.`. Restored those exact headings/phrasing, without changing project state or checker rules.
- This is a docs-only checker repair; FRP production source SHA `400af19517b7b1e60930e181c0c034972044a961` remains the code validation target for XY-C1 Build/TRX/artifact.

## 2026-12-01 — Bind FRP daemon identity to effective UID

- The FRP matcher validated the installed executable symlink and exact NUL-delimited argv but not process ownership. A same-binary/same-argv process under a non-root effective UID could be misclassified as FRPC/FRPS, suppress watchdog recovery, or become eligible for root stop signals. The matcher now reads `/proc/<pid>/status` after executable/cmdline validation, validates all four `Uid:` values and accepts only effective UID 0. Missing, unreadable or malformed UID metadata remains UNKNOWN while the proc directory exists; non-root EUID is a definite unrelated process.
- Added synthetic root-UID defaults for proc fixtures, explicit non-root lookalikes in startup and stop regressions, and a missing-status UNKNOWN/no-signal regression. Extended the FRP lifecycle source contract to require EUID validation after exact argv parsing and the new test cases.
- NFS mount-revalidation closure: NFS #46575912680 and AI #46575912726 PASS on `71d81d1e703dc97a94eabfa23a9d1658c1d10c6c`; Process #46575764792 and storage #46575764656 PASS on ancestor `3e53f88`. XY-C1 #46574625239 on NFS production source SHA `7de46354c1081bbac302b4ab4ee588c23c9bffa5` passed Build, TRX verification and artifact upload.
- FRP lifecycle, Process and XY-C1 validation for this root-effective-UID source change is pending on the new exact SHA at commit creation. No router or hardware L4 claim.

## 2026-12-01 — Fix NFS workflow checker missing fixture binding

- Exact NFS run #46575764600 on `3e53f88e66e43eb3957ed9aa86830d617fa0d819`: the lifecycle script itself passed, including the new post-preflight mount conflict regression and all three sentinel-preservation assertions; NFS IPv4/IPv6 export ACL policy and EINTR-safe service wait policy also passed. The final inline Python source-contract step then failed with `NameError: name 'lifecycle_test' is not defined`: new assertions referenced the test source without loading it. Added the missing `Path("trunk/user/nfs-utils/tests/nfsd_start_lifecycle.sh").read_text()` binding before those assertions. No production NFS source change is needed for this failure.
- Exact same-SHA AI handoff #46575764601 PASS. Process inventory #46575764792 and USB storage hotplug #46575764656 were still running at the last read. NFS checker requires a fresh exact-SHA rerun; no firmware Build/TRX/artifact result is claimed.

## 2026-12-01 — Correct NFS regression sentinel newline encoding

- The trace on exact SHA `79d45445fb4439681749629b4248c3b8b458c399` resolved the NFS test failure. The source guard read the injected fixture mount table, observed `mount_result=conflict` for rpc_pipefs, returned status 1 and exited before truncating etab. The test's failure was a false negative: the three sentinel writers used a literal doubled backslash sequence (`\\\\n`) while the assertions compared against command-substitution output with the trailing newline removed. Changed the writes to proper one-backslash newline escapes so the file contents now match the expected sentinel values.
- Removed the temporary trace-only argument after root cause was confirmed. Retained the deterministic post-preflight mount mutation, mount-table path assertion, marker checks and workflow source-order contract. Exact NFS rerun on this correction SHA is required; no CI PASS is yet claimed.
- At last read on SHA `79d45445fb4439681749629b4248c3b8b458c399`: AI #46575579723 PASS; MiniUPnP NFQUEUE #46575579705, 802.1x #46575579826, select #46575579607 and UDP #46575579619 PASS. Process #46575579545 and storage #46575579623 were IN_PROGRESS. No same-SHA XY-C1 was triggered because production source was unchanged.

## 2026-12-01 — Capture NFS post-preflight mount-guard execution trace

- The post-touch regression still failed on exact SHA `682f72d967d48461cb4726affddc18706d7ba937`: the mock touch marker and conflicting rpc_pipefs row were present in the test mount file, but startup nevertheless truncated etab and proceeded to the nfsd mock path. This proves the mutation hook itself ran; the remaining discrepancy is between the generated script's mount-table read/revalidation and the fixture's expected view. Added a generated-script assertion that the temporary `$tmp_dir/proc/mounts` path is embedded, and enabled shell xtrace for only this fixture invocation to expose the guard's actual status/order. Next step is to inspect that exact trace and fix the source or path rewrite rather than weaken the safety assertion.
- Exact 682 SHA AI handoff #46575198141, Process inventory #46575198318, 802.1x #46575198124, MiniUPnP select #46575198094, UDP #46575198227 and NFQUEUE #46575198153 PASS; USB storage #46575198103 remained IN_PROGRESS. NFS #46575198165 FAIL. No current-descendant XY-C1 was expected because this checkpoint changes only test/workflow/docs; production NFS source SHA remains `7de46354c1081bbac302b4ab4ee588c23c9bffa5`, with XY-C1 #46574625239 still IN_PROGRESS at the last read.

## 2026-12-01 — Move NFS race injection to the post-preflight state-setup boundary

- Exact NFS run #46574945909 on `9d191db115d2f35a09caf746f1109de35802485f` still failed in the new fixture after syntax passed: the expected rpcbind-hook conflict did not stop recovery-state reset, and the test reported the `/proc/123/stat` mock path missing. Rather than relying on process-launch timing, the fixture now intercepts the real startup `touch /etc/exports` operation, publishes the mount conflict immediately afterward, and confirms the mutation marker and conflict row before asserting that etab/rmtab/xtab remain intact. The next directory setup and per-file mount guard are therefore the exact path under test.
- Exact AI run #46574945774 failed because the handoff did not contain the exact phrase `Before context exhaustion`; the cross-session mandate now includes it alongside the already-added `one atomic main commit`. No checker semantics were relaxed.
- The correction requires fresh exact-SHA NFS and AI Actions. Parent #46574945814 (MiniUPnP select), #46574945928 (MiniUPnP UDP), #46574945824 (MiniUPnP NFQUEUE) and #46574945986 (802.1x) PASS. Process #46574945855 and storage #46574945821 were IN_PROGRESS. XY-C1 for the correction SHA pending.

## 2026-12-01 — Make NFS startup race injection deterministic and repair handoff contract text

- Exact NFS lifecycle run #46574625348 on `7de46354c1081bbac302b4ab4ee588c23c9bffa5` failed after shell syntax passed. Its new mount-conflict fixture injected from the mock `mkdir` shim but did not leave the intended conflict visible at the startup revalidation point; the script advanced to a later mock process path and the `etab` sentinel was truncated. Replaced that weak trigger with an explicit mount-table replacement at the end of the mock `rpcbind` command, before the next process inventory and recovery-state guard. The test now asserts the injection marker and all three sentinel contents.
- Exact AI docs run #46574625290 failed because `SESSION_HANDOFF.md` did not contain the literal contract phrase `one atomic main commit`; the handoff now states that exact invariant. Other same-SHA checks: Process #46574625242, 802.1x #46574625240, MiniUPnP UDP #46574625268, MiniUPnP select #46574625219, MiniUPnP NFQUEUE #46574625214 and USB storage #46574625400 PASS. XY-C1 #46574625239 was IN_PROGRESS at last read.
- The corrected NFS test and handoff wording require new exact-SHA Actions. No NFS physical-router L4 or current-commit XY-C1 Build/TRX/artifact PASS is claimed.

## 2026-12-01 — Revalidate NFS mount ownership before startup state resets

- `func_start()` checked reserved nfsd/rpc_pipefs mounts only at entry, then performed process checks and directory preparation before truncating `etab`, `rmtab` and `xtab`. A mount replacement during that interval made the original preflight stale while startup continued toward recovery-state writes.
- Added start-side mount-inventory revalidation before export-state setup and immediately before each recovery-file truncate. Conflicting or unreadable mount inventory aborts before the next destructive write. This narrows the race but does not make userspace checks atomic with kernel mount changes; an earlier file already reset before a later race cannot be restored by this guard.
- Added a deterministic regression that replaces rpc_pipefs during mocked directory preparation, before the first state reset; all three sentinel files must remain intact, with no module-load, mount or export operation afterward. The workflow source contract checks each revalidation gate.
- Exact-head NFS lifecycle, AI handoff, Process inventory and XY-C1 checks are pending at commit creation. Parent `7981354034a976ee8b888bbca373aee1065bbc8c`: Process #46574472150 and storage-hotplug #46574472183 were IN_PROGRESS; earlier storage run #46574305595 on `9e1a09e4992dbf8f05e2037ee496e63a78c60856` failed only because a GNU tar fixture padded with the two-byte literal `\\0`, then commit `7981354034a976ee8b888bbca373aee1065bbc8c` corrected the four NUL literals. Prior RStats SHA `d065152c0ef5b1646cacf339e874185a21247d1c` passed its RStats, Process, AI and XY-C1 workflows, including Build/TRX/artifact. No physical-router L4 claim.

## 2026-12-01 — Correct GNU tar long-hardlink fixture NUL padding

- Exact storage-hotplug run #46574305595 on `9e1a09e4992dbf8f05e2037ee496e63a78c60856` failed in the new GNU long-hardlink fixture because its padding byte was written as the two-byte literal `\\0`; Python `bytes.ljust()` requires a single-byte fill.
- Replaced the four escaped backslash-zero literals with actual NUL byte escapes. This is a test-fixture correction only; the firmware extractor source did not change. Exact-head Process #46574472150 and storage-hotplug #46574472183 on corrected SHA `7981354034a976ee8b888bbca373aee1065bbc8c` were IN_PROGRESS at this checkpoint.

## 2026-12-01 — Bound RStats speed-ring catch-up and elapsed persistence timers

- A long daemon/scheduler pause made `iterate_netdev()` and `fill_speed_gaps()` loop once per elapsed tick although only one `MAX_NSPEED` ring is retained. The old missing-interface test compared ring positions, so an exact-ring gap could wrap to the same tail and skip stale accounting; adding long ticks to `int skips` could overflow.
- Added a checked ring-window policy that caps writes/zero-fill at one ring, computes wrapped slots without overflowing `current_tail + ticks`, and tracks interfaces sampled in each complete `/proc/net/dev` snapshot. Missing interfaces expire by elapsed gap even when ticks wrap to the same index, before narrowing or adding to `skips`.
- The monthly flash-save timer now saturates at its threshold after a long pause or repeated storage failure, preserving immediate retry state.
- Added GNU89/Werror/ASan/UBSan tests for ring boundaries, `LONG_MAX`, full-ring stale expiry, invalid inputs and timer saturation. Extended the RStats source contract and push/PR filters for the new header. Exact-head RStats/AI/Process/XY-C1 validation pending; no MIPS/uClibc or hardware L4 claim.

## 2026-12-01 — Close IAPP TCP sockets when descriptor 0 is returned

- Three Ralink IAPP TCP send handlers used `if (SocketPeer > 0) close(SocketPeer)` even though their `socket()` calls correctly treat only negative results as failure. A valid fd 0 was therefore leaked on the connect/send/error cleanup path.
- The UDP-fallback send handler needs an explicit absent sentinel: changing the close check alone would close stdin on its no-TCP path. Initialize all three `SocketPeer` values to -1, remove its redundant zero reset, and use `SocketPeer >= 0` for cleanup.
- Added exact source-contract coverage for initialization, socket failure check and fd-0-inclusive close predicate in all three functions. Existing IAPP workflow runs the checker; Exact-head IAPP #46571658979, signal termination #46571658418, AI #46571658359 and Process #46571658355 PASS on `ae148514211eb53deb2d39723beeee0fde3dcdf8`; XY-C1 #46571658373 remains in Build XY-C1 (TRX/artifact pending). Parent U2EC XY-C1 #46570767823 also remains in progress. No physical Wi-Fi L4 claim. No physical Wi-Fi L4 claim.

## 2026-12-01 — Correct U2EC pthread discovery worker callback ABI

- `pthread_create()` was given `(void *)add_remote_device`, but the routine was declared `void add_remote_device()`; POSIX requires a function returning `void *` and taking a `void *` argument. The object-pointer cast does not repair the incompatible function type, and the worker's early returns had no valid thread result.
- Changed the worker to `static void *add_remote_device(void *unused)`, return `NULL` on its four early-exit paths, and pass the function pointer directly.
- Added source-contract regression assertions for callback signature, early-return values and pthread_create argument. The previous U2EC fd-0 slice on parent `54072d990269f3d8a6cb412d4ecdf8639c7f8c6e` passed U2EC #46570493566, AI #46570493593 and Process #46570493718; XY-C1 #46570493470 was still building at last poll. On exact head `3487b42116fe65e0f84940c436ca5d22c2431ea0`, U2EC #46570767915, AI #46570767837 and Process #46570767791 PASS; XY-C1 #46570767823 remains IN_PROGRESS (Build active; TRX/artifact pending). No USB hardware L4 claim.

## 2026-12-01 — Accept descriptor zero in U2EC client dispatch

- `establish_connection()` accepts fd 0, confirms it fits both `FD_SETSIZE` and `fd_in_use[]`, sends the initial response, records it and adds it to the select set. However `usb_connection()` rejected all `sockfd <= 0`, silently dropping a valid client whenever stdin was closed and the accepted TCP socket landed on descriptor 0.
- Changed only the invalid lower-bound check to `sockfd < 0`. The subsequent `u2ec_fd_is_usable()` remains responsible for the upper bounds before the tracked-array index is read.
- Extended `check_u2ec_socket_io.py` to pin this production call-site ordering and reject reintroduction of `sockfd <= 0`; the existing GNU89/ASan/UBSan policy test already asserts descriptor 0 is usable. The U2EC socket-I/O workflow and broad XY-C1 U2EC path filter cover this slice. Exact-head U2EC, AI and XY-C1 runs are pending at commit creation; no hardware L4 claim.

## 2026-12-01 — Fix p910nd source-checker whitespace expectation

- Exact-head p910nd run #46569927247 on `d50ddcd860fd4d28aa009d3a7e75c676f9d55abc` passed the new real inetd runtime integration: the planted lock symlink failed the job, `/dev/null` succeeded, and `/dev/full` failed the job.
- The run then failed only in a checker assertion: `main_compact = compact(main)` normalizes whitespace to single spaces, but the new assertion expected a fully whitespace-stripped token. Corrected the expectation to match the checker's actual normalization. Final p910nd #46570059611 and AI #46570059588 PASS on validation head `3eae6290c822413cdd42ef277e134cf160bd63b0`; exact-production-source XY-C1 #46569724153 later PASS including Build, TRX and artifact upload. Physical printer/hotplug L4 unverified.

## 2026-12-01 — Correct p910nd inetd integration lock fixture

- Exact-head p910nd run #46569724078 failed at the first new integration assertion because the fixture planted a symlink at p9100, while production LOCKFILE is formatted as /p910%cd and resolves to p9100d. The source change compiled and the pre-existing GNU89/Werror/ASan/UBSan policy binary passed before that assertion.
- Changed the test fixture to target p9100d and added a source/checker contract tying the path to the production LOCKFILE format. Exact-head p910nd and AI checks are pending after this test-only correction; XY-C1 #46569724153 on source commit a4fe63c952aeec358d1e07b706663b6a963f8af5 was still in progress at last poll.

## 2026-12-01 — Propagate p910nd inetd job failures

- one_job() returned void and main() always exited 0 in inetd mode, even when the singleton lock could not be acquired, the accepted stream failed to print, or closing the printer failed. This incorrectly advertised failed print jobs as successful to inetd/supervisors.
- Make the job return status-bearing and preserve its first errno through logging and descriptor/lock cleanup; map failure to process exit 1. Standalone listener handling is unchanged.
- Added a real TCP-inetd integration test with a temp lock directory: planted lock symlink must fail, a transfer to /dev/null succeeds, and a transfer to /dev/full fails. Exact p910nd/AI/XY-C1 checks are pending at commit creation; no hardware printer L4 claim.

## 2026-12-01 — Restore AI handoff's exact first-action heading

- After the exact governance phrase correction, AI handoff run #46568619190 on `8371d0209ae77ac8e0348e3a38718ea97338d58b` exposed a second handoff-contract mismatch: the heading used “Exact first actions” while the checker requires `## Exact first action for the next GPT`. Restored the singular required heading; no source behavior changed.
- The UDPXY select-fd regression #46568436797, UDPXY status-page send regression #46568436535 and Process inventory #46568436741 passed on source SHA `0573eefb859135f4af9c1d2af2a3566638d4a621`. That exact SHA's XY-C1 #46568436559 was still in progress at last poll; require Build/TRX/artifact before L3.

## 2026-12-01 — Restore exact AI handoff checkpoint contract wording

- Exact-head AI handoff run #46568436537 on source commit `0573eefb859135f4af9c1d2af2a3566638d4a621` failed only because the handoff said “a documentation edit is conditional”; the governance checker requires the exact phrase “a document edit is conditional”. Restored the required sentence without changing the checkpoint policy.
- On the same source SHA, UDPXY select-fd regression #46568436797, UDPXY status-page complete-send regression #46568436535 and Process inventory #46568436741 passed. XY-C1 #46568436559 remains in progress; Build/TRX/artifact must be inspected before any L3 claim. This documentation correction requires a fresh exact-head AI handoff result.

## 2026-12-01 — Treat UDPXY descriptor 0 as valid across relay and cleanup paths

- Found a real POSIX descriptor-0 handling defect in UDPXY: select validation already accepts fd 0 and the package initializes optional descriptor slots to -1, but relay, packet I/O, socket helpers and cleanup still used `fd > 0`, bare truthiness or `fd <= 0`.
- A closed standard-input stream can cause `accept()`, `socket()`, `open()` or `creat()` to return 0. Before this fix, accepted fd 0 could be rejected by assertions and skipped by response/media writes; fd-0 output files could be left unwritten and leaked; multicast fd 0 could avoid refresh/close; and source-file or stats-pipe fd 0 could trip assertions.
- Added `udpxy_fd_is_present()` with the existing `-1` ownership sentinel, then converted request/relay/status assertions and optional descriptor gates, network/file writes and cleanup, packet file/socket assertions, socket timeout/buffer checks, server-pipe reads, accepted-client cleanup and `udpxrec` refresh checks.
- Added a GNU89 test and expanded the existing select-fd workflow with Werror/ASan/UBSan execution plus source-contract checks that pin all repaired integration sites and the `-1`-only absence convention. Added every changed source/header/test to both exact workflow path filters. XY-C1 already watches `trunk/user/udpxy/**`.
- Parent main `805c5e7032eb3a4b4351b2700e08d862c62e51b8`: Process #46567477045, AI docs #46567477178, NVRAM #46567476960, MiniUPnP UDP #46567477070, NFQUEUE #46567476944, select-fd #46567477067 and 802.1x #46567476927 all PASS. Parent XY-C1 #46567476963 is still in Build XY-C1 (TRX and artifact pending); this production-source commit needs its own exact-head host and XY-C1 checks. No full local package/MIPS build or hardware L4 result is claimed.

## 2026-12-01 — Bound LAN authentication credential-read EINTR retries

- Found an unbounded EINTR loop in `lanauth_read_private_password_file()`: a persistent signal stream could keep the one-shot private password-file read spinning indefinitely instead of failing closed.
- Added a maximum of eight consecutive EINTR retries. Successful read progress resets the consecutive-interruption counter; exhausted EINTR preserves `errno=EINTR`, follows the existing same-inode consume path, and clears the password buffer.
- Added an injectable read seam and GNU89 regression cases: one transient EINTR must recover in exactly two calls; persistent EINTR must stop after exactly nine calls, return EINTR, clear the full password buffer and consume only the verified opened file. Existing symlink, mode, owner, link-count, size and inode checks remain unchanged.
- Extended the Process lifecycle workflow source contract to require the retry budget, injected read path and both regression cases. The workflow already compiles this test with GNU89, Werror, ASan and UBSan and path-filters all `trunk/user/lanauth/src/**` files.
- Parent main `1595ec5eca0e2253c52d58e6e766d146c4a865d2` has exact-head AI handoff #46566912969 PASS and Process inventory #46566913278 PASS. XY-C1 #46566913067 was still in progress at slice creation; this new source SHA needs exact-head Process/AI/XY checks. No local full firmware build or physical-router L4 result is claimed.

## 2026-12-01 — Bound shared waitfor descriptors before FD_SET

- Found a memory-safety defect in the exported waitfor() helper: an invalid or oversized descriptor reached FD_SET(fd, &rfds) unchecked. Values below zero or at/above FD_SETSIZE can index outside the fd_set storage; fd + 1 is not a valid select nfds for such values either.
- Added shutils_waitfor_fd_is_valid() and made waitfor() fail with EINVAL before any fd_set access. Valid descriptors preserve the caller's existing errno.
- Added GNU89/Werror/ASan/UBSan coverage for descriptor 0, the highest valid descriptor, -1, FD_SETSIZE and INT_MAX. Added a workflow source contract requiring the guard before FD_SET and select; the Process lifecycle path filters and XY-C1 production header filter now include the new files.
- Prior exact-head evidence: NVRAM audit #46566227029 PASS on c0fbaee6e00ae6717c7bedd5c926035feee8f21a; VSFTPD #46566453258 and AI handoff #46566453181 PASS on 1239a5cc80113980272316f3f222b296083976de. XY-C1 #46566226998 for production changes on c0fbaee6e00ae6717c7bedd5c926035feee8f21a was still in progress at last poll. This new exact-head Process/AI/XY-C1 verification is pending at commit creation; no local full firmware build or hardware L4 result is claimed.

## 2026-12-01 — Normalize pinned-open source contract whitespace

- Exact-head VSFTPD run #46566227003 for `c0fbaee6e00ae6717c7bedd5c926035feee8f21a` passed the GNU89/Werror ACL path C regression, including the new `/dev/null` special-device rejection test, then failed in the workflow's inline source contract at line 461.
- The contract expected the new `FTP_ACL_PATH_OPENAT(...)` call to be on one physical line, while the production helper intentionally wraps its arguments across lines. Normalized helper whitespace before checking the semantic call, without weakening any syscall/flag assertions.
- The NVRAM transaction boundary job on the same SHA had passed all individual compile/run regressions (including legacy migration preflight) and was still executing the broader raw-ioctl audit at last poll. Exact-head AI and XY-C1 runs were still active; inspect them on their own SHAs.

## 2026-12-01 — Pin FTP regular files before opening for data access

- Found a path-race security gap in vsftpd's ACL metadata and existing STOR openers: they checked the leaf with `fstatat()` and then opened the public pathname for read/write. A concurrent replacement between those operations could make the FTP worker open a device node before the subsequent `fstat()` rejected it. `O_NONBLOCK` avoids FIFO hangs but does not prevent character/block device open side effects.
- Added `ftp_acl_path_open_pinned_regular_file_at()`: first obtain an `O_PATH | O_NOFOLLOW` descriptor, require a single-link regular inode, then reopen that pinned inode through `/proc/self/fd/N` with the requested data-access flags and revalidate the public leaf's device/inode/link count before returning.
- Routed existing ACL file opens, bounded ACL metadata reads, and existing STOR targets through the pinned helper. New-file creation remains `O_CREAT | O_EXCL`, which cannot open a pre-existing special file.
- Added injected open-call counters and a `/dev/null` regression proving both ACL reads and existing STOR reject a device node without making a non-`O_PATH` pathname open or proc-fd data reopen. Updated the vsftpd workflow's inline source-contract checks for the pinned descriptor boundary.
- NVRAM migration-plan preflight source commit `78e2516a9e63ec173bf3a843d87fb04c9f6768ca` has exact-head workflows pending at the last poll; this FTP security slice is independent and its exact-head checks are pending at commit creation.

## 2026-12-01 — Preflight complete legacy NVRAM migration plans

- Found an input-validation ordering defect in `rc_nvram_legacy_publish_then_unset()`: it validated each replacement only as it reached that write. A plan with a valid first replacement and malformed later entry could therefore mutate NVRAM before returning `EINVAL`, even though the full plan was invalid.
- A second invalid plan could name the legacy source key as its own replacement; the helper would set that key and then immediately unset it, destroying the source value it was meant to preserve.
- Added a full preflight pass before any `ops->set()`: all replacement names/values must be valid and no target may alias the source key. Added regressions proving a malformed second entry and source-key alias both return `EINVAL` with zero set/unset calls and no changed flag.
- Added the regression to the NVRAM transaction boundary workflow under GNU89, warnings-as-errors, ASan and UBSan. This commit's exact-head NVRAM/AI/XY-C1 Actions are pending at commit creation; no local full firmware build is claimed.
- QMI credential work is now green at host level: USB modem workflow #46565042381 and AI handoff workflow #46565042397 both passed on `1081a2a6e7149a32d348844b72842f43d93fa42d`. QMI firmware production validation passed on exact source SHA `d3fe7ab511acbb804008e22d7a40f1d52d773211`: XY-C1 Build, TRX verification and artifact upload all succeeded; artifact ID `15447673291` (12,880,094 bytes). Later dbf1/1081 commits changed only host-test invocation/checker/docs, not firmware production inputs.

## 2026-12-01 — Align QMI credential source contract with bounded unlink helper

- Exact-head USB run #46564814089 on `dbf1ead5a4a09958c32fee05788833a5dbf02414` compiled and passed the QMI credential staging regression (including both new cleanup EINTR tests), then failed in `scripts/check_uqmi_private_credentials.py`: the source-contract still required a literal `unlinkat(` call inside the credential header.
- The header now intentionally delegates unlink to the existing bounded `config_file_unlink_staged_at()` helper. Updated the checker to require that exact delegation, inspect the generic helper's injected `unlinkat` call and bounded EINTR limit, and require both transient/persistent cleanup regression cases. This strengthens rather than removes the security contract.
- The malformed test-call issue from #46564623135 is resolved: the QMI staging C regression passed on #46564814089. Overall USB workflow remains FAIL until this source-contract correction passes on a fresh exact SHA.

## 2026-12-01 — Fix QMI cleanup regression invocation syntax

- Exact-head USB modem identity run #46564623135 for `7aaeed3678b8f54bb837b872979c7e6bb1d5d180` failed while compiling `modem_qmi_credentials_file.c`: the two newly-added cleanup test calls in `main()` contained literal backslash-`t` characters instead of leading tab indentation. The production helper compiled; the malformed test calls caused stray-backslash/implicit-declaration errors and left the new functions unused.
- Corrected only the two invocation lines. The next exact-head USB run must compile and execute both transient and persistent unlink EINTR tests; no PASS is claimed for the failed SHA.
- XY-C1 run #46564623083 and its successor must be checked on their exact source SHAs; run #46564623083 was still in progress at the last observation.

## 2026-12-01 — Retry interrupted QMI credential cleanup safely

- Review of the private QMI credential teardown found its inode-checked unlink path called `unlinkat()` once per cleanup attempt. The caller only performs two total cleanup attempts, so a short burst of repeated `EINTR` could leave a credential file in its private `/tmp` directory despite teardown being otherwise retryable.
- Reused the existing bounded `config_file_unlink_staged_at()` helper (eight EINTR retries) for both the validated cleanup path and the pre-identity failure path; no new unbounded loop or deletion authority was introduced.
- Added injected transient and persistent unlink interruption cases. The transient case must succeed after four calls; persistent EINTR must stop at nine calls, preserve the file/directory for explicit retry, then clean both after the injected fault is cleared.
- The previous write-EINTR fix passed the full USB modem identity workflow #46564150365 on exact source SHA `d3fe7ab511acbb804008e22d7a40f1d52d773211`; AI handoff docs #46564265743 passed on `43ce76b5f6d1b2b91402bbfce8af8a57a1611b0d`. XY-C1 run #46564150385 remained in progress on the former SHA. New exact-head USB/AI/XY-C1 checks are required for this cleanup slice.

## 2026-12-01 — Complete exact wording of the handoff execution rule

- Exact-head AI handoff validator #46564150345 for `d3fe7ab511acbb804008e22d7a40f1d52d773211` failed on one remaining contract literal: the handoff said “one commit” but did not include the required phrase “one atomic main commit”.
- Added the exact continuous-execution wording to the existing cross-session mandate. This is a second consolidated documentation-contract repair because the required validator remained red; no product source changed in this documentation-only commit.
- The same source SHA's USB modem and XY-C1 workflows were still running at the last observation; their exact-head outcomes remain to be checked.

## 2026-12-01 — Bound QMI credential write EINTR retries

- Found an unbounded retry loop in `modem_qmi_credentials_write_all()`: persistent signal interruption could keep the QMI credentials staging path spinning indefinitely before a session could start or fail cleanly.
- Added an 8-retry consecutive EINTR bound. A successful partial write resets the consecutive-interruption count; non-EINTR errors, zero-byte writes and exhausted EINTR retries still fail with their original error.
- Added a test-only write seam and regressions for one transient EINTR followed by success and persistent EINTR exhaustion. The exhaustion case asserts the exact maximum call count, preserved `EINTR`, and cleanup of the staged secret file/private directory.
- USB modem identity workflow already compiles this test with `-std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined`; XY-C1 path filters include the helper and regression. Exact-SHA USB/AI/XY-C1 Actions are pending at commit creation; no local full-repository build is claimed.

## 2026-12-01 — Repair handoff contract after exact-head validator failure

- Exact-head FRP workflow #46563667442 for `c9dc7b9e2082595bdd7896c15bca501218b36d31` passed. AI handoff docs #46563667644 failed because the rewritten current handoff omitted the required `Mandatory handoff checkpoint` rule and the canonical section headings; this is a blocking validator failure, not a cosmetic refresh.
- Restored the checkpoint rule and required handoff headings, recorded the changed exact-head CI facts, and left XY-C1 run #46563667996 explicitly pending/in progress at the last check.
- This is one consolidated documentation-contract repair because the prior handoff content prevented required CI validation; no product source changed in this documentation-only commit. The next exact-head AI handoff run must pass.

## 2026-12-01 — Keep FRP last-good configs on failed pair preflight

- Found a destructive preflight/rollback ordering defect in `frp_publish_enabled_configs()`: it marked the pair transaction active before validating both staged files and targets or allocating the private backup directory. If a stage disappeared, validation returned before any backup or publication, but the EXIT cleanup still ran rollback; `frp_rollback_config_pair()` interpreted the missing stage as a consumed publication and removed the existing last-good target.
- Reproduction confirmed the old ordering deleted the last-good client config; moving transaction activation until after both stage/target checks, private backup-directory creation/mode verification and backup-path initialization preserves it.
- Added deterministic missing-client-stage and missing-server-stage regressions with both prior live configs present, plus a source-contract assertion that rollback cannot activate before preflight/backup setup. FRP workflow already path-filters the changed source, test and checker.
- The full FRP host workflow, exact-SHA Actions and XY-C1 Build/TRX/artifact validation are pending at commit creation. No physical-router L4 result is claimed.

## 2026-11-30 — Confirm NFS stop-race slice verification

- Exact-head NFS lifecycle: #46561512284 success for `bf16aced7e16a77c4d0e74a5d4a31cad9e467333`; AI handoff documentation: #46561512349 success. Both categories report PASS.
- XY-C1 production SHA `c59d57b9b6371cc0ee872fde58cf8ae766a8ae92` remains validated by #46559599628: Build XY-C1, TRX verification and artifact upload PASS. L4 router validation is not claimed.
- Next independent focus: validate FRP paired-config rollback failure coverage; implement only after identifying a reproducible gap.

## 2026-11-30 — Fix NFS race fixture newline escaping

- Exact NFS run #46561274610 for `21695d56127e9076d8abba8b126032a3d7c6eb0a` passed both shell syntax checks and failed during the rpc_pipefs race scenario: its rmtab expectation contained literal backslash-n because five printf format strings in the reconstructed test had two backslashes.
- Corrected the five over-escaped literals in the mount mock and both rmtab/xtab fixtures. No production source changed in this test-only repair; exact-head NFS and AI checks are required.

## 2026-11-30 — Rebuild NFS stop-race regression from clean baseline

- Reconstructed `nfsd_start_lifecycle.sh` from clean baseline blob `643f40fb924308d70bebe6e43d5e19d475175cba` after repeated test-only patches produced duplicated/truncated shell blocks.
- Updated the existing rpc_pipefs mutation case to assert fail-closed behavior after the first TERM (unsignalled nfsd remains; no later signal/exportfs/unmount; export/client state is retained). Added exactly one parallel nfsd-mount replacement at the first TERM, with the same no-follow-up-signal and state-retention assertions; the NFS workflow contract already pins both tests.
- XY-C1 exact production-source run #46559599628 on `c59d57b9b6371cc0ee872fde58cf8ae766a8ae92` passed Build XY-C1, TRX verification and artifact upload. Exact-head NFS and AI handoff checks remain pending for this test reconstruction. No local shell run or L4 router test is claimed.

## 2026-12-01 — Align rpc_pipefs stop-race test with fail-closed signal policy

- After the NFS shell syntax check passed on `a85468d1c47c2ef67a3223f593b307284ee213d3`, lifecycle run #46560289613 reached the existing `MUTATE_MOUNT_ON_KILL=rpc_pipefs` scenario. That test still expected both daemon processes to disappear, but the new between-signal mount guard correctly refuses to signal nfsd after rpc.mountd's TERM reveals a conflicting rpc_pipefs tuple.
- Updated the test to require rpc.mountd to be gone, nfsd to remain unsignalled, exactly one TERM, no SIGINT/SIGKILL, no exportfs/unmount and preservation of etab/rmtab/xtab. Extended the workflow source/test contract to keep this scenario covered. New exact-head run required; no local test or target build claimed.

## 2026-12-01 — Complete NFS stop race regression and restore prior test setup

- The first syntax follow-up was incomplete and left the injected TERM-log grep truncated immediately before the existing surviving-daemon assertions.
- This commit completes the race checks (only the first TERM is allowed; no exportfs/umount; export/client state retained) and restores the prior `reset_fixture` / `run_command kill` setup before the existing fail-signal assertions. Exact-head NFS Actions must verify syntax and execution; no local test or firmware result is claimed.

## 2026-12-01 — Repair NFS lifecycle test syntax after stop-signal race coverage

- Exact NFS run #46559599684 on `c59d57b9b6371cc0ee872fde58cf8ae766a8ae92` failed at `sh -n`: an inserted race regression truncated the existing `grep -q '^kill -TERM 124$' "$COMMAND_LOG"` assertion, leaving its single quote open until a later regex. Restored the full assertion and kept the surrounding existing stop postcondition test intact.
- Exact AI handoff #46559600121 passed on the failing parent; parent XY-C1 #46559599628 was still IN_PROGRESS at last poll. This syntax-repair commit requires fresh exact-head NFS and AI checks; no local shell test, target build or TRX result is claimed.

## 2026-12-01 — Revalidate NFS mount ownership between stop signals

- NFS stop checked reserved nfsd/rpc_pipefs mountpoints at entry and before export withdrawal, but not between TERM/SIGINT or TERM/KILL. A mount replacement during graceful shutdown could therefore be followed by another daemon signal. A shared tri-state guard now revalidates after PID snapshots, between daemon signals, before forced termination, before each PID-bound signal, and before export withdrawal.
- Added a deterministic regression replacing the nfsd mount at the first TERM boundary while keeping both daemon identities live; stop must retain export/client state and issue no later signal, exportfs or unmount.
- XY-C1's explicit push path filter omitted production runtime script `trunk/user/nfs-utils/nfsd.sh`; added the path and a detector regression. Exact-head NFS, AI handoff and XY-C1 results are pending for THIS COMMIT; no local test, target build or hardware validation is claimed.

## 2026-12-01 — Propagate cascaded MT7620 switch command failures

- `esw_vlan_apply_rules()` ignored every status-returning MT7620 VLAN clear/set operation (base VID and tagged IPTV/INET entries), then continued configuring the MT7530 table. A failed secondary-switch transaction could therefore produce a split-brain VLAN topology while bridge setup reported success. Each clear/set result now stops the operation immediately on failure; the existing bridge rollback path receives the error.
- `esw_mac_table_clear()` also discarded the secondary MT7620 MAC-table clear result. It now combines MT7530 and MT7620 outcomes with `mtk_esw_first_error()`, retaining the first failure while still attempting both switch cleanups. The existing unit test covers first-error preservation; the Switch CLI source contract now pins every cascaded VLAN status check and MAC status accumulation. The legacy `mt7620_esw_pvid_set()` API is void, so this change does not claim to detect errors that API cannot report.
- Exact-head switch CLI Actions pending. No local toolchain build was available in this session; firmware CI remains the build authority.

## 2026-12-01 — Exercise NFS stop mount-ownership recheck race

- Added a deterministic lifecycle fixture that changes rpc_pipefs ownership on the first PID-bound stop signal, after both initial mount preflight checks have passed. The test verifies both daemons can terminate but the second mount-inventory check refuses export withdrawal/unmount, retaining etab/rmtab/xtab and the unrelated mount. This exercises the race-specific guard immediately before `exportfs -ua`, not only the initial preflight.
- Exact NFS run #46558343105 for parent `99fb9644d149085a50b2bd8cc354bf971b6896de` was queued at the last poll; this combined coverage requires its own exact-head Actions.

## 2026-12-01 — Extend NFS stop mount-ownership regressions

- Expanded the stop-path regression matrix to cover a conflicting rpc_pipefs mount (in addition to nfsd) and a malformed/incomplete `/proc/mounts` inventory. Each case preserves etab/rmtab/xtab, daemon identities and mount inventory, and asserts that no kill, exportfs or umount command runs. These tests specifically exercise the two independent preflight gates and the UNKNOWN branch before destructive stop operations.
- The preceding NFS stop preflight exact-head Action #46557585380 passed on `fdb78091ddd5dbdc6fb1a15a77ecaac2b5e8074f`; this test-only coverage extension requires a fresh exact-SHA rerun.

## 2026-12-01 — Fail closed on NFS stop mount conflicts

- The stop path previously signalled nfsd/rpc.mountd and invoked `exportfs -ua` before checking whether the reserved nfsd/rpc_pipefs mountpoints were still the expected filesystems. An explicit stop against a conflicting mount could therefore stop the server and clear `etab` before `func_unmount_if_mounted()` finally refused to detach the unrelated mount. Stop now preflights both mount tuples before any signal, and rechecks immediately before export withdrawal.
- Added a live-daemon regression with an unrelated filesystem at the nfsd mountpoint; it verifies all export/client state files and the mount inventory remain unchanged and no signal/exportfs/umount command runs. Exact-head NFS Actions pending.

## 2026-12-01 — Preflight NFS pseudo-filesystems before resetting export state

- `func_start()` previously truncated `/var/lib/nfs/etab`, `rmtab` and `xtab` before checking whether the reserved nfsd and rpc_pipefs mountpoints were occupied by conflicting/stacked filesystems or whether `/proc/mounts` was readable. A startup rejected for a mount conflict therefore destroyed prior NFS export/client recovery state. It now validates both mount tuples before starting rpcbind or touching those files; UNKNOWN/conflict fails closed.
- Extended both conflicting-mount regressions to seed all three recovery tables and assert byte-for-byte contents remain, with no rpcbind/exportfs/mount/umount command attempted. The workflow source contract pins the mount inventory checks ahead of all startup side effects. Exact-head NFS Actions pending.

## 2026-12-01 — Refresh active handoff after MTK bridge failure-containment work

- Active main checkpoint parent: `cc46aa7288888c61cff52f995c663f1fe07b491b` (`test(adbyby): repair static-rule preflight harness`); frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- MTK bridge isolation failure containment is present on the current source path: WAN PHY power-down guard covers bridge-mode, bridge-isolation and VLAN-rule changes.
- The current source also contains previous-policy replay and pending-rule preservation. This remains best-effort software re-application, not register-level hardware snapshot rollback.
- Switch CLI #46555482316 PASS on source SHA `ba6b35e7a19c83403fcc1b433f7d39cf13aca6df`; XY-C1 #46555482462 was PENDING at the latest confirmed poll. Earlier XY-C1 SHA `c99668e` has Build/TRX/artifact PASS, but that does not validate newer MTK changes.
- No local kernel test/build or physical-router validation is claimed.

## 2026-12-01 — Repair Adbyby per-client preflight test harness

- Exact-head Adbyby run #46556593966 on `57d484906c5f6ee15d2bcc41f5f1e78cfa498b85` passed shell syntax and all existing regressions, then failed because the extracted helper lacked its required `ADBYBY_MAX_STATIC_IP_RULES` constant. After moving the preflight to `add_rule()`, run #46556798913 on `aa6d047d8fddd717d4f76734f519d0ca5700bc5c` passed the existing suites but failed the new test because several negative cases still called the renamed `expect_ip_rule_failure` helper.
- The harness now provides the 64-entry cap (also pinned to 64 in the production source checker) and consistently invokes `expect_add_rule_failure`. The regression continues to drive `add_rule()` and asserts that rejected/missing NVRAM snapshots produce no iptables/ipset mutations. Exact-head rerun pending.

## 2026-12-01 — Replay the last committed MTK bridge/VLAN policy after failed transitions

- A partial bridge transition previously left mixed switch state and only kept WAN PHYs down. Added a best-effort rollback executor: temporarily replace requested VLAN rules with last committed `g_vlan_rule[]`, restore prior bridge-mode/B-WAN state, reapply prior port masks, force previous VLAN/IGMP/MLD mode, then reinstate requested rules so the failed change remains retryable.
- WAN PHY restoration now depends on rollback status: successful replay permits link restoration; failed replay keeps WAN PHYs quiesced. The original transition error remains the return value; rollback errors are logged separately.
- Added policy tests for snapshot/restore of requested versus applied VLAN rules, invalid buffers, and WAN power-restore decisions for pre-write failure, successful apply, successful rollback and failed rollback. Updated Switch CLI source-order assertions.
- This is policy replay, not a raw hardware snapshot. It does not restore learned MAC entries and rollback commands can fail. No local kernel compile, regression run or physical-router validation is claimed; exact-SHA Actions required.
- Previous XY-C1 source SHA `c99668eb1b8de3482604501dbf1efdce35d01fd2` has Build/TRX/artifact PASS (#46552794858); do not attribute that result to new MTK source.

## 2026-12-01 — Move Adbyby per-client preflight ahead of chain creation

- A post-commit review caught that the first guard was at the start of `ip_rule()`, after `add_rule()` had already created the ADBYBY chain and inserted base return rules. The error path would roll those changes back, but it did not satisfy the stronger invariant of no firewall mutation before the NVRAM table is known-good. Moved the count/selector preflight to the very first statement in `add_rule()` and changed the regression to exercise that outer entry point, asserting an empty iptables/ipset command log on all invalid/read-failure cases.
- The static source contract now pins preflight before `-N ADBYBY`; `ip_rule()` consumes the captured count and checks each indexed value/status.

## 2026-12-01 — Repair Adbyby per-client workflow path filter

- The first exact-head workflow #46556477347 on `362f194641d46617a3be68d3490e7236aef48111` failed before creating a job because the new test path was inserted into the YAML block list with a comma/without a dash; it also had not been added to the `pull_request` filter. Corrected both path lists, made the shell bound use `ADBYBY_MAX_STATIC_IP_RULES` rather than a duplicate literal, and removed a duplicate checker path entry. No production policy semantics changed in this follow-up.

## 2026-12-01 — Bound Adbyby per-client firewall rule snapshots

- `ip_rule()` read `adbybyip_staticnum_x` without checking the NVRAM command status or validating the value. A backend error, malformed/negative count or count above the UI's 64-entry limit could be interpreted as no configured per-client policies; the function then proceeded to install the global redirect policy. The count is now checked and normalized in `add_rule()` before it creates the ADBYBY chain or makes any firewall mutation; invalid selectors/counts fail closed and backend errors are preserved. Each indexed IP/mode read is also checked, the loop is bounded and no longer invokes external `seq`/`expr`.
- Added a shell regression that injects NVRAM read failures, malformed/negative/overflowing/excessive counts, verifies no firewall mutation occurs on preflight errors, and covers the 64-entry and empty legacy defaults. The Adbyby workflow and source-contract checker run the new test.
- Exact-head Adbyby firewall snapshot/source-contract fix at `17d9c026644720bc57d26974b61bc0cf87921250` passed workflow #46555994887; the per-client preflight slice now requires its own exact-SHA Adbyby and XY-C1 verification.

## 2026-12-01 — Fail closed when Adbyby firewall state cannot be read

- `adbyby_publish_started_service()` previously used `if ! iptables-save | grep ADBYBY`; POSIX pipeline status reflected only `grep`, so an `iptables-save` error with empty output was misclassified as “chain absent” and triggered firewall mutation. `reload_rule()` used the same unsafe test and also ignored `del_rule` failure.
- Added a shared status-bearing snapshot helper: 0 = matching Adbyby rule exists, 1 = a successful snapshot proves it absent, 2 = the snapshot/search is unknown. Startup only calls `add_rule` for status 1; reload stops on cleanup or snapshot errors. Regression injects an `iptables-save` failure and verifies no firewall add, hosts update or dnsmasq restart follows; source checker covers both callers.
- P910ND exact-SHA Action #46554776537 on `df93ce9022863d87b8566ef55d8e7c3a114033cd` PASS. Redsocks HTTPS checker exact-SHA Action #46555573508 on `6412c6cd7dbb30cd8aee33cc6a951a2ae513e8d0` PASS. XY-C1 firmware run #46555375100 on production Redsocks SHA `8fcdcad9e41d8680b73601af473585c966818b01` was still building at last poll; do not claim Build/TRX/artifact PASS until confirmed.

## 2026-12-01 — Repair Redsocks HTTPS source-checker regression

- Exact-head Redsocks run #46555375502 passed shell syntax and all bounded lifecycle tests, then failed the new source contract because it searched for strings in the SOURCE Path object instead of the already-loaded lowercase source text. Corrected the checker to use the existing text variable. Rerun required; production HTTPS change remains committed separately.

## 2026-12-01 — Quiesce WAN PHYs for isolation-only mode changes

- Review of the first bridge power-safety patch found that `change_bridge_mode()` only powered WAN PHYs down for `bridge_changed || vlan_rule_changed`; a `br_iso_changed`-only transition changed port masks without entering the quiesced window. That would have bypassed the new partial-failure safety gate.
- Expanded the power-down precondition to include `br_iso_changed` and tightened the Switch CLI source contract to enforce power-down before any isolation attempt for all three topology-change classes. Thus a failed mask update in an isolation-only request also leaves WAN PHYs off.
- This follow-up closes an uncovered branch in the preceding MTK bridge fail-closed slice. Exact-SHA Switch CLI and XY-C1 checks remain the verification boundary.

## 2026-12-01 — Protect Redsocks country-zone downloads with verified HTTPS

- The firewall bypass set was fetched over plaintext HTTP, allowing an on-path attacker to replace the country CIDR list before it was imported into ipset. The fixed IPdeny endpoint now uses HTTPS. XY-C1 enables OpenSSL-backed BusyBox wget with certificate verification and includes the OpenSSL executable; regressions pin the HTTPS URL and reject plaintext or certificate-verification bypass. Exact-head Redsocks Actions pending.

## 2026-12-01 — Keep WAN PHYs quiesced after incomplete MTK bridge isolation

- `change_bridge_mode()` previously powered WAN PHYs back up after topology programming failed, including after `esw_mask_bridge_isolate()` or `esw_vlan_bridge_isolate()` had already changed part of the switch forwarding state. This could re-expose the external WAN link while VLAN/matrix/IGMP/MAC-table programming was incomplete.
- The transition now distinguishes a PHY power-down failure (topology writes have not started, so best-effort power restoration is safe) from a failed isolation attempt (keep WAN PHYs down). Successful isolation still restores WAN service; bridge caches remain retryable after an error.
- Added GNU89 policy regression coverage for pre-transition failure, successful transition, and negative/positive topology failures; updated the Switch CLI workflow source-order contract. This does not roll back already-applied VLAN/mask writes and does not claim LAN-side topology is fully transactional.
- Previous exact-source XY-C1 #46552794858 on `c99668eb1b8de3482604501dbf1efdce35d01fd2` completed PASS: Build XY-C1, TRX verification and artifact upload succeeded; artifact `XY-C1-firmware-c99668eb1b8de3482604501dbf1efdce35d01fd2` (12,880,440 bytes; artifact id 15442476556). New bridge-source SHA requires new Switch CLI and XY-C1 Actions.
- No local kernel compile, local regression run or physical-router L4 validation is claimed.

## 2026-11-30 — Prevent p910nd PID-file startup hangs on FIFOs

- PID-file validation checked inode type only after opening; an unexpected FIFO at the PID path could block the daemon before the regular-file check. `O_NONBLOCK` is now set before `fstat`, with a bounded child-process regression and exact source contract. P910ND run #46554776537 on source SHA `df93ce9022863d87b8566ef55d8e7c3a114033cd` passed its GNU89 ASan/UBSan socket regression and source-contract job.

## 2026-11-30 — Confirm AI handoff and same-SHA DDNSTO retry; refresh build checkpoint

- AI handoff #46552957489 on `14d7442a0d3a42bf381fd97d8e94827c91485bab` PASS; exact cross-session wording is satisfied. MiniUPnP UDP #46552957548, NFQUEUE/SSDP #46552957559, select #46552957483 and 802.1x #46552957544 also PASS on this docs-only SHA.
- Product/checker SHA `c99668eb1b8de3482604501dbf1efdce35d01fd2`: Firewall Startup #46552794746, USB modem #46552794824, Process inventory #46552794691 and WAN route #46552794984 PASS. XY-C1 #46552794858 remains IN_PROGRESS; no Build/TRX/artifact result claimed.
- DDNSTO #46552026058 attempt 1 failed initial start; the failed job rerun at attempt 2 passed on identical source SHA `e1d82bf5ad4bd1a3251473fd02148fd79ddf3a48`. No source/test patch was made; treat first attempt as transient unless reproduced.

## 2026-11-30 — Restore the literal cross-session commit rule in the active handoff

- AI handoff documentation run #46552794991 on `c99668eb1b8de3482604501dbf1efdce35d01fd2` passed checkout/setup, then failed its first validation step because the active handoff described complete-tree publication without the exact required phrase `one atomic main commit`.
- Added the precise phrase to the active `# Cross-session execution mandate` without weakening the checker. Updated the active verification boundary to record the NAT-helper checker correction, exact current-head results and current pending jobs.
- Documentation-only follow-up. The exact-SHA AI handoff rerun and other current-head Actions remain to be checked; no local test/build or router L4 claim is made.

---

## 2026-11-30 — Match NAT-helper source contract to captured status flow

- Exact-head main `6f053e714e7c6e62b23c2854afeb4ad0af920200`: PID 1 notification #46552362699, AI handoff #46552362378 and router-mode update #46552362479 PASS. The conntrack policy compile/regression passed under GNU89, ASan and UBSan.
- Firewall Startup #46552362475 and USB modem identity #46552362481 both reached the final shared `check_modem_wan_start_status.py` source contract, then failed at its assertion that `RC_SOURCE` contain exactly two direct `rc_notify_merge_action_result(action_result, reload_nat_modules())` calls and no assignment-form call. The implementation deliberately captures one result in `nat_module_status` for the conntrack gate; the standalone `RCN_RESTART_FIREWALL` branch retains the other direct merge. Earlier C/runtime and other source-contract steps passed.
- Updated the checker to require one direct merge and one captured status that is merged, while preserving a strict count of the two call sites. No production code changed. Exact-SHA Firewall, USB modem and XY-C1 runs after this correction must be checked before claiming PASS. No local compiler or router L4 result is claimed.

---

## 2026-11-30 — Align follow-up contracts for conntrack flush gating

- Exact-SHA implementation commit `e1d82bf5ad4bd1a3251473fd02148fd79ddf3a48` added the conntrack gate. Its notification GNU89/ASan/UBSan C tests all passed, but the final source/path contract failed because the new policy and test paths were missing from the workflow's pull_request filter.
- The same SHA exposed two stale source contracts: Firewall Startup's modem/WAN checker required a direct `restart_firewall()` call rather than accepting captured `firewall_status`; the router-mode checker required generic `-1` rather than the concrete `router_mode_status`. Updated each assertion to match the preserved production status semantics.
- AI handoff #46552026607 also failed because the active handoff lacked canonical section headings and `# Cross-session execution mandate`. Rebuilt the active checkpoint with the required headings, rule text, current implementation and exact failure/pending state.
- Exact-SHA reruns for the checker/path and active-handoff corrections are pending. No local compilation was run.

## 2026-12-01 — Preserve conntrack sessions when netfilter refresh fails

- `RCN_RESTART_NETFILTER` previously called `flush_conntrack_table(NULL)` unconditionally, including when `update_router_mode()` failed and the NAT/firewall rebuild was skipped. It also flushed after failed NAT-helper reconciliation or failed `restart_firewall()`.
- `restart_firewall()` returns nonzero when the core rebuild or independent UPnP refresh fails. The core restore transaction aborts through `firewall_restore_transaction_abort()` on a failed table apply, restoring changed tables in reverse order when rollback operations succeed. Flushing conntrack in that state destroys connections that still belong to the restored ruleset.
- Added `rc_conntrack_flush_should_run()`; the PID 1 notification handler now flushes only when router-mode refresh, NAT-helper reload and firewall restart all return success. Failure paths preserve the first error and log that the destructive flush was skipped. The existing conntrack GNU89 test now covers success and each positive/negative failure status; the notification workflow runs it under ASan/UBSan and asserts production call ordering.
- Source parent: `94066a30ad349dc1d3fdda2dc4040cd979362ef1`. Exact-SHA notification regression and XY-C1 firmware validation are pending at commit creation. No local compiler/test or physical-router L4 result is claimed.

---

## 2026-11-30 — Restore the mandatory active handoff checkpoint contract

- Exact AI handoff documentation run #46551587392 on `d9f6feacd4b562442a10761573e376da68b3da30` failed because the newly promoted active handoff omitted the required end-of-session accuracy-checkpoint rule. The historical record still had the rule, but the validator requires it in the current active checkpoint.
- Added the mandatory checkpoint paragraph to the active section. This is a documentation-contract correction only; the Firewall VTS source/test change and its exact PASS remain unchanged. Exact AI handoff rerun pending.

## 2026-11-30 — Fail closed on incomplete virtual-server firewall rule reads

- Commit `24e111fc18cb24d5989602721846407bb47c36ae` updates both IPv4 VTS filter/NAT emitters: checked read failures for source range, protocol, external port and numeric IP protocol now abort staging, while a malformed optional source range with no read error retains the old skip behavior. Added GNU89 policy regression and source contracts.
- Exact Firewall run #46550682451 reached and passed the new checked-read and VTS compile/run steps, then failed because a later inline workflow assertion still required the old protocol-skip branch. This was a stale test contract, not a production regression.
- Commit `4e5bada5e7e0b6bb392ae05dccbc098eaad73bb9` updated that inline contract. Exact Firewall rerun #46550876213 PASS; its AI handoff, MiniUPnP UDP/SSDP/select and 802.1x companion checks also PASS. No local compilation was run.
- XY-C1 run #46550682044 for the production source SHA `24e111...` was still IN_PROGRESS at the checkpoint; no firmware Build/TRX/artifact result is claimed.

## 2026-12-01 — Tighten RFC 3021 scan state typing and completion diagnostics

- The /31 peer output now uses the exact `uint32_t` type consumed by the policy helper. Corrected the new one-time scan-completion debug string to retain the normal newline escape rather than printing a literal backslash-n.
- This is a narrow follow-up to `eb272a7abb23e2cf3407f3bef2e58832207c2b70`; scan selection and state transitions are unchanged. Exact-SHA Actions for the follow-up are pending.

---

## 2026-12-01 — Restore networkmap peer discovery on RFC 3021 /31 links

- The existing ARP receive policy and unit tests accepted both /31 endpoints, but `nmap_iterate()` scanned host indices with `1 <= index < host_mask`. With `host_mask == 1`, the scan ended before sending any request, so a /31 LAN never discovered its only peer. A /32 correctly has no second endpoint.
- Added an explicit /31 peer selector, a one-probe scan followed by the existing two-second receive window, and regression tests for both endpoint orientations, non-/31 no-op behavior and malformed arguments. The networkmap source checker now verifies the production call path. Generic subnet scan behavior is unchanged.
- The firewall source/test review continued on main through the VTS read hardening; its exact-SHA follow-up workflow correction is being verified independently. This networkmap slice is independent of those Actions.
- Primary implementation commit: `eb272a7abb23e2cf3407f3bef2e58832207c2b70`; a type/diagnostic-only follow-up is recorded immediately below. Exact-SHA CI is pending. No physical-router/L4 claim is made.

---

## 2026-11-30 — Align Firewall Startup workflow contract with VTS fail-closed behavior

- Exact-SHA Firewall Startup workflow #46550682451 on `24e111fc18cb24d5989602721846407bb47c36ae` passed all compile/runtime regressions and the standalone firewall IP NVRAM checker, including the new VTS policy test. Its later inline contract failed because it still required the old behavior (`if (!proto)` skip and the obsolete log text), which the new safety fix intentionally removed.
- Updated the workflow's inline source contract to require the required-field fail-closed helpers, preserved optional-source parser semantics and both regression cases. No production source change in this follow-up. New exact-SHA CI is pending.

## 2026-11-30 — Fail closed on incomplete virtual-server firewall reads

- The IPv4 virtual-server filter/NAT emitters previously skipped entries when checked reads for the source range, protocol, external port or numeric IP protocol failed. The NAT chain has a later DMZ catch-all, so silently omitted entries could fall through to a different destination instead of aborting the incomplete ruleset.
- Both emitters now preserve the legacy skip for malformed optional source-range syntax, but distinguish that case from checked NVRAM/backend errors. Failed required conversions propagate an error to the enclosing core firewall transaction, which rolls back already-restored tables.
- Added GNU89 regression coverage for required-read failures, no-errno invalid optional source-range compatibility and source contracts for both emitters. Exact-SHA Firewall Startup Actions pending; no local checkout/compiler execution was available in this connector-only session.

## 2026-12-01 — Align storage safe-remove checker with durable timestamp publication

- Base main SHA: `50b485ff541ce3ba773b771d6f2bebbdcff8ad57`; checker-only follow-up commit: `b1249424c01db2f692530165b8c7b2c7d926c5a9`.
- Exact-main Storage hotplug run #46547825123 failed only in the final source checker: all earlier host/ash regressions passed, but `check_storage_safe_remove.py` still required raw `fsync(fileno(fp))`. The production writer now uses bounded `config_file_sync_fd(fileno(fp))` and syncs the parent directory after rename. Updated the checker to require both helpers and the complete file-sync → close → rename → parent-sync order.
- The correction's exact-SHA USB Storage hotplug run #46549844887 and XY-C1 firmware validation run #46549844809 both completed SUCCESS on `b1249424c01db2f692530165b8c7b2c7d926c5a9`. No production behavior changed; no local checkout test was run in that connector-only slice.

---

## 2026-11-30 — Retry interrupted system-time file fsync before publishing

- Follow-up to the directory durability fix: `storage_save_time()` used the newly available `config_file_sync_fd()` for the containing-directory sync, but still called raw `fsync(fileno(fp))` for the staged file. A signal interrupt could therefore abort a valid save instead of using the helper's bounded EINTR retries.
- Switch staged-file durability to the same bounded helper. Extend the GNU89 test's fsync injector to distinguish regular files from directories and cover two transient EINTRs followed by success, exhaustion of the retry budget (initial call + eight retries), and immediate propagation of a non-EINTR EIO. The source checker now enforces the file-fsync → rename → parent-fsync sequence through the shared helper.

---

## 2026-11-30 — Reject malformed RStats flash-storage selectors

- `rstats_nvram_storage_mode()` used `atoi()`, so corrupt NVRAM such as `2junk` was accepted as mode 2, nonnumeric text silently disabled persistence, and out-of-range integers were accepted even though the supported selector modes are 0–7. Large decimal strings also risked undefined overflow behavior.
- The parser now accepts only decimal digits representing a mode from 0 through 7, preserves the absent-key default, and returns an error without changing the caller's output on malformed/unsupported values. The RStats regression covers valid endpoints, leading zeros, signs, whitespace, suffixes, values above 7 and very long numbers; the existing RStats workflow asserts the strict parser contract.
- Exact-SHA Actions verification is pending.

---

## 2026-11-30 — Fsync the system-time directory after atomic publication

- `storage_save_time()` already flushed and fsynced the staged file before rename, but returned success without syncing `/etc/storage`. A crash after rename could therefore lose the directory entry even though the file contents had been synced.
- The writer now calls `config_file_sync_parent("/etc/storage/system_time")` after rename and routes a directory-sync/close failure through the existing errno-preserving failure path. The PID 1 source contract checks file-fsync → rename → parent-fsync ordering.
- Added a GNU89 host regression that injects a directory-fsync failure, verifies the error is preserved, then verifies a later retry succeeds. Exact-SHA Actions verification is pending.

---

## 2026-11-30 — Retry WAN PPP credential-file cleanup on both generation failures

- Follow-up inspection found `launch_wan_pppd_locked()` still had two weaker exits than the VPN/USB PPP callers: a failed `ppp_options_file_finish()` returned without the caller-level retry or a "cleanup pending" diagnostic, while the `invalid_options` label bypassed the bounded unlink helper with one ignored raw `unlink()`. A transient unlink interruption could leave the private (0600, under /tmp/ppp) credential-bearing options file behind without reporting it.
- Both exits now make the additional bounded `ppp_options_file_remove(options)` attempt and log the exact retained path if cleanup still cannot complete; original configuration/flush errno is preserved. The PPP options workflow now watches `net_ppp.c` and asserts both error exits use the retry helper and never raw-unlink the options file. Existing C regression already injects EACCES and a bounded EINTR storm, then proves a later cleanup retry removes the retained path.
- Process inventory checker's stale literal-unlink assertion was corrected in `887afb5d518f720272640042183a35c78709a8fd`; its exact-SHA run `#46545245446` was in progress at last observation.

---

## 2026-11-30 — Align VPN credential audit with bounded PPP cleanup wrapper

- Exact-SHA PPP options-file stability regression `#46544517939` passed on `2eea63178aaca2070bf92a405d94e9fe8c5e26aa`, including the GNU89/Werror/ASan/UBSan test that injects EACCES and bounded EINTR failures and verifies the options pathname remains retryable. The broader Process inventory and lifecycle regression `#46544518008` failed only after that C test passed: `scripts/check_vpn_credential_files.py:67` still required literal `unlink(path)`, while the new helper intentionally uses the injectable `ppp_options_file_remove_with()` abstraction (defaulting to `unlink`) and calls its wrapper from `ppp_options_file_finish()`.
- Updated the source contract to verify the production default unlink binding, ENOENT idempotence, bounded EINTR retry, finish-path cleanup call and test's EACCES/EINTR injection. No production PPP behavior changed in this checker-only follow-up.
- At source SHA `2eea63178aaca2070bf92a405d94e9fe8c5e26aa`: NVRAM transaction audit `#46544518017` completed/success; XY-C1 Firmware Validation `#46544518014` was still running at last observation. A completed firmware result is not inferred.

---

## 2026-11-30 follow-up handoff

Current main before this documentation commit: `d3d7e3a5547e1f962cb7203f493d91211c1e1ee3`.
Backup branch unchanged: `72f4f157a084f8184b9597ca5bf334b8080e5807`.
PPP options-file cleanup: `2eea63178aaca2070bf92a405d94e9fe8c5e26aa` — FAIL; NVRAM transaction boundary audit: in_progress (#46544518017); WAN interface teardown stability regression: completed/success (#46544517866); XY-C1 Firmware Validation: in_progress (#46544518014); detect_link signal lifecycle stability regression: completed/success (#46544517971); VPN server lifecycle stability regression: completed/success (#46544517924); Firewall Startup Stability Regression: completed/success (#46544517935); USB modem WDM/NDIS physical identity stability: completed/success (#46544517945); PPP options file stability: completed/success (#46544517939); AI handoff documentation contract: completed/success (#46544517903); WAN route operation status regression: completed/success (#46544518192); WAN DHCP callback state stability regression: completed/success (#46544518073); Process lifecycle inventory - 2eea63178aaca2070bf92a405d94e9fe8c5e26aa: completed/success (#46544517860); OpenVPN client credential staging regression: completed/success (#46544517944); DNSMasq lifecycle stability regression: completed/success (#46544518258); HTTPD Authentication and Security Regression: completed/success (#46544518021); Process inventory and lifecycle fail-closed regression: completed/failure (#46544518008).

Reliability slices recorded in this continuation: firewall/Adbyby temp-file ownership and bounded transaction paths; FTP stage cleanup retention; DNSMasq static-host rollback retry; MiniUPnP stage cleanup ownership; Inadyn hard-link snapshot cleanup retention; mdev stage cleanup retry; OpenVPN credential stage cleanup ownership; and PPP options helper/caller retry where committed.

Exact-SHA workflow snapshot:
```
FTP stage cleanup (075fb2189dfc): no branch run visible
DNSMasq rollback retry (dbc006b35114): no branch run visible
MiniUPnP stage cleanup (54bb812522ca): no branch run visible
Inadyn backup cleanup (c0f2c05a3211): Manual DDNS hostname result failure regression=completed/success (#46541330444); Samba share configuration stability regression=completed/success (#46541330421)
mdev stage cleanup (bc471737bf1e): HTTPD Authentication and Security Regression=completed/success (#46541781998); AI handoff documentation contract=completed/success (#46541782018); PID 1 notification queue stability regression=completed/success (#46541782027); RC timezone environment NVRAM failure regression=completed/success (#46541781967); PID 1 mdev hotplug configuration security regression=completed/success (#46541782247); DNS Forwarder launch path stability regression=completed/success (#46541782032); Process lifecycle inventory - bc471737bf1e2ef1c5b0a5795146d598e0c5389a=completed/success (#46541782082); DNSMasq lifecycle stability regression=completed/success (#46541782043); Process inventory and lifecycle fail-closed regression=completed/success (#46541781926); USB storage hotplug stability regression=completed/success (#46541782090); NVRAM transaction boundary audit=completed/success (#46541781944); XY-C1 Firmware Validation=completed/success (#46541782035)
OpenVPN credential cleanup (8b301d0f3840): OpenVPN client credential staging regression=completed/success (#46543191833)
Concurrent OpenVPN scope follow-up (3b6ec55e9641): NVRAM transaction boundary audit=completed/cancelled (#46543920851); XY-C1 Firmware Validation=in_progress (#46543920911); OpenVPN client credential staging regression=completed/success (#46543921052); MiniUPnP NFQUEUE SSDP packet framing regression=completed/success (#46543920802); MiniUPnP UDP datagram receive framing regression=completed/success (#46543920814); VPN server lifecycle stability regression=completed/success (#46543920768); IPv6 service-type checked-read regression=completed/success (#46543920842); MiniUPnP select descriptor bounds regression=completed/success (#46543920948); 802.1x event-loop signal and descriptor safety=completed/success (#46543920879); AI handoff documentation contract=completed/success (#46543920913); Process lifecycle inventory - 3b6ec55e96417e9acf4cabc2768016bb534f19ed=completed/success (#46543920797); HTTPD Authentication and Security Regression=completed/success (#46543921003)
```
No local firmware build or local C test run is claimed. Actions state is reported only where a matching branch run was visible.

## 2026-11-30 — Cross-subsystem reliability and cleanup ownership

Completed or advanced the following small atomic changes on main:
- Firewall: `19c4ea1958`, with follow-up checker/contract commits; bounded firewall and Adbyby fixed-size snapshot pathname validation (`63c57b5220`, `0da2a33c24`).
- FTP staged-file cleanup: `3416b302b6` and follow-ups; final failed-path retention fix `075fb2189d`.
- DNSMasq static-host rollback retry: `dbc006b351`.
- MiniUPnP config stage ownership: `54bb812522`.
- Inadyn snapshot cleanup ownership: `c0f2c05a32`.
- mdev staging cleanup retry: `bc471737bf`.
- OpenVPN credential staging cleanup ownership: `ea87ab2663`, with test/checker contract follow-ups `7b82f66b33` and `8b301d0f38`; concurrent follow-up `3b6ec55e96` adjusted credential cleanup scope.
- PPP options file work is present on main as `2eea63178aaca2070bf92a405d94e9fe8c5e26aa`; its current exact-SHA Actions state is NVRAM transaction boundary audit: in_progress (#46544518017); WAN interface teardown stability regression: completed/success (#46544517866); XY-C1 Firmware Validation: in_progress (#46544518014); detect_link signal lifecycle stability regression: completed/success (#46544517971); VPN server lifecycle stability regression: completed/success (#46544517924); Firewall Startup Stability Regression: completed/success (#46544517935); USB modem WDM/NDIS physical identity stability: completed/success (#46544517945); PPP options file stability: completed/success (#46544517939); AI handoff documentation contract: completed/success (#46544517903); WAN route operation status regression: completed/success (#46544518192); WAN DHCP callback state stability regression: completed/success (#46544518073); Process lifecycle inventory - 2eea63178aaca2070bf92a405d94e9fe8c5e26aa: completed/success (#46544517860); OpenVPN client credential staging regression: completed/success (#46544517944); DNSMasq lifecycle stability regression: completed/success (#46544518258); HTTPD Authentication and Security Regression: completed/success (#46544518021); Process inventory and lifecycle fail-closed regression: completed/failure (#46544518008).

Actions snapshot at handoff:
```
19c4ea1958: No exact-SHA Actions run visible at handoff capture.
63c57b5220: No exact-SHA Actions run visible at handoff capture.
0da2a33c24: No exact-SHA Actions run visible at handoff capture.
075fb2189d: No exact-SHA Actions run visible at handoff capture.
dbc006b351: No exact-SHA Actions run visible at handoff capture.
54bb812522: No exact-SHA Actions run visible at handoff capture.
c0f2c05a32: Manual DDNS hostname result failure regression: completed/success (#46541330444); Samba share configuration stability regression: completed/success (#46541330421); Inadyn fail-closed lifecycle regression: completed/success (#46541330805); WAN DHCP callback state stability regression: completed/success (#46541330713); miniupnpd atomic configuration publication regression: completed/success (#46541330522); Process lifecycle inventory - c0f2c05a32118e3054af5d77ec840365cd99f4c0: completed/success (#46541330496); DNSMasq lifecycle stability regression: completed/success (#46541330539)
bc471737bf: HTTPD Authentication and Security Regression: completed/success (#46541781998); AI handoff documentation contract: completed/success (#46541782018); PID 1 notification queue stability regression: completed/success (#46541782027); RC timezone environment NVRAM failure regression: completed/success (#46541781967); PID 1 mdev hotplug configuration security regression: completed/success (#46541782247); DNS Forwarder launch path stability regression: completed/success (#46541782032); Process lifecycle inventory - bc471737bf1e2ef1c5b0a5795146d598e0c5389a: completed/success (#46541782082); DNSMasq lifecycle stability regression: completed/success (#46541782043); Process inventory and lifecycle fail-closed regression: completed/success (#46541781926); USB storage hotplug stability regression: completed/success (#46541782090); NVRAM transaction boundary audit: completed/success (#46541781944); XY-C1 Firmware Validation: completed/success (#46541782035)
ea87ab2663: HTTPD Authentication and Security Regression: completed/success (#46542755377); NVRAM transaction boundary audit: completed/cancelled (#46542755403); IPv6 service-type checked-read regression: completed/failure (#46542755374); OpenVPN client credential staging regression: completed/failure (#46542755420); VPN server lifecycle stability regression: completed/failure (#46542755298); Process lifecycle inventory - ea87ab2663d5b36083b2c6af89356437b91bc381: completed/success (#46542755612); XY-C1 Firmware Validation: completed/failure (#46542755436)
7b82f66b33: OpenVPN client credential staging regression: completed/failure (#46543007327); Process lifecycle inventory - 7b82f66b33972583a6e33c4551bc21c49650bd7e: completed/success (#46543007302); VPN server lifecycle stability regression: completed/success (#46543007563); NVRAM transaction boundary audit: completed/success (#46543007606)
8b301d0f38: OpenVPN client credential staging regression: completed/success (#46543191833)
3b6ec55e96: XY-C1 Firmware Validation: in_progress (#46543920911); OpenVPN client credential staging regression: completed/success (#46543921052); MiniUPnP NFQUEUE SSDP packet framing regression: completed/success (#46543920802); MiniUPnP UDP datagram receive framing regression: completed/success (#46543920814); VPN server lifecycle stability regression: completed/success (#46543920768); IPv6 service-type checked-read regression: completed/success (#46543920842); MiniUPnP select descriptor bounds regression: completed/success (#46543920948); 802.1x event-loop signal and descriptor safety: completed/success (#46543920879); AI handoff documentation contract: completed/success (#46543920913); Process lifecycle inventory - 3b6ec55e96417e9acf4cabc2768016bb534f19ed: completed/success (#46543920797); HTTPD Authentication and Security Regression: completed/success (#46543921003); NVRAM transaction boundary audit: completed/cancelled (#46543920851)
```
Current main SHA before this documentation commit: `2eea63178aaca2070bf92a405d94e9fe8c5e26aa`.
Backup ref left unchanged: `72f4f157a084f8184b9597ca5bf334b8080e5807`.
No local firmware compile or local C test execution is claimed; this log records GitHub Actions results only.

## 2026-11-30 — Initialize IPv6 firewall logging state and VTS protocol pointers

- XY-C1 compilation reported `is_logaccept may be used uninitialized` in `ip6t_filter_rules()`: unlike IPv4, IPv6 never derived the LOG_ACCEPT chain flag from the caller's `logaccept` argument before using it to declare and emit the chain. This could omit the custom chain while later rules reference it. Derive the flag beside the existing LOG_DROP flag.
- The build also reported `protono may be used uninitialized` in both virtual-server helpers. Initialize the per-entry protocol pointer to NULL before iteration; it is validated before use. Source regression assertions require both pointer initializers and the IPv6 chain assignment before first use.

---

## 2026-11-30 — Reap orphaned OpenVPN client credential staging files safely

- The OpenVPN client publisher retains a pinned parent descriptor and staged path when bounded unlink/fsync cleanup fails. The client-config caller makes one final retry, then closes the descriptor as the short-lived `rc` process exits; a persistent filesystem error can therefore leave a root-only `secret.tmp.XXXXXX` containing credentials indefinitely. Add a next-start/stop sweep that opens the parent without following symlinks, matches only the exact six-character mkstemp suffix, checks regular-file type, effective-UID ownership, single link and mode 0600 without following candidate symlinks, unlinks relative to the pinned directory and fsyncs after removal. Suspicious names are left untouched and fail closed.
- Regression covers exact-target cleanup, unrelated target preservation, durable parent fsync, rejection/preservation of permissive files and symlinks. The scan runs before client config generation and after the daemon has stopped. No action result is claimed yet for this commit.

---

## 2026-11-30 — Fix OpenVPN client credential cleanup declaration placement

- The XY-C1 exact-SHA build for `ea87ab2663d5b36083b2c6af89356437b91bc381` failed in production compilation with `vpn_openvpn.c:1466: 'secret_cleanup' undeclared`. The cleanup object had accidentally been declared inside `openvpn_create_server_conf()` and was referenced in `openvpn_create_client_conf()`; the server-side declaration was unused. Move the object into the client configuration builder and assert in the source contract that it is local to the correct builder and precedes initialization.
- The descendant OpenVPN client staging regression #46543191833 passed after the checker normalization. This commit fixes the separate production-build compile failure; no rebuilt XY-C1 PASS is claimed until the descendant firmware run completes.

---

## 2026-11-30 — Align IPv6 service-type source contract with firewall transaction error encoding

- Firewall transaction fix `3d81c851168ee0bd162e864f7e2707e0b2edf9df` makes checked NVRAM/config errors from IPv4 NAT, IPv4 filter and IPv6 filter builders sticky transaction failures. The filter builders still return their positive module bitmask on success; positive errno statuses are encoded below zero and decoded at the transaction boundary. The core transaction test now covers module-bit success, encoded errno, generic staging failure and rollback after a prior table restore.
- Exact-SHA Firewall Startup Stability #46542514732 PASS. WAN route #46542514585, WAN DHCP callback #46542514593, Process inventory #46542514603, FULLCONENAT #46542514564 and HTTPD Authentication/Security #46542514616 PASS. IPv6 service-type #46542514592 failed only in the source integration checker: its three firewall builder assertions still expected unencoded positive returns. The two compiled tests in that job passed; this commit aligns the checker with the new return contract. XY-C1 #46542514725 and NVRAM audit #46542514654 were still pending at the last observation; no firmware-build or NVRAM PASS is inferred.
- No hardware/router runtime L4 verification is claimed.

---

## 2026-11-30 — Record exact-SHA L2/L3 for BusyBox, RAETH and infosvr

- BusyBox empty symlink-target extraction guard 7eb408b: storage hotplug #46532494245 PASS; AI handoff #46532494251 PASS; same-SHA XY-C1 #46532494287 Build/TRX/artifact PASS (artifact 15432697604, 12,878,002 bytes). Process inventory/fail-closed and HTTPD auth regressions PASS. NVRAM audit #46532494318 was cancelled and is not counted as PASS.
- RAETH RX alignment/source slice 4cc61a9: dedicated GE2/RX workflow #46397762008 PASS; same-SHA XY-C1 #46397761981 Build/TRX/artifact PASS (artifact 15368303062, 12,872,723 bytes).
- infosvr production source 90c5159: same-SHA XY-C1 #46477370694 Build/TRX/artifact PASS (artifact 15406412430, 12,876,018 bytes). Packet test placement was corrected in 65bf4a7; stale checker text was corrected in 0014f12; exact infosvr workflow #46478006970 PASS. Earlier failures #46477370721 and #46477576334 are superseded by those corrected runs.
- MTD NAND logical mapping and its checker passed MTD policy #46531024831 and XY-C1 #46530757464 Build/TRX/artifact (artifact 15431282825). No hardware L4 is claimed.

---

## 2026-11-30 — Reject empty symbolic-link targets during BusyBox archive extraction

- data_extract_all() retained a TODO for corrupted archives with a NULL symlink target. It passed the pointer to symlink(2), then formatted it with %s on the error path, risking undefined variadic behavior.
- Reject NULL/empty targets before filesystem operations. Added GNU89 helper tests and a real empty-linkname USTAR fixture; the Storage workflow runs the safe-extract C regression and expanded production BusyBox archive fixtures.

---

## 2026-11-30 — Restore required AI handoff section heading

- The PAX-span source commit d3c0ba7 was correct, but its documentation-contract run #46530587427 rejected SESSION_HANDOFF.md because the active heading read “Active source work” instead of the required “Active task”.
- Restored the canonical required heading, documented the exact failed SHA/run, and kept the current Storage/XY-C1 pending state explicit. No firmware source changed in this follow-up.

---

## 2026-11-30 — Bound BusyBox PAX record spans before advancing parser cursor

- process_pax_hdr() previously did p += len and sz -= len before validating an untrusted PAX record length. The later wrap check rejected oversized records, but the pointer had already been advanced outside the allocated header buffer, which is undefined C pointer arithmetic.
- Added a bounded-span policy checked before cursor movement, GNU89 boundary cases, and an archive-level fixture with a 4 GiB declared PAX record followed by a normal member. The storage hotplug workflow already compiles and runs the shared TAR-policy tests and host BusyBox archive fixtures.

---

## 2026-11-30 — Add missing XY-C1 trigger for BusyBox libarchive tar sources

- The TAR-size fix commit aa70d3224e35435e3f272a904c38e6fe9ba03036 triggered storage/host CI but no XY-C1 workflow: the workflow path allowlist named several BusyBox sources but omitted archival/libarchive production files. A successful host check is not firmware L3.
- Added get_header_tar.c and tar_size_policy.h to the XY-C1 push path filter and regression assertions that both files are firmware inputs. Updating the XY-C1 workflow itself also forces this follow-up commit through the full Build/TRX/artifact path.

---

## 2026-11-30 — Reject malformed negative BusyBox tar member sizes

- Bound the raw octal/base-256 TAR size against OFF_T_MAX before converting to signed off_t. This closes a parser-to-copy-helper mismatch: a wrapped negative length is otherwise treated as an absolute length by the copy path and can cause malformed archive members to be written.
- Added GNU89/ASan/UBSan boundary tests and an end-to-end host BusyBox extraction test for negative octal and base-256 sizes. The existing storage-hotplug workflow builds the production BusyBox tree and executes both regressions; exact-head CI is pending.

---

## 2026-11-30 — Prevent BusyBox tar --overwrite symlink and hardlink truncation

- `tar --overwrite` sets `ARCHIVE_O_TRUNC`, which previously bypassed old-leaf unlinking and opened archive members with `O_TRUNC`. A symlink member followed by a same-name regular member could write through the symlink; an existing hardlink could truncate its shared inode. Treat `ARCHIVE_O_TRUNC` as an unlink-old policy and keep `O_EXCL` for creation. `unlink()` acts on the directory entry itself and a racing replacement is rejected by exclusive create.
- Added regressions proving a symlink's target contents and a hardlink's shared inode survive overwrite cleanup. Exact HTTPD security `#46527247259`, BusyBox/storage hotplug `#46527247227` (includes compilation of `archival/libarchive/data_extract_all.o` and ash lifecycle regressions), Process `#46527247240`, NVRAM `#46527247281`, and AI handoff `#46527247125` all PASS on `070e6a8fe9bf35e5e4c7f60474a7fea368311c3c`. Full XY-C1 Build/TRX/artifact PASS remains verified on parent production SHA `4529f804a9b66a2617013c563cafe4c482a11dd2`, not on current main.

---

## 2026-11-30 — Bound HTTPD legacy NVRAM profile length before signed conversion

- Legacy `HDR1` upload headers carry an unsigned 32-bit profile length, but HTTPD stores the decoded value in signed `long`. On 32-bit router builds, values above `LONG_MAX` could become negative and corrupt upload-length handling. Added a shared length decoder that rejects unrepresentable `HDR1` lengths while retaining `HDR2`'s intentional low-24-bit encoding.
- Added a simulated 32-bit-boundary regression covering `LONG_MAX`, `0x80000000`, HDR2 masking, invalid format flags and output preservation. Exact HTTPD #46525448176 and AI handoff #46525448215 PASS on `4529f804a9b66a2617013c563cafe4c482a11dd2`; exact-SHA XY-C1 #46525449024 was still building.

---

## 2026-11-30 — Decode HTTPD firmware headers without aligned struct access

- The multipart receive buffer is offset from the allocation base and is not guaranteed to meet `image_header_t` alignment. Casting it to a structure and reading the 32-bit magic/size fields can trigger undefined unaligned accesses or a MIPS alignment exception. Replaced those reads with explicit big-endian byte decoding and checked payload-size addition against `LONG_MAX`.
- Added a dedicated parser header and a regression that forces a misaligned buffer, checking successful parse, product mismatch, truncated header and invalid magic. HTTPD #46524630680 and AI handoff #46524630873 PASS on checker-fix SHA `ea7d38e3758f2837493c8f7050aa97c6d8481f36`; exact-SHA XY-C1 was not complete in this slice.

---

## 2026-11-30 — Retry interrupted COMGT serial writes

- `writecom()` sent each modem byte with one raw `write()` call and treated `EINTR` as a fatal communication error. A signal arriving before byte transfer could abort an otherwise healthy modem script. Added an EINTR-only retry helper while preserving the existing success return convention and propagating real I/O failures.
- Added regression cases for a synthetic one-time EINTR followed by success, real pipe byte delivery (`0x80`), preserved `EPIPE`, zero-byte `EIO` and invalid arguments. The isolated GNU89/Werror/ASan/UBSan smoke test passed; exact COMGT #46525067135, Process inventory #46525067261 and NVRAM boundary #46525067124 PASS on `8eb11cabb2ce04bd1955350886da144a5fa5e9f6`. XY-C1 #46525066928 remained at Build XY-C1 when last polled.

---

## 2026-11-30 — Require MiniUPnP firmware-stop gate in process lifecycle contract

- `flash_firmware()` already stopped MiniUPnPd explicitly, preserved the first failure and aborted before storage persistence/MTD because MiniUPnPd is not part of `stop_services(0)`. The existing source contract did not protect that important call site.
- Added source-order checks for `stop_upnp()`, first-errno capture, `stop_services(0)` and the combined abort gate before later stop/persistence/flash operations. Exact process-lifecycle run #46522609305 was pending at last poll.

---

## 2026-11-30 — Reject non-canonical USB storage device aliases

- Tightened `storage_hotplug_device_name_is_valid()` to reject leading-zero aliases for SCSI partition numbers and MMC disk/partition numbers. This closes ambiguous path/lock/swap identities such as `sda01`, `mmcblk01` and `mmcblk0p01`.
- Added regression cases. On parent production SHA `721ce2f`, USB storage #46522107790, NVRAM #46522107892 and Process inventory #46522107826 PASS; XY-C1 #46522108108 was still building.

---

## 2026-11-30 — Reject undefined hardware NAT selector values

- WAN UI exposes only `hw_nat_mode=0,1,2`, but the transactional NVRAM snapshot accepted any signed integer. An out-of-range nonzero value could incorrectly enable HW NAT with undefined mode semantics.
- The snapshot now rejects values outside 0..2 before publishing its settings structure. GNU89/ASan/UBSan regression cases cover negative, unknown and extreme values and assert that prior settings remain unchanged on error.
- WAN route #46521884834 and Process inventory #46521884781 PASS; NVRAM #46521884595 was cancelled; XY-C1 #46521884630 was building. NVRAM #46522107892 later PASS on descendant `721ce2f`.

---

## 2026-11-30 — Validate USB SCSI/MMC identity before hotplug side effects

- `mdev_sd_main()` and `mdev_mmc_main()` now reject non-canonical block-device names before creating a lock path or attempting swapoff. The parser accepts whole disks and positive partition indices, rejects traversal/malformed suffixes, and excludes MMC boot/RPMB/GP nodes.
- Added host regression cases and source-order assertions; updated storage and XY-C1 path filters. Exact USB storage, NVRAM, Process inventory and fail-closed Process workflows on `32f0b11` passed.

---

## 2026-11-30 — Revalidate VSFTPD upload descriptor against authorized path

- After opening an upload target, VSFTPD checks regular-file type, single-link count and the no-follow directory entry; the opened descriptor's device/inode must still match the authorized leaf. Newly hard-linked files and renamed/replaced leaves are rejected.
- Added hard-link and pathname-replacement regression cases. A first workflow attempt exposed an older static-contract expectation; the follow-up retained direct regular-file/link-count checks and exact VSFTPD run #46519049451 PASS.

---

## 2026-11-30 — Verify XY-C1 production artifact for complete source SHA

- Exact XY-C1 workflow #46519772726 PASS on production SHA `32f0b11fdc43aa793e8c071d134741e44d8d701f`: Build XY-C1, TRX verification and artifact upload all completed successfully.
- Artifact #15426622396: 12,876,809 bytes, SHA-256 `6aaa77308d59ee8ec786ef072707d41d2e62f6af711c9faa8e6ce593e04a126b`. Subsequent HW NAT and canonical storage-name production commits require later exact-SHA XY-C1 validation; the earlier L3 claim does not extend to them.

---

## 2026-11-30 — Correct RC integer source-contract helper name

- Exact NVRAM workflow #46518194482: the new checked-integer C regression passed under ASan/UBSan; all previous NVRAM transaction, lock, compaction, rehash and snapshot tests also passed. The only failure was a Python source-contract typo that expected `rc_nvram_legacy_publish_and_unset()` instead of the actual existing helper `nvram_legacy_publish_and_unset()`.
- Corrected the two contract assertions to match the real helper. No production code changed in this follow-up; the exact workflow rerun is pending.

---

## 2026-11-30 — Reject out-of-range RC NVRAM integer conversions

- `rc.c` used `atoi()` on persistent `mr_ttl_fix` and `front_leds` values before legacy NVRAM migration. ISO C leaves `atoi()` behavior undefined when the decimal result is outside `int`; malformed flash state could invoke undefined conversion while startup decides which keys to publish and delete. Two LED command arguments used the same unchecked conversion.
- Added `rc_atoi_checked()`, based on `strtol()`, preserving decimal-prefix/no-digit behavior while rejecting LONG or int-range overflow. Legacy migration validates before publishing replacements or unsetting the original keys; on overflow, startup returns the conversion error and retains the source key. LED CLI commands also return the checked error instead of passing an undefined integer to control functions.
- Added GNU89/Werror/ASan/UBSan regression for valid prefixes, whitespace/sign, no-digit behavior, INT_MIN/INT_MAX, both out-of-range directions, output preservation and invalid arguments. A Python source contract confirms all four `atoi()` call sites are removed and validation precedes NVRAM deletion. Exact NVRAM Actions are pending for this source SHA.

---

## 2026-11-30 — Detect overflow in COMGT val()/atol() conversion

- COMGT's `val($s)` and `atol($s)` expression functions called C `atol()` on script-provided strings. On 32-bit router targets, a modem response or script value outside signed-long range invokes undefined behavior in the C library conversion; the result is then assigned to an unsigned-long expression value.
- Replaced the conversion with a small `strtol()` policy that preserves the legacy decimal-prefix behavior (leading whitespace/sign, ignored trailing characters, and zero when no digits are present) while detecting `ERANGE` before unsigned conversion. Valid negative values retain the prior unsigned conversion; out-of-range values fail the script explicitly.
- Added GNU89/Werror/ASan/UBSan tests for legacy prefix semantics, LONG_MIN/LONG_MAX, both overflow directions, output preservation, and invalid arguments. Exact COMGT and XY-C1 Actions are pending.

---

## 2026-11-30 — Align COMGT source contract with combined monotonic timer declarations

- Exact-head COMGT workflow #46515637064 executed all baud, duration, ASan/UBSan and legacy GET/string/serial/WAITFOR regressions successfully, then the final Python source contract failed because it required `unsigned long duration;` as a standalone declaration. The monotonic-clock slice legitimately declares `unsigned long duration, htime_value;` in `doscript()`; runtime behavior and tests were not the failure.
- Updated the checker to accept either the standalone declaration or the combined declaration while still requiring `long microseconds`, checked delay conversions, and the rest of the sleep/flash contract. Exact rerun pending. The same SHA's AI handoff, MiniUPnP, 802.1x and process-inventory checks passed; XY-C1 is still independently building.

---

## 2026-11-30 — Use CLOCK_MONOTONIC for COMGT elapsed-time deadlines

- `htime()` previously subtracted wall-clock `gettimeofday()` samples from a startup `time(0)` anchor. NTP synchronization or an administrator changing the clock could move waits and modem GET timeouts forward or backward even though elapsed time had not changed.
- Rebased `htime()` and the `hset` command onto `CLOCK_MONOTONIC`. The policy helper preserves the hundredths-of-a-second API and unsigned wrap semantics; a failed transient clock read returns the last valid sample rather than jumping to zero. Startup now fails cleanly if the monotonic clock cannot be initialized.
- Added GNU89/Werror/ASan/UBSan tests for anchor/reset semantics, centisecond progress, and malformed timespecs. Exact COMGT and XY-C1 checks for the monotonic slice are pending.

---

