# 솔라리스 양익 협공과 공성 밸런스

2026-12-23 · UE 5.8.4 · Win64 Development · codex/phase1-playground

## 플레이 방법

- 전역 사령부에서 **오메가 총공세**를 열면 두 전대가 집결해 있다. 은하 지도에서 양익 동시 도약 → 1배속 → 차단 경보 확인 → 교전 순으로 진행한다. 두 관문은 같은 시계로 싸운다. 전술 화면에서 북익·남익 버튼으로 시점을 옮기고 양익 동시 공격을 누른 뒤 Space로 재개한다. 정지와 배속은 양쪽에 함께 적용된다.
- 정규 후반 전역은 베가와 헬릭스를 해방하고 최종 공세를 승인받아야 한다. 작전 변경에서 S4-G3 또는 S5-G3 집결지를 골라 이동한다. 양쪽 집결지와 동부 관문이 안전하고 전투함이 두 척 이상이면 함대 분리 · 양익 협공을 사용할 수 있다. 정규 함대는 큰 전투함부터 현재 선체 잔량 합계가 더 작은 쪽에 배치한다. 독립 작전은 고유 전대 구성을 쓴다.
- 단독 진입하면 두 관문이 모두 건재할 때에 한해 적 예비대가 집중된다. 협공 시 각 관문에는 요새와 호위함이 남는다. 양쪽 결과가 확정되면 함께 반영한다. 한쪽만 열려도 해당 방면으로 진격할 수 있다. 구 저장의 순차 전투도 읽을 수 있도록 별도 전선 정보는 새 협공 교전에만 붙인다.
- 침몰 표시는 텍스트 실측 폭에 맞춰 빈 공간에 두고 잔해와 선으로 연결한다. 공간이 모자라면 같은 진영의 가까운 잔해만 묶고 가장 먼저 붕괴하는 시간을 보여준다.

## 50코스트 가상 원정대의 실제 전투 시뮬레이션

[시드별 원자료](WingBalance.csv)에서 Pre는 조정 전, Post는 조정 후다. 3개 전장 × 4개 편성 × 3개 시드(260112, 260113, 260114)를 각각 실행했다. 매회 빈 월드에서 동일한 선체와 캠페인 장비로 시작한다. 첫 함재기 출격 위상은 테스트 월드의 초기값으로 양쪽 동일하게 고정했다. 실전 지휘 코드와 전투 서브시스템을 0.25초 간격으로 구동하고 경고 정지는 재개했다. 480초까지 승패가 나지 않으면 시간 초과다. 평균에 시간 초과 상한을 포함했다.

| 편성 | 함선 | 아이기스 정면 평균 초 | 헬릭스 평균 초 | 단독 북서 관문 평균 초 |
|---|---|---:|---:|---:|
| 전함 | 전함 2 | 63.0 → 54.4 | 130.8 → 130.8 | 65.3 → 159.4 |
| 혼성 | 전함, 바스티온 2, 벡터 2, 레이더함 | 480.0 제한 → 74.3 | 123.1 → 123.1 | 111.6 → 88.9 |
| 중형 | 바스티온 3, 벡터 3, 순양함 3, 레이더함 | 103.0 → 75.5 | 109.3 → 109.3 | 134.6 → 108.0 |
| 항모 | 항공모함, 바스티온 2, 벡터 2, 레이더함 | 119.8 → 65.5 | 130.4 → 130.4 | 89.3 → 98.5 |

| 전장별 12전 | 승리 수 | 합계 전력 이탈 | 평균 잔여 선체 비율 |
|---|---:|---:|---:|
| 아이기스 | 9 → 12 | 11 → 0 | 92.94% → 100% |
| 헬릭스 | 12 → 12 | 15 → 15 | 90.52% → 90.52% |
| 북서 관문 | 12 → 12 | 0 → 10 | 99.88% → 93.05% |

- 혼성 편성이 접근 중 호위함을 따라 한 줄로 몰리던 상황을 해결했다. 자동 공성 전열을 전선별 각도와 고도로 분리하고 지정 위치에서 포대가 선회할 수 있게 했다. 수동 이동·정지와 블랙홀 궤도 제어는 유지했다. 무장 피해와 선체·쉴드 수치를 변경하지 않았다.
- 아군 함선에서 발사해 함선에 명중한 기록 중 같은 편에 맞은 비율은 3,402/36,542(9.31%)에서 60/39,029(0.154%)로 감소했다. 조정 후 아군 오사로 직접 차감된 선체는 0이다. 쉴드에 맞은 탄은 여전히 존재한다. 로그의 OVCombat result=1, faction=0, target=OVShip을 세고 아군부터 생성하는 테스트 월드의 함번과 편성 수로 구분했다. 함재기 자체 사격과 요격은 이 비율에서 제외했다.
- 잔여 선체는 출전 선체 총량 대비 끝까지 가동 중인 아군의 선체 합이다. 파괴, 중립화, 이탈, 나포 등 가동하지 못하는 출전함은 이탈에 포함했다. 헬릭스는 시드별 시간과 손실이 같았다. 정해진 편성의 자동 교전 결과이며 플레이어 승률이나 난이도 모드별 통계로 일반화할 수 없다.
- 조정 전 아이기스는 혼성 세 번의 시간 초과로 검사 실패, 헬릭스는 12전을 정상 기록한 뒤 병렬 캐시 쓰기 충돌로 자동화 실패였다. 이후 병렬 에디터는 캐시 쓰기를 끄고 세 지역 모두 통과했다. 실패 로그에 재출력된 요약은 제외하고 LogTemp의 Display 원본만 집계했다.

## 검증 및 재현

