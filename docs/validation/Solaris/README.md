# 솔라리스 수복 전역 · 첫 플레이 빌드

> 아래는 `cc3d4f6` 기준의 첫 번째 검증 기록이다. 현재 실행 방법과 최신 결과는 [3~5막과 특이점 강습](LateFront.md)을 참조한다.

기획 기준은 work d07deb5의 `docs/01_design/strategy/CAMPAIGN_TUTORIAL_SCENARIO.md`다. 개발 기준은 32b146b 위의 작업 폴더다. 수정 중이던 기지, 함선, 타이틀, 설정과 배포 도구를 유지했다. 이 문서는 캠페인 구현과 시험 범위만 다룬다.

## 첫 지휘

게임 타이틀에서 **캠페인 → 솔라리스 수복 전역 → 새 전역 개시**를 선택한다. 방향키 위·아래와 Enter도 사용할 수 있다. 전투는 정지 상태로 열린다. WASD로 카메라를 150m 이상 이동하고 왼쪽 명령 카드의 **전투함 선택**을 누른다. 정지 중 **알파 고지 지정**을 누르고 Space로 재개한다. 전투함이 도착하면 **전투함 집중 공격**을 누른다.

- Space로 정지·재개하고 1, 2, 3으로 배속을 조정한다. 전역도는 3장부터 M 또는 Tab으로 연다. 행성을 눌러 구역을 보고 우측에서 명령을 내린다. 목표 위치와 함대 위치는 서로 독립적으로 확인한다.
- 기지 화면의 작전 버튼으로 공병에게 공사를 맡길 수 있다. 비용과 공사 시간이 적용된다. 직접 건설할 때 Q/E는 90도 회전, 캠페인에서 Page Up/Down은 고도 조절이다. 기지 시험장은 R/F를 유지한다.
- 전술 화면 상단 **전역 저장**으로 수동 저장한다. 장별 진행은 자동 저장한다. 정규 캠페인 두 모드가 수동·자동 각각 한 자리, 독립 전술 세 모드가 수동·자동 각각 한 자리를 공유한다. 새 게임을 진행하면 같은 그룹의 자동 기록은 갱신된다. 3막 인계 지점은 별도 저장한다. 정상 저장은 Saved/SaveGames에, 검증용 -OVCampaignQA 저장은 Saved/Validation/Solaris/SaveGames에 위치한다.
- 전역도에서 시간이 계속 흐른다. 항로를 지정해도 움직이지 않으면 상단 정지 상태부터 확인한다. 차단 경고와 블랙홀 접근 경고는 내용을 확인하고 재개한다.

## 작전 흐름

| 구간 | 진행 방법 |
| --- | --- |
| 1장 침묵한 궤도 | 전투함 집결, 고도 이동, 철혈 정찰대 격파 |
| 2장 궤도 조선소 | 연결된 창고 두 동, 채굴선 두 척 가동, 호위함 건조와 중형 함체 연구 |
| 3장 보급 회랑 | 코어 II 승격, S1-B로 항해, 자원 전초기지와 셔틀 첫 수송 |
| 4장 북부 관문 | S1-G2 비콘, S1-G1 전투 전초기지·차단기·레일포·대공포, 수송 정책과 두 차례 방어 |
| 5장 첫 도약 | 바스티온과 백터를 중형 조선소에서 출항시킨 뒤 S2-G1 도약, 교전과 수리 |
| 6장 중력 우물 | S3-G1 강제 차단 경보 확인, 긴급 후퇴, S2-G2에서 우회 정찰 |
| 7장 사건의 지평선 | S2-B 진입, 안전 궤도 유지, 모함 편대 발진, 방공 약화 후 강습선 접안, 생명 유지실 공작과 함교 점령 |
| 8장 지휘권 | 지휘권 인수 후 돌파·보급·공세 중 하나를 선택한다. 같은 월드와 함대에서 자유 전역이 시작된다. |
| 자유 전역 | 6성계 40구역 10항로에서 적 습격에 대응한다. S3-G1 해방 후 외곽 광맥, 코어 IV, 초대형 조선소와 초대형 도크를 확보해 S6-HQ 공격 조건을 갖춘다. |

