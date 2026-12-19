# 솔라리스 수복 전역 · 3~5막과 특이점 강습

기준은 개발 브랜치의 첫 캠페인 빌드 `cc3d4f6`과 기획 `work`의 `d07deb5`다. 기획 원문은 [튜토리얼·시나리오](https://github.com/Jaound/A1/blob/d07deb5/docs/01_design/strategy/CAMPAIGN_TUTORIAL_SCENARIO.md)와 [전초·항로](https://github.com/Jaound/A1/blob/d07deb5/docs/01_design/strategy/OUTPOST_GALAXY_SYSTEMS.md)를 사용했다. [이전 실행 기록](README.md)은 첫 회차 결과로 보존한다.

## 빠른 시작

- 새 로컬 테스트 폴더는 `I:\2026_2\GDD\OrbitalVanguard-Playtests\Solaris-FinalFront\Windows`이다. `Solaris.cmd`는 이 PC에서 1920×1080 DX12 및 2560MiB 레이 트레이싱 지오메트리 예산으로 캠페인 선택 화면을 연다. `OrbitalVanguard.exe`는 기본 설정으로 타이틀을 연다.
- **솔라리스 수복 전역 → 3막부터 실습**을 누르면 실제 도입부 1~8장을 통과한 별도 예시 기록으로 진입한다. 플레이어의 **3막 인계 지점**이 있으면 그것을 먼저 표시한다. **새 전역 개시**는 처음부터 시작한다. 정규 수동·자동 저장과 독립 전술 수동·자동 저장은 각각 별개다. 예시 자체는 읽기 전용으로 취급한다.
- 예시의 첫 위치는 시그너스 S2-B이며 헬릭스 방면이 선택돼 있다. 우회 경로로 플레이하려면 상단 **작전 변경 → 아이기스**를 누른다. 기본 상태에서 **목표 위치**를 누르면 헬릭스를 안내한다.
- 정상 빌드에는 자동으로 시험 저장을 넣지 않는다. 이 PC의 새 시험 폴더에만 `Saved/Validation/Solaris/SaveGames/AutoSave_CampaignAct3_Start.sav` 사본을 `OrbitalVanguard/Saved/SaveGames/OVSolarisAct3Sample.sav`로 제공한다. 다른 저장을 가져오거나 수정하지 않는다. 기존 전역 저장은 이전 패키지에 남는다.
- **특이점 강습**과 **오메가 총공세**는 각각 목록에서 직접 선택하고 **전술 작전 개시**로 들어간다. 정지 중 명령을 지정하고 Space로 재개한다. 1·2·3으로 배속을 조정하고 M 또는 Tab으로 전역도를 전환한다.

## 작전 지휘

| 구간 | 실제 명령과 효과 |
| --- | --- |
| 3막 | 전역도 상단 **작전 변경**에서 방면을 바꾼다. 아이기스 S3-G1 정면 진입 또는 S2-G2 → S3-G2 → S3-G1 우회가 가능하다. 우회하면 증원군을 차단한다. 관문에서 **경보 확인** 후 후퇴하거나 **요새 돌파**를 누른다. 버튼이 보이지 않으면 **함대 위치**로 돌아간다. 직항 복구로 아이기스 방향 셔틀의 추가 왕복 구간이 사라진다. |
| 4막 | 베가 S4-A는 최고급 광석 200, 헬릭스 S5-A는 160을 실어 보낸다. 헬릭스와 아이기스를 확보하면 원거리 수송 주기가 25% 줄어든다. 해당 지점의 방어대를 격파하고 자원 전초와 셔틀을 배치한다. |
| 방어 | 습격 경보에서 포대 방어력과 필요한 수치를 비교한다. 인접 전투 전초의 무장 강화 등급 합이 공격력 이상이면 자동으로 막는다. 도크와 차단기는 화력에서 제외한다. 예를 들어 S1-G1 레일·대공을 각각 Mk.III로 올리면 S1-B에 6점을 제공한다. S4-G1에서도 같은 방식으로 베가를 지킬 수 있다. |
| 산업 | 기지에서 제시되는 연구·건설 명령을 순서대로 실행하거나 직접 배치한다. 연구소와 저장 공간, 코어 IV 및 초대형 조선소와 32점 접안 시설을 준비한다. 공사 비용과 시간은 기지 규칙을 따른다. 직항 해방과 두 시설의 실제 연결·가동이 필요하다. 연결이 끊기면 공세 허가도 보류된다. |
| 5막 | S6-G1 또는 G2 하나를 돌파하면 오메가 내부가 열린다. 양쪽을 제압하면 성채 예비 전함이 빠진다. S6-A의 조선소를 먼저 파괴하면 성채의 바스티온급 구축함 증원도 사라진다. 성채는 방호막을 두 번 재충전하며 중앙 성채 완파 시 승리한다. S6-B 기함 격파도 성채의 예비 전함 배치를 막는다. |
| 항복 유도 | 전역도 **작전 변경 → 항복 유도**로 추적한다. 정규 전역에서는 베가·헬릭스 생산 거점과 S6-A 외곽 조선소를 무력화하고 S6-B의 크렐 기함 부대를 격파해도 승리한다. 북쪽으로 들어가 S6-A를 먼저 무력화하면 세 생산 거점이 모두 정지한 경우 S6-B 방공함 지원이 사라진다. 남쪽만 열었으면 S6-C를 지나 S6-B 기함부터 격파한 뒤 S6-A로 간다. 목표 전환은 추적 경로만 바꾼다. 달성한 조건은 유지된다. 자유 전역은 성채 격파가 필요하다. |
| 독립 오메가 | 베가 북익과 헬릭스 남익 중 한쪽을 지휘하거나 양쪽을 함께 도약시킨다. 동시 도약은 양 전대가 같은 시각에 도착하고 플레이어는 북서전과 남서전을 차례로 지휘한다. 두 관문을 모두 뚫으면 합류한다. 한쪽만 돌파한 상태로도 성채에 진입할 수 있다. |

## 특이점 강습

독립 임무에서 적 구축전함은 항행 중 쉴드 20%로 시작한다. 최대 쉴드·선체·요격포 8문과 공통 무장 수치는 유지했다. 주포와 부포는 교대로 운용한다. 도입부 C07의 전함은 기존 방공 5문과 선체 15% 보호 규칙을 유지한다.

1. **남측 안전 궤도 진입 → Space → 함재기 출격**으로 시작한다. 적 기함 자체의 쉴드가 꺼지고 요격포 8문 중 가동 수가 2문 이하로 줄면 **강습선 돌입**을 누른다. 주변 방공함의 격파는 필수 조건에 포함되지 않는다.
2. 접근 중에는 접안 명령을 한 번 예약한다. 강습선이 사거리에 들어오면 자동으로 접안한다. 진입한 대원에게 **생명 유지실 공작 → 함교 점령**을 명령한다.
3. **나포함 탈출**을 눌러 나포한 기함을 3.60km 밖까지 호위한다. 점령만으로는 승리하지 않는다. 독립 전술전에서는 기함이나 강습대를 잃을 수 있다.

## 재현 명령

프로젝트 폴더에서 사용한 명령의 핵심 인수다. 실제 실행에서는 작업별 로그 경로를 분리했다. PIE 검사는 개발용 편집기의 Python 플러그인을 사용한다. 일반 플레이어 저장 경로와 구분하기 위해 검사 도구가 `-OVCampaignQA`를 확인한다.

```powershell
$ue = 'E:/UE_5.8/Engine'
$project = (Resolve-Path -LiteralPath './OrbitalVanguard.uproject').Path
$tools = (Resolve-Path -LiteralPath './Tools/ValidateSolaris.py').Path.Replace('\','/')
& "$ue/Build/BatchFiles/Build.bat" OrbitalVanguardEditor Win64 Development "-Project=$project" -WaitMutex -gather
& "$ue/Build/BatchFiles/Build.bat" OrbitalVanguard Win64 Development "-Project=$project" -WaitMutex -gather
& "$ue/Binaries/Win64/UnrealEditor-Cmd.exe" $project -nullrhi -NoP4 -OVCampaignQA '-ExecCmds=Automation RunTests OrbitalVanguard;Quit' '-TestExit=Automation Test Queue Empty' "-ReportExportPath=$PWD/Saved/Validation/Solaris/ActsFinal" -unattended -NoSound -NoSplash
& "$ue/Binaries/Win64/UnrealEditor.exe" $project /Game/Maps/ControlRange "-ExecCmds=py $tools" -OVCampaignQA -OVSolarisPursuit -nullrhi -NoP4 -unattended -NoSound -NoSplash
& "$ue/Build/BatchFiles/RunUAT.bat" BuildCookRun "-project=$project" -target=OrbitalVanguard -platform=Win64 -clientconfig=Development -installed -noP4 -skipbuildeditor -nocompileeditor -cook -iterate -map=ControlRange -stage -pak -iostore "-applocaldirectory=$ue/Binaries/ThirdParty/AppLocalDependencies" -archive "-archivedirectory=$PWD/Saved/Solaris-Repro" -utf8output -unattended -prereqs -nodebuginfo
```

- 기존 3막 인계 저장이 없으면 처음 한 번은 PIE 명령에서 `-OVSolarisPursuit`를 빼고 도입부를 진행해 전용 슬롯을 생성한다. 그 뒤 스위치를 하나씩 바꾸어 실행한다. 결과는 `Saved/Validation/Solaris`의 JSON으로 확인한다.
- `-OVSolarisFront`는 3막 저장과 단독 아이기스·오메가, `-OVSoloCapture`는 독립 특이점 나포·탈출, `-OVSolarisPursuit`는 습격과 수송을 켠 정규 후반부 경로다. 후반 산업 저장이 이미 있으면 `-OVSolarisPursuit -OVPursuitFinish`로 4막 후반부터 검사할 수 있다. `-OVSolarisSample`은 QA 저장 폴더에 예시 파일을 복사한 뒤 선택 화면과 같은 불러오기 명령을 검사한다. 산업 재검사 필터는 `OrbitalVanguard.Campaign.Industry`다. C++ 수정 후에는 조리한 콘텐츠를 재사용해 `-cook -iterate` 대신 `-skipcook`으로 다시 스테이징한다.

## 검증 기록

| 구분 | 확인 범위 |
| --- | --- |
| Win64 Development | UE 5.8.4 에디터 및 게임 빌드 성공. UAT로 ControlRange를 조리하고 IoStore 패키지를 만들었다. 프로그램만 재빌드한 마지막 회차에는 조리한 파일을 유지하고 `-skipcook -stage -skipPak -skipIoStore -NoCleanStage`로 실행 파일을 다시 스테이징했다. 원본 게임 바이너리와 최종 패키지의 내부 실행 파일 SHA-256이 일치한다. |
| 최종 자동 회귀 | SolarisRelease 188/188. 캠페인 18개를 포함해 137개 성공, 51개 경고 동반 성공, 실패 및 미실행 0개. 종료 코드 0. 추천 조선소 위치와 남서쪽 경로 안내 수정을 모두 포함한 최종 실행이다. |
| 중간 자동 회귀 | ActsFinal 188/188. 성공 137, 경고 동반 성공 51, 실패 0, 미실행 0. 캠페인 18개 포함. 주요 경고는 테스트 월드 정리 시의 LogSpawn, 연결 검사 LogHttp, LogConsoleManager다. 추천 건설의 대체 위치와 남서쪽 목표 추적을 보완하기 전 실행했다. 이후 산업 필터 4/4, 최종 항로 필터 7/7을 각각 재빌드 후 통과했다. |
| 산업·저장 | 단위 검사는 습격을 끄고 베가·관문 전투 승리를 주입한 경우를 포함한다. 기지 연구·증설, 셔틀과 화물, 초대형 건조 및 출항, 통로 단절과 복구는 실제 시스템을 사용한다. 구버전 S6-B 전초는 보존하며 기함 격파로 인정하지 않는다. |
| PIE Pursuit | 최종 빌드 35/35. 도입부에서 실제로 만든 3막 기록을 불러왔다. S1-G1 포대 강화 → S3-G2 우회와 S3-G1 해방 → S4-G1 요새 건설 및 S4-A 해방·셔틀 → 코어 IV·초대형 조선소 및 접안 시설 완공 → 저장·복원 → 헬릭스 해방 → 남서 요새 돌파 → 구축전함 건조·출구 확보·출항 → S6-B 기함 격파 → S6-A 파괴 순으로 진행했다. 습격 AI와 정상 비용을 유지했다. 최종 구역 35에서 본거지 생존, 기함 무력화, 생산망 정지, 대체 승리와 종료 상태를 확인했다. |
| PIE Front | 31/31. 첫 빌드에서 만든 3막 기록 진입, 세 작전 우선순위, 우회 후 봉쇄선 전투 승리, 독립 아이기스 점령과 독립 오메가 양익 동시 도약, 북서 요새 격파 후 저장·남익 복원, 남서 요새 격파, 합류, 중앙 성채 완파를 확인했다. |
| PIE Cygnus | 7/7. 독립 전술전에서 쉴드·방공 제압, 강습선 접안, 12명 진입, 생명 유지실 공작, 함교 점령과 탈출까지 성공했다. 약 381 게임초는 한 실행의 관측값이다. 자동 검사에서는 강습선 전멸, 기함의 사건의 지평선 추락, 조기 강습 차단을 검사했다. |
| 3막 예시 파일 | 새 패키지의 `OVSolarisAct3Sample.sav` 사본을 사용해 PIE Sample 3/3 통과. 정규 전역 3막 일시정지 진입, 작전 변경, 예시 파일 내용 보존을 확인했다. |
| 실제 화면 | [독립 오메가 전역도](Wings.png)는 DX12 Windows 패키지 1600×900 캡처다. 최종 경로 안내 수정 전 촬영했다. 최종 패키지는 1920×1080으로 열어 정상 전역 선택 화면과 3막 실습 항목, 2560MiB 반영 로그를 확인했다. |

최종 내부 실행 파일의 SHA-256은 `2817B8B11C8E9F0A90BBD2E098BFEC41846DB20AEF82594170A6DC04E9D98281`이다. 테스트 전용 저장과 실행 파일은 Git에 넣지 않는다.

## 플레이할 때 참고할 점

- **철혈 방어선** 직후에 습격이 시작되면 목표 추적기가 습격 지점을 먼저 가리킨다. 상단 경보에서 자동 방어가 가능하면 함대를 돌리지 않고 수동으로 다음 구역을 선택할 수 있다.
- 이 인계 기록에서 남서 요새를 뚫고 남은 전투함 2척으로 곧장 S6-B에 진입했을 때는 패퇴했다. **초대형 조선소 → 구축전함**으로 증원하고 출구 앞의 함선을 이동시킨 다음 출항시키는 것을 권한다. 통로가 막혀 있으면 전투함이 대기한다. 조선소 추천 배치는 귀환한 함선이 기본 자리에 남아 있으면 다른 높이의 후보를 검토한다. 조선소 본체 배치와 출항 때 항로의 함선 점유는 따로 검사한다.
- 단독 오메가에서 동시 도약은 두 전장을 동시에 실시간 조종하는 방식과 다르다. 관문 교전은 순서대로 진행하며 대기 편대는 다른 전투에 참여하지 않는다. 성채는 기존 함체와 방호막 재충전 규칙을 사용한다. 코어, 방호 모듈, 접안함 각각의 독립 공간 방호막과 비상 접안 연출은 이번 범위에 포함하지 않았다.
- 승리 경로 검사는 PIE에서 플레이어 명령과 시뮬레이션을 호출했다. 모든 전술·패전·복구 조합, 저사양 그래픽 및 다른 PC, 전 과정을 마우스로 진행한 결과, 반복 시험을 통한 승률 분포는 확인하지 않았다. 이 PC의 새 게임 창 위에는 Windows Defender 방화벽 창이 표시됐다. 해당 창의 설정은 변경하지 않았다.
