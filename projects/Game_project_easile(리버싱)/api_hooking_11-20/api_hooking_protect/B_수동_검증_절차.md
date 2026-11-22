# EASILE HK-01 — 방어 B 수동 검증

## 대상과 목적

이 폴더의 GameClient.exe에서 기존 main_spawn.dll로 투사체 생성 함수 후킹을 시도한 뒤, 방어 B의 코드 변조 탐지 기록을 확인한다. 바이너리 수정, 재빌드, 방어 비활성화는 필요하지 않다.

- 테스트 폴더: `C:\Users\정명훈\OneDrive\Desktop\api_hooking_v1114`
- 아래 명령은 사용자가 수동으로 실행하는 절차다. 이 안내서를 작성하면서 게임이나 injector를 실행하지 않았다.
- 방어 A/B/C가 함께 활성화된 조건이다. A가 먼저 탐지할 수 있으므로 B의 성공 여부는 B 로그로 판정한다.

## 1. 사용할 파일

원본 경로는 `D:\GitHub\security\projects\Game_project_easile(리버싱)` 기준이다. 이 폴더에는 아래 원본의 복사본이 들어 있다.

| 파일 | 역할 | 원본 상대 경로 |
|---|---|---|
| GameClient.exe | 지정 해시의 최종 Release 게임 | `evidence\hk01_triple_20261114\final_20261114_112516\bin\Release\GameClient.exe` |
| main_spawn.dll | 해당 EXE용 기존 SpawnProjectile 후킹 DLL | `api_hooking_project\hk01_retest\followup_20261114\build\main_spawn_dll_120914_413001\main_spawn.dll` |
| injector.exe | 기존 단일 DLL 주입 도구 | `api_hooking_project\injector.exe` |

SHA-256:

```text
GameClient.exe
3027C3DA7E340DA1A6BA1D853315BECB73FF26290B59156C4F435A17779C8153

main_spawn.dll
CCD4020669ECF5381355162284CD4AE30660B0E42817DAD4781A3F3E6A9CCDB9

injector.exe
6B6B69517A1834A039B41FB52B726B68A723C573011B3470322B4FE123B490A7
```

현재 프로젝트의 `build\Release\GameClient.exe`와 `api_hooking_project\GameClient.exe`는 위 해시와 다르므로 서로 바꾸어 사용하지 않는다.

## 2. 실행 전 확인

1. 다른 GameClient가 실행 중이면 종료하여 대상을 구분한다.
2. PowerShell을 열고 아래 명령을 실행한다. 이후 명령은 같은 PowerShell 창에서 이어서 실행한다.

```powershell
Set-Location -LiteralPath 'C:\Users\정명훈\OneDrive\Desktop\api_hooking_v1114'
Get-FileHash -LiteralPath '.\GameClient.exe','.\main_spawn.dll','.\injector.exe' -Algorithm SHA256 | Format-List Path,Hash
```

해시가 위 목록과 다르면 중단한다.

기존 `GameClient.log`가 있으면 아래처럼 별도 이름으로 보존한다. 새 실행과 과거 결과를 섞지 않기 위한 조치다.

```powershell
if (Test-Path -LiteralPath '.\GameClient.log') {
    $logBackup = 'GameClient_before_' + (Get-Date -Format 'yyyyMMdd_HHmmss_fff') + '.log'
    Move-Item -LiteralPath '.\GameClient.log' -Destination $logBackup
}
```

이 명령은 이 테스트 폴더의 로그만 이름을 변경하며, 프로젝트의 원본 증거에는 손대지 않는다.

## 3. 정상 실행 확인

아래 명령으로 게임을 실행한다. 작업 폴더를 명시하므로 로그도 이 테스트 폴더에 기록된다.

```powershell
$testFolder = (Get-Location).Path
$game = Start-Process -FilePath (Join-Path $testFolder 'GameClient.exe') -WorkingDirectory $testFolder -WindowStyle Normal -PassThru
$game.Id
```

게임 창에서 Enter로 시작하고 정상 화면과 플레이를 확인한다. WASD/방향키로 이동하고 K 또는 마우스 왼쪽 클릭으로 기본 공격한다.

게임이 실행되지 않으면 주입으로 넘어가지 않는다. 이 PC에서는 주요 DirectX 및 VC++ 런타임 DLL의 존재를 확인했다. 정적 조사에서 별도 이미지·맵·셰이더 파일 의존성은 발견되지 않았다. 새 폴더에서의 실제 실행은 이 안내서 작성 시 미실행이다.

## 4. 기존 DLL을 수동 주입

게임을 실행한 상태에서 같은 PowerShell 창으로 돌아와 아래 명령을 실행한다.

```powershell
$game.Refresh()
if ($game.HasExited) { throw '게임이 종료되어 있습니다. 다시 실행한 뒤 진행하세요.' }
& '.\injector.exe' $game.Id (Join-Path $testFolder 'main_spawn.dll') '-'
```