자유 전역으로 바로 시작하면 코어 II 기지, 방어·연구·생산 시설, 레이더와 아카데미, 구축함·초계함·호위함 각 두 척과 영웅 네 명이 준비된다. 아이기스 봉쇄 돌파, 특이점 강습, 오메가 총공세는 각자 독립 세션이다. 아이기스는 30분 안에 요새를 격파하고 S3-C를 점령한다. 독립 특이점 강습에서는 나포한 함선을 중심에서 3.6km 이상 밖으로 호위한다.

## 구현 위치와 재현

- Source/OrbitalVanguard 아래 OVCampaign과 Brief, Save, Menu, OVHUDCampaign은 진행 상태·통신·저장·선택 화면을 맡는다. OVCampaignMap·Atlas·AtlasArt는 항로와 보급, 침공, 성계 화면을 그린다. OVCampaignBase와 OVCampaignCombat 계열이 기존 기지와 함선·함재기·선내 전투를 호출한다.
- Content/UI/Title/Solaris의 Solaris와 Officers는 전역 전용 이미지다. M_CampaignWorld는 성계별 파라미터가 있는 구형 천체 재질이다. Tools/BuildSolarisWorld.py는 이 재질을 다시 만들 때만 사용한다.
- UE 5.8 설치본에서 프로젝트를 지정하고 Build.bat OrbitalVanguardEditor Win64 Development 및 Build.bat OrbitalVanguard Win64 Development에 -WaitMutex -gather를 사용했다.
- UnrealEditor-Cmd.exe에 프로젝트와 `-nullrhi -unattended -OVCampaignQA -ExecCmds="Automation RunTests OrbitalVanguard.Campaign;Quit" -TestExit="Automation Test Queue Empty"`를 지정한다. 전체 회귀 필터는 OrbitalVanguard다.
- UnrealEditor.exe에 프로젝트와 `/Game/Maps/ControlRange -nullrhi -OVCampaignQA -unattended -ExecCmds="py <프로젝트의 절대 경로>/Tools/ValidateSolaris.py"`를 지정한다. 도입 진행 후 -OVSolarisFront를 추가해 3막 기록과 두 독립 교전을 실행한다. -OVSoloCapture는 독립 특이점 강습, -OVResumeBoarding은 7장 수동 저장부터의 검사다. 결과는 Saved/Validation/Solaris에 있다.
- 별도 진입 인자는 -OVTitlePanel=Campaign, -OVPlayScene=CampaignGuided, CampaignSandbox, ScenarioAegisBreach, ScenarioCygnusBoarding, ScenarioOmegaFinale다.

## 2026-12-19 검증 결과

UE 5.8.4 Win64 Development Editor와 게임을 각각 빌드했다. RunUAT BuildCookRun에 `-platform=Win64 -clientconfig=Development -cook -iterate -stage -pak -iostore -archive -prereqs`를 사용해 Windows 패키지를 만들었다. AutomationTool 종료 코드 0. 이 PC의 실행본은 `I:\2026_2\GDD\OrbitalVanguard-Playtests\Solaris-FirstCommand\Windows\OrbitalVanguard.exe`이다. 실행 파일과 하위 폴더를 함께 둔다.