- [검사별 결과](WingChecks.json) · [잔해가 몰린 장면](Wing-Compact.png) · [북익 지휘](Wing-North.png) · [20초 뒤 저장을 복원한 남익](Wing-South.png)
- Win64 Development Editor와 Game 빌드 성공. 전체 자동화 205개 통과(경고 동반 51, 실패·미실행 0). 캠페인 31개 중 GuidedBoarding에서 HTTP 시간 초과 경고 1개가 있었다. 전체 로그에는 월드 컨텍스트가 없는 테스트 액터 정리와 콘솔 변수 관련 경고도 있다. 이번에 추가한 전선·시뮬레이션·잔해 검사는 경고 없이 성공했다.
- 에디터 플레이에서 3막 인계본부터 산업 발전, 남서 관문, 구축전함 건조·출항, 크렐 기함과 조선소 파괴, 항복까지 35/35. 산업 저장에서 이를 다시 진행하는 검사는 24/24. 북부 우회와 독립 아이기스, 오메가 협공·성채 함락 38/38. D3D12 UI 10/10. 혼성 편성의 첫 시드를 세 전장에 추가 재생해 기존 Post 결과와 대조했다. 각 검사는 겹치는 경로를 포함하므로 단순 합산하지 않는다.
- 위 전체 자동화 후 화면 검토에서 교전 중에도 선행 조건을 말하던 통신을 양익 전용 대사로 교체했다. 전투 규칙은 유지했다. Win64 게임과 에디터를 재빌드하고 조리된 콘텐츠를 그대로 사용해 UAT로 실행 파일을 다시 스테이징했다.
- Windows Development 패키지의 내부 실행 파일은 GameE와 해시가 같다(`B2FAA8FE40AF688673ABF2C347610B79E271C7702E2A85694E2D9DA13C6E4778`). 이 PC의 `I:/2026_2/GDD/OrbitalVanguard-Playtests/Solaris-TwinFront/Windows/Solaris.cmd`로 전역 사령부를 연다. 별도 시험 저장 OVSolarisAct3Sample.sav를 넣었다. 패키지 1920×1080에서 전역 사령부·3막부터 실습 표시를 확인했다. 전투 검사는 에디터 자동 입력과 C++ 시뮬레이션으로 수행했다. 패키지에서 직접 마우스로 캠페인을 완주하거나 다른 하드웨어에서 성능을 확인하지 않았다.

프로젝트 폴더에서 실행한 명령의 핵심 인수다. 전체 로그와 시드별 원본은 이 PC의 `Saved/Validation/Solaris/Twin`에 있다. PIE는 QA 전용 슬롯에 쓰며 후반부 검사는 유효한 3막 인계본이 필요하다.

```powershell
$ue='E:/UE_5.8/Engine'
$p="$PWD/OrbitalVanguard.uproject"
$out='I:/2026_2/GDD/OrbitalVanguard-Playtests/Solaris-TwinFront'
& "$ue/Build/BatchFiles/Build.bat" OrbitalVanguardEditor Win64 Development "-Project=$p" -WaitMutex -NoUBTMakefiles
& "$ue/Build/BatchFiles/Build.bat" OrbitalVanguard Win64 Development "-Project=$p" -WaitMutex -NoUBTMakefiles
$cmd="$ue/Binaries/Win64/UnrealEditor-Cmd.exe"
$flags='-OVCampaignQA','-unattended','-nosound','-NoP4','-nosplash','-NoAssetRegistryCacheWrite'
& $cmd $p @flags -nullrhi '-ExecCmds=Automation RunTests OrbitalVanguard;Quit' '-TestExit=Automation Test Queue Empty'
foreach ($i in 13,27,38) {
  & $cmd $p @flags -nullrhi "-OVBalanceSector=$i" -OVBalanceSeeds=3 '-ExecCmds=Automation RunTests OrbitalVanguard.Campaign.Combat.FleetBalance;Quit' '-TestExit=Automation Test Queue Empty'
}
# 다른 실행은 -OVWings 대신 -OVReviewUI, -OVSolarisFront, -OVSolarisPursuit 또는 -OVSolarisPursuit -OVPursuitFinish 사용
& "$ue/Binaries/Win64/UnrealEditor.exe" $p /Game/Maps/ControlRange @flags "-ExecCmds=py $PWD/Tools/ValidateSolaris.py" -NoLiveCoding -OVWings -OVCampaignPhotos -RenderOffscreen -d3d12 '-ini:Engine:[SystemSettings]:r.RayTracing.ResidentGeometryMemoryPoolSizeInMB=4096'
$uat="$ue/Build/BatchFiles/RunUAT.bat"
$pack='BuildCookRun',"-project=$p",'-target=OrbitalVanguard','-platform=Win64','-clientconfig=Development','-installed','-noP4','-skipbuildeditor','-nocompileeditor','-map=ControlRange','-stage',"-applocaldirectory=$ue/Binaries/ThirdParty/AppLocalDependencies",'-archive',"-archivedirectory=$out",'-utf8output','-unattended','-prereqs','-nodebuginfo'
& $uat @pack -cook -iterate -pak -iostore
# 콘텐츠가 동일한 경우 실행 파일 재반영
& $uat @pack -skipcook -nocleanstage -skippak -skipiostore
```

최종 구현 3475ac1에서 D3D12로 양익 협공을 다시 실행해 WingsE 21/21 통과를 확인했다. 새 대사는 개전 즉시 양쪽 전대의 임무를 표시한다. 양쪽에서 전진한 위치를 저장 직후와 복원 직후 대조했고, 합류 뒤 중앙 성채의 방호막 표시 3 → 2 → 1 및 전역 승리를 확인했다.
