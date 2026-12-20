# EASILE v0.14 validation record (English)

Translation of [the original Korean record](v014-validation.md). Test date: 2026-09-29. Windows x64, Visual Studio 2022/MSVC v143, DirectX 11. Baseline 1.0 was confirmed on 2026-09-30 after the project owner manually checked movement, combat, skills and gameplay flow. Automated GUI input and manual confirmation are separate evidence.

## Implementation changes

- MathTypes/MapPaths: 1920 x 1440 world, lane width 280, spacing 360, jungle corridors/rooms/walls and shared collision, line-of-sight and pathfinding.
- Camera/Application/Renderer/Snapshot: player-follow camera, world/screen transforms, mouse aiming and fixed HUD.
- BotHero/BotController/GameWorld: four heroes, three independent bot FSMs with separate timers and targets, team movement/recovery/combat, collision/respawn and tower targeting.
- Projectile/Hero/VisibilitySystem: shooter ID and origin, individual XP, ten-second ultimate cooldown and multi-hero vision.
- GameTests: adapted regression fixtures to the expanded coordinates and added G18–G28.
- PowerShell tooling: GUI input, builds, tests and executable hash collection. The v0.14 design and visual evidence were archived without deleting earlier work.

## Recorded builds and tests

| Check | Debug x64 | Release x64 |
| --- | --- | --- |
| GameClient and GameTests build | PASS | PASS |
| Existing regression checks (38) | PASS | PASS |
| New checks (11) | PASS | PASS |
| Total | 49/49 | 49/49 |
| Deterministic full match (three runs) | PASS | PASS |
| GUI smoke (five frames and exit) | PASS | PASS |
| Expanded-map rendering (five scenarios) | PASS | PASS |
| Automated keyboard/mouse input | Executed | Executed |
| Manual play | Separate owner confirmation on September 30 | No configuration-specific manual result asserted |

Evidence: [Debug build](v014/Debug-build.txt), [Release build](v014/Release-build.txt), [Debug tests](v014/Debug-tests.txt), [Release tests](v014/Release-tests.txt), [Debug smoke](v014/Debug-smoke.log), [Release smoke](v014/Release-smoke.log), [Debug visuals](v014/Debug-visual.txt), [Release visuals](v014/Release-visual.txt), [Debug GUI](v014/Debug-gui.txt), [Release GUI](v014/Release-gui.txt).

G18/G19 verify teams, IDs, spawn collision, independent bot HP/FSM/restarts. G20 checks target selection, friendly fire and shooter XP. G21 verifies expanded terrain and movement boundaries; G22 swept cross-lane projectile blocking; G23 jungle navigation and bot pathfinding; G24 walls/projectiles and attack boundaries; G25 bushes and shared visibility; G26 minion lanes and tower-to-nexus siege; G27 inverse camera transforms and resizing; G28 full-match input replay without forced HP changes or instant tower/nexus destruction. Earlier regressions cover recovery, XP, respawn, draw, controls/focus, tower/minion priority, siege, bot cover and repeated restarts.

## Measurements (same in Debug and Release)

| Metric | Recorded value |
| --- | --- |
| World-coordinate area | Exactly 3x previous area |
| Traversable area | Approximately 3.26271x (8-pixel raster, excluding walls) |
| Lane width/center spacing | 280/360, both twice previous values |
| Base to top/mid/bottom center | 4.10/3.43/4.10 s |
| First minion-only collision | 5.63 s |
| First minion damage in replay | 3.74 s |
| First hero damage | 2.20 s |
| First blue minion entering opposing tower range | 8.20 s |
| Three full-match runs | 18.51 s each |

G28 uses identical seed and input (10 ms movement, basic attacks every 0.1 s, ultimate requests every second). This measures repeatability rather than human match length or final balance. Basic damage remained 5 with no separate cooldown; hero speed remained 220; ultimate cooldown was 10 s; minion speed changed from 110 to 130.

The GUI procedure sent keyboard/mouse events, checked the foreground window and exercised resizing. It provides evidence of input delivery/execution, not exhaustive assertions of every gameplay effect; numerical collision/camera/aim assertions were covered by regression tests. The original design document was updated to v0.14 while retaining v0.13 and was reported visually reviewed across 34 rendered pages.

## Build identity and limitations

- Debug GameClient SHA-256: B853C0CBE546F0FAAED2064DC4E0D648F0050167F7F550B3B587689FF26C0808
- Release GameClient SHA-256: 4AC67F48BE58140159375027C69BCF65A22696E1C62CDD04CDEE38BD5AEC5DC9
- Historical validation command: `powershell -ExecutionPolicy Bypass -File tools/validate_v014.ps1 -Gui` (from the project directory; use a Windows desktop with DX11 and required tools).
- [Debug hash](v014/Debug-sha256.txt) / [Release hash](v014/Release-sha256.txt).

The security experiments had not yet been performed at the time of this baseline decision. Later security results are separate from the September baseline. This translation does not represent a fresh execution or claim a configuration-specific manual play result.
