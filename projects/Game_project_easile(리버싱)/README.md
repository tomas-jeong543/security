# EASILE — Iterative Game Security Lab

A Windows x64 2D game built as a controlled environment for studying client-side software integrity. The project combines game development, reverse engineering, defensive programming and regression testing.

**Period:** September–November 2026 · **Status:** Three attack/defense iterations completed and documented; final project commit November 22, 2026.

**Stack:** C/C++17, Win32, DirectX 11, Visual Studio 2022, MSVC v143, Windows SDK, PowerShell, PE analysis and CRC32.

## Project approach

I used an Agile-inspired experimental cycle: establish a playable baseline, identify a weakness, reproduce it in my own game, introduce a countermeasure, and evaluate the result before the next iteration. AI-assisted development was used for the initial game implementation and parts of the documentation and engineering workflow; the project is not presented as entirely unaided work.

| Iteration | Security problem | Defensive approach / evidence |
| --- | --- | --- |
| 1 — Binary patching | Modification of ultimate cooldown logic | Code-integrity checking; [experiment report](release_v10_03/EASILE_PATCH01_공격_방어_실험보고서_정명훈..pdf) |
| 2 — DLL injection | Runtime modification of gameplay behavior | Expanded integrity checking and loaded-module monitoring; [experiment report](dll_injection_project/dll_injection_project/EASILE_PATCH02.pdf) |
| 3 — API hooking | Modification of game behavior and weaknesses in a single defensive check | Layered module monitoring, runtime code-integrity checks and watchdog; [final report](api_hooking_11-20/api_hooking_protect/EASILE_HK01_공격방어_최종보고서.pdf) |

The experiments concern an owned educational game, not a commercial game or a third-party service.

## Game architecture

The baseline is a top-down 2D game with three lanes, a central jungle, two heroes per team, towers, minions and a nexus. The world is 1920 × 1440 with a player-centered camera. Bots have independent finite-state machines for movement, combat and recovery.

| Area | Source |
| --- | --- |
| Game simulation and rules | [GameWorld.cpp](src/GameWorld.cpp) |
| Terrain and collision | [MapPaths.h](src/MapPaths.h) |
| Bot behavior | [BotController.h](src/BotController.h) |
| Runtime integrity monitoring | [IntegrityGuard.cpp](src/IntegrityGuard.cpp) |
| Automated gameplay tests | [GameTests.cpp](tests/GameTests.cpp) |

## Validation and results

[Baseline validation (English)](evidence/v014-validation.en.md) · [Security experiment reports (English companion)](SECURITY_EXPERIMENTS_EN.md)

The baseline was approved after manual gameplay on September 30, 2026. The archived [baseline validation record](evidence/v014-validation.md) reports:

- Debug and Release x64 builds passed.
- 49 automated checks passed in each configuration (38 existing regression checks and 11 additional cases).
- Three deterministic full-match runs passed; GUI smoke tests and five expanded-map rendering scenarios passed.
- Manual gameplay confirmation was recorded separately from automated checks.

These figures apply to the September baseline, not automatically to every later security build.

For the final security iteration, the archived [runtime log](api_hooking_11-20/api_hooking_protect/GameClient.log) records normal gameplay followed by an explicit HK01_B code-integrity detection event. It also records initialization of the other monitoring layers. This is evidence of the observed detection, not proof that every possible attack is prevented or that all layers independently detected the same event.

The final [attack and defense report](api_hooking_11-20/api_hooking_protect/EASILE_HK01_공격방어_최종보고서.pdf) and [attack study report](api_hooking_11-20/api_hooking_attack/EASILE_HK01_Bot_Aim_Hooking보고서.pdf) are retained in Korean. The [final commit](https://github.com/tomas-jeong543/security/commit/31348fe0368e87cb3f077747590d08b53756d784) records project completion.

## Build and run

Requirements: Windows x64, Visual Studio 2022 with Desktop development with C++, MSVC v143, Windows SDK and DirectX 11.

Open [EASILE.sln](EASILE.sln), select Debug or Release and x64, and build the solution. Alternatively, from a Visual Studio Developer PowerShell in this directory:

```powershell
msbuild EASILE.sln /p:Configuration=Release /p:Platform=x64 /m
.\build\hk01\Release\GameClient.exe
.\build\hk01\Release\GameTests.exe
```

The output path above follows the current Visual Studio project settings. Historical experiment folders and binaries may have different paths. The headless regression executable can be run independently of the GUI; the December 20, 2026 [GitHub Actions run](https://github.com/tomas-jeong543/security/actions/runs/50620639290) completed fresh Debug and Release x64 builds, with 49 passing regression checks in each. GUI and historical security experiments were not rerun.

Baseline controls: Enter to start, WASD or arrow keys to move, left mouse button or K for basic attacks, J for ultimate, Tab to change aiming mode, P to pause, and R to restart from the result screen.

Baseline test options include `GameClient.exe --smoke-gui` and `GameTests.exe --visual-expanded`. GUI validation requires a Windows desktop and a compatible graphics device. Historical security artifacts are build-specific; a fresh build is not assumed to reproduce the exact archived executable.

## Repository and limitations

- [Design document (v0.14, Korean PDF)](<release_v10_03/EASILE_2D게임_및_보안반복실험_설계서_v0.14.pdf>)
- [Baseline validation](evidence/v014-validation.md)
- [Final security report](api_hooking_11-20/api_hooking_protect/EASILE_HK01_공격방어_최종보고서.pdf)
- [Final experiment archive](api_hooking_11-20/)

Client-side integrity checks operate within a potentially untrusted process. CRC32 is useful for detecting changes but is not a cryptographic authentication mechanism. The project does not claim production-grade anti-cheat, complete tamper resistance, or independently audited security. Historical evidence may depend on specific local binaries and tool versions. The historical reports remain distinct from the fresh CI build and headless regression tests.

Potential future work includes independent test fixtures, documented threat models, reproducible build artifacts and evaluation of detection overhead and false positives.

## 한국어 요약

직접 소유한 2D 게임을 대상으로 바이너리 패치, DLL Injection, API Hooking의 세 차례 공격·방어 반복 실험을 진행한 프로젝트입니다. 2026년 9월 30일 게임 Baseline을 확정하고 11월 22일 최종 결과를 커밋했습니다. 게임 개발과 보안 기능 설계, 회귀 테스트, 실험 기록 및 기술 문서화를 함께 수행했습니다. 세부 보고서는 위 링크에서 확인할 수 있습니다.
