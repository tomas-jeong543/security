# EASILE — Security experiment reports (English companion)

The experiments were conducted on the author's own educational Windows x64 game. This companion consolidates the English portfolio findings and the archived Korean final experiment text, not a fresh attack or test run. The first two PDF reports and the final attack PDF were not available in full for this documentation pass, so their entries below are explicitly summaries rather than full translations.

## Iteration 1 — Binary patching

The experiment examined modification of ultimate cooldown logic in a local game binary and introduced code-integrity checking as a countermeasure. The approach was to establish a playable baseline, reproduce a weakness, add a defensive check and evaluate it before the next experiment. Exact measurements and screenshots must be consulted in the [original PATCH01 report (Korean PDF)](<release_v10_03/EASILE_PATCH01_공격_방어_실험보고서_정명훈..pdf>). No additional success metrics are inferred.

## Iteration 2 — DLL injection

The second experiment studied runtime gameplay modification and expanded integrity checking and loaded-module monitoring. Module monitoring compares against a baseline and is a detection mechanism, not a guarantee that code cannot load. See [the original PATCH02 report (Korean PDF)](dll_injection_project/dll_injection_project/EASILE_PATCH02.pdf) for the experiment-specific evidence. This English overview does not assert unverified injection or defense counts.

## Iteration 3 — Function hooking, HK-01

**Experiment period:** 2026-11-01 to 2026-11-14. **Environment:** Windows x64, Visual Studio 2022/MSVC v143, MinHook. Source: [archived final report text](api_hooking_project/.report_work/manual_b_update_20261114/text-after.txt), [final report (Korean)](<api_hooking_11-20/api_hooking_protect/EASILE_HK01_공격방어_최종보고서.pdf>) and [attack study (Korean)](<api_hooking_11-20/api_hooking_attack/EASILE_HK01_Bot_Aim_Hooking보고서.pdf>).

### Objective and threat model

Study a controlled change to bot aiming direction in the local game and evaluate layered defenses against runtime code modification. The original implementation specifies a +30-degree direction change. This is the configured rotation, not a measured per-projectile angle. The experiment compared candidate functions affecting bot behavior and projectile creation, then focused on the projectile boundary. The owner reported observing changed behavior during gameplay; a later menu-state run recorded hook installation and module detection but did not establish detour execution or the resulting angle.

### Defensive design

| Layer | Purpose | Detection response |
| --- | --- | --- |
| A — Module monitoring | Detect newly loaded, unapproved modules relative to a baseline | Warning followed by exit code 1 |
| B — Projectile-boundary integrity | Check code integrity before projectile creation and recheck within the original body | Exit code 2 |
| C — Independent watchdog | Independently check scanner code integrity | Exit code 3 |

The original report describes comparison of CRC32 and full bytes against the executable's disk-backed function ranges, accounting for relocation, with the watchdog operating roughly every 100 ms and module scans roughly every second. These are experimental settings, not guarantees. A previous normal run exposed false positives for legitimate Windows modules; a narrow path-and-hash exception was documented for five verified Microsoft-signed files. That evidence is specific to the tested machine/version and is not a universal false-positive result.

### Recorded observations

| Test | Recorded result | Qualification |
| --- | --- | --- |
| TC-H01 | Configured +30-degree aim change; owner reported observing it in play | No independent per-call angle measurement |
| TC-H02 | Historical scanner behavior modification was observed | Separate earlier test |
| TC-H03 | A detected a loaded module in the actual game | A detection is not B success |
| TC-H04 | Independent projectile-boundary fixture reported B detection and exit 2 | Fixture, not a full game run |
| TC-H05 | Actual GameClient C detection and self-exit 3 | Historical separate execution |
| TC-H06 | Actual game manual B test (Nov 14): HK01_B detection, reported exit 2 | Log records B; exit value was operator-observed |
| TC-H07 | Debug/Release regression checks each 49/49, exit 0 | Historical test records |
| TC-H08 | Normal smoke: five rendered frames, exit 0 | Not a long-duration performance test |

For the November 14 manual test the [game log](api_hooking_11-20/api_hooking_protect/GameClient.log) records HK01_B with a modified-or-unreadable projectile-function condition. The operator reported exit code 2 for that process. The loader success message does not independently establish hook installation, detour execution or the final projectile direction. A recorded external cleanup code 77 is not an application self-exit or evidence of B success. Previous UI collection failures and separate fixtures remain distinct from the actual game result.

### Artifact identification

The original final report identifies the baseline GameClient SHA-256 as `32A1D0D4D8FBF15E2A1E45467475A6057F26EEE54B1AF5746945DE24C768A926` and the defended Release executable as `3027C3DA7E340DA1A6BA1D853315BECB73FF26290B59156C4F435A17779C8153`. These hashes identify recorded artifacts; they do not authenticate the software or establish that a new build is equivalent.

### What remains unverified

No repeated statistical measurement of accuracy, FPS, long-duration false positives or gameplay impact was recorded. A successful integrity detection is not proof that every attack was blocked, that every defensive layer independently detected the same event, or that a projectile was measured at +30 degrees. Client-side code operates in a potentially untrusted process; comparison against an altered on-disk executable, check coverage and timing, and watchdog availability limit the assurance provided. CRC32 is not cryptographic authentication. External signing, fixed trust profiles and server-side extensions were not delivered in this experiment.

Original supporting records: [November 7 validation](api_hooking_project/HK01_validation_result.md), [triple-layer defense](docs/hk01-triple-defense-20261114.md), [follow-up validation](docs/hk01-final-gaps-followup-20261114.md), [report completion](docs/hk01-final-report-completion-20261114.md), and [baseline tests (English)](evidence/v014-validation.en.md).

## Takeaway

The iterative approach established a playable, tested baseline, studied three categories of modification and added layered defensive checks. The final report distinguishes observed events, operator observations, fixtures and unmeasured quantities. It documents a learning and engineering outcome, not production-grade tamper resistance or an independent security audit.