- `$game.Id`는 위에서 직접 실행한 게임의 PID다.
- 마지막 `-`는 두 번째 DLL을 주입하지 않는 옵션이다. 생략하지 않는다.
- injector를 인자 없이 더블클릭하면 기본 DLL 경로를 사용하므로 이번 절차에서는 위 명령을 사용한다.
- Dll2.dll이나 다른 DLL을 추가로 주입하지 않는다.
- `DLL loaded` 또는 `Single-DLL injection complete`는 로드 결과이며, B의 탐지 성공을 의미하지 않는다.

## 5. B 검사 유도와 결과 확인

주입 후 게임이 계속 동작하면 게임 창으로 돌아가 기본 공격(K 또는 마우스 왼쪽 클릭)을 하거나 봇이 공격하도록 진행한다. 방어 B는 투사체 생성 경로에서 코드 변조를 검사한다. 정상 코드 경로에 도달하기 전에 종료되거나 다른 방어가 먼저 개입할 수도 있다.

PowerShell에서 로그를 확인한다.

```powershell
Get-Content -LiteralPath '.\GameClient.log' -Tail 80
Select-String -LiteralPath '.\GameClient.log' -Pattern '\[SECURITY\]\[DETECTED\]\[HK01_[ABC]\]'
```

B 탐지 판정에 사용할 기록:

```text
[SECURITY][DETECTED][HK01_B][SpawnProjectile_modified_or_unreadable]
```

타임스탬프 등의 접두사가 앞에 붙는 것은 정상이다. 기존 최종 검증 기록에서도 같은 해시의 EXE와 이 DLL 조합으로 위 문구가 관측되었다. 이번 수동 실행의 결과는 새 로그로 별도 확인해야 한다.

| 관측 | 판정 |
|---|---|
| 새 로그에 위 HK01_B DETECTED 기록이 있음 | 이번 실행에서 B 탐지 확인 |
| HK01_A DETECTED 또는 새 DLL 경고만 있음 | A 탐지 확인, B 탐지는 미확인 |
| HK01_B_SpawnProjectile BASELINE만 있음 | 초기 기준값 기록이며 B 탐지 성공 아님 |
| 게임 종료만 있고 HK01_B DETECTED가 없음 | 종료만으로 B 성공 판정 불가 |
| DLL 로드 성공만 있음 | 로드 확인, B 탐지는 미확인 |
| 주입 실패 또는 로그 없음 | B 검증 미완료; 오류 출력과 작업 폴더 확인 |

A의 경고가 나타나면 문구를 기록한다. A가 먼저 탐지하는 결과도 그대로 보존한다. B를 보기 위해 DLLGuard나 B/C·CRC32 검사를 끄거나 패치하지 않는다.

## 6. 결과 보존

게임과 injector가 종료된 뒤 새 GameClient.log와 콘솔 출력, 경고 화면, 수행한 조작을 보존한다. 실행 시각과 B/A 탐지 여부를 함께 기록한다. 재시도 전에 2절의 로그 보존 명령을 다시 수행하고 게임 실행부터 새로 시작한다.

## 경로·의존성 참고

- GameClient.log는 실행 작업 폴더에 추가 기록된다. 위 Start-Process 명령은 이 폴더를 작업 폴더로 지정한다.
- injector의 상대 DLL 경로는 injector.exe가 있는 폴더 기준이다. 위 명령에서는 절대 경로를 전달한다.
- 게임은 Windows/DirectX/VC++ 런타임에 의존한다. 주요 항목은 d3d11.dll, D3DCOMPILER_47.dll, MSVCP140.dll, VCRUNTIME140.dll, VCRUNTIME140_1.dll이다.
- main_spawn.dll의 정적 의존성은 CRYPT32.dll과 KERNEL32.dll이며, 별도 MinHook DLL은 요구하지 않는다.
- PDB, MAP, GameTests.exe, Hk01Probe.dll은 이 수동 절차에 사용하지 않는다.

## 근거

- DLL 대상 및 해시: `api_hooking_project\hk01_retest\followup_20261114\adapted\main_spawn\provenance.json`
- 기존 세 파일 조합: `api_hooking_project\hk01_retest\followup_20261114\runs\20261114_121201_637835\main_spawn\result.json`
- 기존 실제 게임 B 탐지 기록: `api_hooking_project\hk01_retest\final_validation_20261114\bot_run\20261114_145720\GameClient.log`
- 기존 injector 옵션: `api_hooking_project\EASILE_HK01_starter_fixed\easile_hk01\injector.c` 및 기존 주입 출력 기록
- 이번 작업 범위: 안내서 작성과 파일 확인. 게임·injector 실행, 주입, 재빌드 및 소스 변경은 미실행.