| 검사 | 실제 결과 |
| --- | --- |
| UE 자동 검사 | Campaign 11/11. 전체 OrbitalVanguard 181/181에 캠페인 포함. 경고 없이 131개, 경고 동반 50개, 실패와 미실행 각각 0개. LogHttp, 컨텍스트 및 콘솔 경고가 남는다. |
| PIE 명령 검사 | PIE.json 68/68. 다섯 시작 방식과 초기 정지, 자유 전역 항행 중 저장·복원, 1~8장 연속 진행, 7장 공작·점령, 3막 선택·재개, BaseTrial 전환 후 상태 정리. |
| PIE 후속 검사 | Front.json 18/18. 3막 기록에서 S3-G1 봉쇄 해제, 독립 아이기스 S3-C 점령과 오메가 성채 함락. 최종전 검사는 결과 도달 여부를 검사하며 실제 로그에서 승리를 확인했다. |
| 독립 특이점 강습 | Cygnus.json의 시작·정지·기지 중복 방지·활성·결과 도달 5개 확인. 자동 접근과 발진만으로는 패배했다. 적 기함 쉴드 78%, 방공 8/8이었으며 독립 작전의 나포 후 탈출 성공은 미검증이다. |
| Windows 직접 입력 | 타이틀에서 캠페인 진입, 첫 전역 개시, 전투함 3척 선택, Esc로 해제 및 메뉴 열기, 수동 저장 후 전역 선택 화면 복귀, 재실행 후 수동 저장 불러오기와 Space 재개. 검증용 슬롯을 사용했다. |
| 실제 화면 | DX12 패키지에서 1600×900으로 [전역 선택](Command.png), [은하 전역도](Atlas.png), [첫 작전](Orbit.png)을 캡처했다. 입력 검사는 1440×810에서 진행했다. |

RTX 5070 12GB에서 기본 레이 트레이싱 지오메트리 예산 400MiB로 실행했을 때 약 577MiB를 요청해 첫 작전 목표 위에 경고가 표시됐다. 최초 시험에서 패키지의 Saved/Config/Windows/Engine.ini로 예산을 2560MiB로 늘렸다. 불러오기와 시간 재개 후 경고가 사라졌지만 종료 시 파일이 정리되어 재실행하면 기본값이 적용됐다. 이 PC용으로 같은 Windows 폴더에 `Solaris.cmd`를 만들었다. 1920×1080 창 모드와 `-OVTitlePanel=Campaign -ini:Engine:[SystemSettings]:r.RayTracing.ResidentGeometryMemoryPoolSizeInMB=2560`을 매번 지정한다. 직접 OrbitalVanguard.exe를 열면 기본 설정을 사용한다. 프로젝트 공통 기본값은 유지했다. 다른 GPU와 대규모 장기 교전에서의 적정값은 미측정이다. 타이틀 배경의 기존 선택 자산 SM_Custom_Planet, MI_Planet, MI_Clouds, MI_Atmosphere 누락 로그와 ControlRange의 구형 시험 배치 경고도 남아 있다.

## 남은 제작 범위

- 도입 8장 이후에는 자유 전역의 목표와 독립 전술전을 플레이할 수 있다. 3~5막 전체의 모든 경로를 이어서 수동 완주하지 않았다. 오메가는 별도 전장에 진입하며 베가·헬릭스 동시 진격과 비상 접안 연출은 후속 과제다.
- 전초기지와 방어 시설은 전략 슬롯으로 운영하고 요새는 기존 함체와 방호막을 사용한다. 셔틀은 가용 수량을 반영하며 개별 선체 배정은 후속 작업이다. 4장의 호위함 편성과 5장의 무손상 시 4초 정비 확인은 시험 규칙이다. 비상 수리함 추가 투입과 후반 습격 균형을 더 점검해야 한다.
- 장교 통신은 초상과 텍스트로 구현했다. 음성, 전체 분기 연출, 저사양 GPU 및 타 기기 테스트는 남아 있다. 독립 특이점 강습은 호위함과 방공함을 먼저 상대하는 경로와 직행 경로의 생존율을 비교해야 한다.

Solaris.cmd로 일반 저장용 1920×1080 전역 사령부 진입과 2560MiB 적용 로그, 화면에서의 경고 해소를 확인했다. 추가로 병렬 실행한 별도 오프스크린 설정 검사 프로세스는 화면 저장 후 종료 처리에 오래 머물러 해당 도구 프로세스만 종료했다. 한 번에 게임 한 개로 테스트하는 것을 권장한다.
