# Current session handoff — 2026-12-05 UTC

## Current repository state

- Current main: `d11fa45513f3cc34db42f1bf3b1f0591678be003`; recent commits: d11fa45513f3 test(zerotier): keep executable probe count stable; 8dd74d121c36 fix(zerotier): verify executable after final argv snapshot; de9382a8a3ab test(wan): follow IPv6 cleanup declaration formatting; 096ad09a96c5 test(ipv6): assert single cleanup return type portably; 37bd8e809ecf fix(ipv6): correct duplicate cleanup return types; d7f23c132100 test(process): anchor scanner source contract by function name.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; untouched/read-only.
- Main-only workflow: one complete tree/commit per task, non-forced exact-parent CAS; no development branches, PRs, or force-push.
- OpenVPN TUN/TAP tri-state interface-presence policy is in main; exact VPN lifecycle #47578338274 and OpenVPN client #47578338213 passed on `4e12621855715df828c85366e325d12f1072bb70`.
- Shared process scanner final PID-generation check is in `4fdd66fdd7717075daa410a998c8ea754fda6968`; source-order workflow anchor correction is `d7f23c1321001ad714722333347214738173e519`; exact Process regression #47579751126 PASS on d7.
- IPv6 cleanup compile blocker fixed in `37bd8e809ecf98d7e6e57020065d09e4294ea646`; checker portability and WAN-route cleanup anchors corrected in `096ad09a96c5d0fdcb988270b423248d09591da9` and `de9382a8a3ab295e43c393ba89796bd54c0a48fd`.
- Latest exact-main Actions: ZeroTier lifecycle stability regression #47580479118 completed/failure; WAN route operation status regression #47580479100 completed/success; XY-C1 Firmware Validation #47580479008 in_progress/pending; Process lifecycle inventory - d11fa45513f3cc34db42f1bf3b1f0591678be003 #47580479011 completed/success.
- XY-C1 source-build run #47580000722 for IPv6 source commit `37bd8e8`: in_progress/pending; this run is the compile/TRX/artifact gate for the duplicate-declaration repair. Do not infer L3 from detector PASS alone.
- Hardware/router runtime L4 remains NOT VERIFIED.

## Active task

1. Poll the latest ZeroTier lifecycle run for the same-argv executable-only execve regression. If it fails, inspect the exact failing step/log and repair the fixture or source before moving on.
2. Verify XY-C1 #47580000722 on the source-containing `37bd8e8` commit: require Build, TRX verification, and artifact upload all PASS before recording firmware L3.
3. Continue with the next concrete incomplete source item from the roadmap; don't repeat broad audits of already-fixed OpenVPN/IPv6/ZeroTier/process paths.

## Previous exact-head validation

- OpenVPN: VPN lifecycle #47578338274, client credentials #47578338213, process #47578338214, AP/router #47578338175, HTTPD #47578338204, IPv6 service type #47578338205, and NVRAM #47578338167 all PASS on 4e126.
- ZeroTier base lifecycle #47579287196 PASS on `5daccf10aada6516c4746d4d563ed65253ac2d01`; follow-up adds final executable revalidation after final argv because execve can preserve PID/start_time and argv while changing only exe.
- Process scanner C compile and deterministic regression passed on 4fdd; first static checker failed on a multiline-source anchor, corrected in d7; exact d7 Process suite #47579751126 PASS.
- Earlier XY-C1 runs often stopped at detector/build or were source-filter-only. Firmware L3 remains unclaimed until a source-containing SHA passes Build, TRX, and artifact.

## Current source slice

- OpenVPN TUN/TAP start/stop use tri-state interface-presence semantics: only ENODEV/ENXIO mean absence; permission/I/O/unknown errors fail closed; `--mktun` requires confirmed absence and teardown failures propagate.
- ZeroTier procfs process matching now rechecks executable after the final argv snapshot, then rechecks start_time. Added an injected executable-only change with identical argv to prove it cannot authorize TERM/KILL.
- Shared process scanner performs a final `/proc/PID/stat` generation check after the final cmdline observation. Regression swaps PID generation while preserving comm and cmdline and expects UNKNOWN/EAGAIN.
- IPv6 `clear_if_addr6`, `clear_if_route6`, and `clear_if_neigh6` each had a duplicated `int` token in their declarations; corrected all three. Source checker now guards against recurrence.

## Exact first action for the next GPT

1. Poll ZeroTier lifecycle for the latest main SHA and inspect the new executable-same-argv case.
2. Poll XY-C1 #47580000722 for Build/TRX/artifact completion on the fixed IPv6 source commit.
3. If both are green, choose the next pending source task from `REFACTOR_ROADMAP.md`; otherwise fix the concrete failing job. Keep source and documentation commits atomic and main-only.

## Verification boundary

- IPv6 source build previously failed on duplicate type specifiers in three cleanup declarations; `37bd8e8` fixes the production source. Its first service-type checker invocation exposed escaped-newline assertion formatting; `096ad09` made it use `chr(10)`. WAN-route source checker then exposed a return-type formatting assumption; `de9382a` now anchors by function name.
- The last observed XY-C1 #47580000722 run for `37bd8e8` was `in_progress/pending`. Record L3 only after the full Build/TRX/artifact chain is green.
- Physical router/hardware L4 remains NOT VERIFIED.

# Cross-session execution mandate

This repository is one continuous development effort across GPT conversations. Make one atomic main commit per logical engineering task. Build all changed blobs and the complete tree before creating the commit, then move `main` with a non-forced compare-and-swap update using the exact expected parent SHA. Do not create development branches or pull requests, do not force-push, and do not split multi-file changes into intermediate commits. Continue independent tasks while Actions are pending. Before context exhaustion, leave the exact source SHA, completed tests, exact-head Action state, validation boundary and next concrete action accurate in this handoff.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion and before every normal session end, compare live main, active engineering task, relevant exact-head Actions, validation boundary, blockers and exact first action against this file. When these facts are accurate, conclude the checkpoint without creating a no-op documentation commit. Update this handoff only when a material fact changes.
