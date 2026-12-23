## 완료 · 기지 운영 4단계 재개 검증과 제출 · 2026-11-26

- 브랜치 `codex/phase1-playground` (시작 기준 로컬·원격 `5405851`, 기획 `work@d07deb5`). `85ff567`·`2d32185`·`4ff7f56`은 현재 이력에 포함됨을 확인했고, 기존 로컬 작업(`DefaultEngine.ini` 스테이징/미스테이징 변경, Shipping 패키징 도구·문서, 별도 HUD/프리뷰 수정)은 보존하며 기지 4단계 검사·문서 변경만 분리 제출했다.
- 과거 중단 기록의 복사본 자동 검사 5건 실패(`164/169`)는 복사본에 `docs/validation/PlayUIR2` 자료가 빠져 발생한 환경 차이로 확인됐으며, 이후 SSD 원본(`ca07e0f`)에서 C++ `170/170`·기지 회귀 PIE `110/110` 통과 이력이 존재한다.
- **이번 실행 결과 (SSD 원본 `I:/2026_2/GDD/A1`)**: Win64 Development Editor 빌드 성공, C++ 전체 자동 검사(`Automation RunTests OrbitalVanguard`, `-NullRHI`) **170/170 통과**(`succeeded=120`, `succeededWithWarnings=50`, `failed=0`), 기지 PIE `ValidateBaseStage4.py` **110/110**·`ValidateBaseStage3.py` **41/41**·`ValidateBaseTrial.py` **83/83** 통과. 1280×800 UI 인수 흐름 PIE **20/20 통과**(캡처 7장 시각 검수 포함)로 타이틀 진입→운영 편성 준비→정상 연구(`6000→5200`) vs 시험 즉시 해금(`5200` 유지)→초계함 건조(`5200→4750`)→출격·함대 선택→표준 도크 복귀·정박→시험 손상 20%→수리 `27`(`4750→4723`)→호환 무장 교체 `40`(`4723→4683`, 피해 `30→80`, 주기 `1.8→3.8초`, 보관 장비 1개)→재출항까지 **동일 Actor·동일 `BaseVesselId` 유지**와 공유 전장 `(3,0,0)` 차단→이동→같은 칸 15초 통로 예약을 재검증했다.
- **신규 Windows 패키지**: `I:/2026_2/GDD/OrbitalVanguardTests/BaseStage4Final/Windows/OrbitalVanguard.exe` (별도 사용자 데이터 `I:/2026_2/GDD/OrbitalVanguardTests/BaseStage4Final_UserData`, 1,078패키지 쿠킹, 바로 실행 배치 `I:/2026_2/GDD/PlayBaseStage4Final.bat`). DX11 1280×800 `BaseTrial` 단독 부팅 로그에서 치명 오류 0건·VFX 누락 경고 0건을 확인했다.
- **알려진 제한 및 미확인 항목**: 탑승 병력·함재기가 있는 운영 함선의 시험 저장 제한은 알려진 제약이며, 실제 접안·재출항 중 영웅·병력·함재기 상태는 정상 보존된다(`ValidateBaseStage4.py` 검증). 자동화 셸 창 격리로 신규 `BaseStage4Final` 독립 창에서의 물리 마우스·키보드 직접 조작, 전체 함종별 도크 통과, 인원 지원소·아카데미 실물 마우스 조작은 직접 미확인 상태다. [상세 실행·검증·제한](validation/BaseTrial4/README.md)
- **다음 재개 지점**: 기지 쉴드, 방어전, 도크 피격 비상 출항, 성계 간 수송, 캠페인 연동.

## Windows 배포본과 함체 표면 복원 · 2026-11-25

- 구현 및 원격 반영 `5405851`. 함선 15종과 함재기 1종의 4096² 원본 노멀 맵을 같은 UE 자산에 반입했다. 초계함은 기존 전용 재질을 사용한다. 함선 카드와 상세 화면에서 텍스처가 준비된 뒤 다시 촬영한다.
- UE 5.8 Win64 Development Editor 빌드 성공. 실제 D3D12/SM6 에디터에서 출격 준비 화면의 16종 카드와 보급수리함 대형 프리뷰를 캡처했다. 별도 신규 프로필의 게임에서 시네마틱 등급을 확인했다.
- Shipping용 재현 스크립트와 VC 런타임, DX11 호환 셰이더를 준비했다. 최종 배포 ZIP의 압축 해제 및 실제 플레이 검사 진행 중.

## 실습과 출격 준비 플레이테스트 수정 · 2026-11-25

- 개발 시작 `b6d138f`, 기획 `d07deb5`, 주요 구현 `36bf102`, 16종 직접 조종·포인터 회귀 `c526339`. 기본 설정 및 기지 4단계의 별도 변경은 로컬에 유지한다.
- 9개 실습 장에 구체적인 조작 순서·목표·시설 효과를 연결했다. 5장 함종 카드의 **직접 조종**, 7장 항공 보급·보충, 9장 강습선 회수는 실제 게임 상태를 확인한다. 빈 출격 편성과 실제 함체·선내도 기반 드래그 설계, 3종 진형, 일시정지 출격을 지원한다.
- 기존 숫자 부대 호출과의 충돌을 해결했다. **1·2·3**은 배속 및 재개, **Space**는 일시정지, **Alt+1·2·3**은 부대 호출이다. 무장 카드용 원본 모델 렌더 10종과 아군·적군 식별을 반영했다.
- [실행 안내·검증 결과·화면](validation/PracticeRevision/README.md). Win64 에디터·Windows 패키징 성공, C++ 자동 170/170, 실습 PIE 162/162, 출격 PIE 657/657, 기지 회귀 110/110, DX11 도면 포인터 검사 1/1. 1280×720·1920×1080 Windows 빌드에서 함선 설계와 출격을 직접 확인했다. 최종 배포 경로는 `../OrbitalVanguardTests/PracticeRevisionPlay/Windows/OrbitalVanguard.exe`이며 5장 함종 카드로 호위함을 배치했다.

## 최신 · 독립 시스템 실습과 함대전 출격 준비 · 2026-11-25

- SSD `I:/2026_2/GDD/A1`. 기획 `d07deb5`, 시작 `4ff7f56`, 실습 체크포인트 `1a8e4c5`, 출격 준비 `7b74b9b`, 최종 코드 `a730f8e`.
- 타이틀 **시스템 실습**에서 9개 장을 선택한다. **작전 개시 → 코스트 함대전**에서 맵·함선·장비·배치·영웅을 확정하고 출격한다.
- Editor 빌드와 Windows 패키징 성공. C++ 자동 169/169, 실습 PIE 104/104, 함대 준비 PIE 278/278, 기지 회귀 PIE 110/110. 패키지에서 소행성 혼성 함대와 블랙홀 49 대 50 출격을 직접 확인했다.
- [실행법·검증 결과·화면·남은 검증 범위](validation/PracticeAndSortie/README.md). 앞선 기지 4단계의 현지 변경은 보존했다. 아래의 이전 중단 기록은 해당 시점의 이력이다.

## 일시 중단 · 기지 운영 4단계 · 2026-11-25

사용자 요청으로 검증과 제출을 중단했다. 다음 명령을 받으면 SSD의 `I:/2026_2/GDD/A1`에서 재개한다.

- 브랜치 `codex/phase1-playground`, 시작 `a384d94`, 기획 `d07deb5`, 로컬 구현 `4ff7f56`. 중단 시 GitHub 직접 조회 결과는 `2d32185`. 마지막 구현 커밋과 동시 접안 추가 검사·안내 문서 변경은 아직 원격에 반영하지 않았다. 기존 사용자 변경인 DefaultEngine.ini와 미추적 Build/는 보존한다.
- SSD 원본의 Win64 Development Editor 빌드 성공(`../Stage4FinalSSD.log`). Windows 패키지 성공(`../Stage4VerifiedPackage.log`). 실행 파일은 `../OrbitalVanguardTests/BaseStage4Verified/Windows/OrbitalVanguard.exe`. 새 패키지의 기지 시험장은 운영 편성과 기지공학 II를 준비하고 일시정지했다.
- 실제 마우스로 연구, 초계함 건조, 출항, 복귀·접안, 20% 손상 수리(일반 자원 27), 무장 교체와 재출항을 확인했다. 저장 파일도 다시 열었다. 최종 패키지에서는 무료 연구(자원 6000/1000/100 유지), 함대 화면 왕복과 1280×800 복귀·접안 버튼을 확인했다.
- 새 4단계 PIE 110/110(`../Stage4Combined/Saved/Validation/BaseTrial4/PIE.json`), 기존 3단계 41/41, 기지 시험장 회귀 83/83. 동시 접안 두 척의 실제 정박 위치, 같은 함선 ID, 영웅 1명·병력 4명·함재기 4기의 접안과 재출항을 검사했다.
- 전체 자동 검사 첫 실행은 169/169. 최종 구현 복사본 재실행은 164/169로, 저장소 docs/validation/PlayUIR2에서 읽는 충돌 검사 자료가 복사본에 없어 기존 5개 검사가 실패했다. 자료를 가진 SSD 원본의 재검사는 사용자 요청으로 도중 중단했다. 최종 원본 자동 검사 결과는 미확정이다.
- 재개 순서: 로컬 상태와 원격 SHA 재확인 → SSD 원본 프로젝트에서 `Automation RunTests OrbitalVanguard` 전체 재실행 → 결과 JSON과 PIE 증거 정리 → BaseTrial4/README.md의 패키지 경로·지원소 설명과 WORK_STATUS.md 갱신 → 관련 검사·기록만 커밋하고 코드 브랜치 푸시 및 원격 일치 확인. 탑승 병력 또는 함재기를 보유한 운영 함선의 시험 저장 제한은 알려진 제약으로 남긴다.

## 현재 · 기지 운영 4단계

시작 코드 `a384d94`, 기획 `d07deb5`. 연구·건조·접안·수리·무장 교체·재출항과 운영 저장 2판을 개발했다. Win64 Development Editor 빌드 성공. 시험장 실측 결과와 재개 위치는 [기지 운영 기록](validation/BaseTrial4/README.md)에 갱신한다.

## 완료 이력 · SSD 기지 접합과 독립 창

외장 SSD의 A1에서 시작 코드 `92ec23e` 이후 기지 모듈 13종의 실제 메시 소켓 20개·팔각 어댑터와 네 개의 독립 창을 적용했다. Win64 에디터 빌드와 기지 자동 2/2·3단계 PIE 41/41·공유 전장 PIE 83/83, 회전 접합 80/80·초계함 왕복 공간 24/24 통과. 1280×800 독립 플레이 창에서 마우스 이동·크기·핀·최소화·닫기와 네 창 동시 열기를 확인했다. 다음 운영 단계는 조선 주문과 함선의 접안·출격이다. 변경 패키지 재생성은 별도 검증 대상이다. [검증·재현·접합 사진](validation/BasePorts/README.md)

## 완료 이력 · 기지 건설 3단계

기획 `91a15db`, 시작 코드 `85ff567`. D의 A1 원본 일치 확인 후 19종·코어·창고·철거·연결망·저장을 통합했다. D에서 Win64 Development Editor·Game 빌드 성공. 자동 168/168, 재접합 수정 뒤 신규 PIE 41/41. 기존 PIE 회귀 83/83. SSD 제출 bf60b47에서 Win64 DX11 패키지를 만들고 실제 마우스·키보드로 임무 진입, 통로 회전·예약, 저장·복원, 함대 왕복, 창고 자동 연결을 확인했다. 원본 외형 13종을 별도 접합 검증 상태로 반입했다. [실행 안내](BASE_TRIAL3_GUIDE.md) · [3단계 검증과 재개](validation/BaseTrial3/README.md).

## 완료 이력 · 기지 건설 시험장 공유 전장

기획 `40bba6e`, 시작 코드 `eb5b99f`, 구현 `57edbba`. 기지와 함대가 카메라를 공유하며 선체가 겹치면 배치와 공사가 대기한다. 6종 원본 근거리 모델, 무료 시험 건설, 단계별 조립 표현을 적용했다. 에디터·게임 타깃 빌드, 전체 자동 167개, PIE 83개 통과. Win64 DX11 패키지에서 실제 마우스로 함명 경고 → 초계함 이동 → 같은 칸 통로 건설을 확인했다. [조작법](BASE_BUILD_CHECKPOINT.md) · [검증과 화면](validation/BaseSharedField/README.md). 다음 운영 단계는 소형함 조선 주문과 실제 접안이다.

## 완료 이력 · 기지 건설 2단계

기획 `40bba6e`, 시작 `08fbd9d`. 시간·고도 입력과 허브 단면을 교정하고 조선소·표준 도크에 원본 메시, 통로 연결면, 50m 출입 여유와 외곽 경로 판정을 연결했다. [조작법](BASE_BUILD_CHECKPOINT.md) · [소켓·출입로·배포 검증](validation/BaseTrial2/README.md). 다음 운영 작업은 소형함 조선 주문과 도크 실제 접안이다.

## 1단계 완료 이력 · 기지 건설 시험장 1단계

개발 시작 c24ab8a, 기획 40bba6e. 초기 건설 브랜치 175ecb4를 병합한 커밋은 7fe5037이다. 독립 임무, 네 원본 모듈, 25m 건설·환불과 함대 전환을 연결했다. 실행 방법은 [시험장 안내](BASE_BUILD_CHECKPOINT.md), 빌드·자동·PIE·실제 입력은 [검증 기록](validation/BaseTrial/README.md)에 있다. 다음 모델 단계는 사용자 포트 표기가 제공될 때 현장 측정 소켓과 대조하는 일이다.

## 이전 · 제공전 분산·비행 연출·외부 무장 수리·선미 엔진 · 2026-11-24

시작 코드 `5497d6f`. 제공전에서 적기당 추격기를 최대 세 기로 제한하고 후방·측면으로 사선을 나눴다. 공중전 탄의 기체 명중 배율은 1.8인 시험값이다. 근접 모형·추진 흔적, 편대 방향과 수량, 원거리 세력별 합산 표식, 실제 명중 시 쉴드 파문·선체 불꽃을 사용한다. 보급수리함은 재료를 지불해 손상·파괴된 무장까지 복원한다. 자가 수리는 내부 시설에 한한다. 신규 함선의 필수 엔진은 선미 고정 슬롯을 쓰고 함교는 그 앞에 둔다.

**실측**. 200코스트 함대전 양측 항모에서 80기씩 출격시켰다. 아군은 제공전, 적은 기본 임무로 두고 다른 시스템을 정지시킨 뒤 함재기 시계만 0.05초씩 진행했다. 시작 거리 200/220/240m에서 표적당 최대 추격기는 세 경우 모두 80→3기, 40초 적기 손실은 2→73/64/61기였다. 첫 적기 손실은 이전 1초, 변경 후 각각 4.5/7/3.5초였다. 격추된 기체의 첫 표적 배정부터 손실까지 중앙값은 13/13.5/17.5초(0.5초 간격 표본)였다. 전체 편대 생존율과 임무 승패는 이 항공전 실험의 지표에 포함하지 않았다. [이전 측정](validation/FighterScreen/FighterScreen_before.json) · [이후 측정](validation/FighterScreen/FighterScreen_after.json) · [근접 렌더](validation/FighterScreen/FighterScreen_near.png) · [전체 보기](validation/FighterScreen/FighterScreen_far.png)

재현은 `Tools/MeasureFighterScreen.py`를 에디터 `-ExecCmds="py <절대 경로>"`로 실행한다. 수리 단계·재료·재건 완료 시점은 자동 검사 `Development.FacilityDamageControl`, 200코스트 실제 슬롯과 강습 회귀는 `Tools/ValidateFleetWingOrders.py`가 확인한다. [플레이 조작](PLAY_SCENARIOS_GUIDE.md)

최종 Win64 Development Editor 빌드 성공. 프로젝트 자동 검사 166개 통과(경고 포함 50개). 200코스트 PIE 등 95개 항목에서 양측 24척의 선미 엔진·후방 함교, 제공전과 포드·강습선 회귀를 확인했다. 1280×720 DX11 별도 게임 렌더의 근접·원거리 캡처를 확인했다. 명령은 게임 API로 실행했으며 이번에 마우스로 재현하거나 패키지를 새로 만들지는 않았다. [개별 검사](validation/FighterScreen/ScenarioChecks.json)

## 이전 · 강습선 내구도·발사 확인·함재기 제공전 · 2026-11-24

시작 코드 `79b7645`. 강습선은 백터급 선체 21,252·방향별 장갑(기본 520, 정면 1,040)을 사용한다. 강습선 쉴드 6,336과 개인 포드 HP 160을 유지한다. 새 기본 배치의 함교는 단층 함선에서는 선미에, 다층 함선에서는 뒤쪽 구획에 놓인다. 포드 탑승창에 적 쉴드와 개인별 순서를 표시하고, 강습선 접안이 중단되면 함교·쉴드 사유를 표시한다. 항모에 제공전 토글을 추가했다. 미사일 비행 모형을 1.5배 확대하고 함선 상세와 카드의 첫 구도를 통일했다.

동일 시드 260112, 중심 거리 175m에서 적 구축전함 집중사격 중 이송 인원이 이전 0/8명에서 8/8명으로 바뀌었다. 첫 진입은 전투 시각 11.87초, 비행 중 최저 선체는 15,328이었다. 선체·장갑과 함교 위치를 함께 바꾼 결과다. 적 쉴드 활성 대조군은 0/8명이다. Win64 Development Editor 빌드, 프로젝트 자동 검사 166개, 200코스트 PIE 검사를 수행했다. 별도 게임 창에서 마우스로 강습선 상세를 열고 모델과 수치를 확인했다. 포드 확인과 제공전은 게임 API로 검증했다. [조작 안내](PLAY_SCENARIOS_GUIDE.md) · [검사 결과](validation/FleetWingOrders/Checks.json) · [수송 실측](validation/FleetWingOrders/Boarding.json)

재현은 프로젝트의 `Tools/ValidateFleetWingOrders.py`를 D3D11 에디터의 `-ExecCmds="py <스크립트 절대 경로>"`로 실행한다. 수송 실측에는 `Tools/MeasureFleet200Boarding.py -OVTag=afterWing -OVCases=closefocusedshuttlehero,closeshieldshuttlehero,closeshuttlehero -OVSeeds=260112 -OVSeconds=110`의 스크립트와 에디터 실행 인자를 사용한다. 다음 플레이 검토 대상은 여러 시드의 강습선 생환율과 편대 거리별 표식·발사·명중 연출이다. 새 연출은 제안 단계다.

## 이전 · 200코스트 영웅 강습 실측 · 2026-11-24

기준 코드 `87d014b`, 측정 도구 `bb7d2cf`. Win64 Development Editor 빌드 성공. 실제 200코스트 함대전과 통제 조건을 합쳐 PIE 53사례를 실행했다. 기본 편성 장기 대조에서 강습 보류 시 두 번 패배했고, 영웅 4명·일반병 4명 포드 강습 시 한 번 승리, 한 번은 900초까지 교전했다. 방공함 호위 시험에서 기본 HP 160 포드 24기 중 23기가 진입했다. 강습선은 집중사격으로 함교를 잃으면 선체가 남아 있어도 접근이 멈췄다. [측정 조건·재현·밸런스 판단](validation/Fleet200Boarding/README.md) · [개별 결과](validation/Fleet200Boarding/Results.json)

다음 검토 후보는 함교 정지 시 강습선 접근 중단 사유 표시, 개인 포드 출발 순서와 쉴드 경고다. 정식 내구도는 현행을 유지했다. 사용자 직접 입력과 패키지 검증은 이번 측정 범위 밖이다.

## 이전 · 소형함 격납고와 선내 강습 지휘 · 2026-11-24

시작 코드 `e2f8003`, 기획 `6fb4ae9`. 격납고와 승하선 연결 `47a3a3e`, 모함 동행·세 경로의 팀별 귀환 `ebec3d5`. 포드 발사와 강습선 출격은 선내 지휘에서 선택한 인원으로 지시한다. 200코스트 함대전의 무장 구축전함에는 외부 초계함·보급수리함을 실을 빈 소형함 격납고가 있다.

패키지에서 마우스로 강습선 카드·상세·출격·전장 선택·재수납을 확인했다. 같은 화면에서 강습 수단 팝업이 뒤의 격납고 탭과 겹칠 때 클릭이 새는 현상을 재현했다. 검증 코드 `539a3bf`에서 같은 위치의 포드 선택, 적함 지정, 실제 발사실 도착 후 확인 클릭과 A팀 출발을 패키지에서 재검증했다. Win64 에디터·패키징 성공. 프로젝트 자동 검사 166개 통과(경고 포함 50개), 에디터 플레이 검사 격납고 58개·강습 경로 84개·영웅 시험장 157개·선내 카드 17개 통과. [실행 결과와 검증 범위](validation/ShipOperations/Results.json). [조작 안내](HERO_ARENA_GUIDE.md) · [일반 함대에서 수납하는 방법](PLAY_SCENARIOS_GUIDE.md)

## 이전 · 실제 게임 및 Windows 패키지 UI 서체 통합 · 2026-11-24

시작 코드 `48963d0`. 한글 본문·강조, 영문 로고, 수치, 짧은 통신에 정적 TTF 5종을 연결했다. Canvas HUD와 UMG가 같은 역할 설정을 사용한다. 영웅 원화·명령 및 전투 수치는 기존 데이터를 사용한다.

Win64 Development Editor 빌드, 글꼴 자동화 및 Windows Development 패키징 성공. 이전 쿠킹 결과의 맑은 고딕 페이로드를 발견해 새로 쿠킹했다. 최종 패키지에서 글꼴 5개의 원본 TTF 바이트와 별도 배포 고지를 대조했다. [사용·교체 방법](UI_TYPOGRAPHY.md) · [검사 기록](validation/Typography/Results.json). 직접 입력과 다른 GPU·운영체제에서의 플레이 검수는 남아 있다.

## 이전 · 영웅 34명 원화 적용 · 2026-11-24

시작 코드 `13e7a12`, 원화 `codex/model-assets@e9ac199`. 고유 30명과 일반형 4명에 전신·초상·선내 SD를 연결했다. 이리스의 기존 원화와 가공본을 보존했다. 주요 변경은 `Roster.json`, `Content/UI/Heroes`, 영웅 정의의 읽기 전용 텍스처 조회, 준비·반입 스크립트와 영웅 시험장 검사다.

Win64 에디터·Windows 패키지 빌드 성공. 최종 패키지 102개 경로 대조, 영웅 시험장 157개·선내 카드 17개 통과. 직접 마우스 검사는 이번에 수행하지 않았다. 다음 검토는 실제 시험장에서 작은 창으로 여러 고유 영웅을 한 방에 모아 축소 상태의 식별성을 확인하는 것이다. [실행 안내](HERO_ARENA_GUIDE.md) · [화면과 검사 결과](validation/HeroRosterArt/README.md)

## 이전 · 선내 지도와 가로 인원 카드 · 2026-11-24

기준 코드 `d17679b`. 선내 지도를 창 상단 전체로 확장하고, 명령 아래의 두 줄 카드에 팀 필터와 가로 슬라이더를 연결했다. 개별 카드 클릭은 층 전환과 단독 선택, Shift 클릭은 복수 선택이다. 지도에서는 관측된 생존 일반병을 같은 방·분대 단위로 묶는다. 선내 UI와 입력 경로를 변경했고, 운송 및 전투 판정은 기존 시스템을 사용한다.

[실행·조작 안내](HERO_ARENA_GUIDE.md) · [실제 렌더 및 검사](validation/InteriorCards/README.md). 다음 플레이 검토는 소형 창에서 여러 방에 흩어진 부상병을 카드로 찾아 철수시키는 동선이다.

## 이전 · 영웅 시험장 팀 직접 편성 · 2026-11-24

영웅 시험장 임무 창에서 **팀 편성**을 누른다. 영웅 개인과 일반병 4인 분대를 A팀·B팀·예비에 배치한다. 팀당 최대 12명·영웅 4명이며 한 목표의 두 팀은 30게임초 간격으로 출발한다. 팀별 진입층은 적함 선내 지도에서 확인하고, 결산에는 진입 전·선내 교전·철수 중의 전사와 구조 대기가 남는다. 진입 알림은 출발팀별, 인명 손실은 개인별로 기록한다.

시작 코드 `e64a8a9`, 검증 코드 `a5f6f4b`, 기획 `6fb4ae9`. 새 실행본과 재현 방법은 [시험장 안내](HERO_ARENA_GUIDE.md), 빌드·회귀·직접 조작 범위와 실측은 [검증 기록](validation/HeroFormation/README.md)에 있다. 다음 플레이 검토는 서로 다른 편성과 진입층을 골라 손실 원인을 비교하는 것이다. 포로 교환과 구조 캠페인은 후속 범위다.

## 이전 기록 · 구축전함 두 강습팀 시험장 · 2026-11-24

작업 브랜치 `codex/phase1-playground`, 시작 `6cf6157`, 강습 구현 `395af72`, 이동 상태 표시 `9ebb947`, 기획 `6fb4ae9`. 시험함의 상주 10명 특례와 실제 팀 정원을 분리했다. 부대는 목표별 최대 두 팀이며, 포드와 강습선이 같은 30게임초 출발 간격을 사용한다. 다른 목표에 세 번째 활동 팀을 유지하는 경우도 검사한다. 아군 일반병 24명과 코어·함교·생명유지실 일반 수비병 각 4명이 개인 단위로 싸운다. 시험장 적 영웅은 일반형 G01~G04만 사용한다.

실행은 **영웅 전투 시험장 → 편성 → 침투 방식 → 팀별 출발 → 지휘/철수**. 동일 편성 한 사례의 실제 진입은 세 방식 모두 24명, 실제 생환은 포드 24명·강습선 15명·혼합 15명이었다. 귀환 결산이 모함 하선보다 먼저 뜨는 경우와 아래쪽 출발 버튼에서 전장 선택이 발생하는 경우를 수정했다. 당시 제안한 팀 편성과 팀별 진입·손실 표시는 상단의 후속 작업에서 구현했다. 포로 교환·구조 캠페인은 후속 범위다. [실행 안내](HERO_ARENA_GUIDE.md) · [검증 기록](validation/HeroArenaTeams/README.md)

## 이전 검증 · 영웅 시험장과 개별 영웅 · 2026-11-24

기획 `6fb4ae9`, 시작 `cd3d24c`, 시험장 `188f5f7`, 게임 코드 `550850a`, 패키징·승리 검사 `8844ec3`. 구축전함 1대1에 각각 영웅 10명, 원 포드 강습·수호·철수·함교 점령이 가능하다. 고유 영웅 30명과 일반형 4종을 등록했다. 이리스에게 전신·초상·선내 SD를 적용했다. 다른 33종은 역할별 대체 표시를 사용한다.

빌드와 Windows 독립 실행 성공. C++ 163개 통과(50개 경고), 시험장 PIE 42개 통과. 실게임 마우스로 이리스 배치와 원화 상세 창을 확인했다. 초기에 발견한 패키지 함체 누락, 정원 10/4, 철수 결산 누락, 교전 중 공작자의 제압 처리 오류를 수정했다. [게임 실행·조작](HERO_ARENA_GUIDE.md) · [실제 검사와 재현](validation/HeroArena/현장검증.md) · [34종별 근거](validation/HeroArena/status.md).

다음 작업은 새 캐릭터 원화가 주어지면 해당 정의 ID에 연결하고, 개별 검증 표에서 한 효과만 확인한 영웅부터 두 번째 효과의 최종 피해·운용 결과를 같은 시드로 비교하는 것이다. M05의 시설 운영 인원은 시설별 집계이며 선내 일반 병력과 구분한다. 현재 별도 개인 표적으로 생성하지 않는다. 에디터 PIE의 스카이돔 범위 경고는 별도 시각 회귀 점검 대상으로 남는다.

## 당시 · 영웅 정의·원화·실전 시험장

시작 cd3d24c, 시험장 188f5f7, 기획 6fb4ae9. 34종 편성 및 실제 포드 진입, 이리스의 3종 이미지와 선내 교전을 구현했다. 직접 마우스 편성·강습·철수 확인. 시험장에서 10명이 원 포드로 돌아오는 경로와 세 배속 비교를 포함해 PIE 37항목 통과. [실행 안내](HERO_ARENA_GUIDE.md) · [개별 효과와 남은 검사](validation/HeroArena/status.md). [현장 검증·재현법](validation/HeroArena/현장검증.md). 157개 C++ 회귀 통과 후 구버전 명단 이관과 추가 고유 효과의 독립 검사를 더했다. 다음은 추가 검사의 최종 재실행과 DX11 패키지 부팅 확인이다.

### 이전 시점의 작업 기록

## 당시 · 영웅 전용 시험장

기획 6fb4ae9, 개발 시작 cd3d24c. 임무 목록의 **영웅 전투 시험장**에서 후보 변경 → 1명 배치 또는 빈자리 채우기 → 강습 시작. 선내 지도에서 적 함교 점령을 지시한다. 양측 구축전함 한 척씩, 공격·요격 무장 0개와 쉴드 용량 0. 개인 포드와 실제 선내 교전을 사용한다. 보유 영웅을 선택하면 시험용 사본을 사용하고 장면 이탈 시 기존 명단을 돌려준다. 일반 시나리오의 함선당 4명 제한은 유지한다.

에디터 빌드 성공. Tools/ValidateHeroArena.py에서 양측 10명, 포드 10기, 10명 진입·목표 접수, 실제 명중과 Fleet50 전환 후 무장 복원을 확인했다. [검사 기록](validation/HeroArena/arena.json). 직접 입력은 별도 확인 대상이다. 다음 작업은 고유 정의 30종과 일반 4종, 이리스 원화 연결 및 고유 효과다.

### 이전 완료 이력

## 현재 · 선택 함선 미사일 경고, 통과 후 자폭, 레이더 지원

구현 a717492, 시작 86965af. 선택한 각 아군의 위치·속도·선체 방향과 미사일 예상 경로를 비교해 위험 경로를 강조하고 가장 이른 최근접 시간을 표시한다. 일반·유도 미사일이 착탄 예정점을 빗나가면 남은 직진 구간의 끝에서 한 번 공중 폭발한다. 통과 전 명중·요격과 비행 중 실제 충돌은 기존 처리 경로를 쓴다. 자폭에는 범위 피해가 없다.

레이더 탐지 지원은 원래 무장의 물리 사거리까지 교전을 허용한다. 교정 함체의 시설 조회에 옛 60m 기본값이 남아 있었고, 교정 시험장 등록 경로가 레이더함 특화를 항상 꺼 두던 문제를 수정했다. 300코스트전 실제 전략미사일함과 레이더함을 분리 배치해 1,540m 지원 발사, 1,700m 탐지 유지·발사 차단, 레이더 시설 파괴 후 탐지 상실을 검사했다. [PIE 결과](validation/RadarMissilePass/radar.json)

Win64 Development Editor 빌드 성공. 자동 검사 154개 통과(경고 포함 50개), 기존 난이도 교전 6사례 및 적 영웅 강습 회귀도 통과했다. [자동 검사 요약](validation/RadarMissilePass/tests.json). 일반·유도탄 실발사 후 경로를 비우고 최근접 예측, 2.95초 생존, 3초 후 제거, 중복 이벤트·피해 없음을 확인했다. 별도 DX11 플레이 창에서 선택 초계함에 **미사일 최근접 3.2초**가 표시됐으며, 다른 프레임에서 통과 후 **3.00056 게임 초**에 비행 목록에서 제거된 미사일의 폭발 표시를 확인했다. 화면 선택은 PIE API로 수행했다. [경고 화면](validation/RadarMissilePass/incoming.png) · [공중 폭발](validation/RadarMissilePass/airburst.png) · [실행 측정](validation/RadarMissilePass/burst.json). 재현은 자동 검사 OrbitalVanguard.Combat.EvadedMissileFuseAndClosestApproach와 Tools/ValidateRadarSupport.py로 가능하다.

### 다음 기획 · 영웅 전투 시험장

사용자 지정 범위는 기존 강습 임무와 별도로 구축전함 두 척을 쓰는 10 대 10 영웅 전투다. 이 장면의 구축전함만 공격 무장·요격·쉴드를 끄고, 양측 각 10명을 편성한다. 플레이어가 보유 영웅을 고르거나 시험 영웅을 생성해 배치할 수 있어야 한다. 15명의 고유 영웅과 개별 초상은 다음 단계의 제작 대상이다.

다음 회의 제안은 ① 접안 상태에서 시작해 선내 이동과 교전부터 시험 ② 같은 원형을 양측에 하나씩 배치하는 대칭 시험을 허용하되 실행 개체·HP·쿨타임은 별도로 관리 ③ 근접·원거리·지원·지휘 네 역할에 각각 4·4·4·3명 후보 배정이다. 각 영웅에 고유 행동, 상대가 대응할 방법, 화면에서 알아볼 표식 한 가지를 먼저 정하고 초상을 제작한다. 생성 영웅과 함선당 10명 예외는 시험 세션에 한정하는 안이다. 이 장면·인물·이미지는 아직 구현하지 않았다.

## 이전 작업 · 미사일 비행 경로와 시나리오 지휘 난이도

시작 코드 `cf5464f`, 검증한 구현 `55d540f`. 전장의 임무 목록과 임무 카드 선택 화면에서 출격 난이도를 바꿀 수 있다. 보통·어려움은 손상 표적을 고려하고, 어려움은 비활성 쉴드도 고려한다. 쉬움/보통/어려움의 상황 확인 간격은 게임 시간 4/0.95/0.45초다. 보통과 어려움의 회피 예측 시간은 3.1초와 5초다. 이 값은 시험 조정값이다. 이동 자동이 켜진 아군도 어려움 회피를 사용한다. 난이도별 공격력·내구·미사일 속도 보정은 없다.

발사체 인스턴스 검사에서 StandardMissile/SM_Source와 AntiShipMissile/SM_Source를 각각 확인했다. 일반탄의 고정 곡선과 유도탄의 제한 선회를 이용해 남은 길을 표시한다. 발사 허가 때에는 현재 아군의 경로 점유를 검사하고 실제 충돌은 비행 중 게임 위치로 판정한다. 유도탄의 점선은 현재 표적 위치에서 예측한 항로다.

Win64 Development Editor 빌드 성공. C++ 자동 검사 153개 통과(경고 포함 49개), 기존 함대 PIE 검사 97개 통과. 300코스트 출격 편성에서 세 개의 교전 쌍을 분리하고 시드 260112, 20초, 전략미사일 27발의 동일 일제 사격으로 비교했다. 적 초계함 피격 수는 260m에서 쉬움/보통/어려움 11/0/0, 440m에서 21/13/12였다. 초기 후보의 보통 260m 피격은 23발이었다. 함체 월드 크기와 접근 평면의 옆 방향을 반영해 회피를 조정했다. 전체 함대 승률이나 장시간 성능 측정은 후속이다.

적 세력의 실제 영웅 15명 중 11명의 보직 활성과 4명의 방어 명령을 확인했다. 별도 강습 검사에서 쉴드가 활성인 동안 포드 발사 0기, 외부 피격으로 쉴드를 내린 후 AI가 1기를 발사했고 실제 도착 후 함교 점령 명령이 발생했다. 렌더 창에서 곡선 점선도 확인했다. 실물 마우스 입력 및 최종 나포까지는 이번 검사의 범위 밖이다.

재현은 에디터의 `Tools/ValidateScenarioCommandAI.py`, `Tools/ValidatePlayScenarioFleets.py`, 자동 검사 `Automation RunTests OrbitalVanguard`를 사용한다. [교정 전](validation/ScenarioCommandAI/volley_before.json) · [최종 실측과 에셋 경로](validation/ScenarioCommandAI/volley.json) · [회귀 결과](validation/ScenarioCommandAI/regression.json) · [플레이 안내](PLAY_SCENARIOS_GUIDE.md)

다음 플레이 점검은 다수 살보가 겹칠 때 선택 함선으로 향하는 경로의 식별성과 여러 시드에서의 임무 승률·영웅 손실률이다.

## 이전 작업 · 2026-11-23 선택 함대의 영웅과 대함 미사일 표시

시작 코드 `3f22088`. 함대 카드는 실제 승선 인원을 표시한다. 전략미사일함의 명령창과 상세창은 전용 장착점 정의를 읽어 대함 미사일을 구분한다. 변경 파일은 OVHUDPlay.cpp, OVHUD.cpp/.h, OVShipLayout.h, OVCombatSubsystem.cpp와 플레이 안내다.

Win64 Development Editor 빌드 성공. 새 빌드로 300코스트전을 시작해 아군 전략 미사일함 11을 선택했다. 일시정지·실제 승선 영웅 4명·대함 미사일 T3를 실행 상태에서 확인했고, 별도 플레이 창 캡처에서 ★ 4/4와 표적 지정 안내를 확인했다. 이번 화면 검사는 API로 함선을 선택했다. 물리 입력과 전체 자동 검사는 이번에 재실행하지 않았다. 로컬 증거는 프로젝트의 Saved/Logs/FleetBadgeBuild.log 및 Saved/Validation/SelectedFleetPreview/에 있다. 직접 확인은 [플레이 안내](PLAY_SCENARIOS_GUIDE.md)의 Shift 선택과 출격 영웅 항목부터 진행한다.

## 이전 작업 · 2026-11-23 함대 다중 선택과 시나리오 영웅 배치

시작 코드 `579f1e1`. Shift 클릭은 선체·이름표·선택 카드를 통해 아군 한 척씩 추가하거나 해제한다. 이름표와 카드에서 Shift가 무시되는 경로, Shift로 빈 공간을 눌렀을 때 기존 선택이 지워지는 문제를 수정했다.

시나리오 출격 영웅은 세력별 20코스트당 1명(올림), 최대 15명으로 설정했다. 강습선부터 한 척당 4명씩 채우고 이후 큰 체급부터 배치한다. 동일 체급은 편성 순서다. 공습 증원은 한 차례 편성이 끝난 뒤, 자유 배치는 교전 시작 시 배치한다. 발급을 따로 집계해 재개에 따른 무료 부활을 막는다. 기존 일반 영웅 명단의 전투 중 변경 제한은 유지한다. 300코스트전은 양측의 대형 항모 한 척을 전략미사일함으로 교체했다. 초대형 항공순양함이 40기를 운용한다.

Win64 Development Editor 빌드 성공. C++ 자동 152/152, 실제 PIE 함대 검사 97/97, 명령 HUD 검사 24/24 통과. C++에서는 좌·우 Shift 키 이벤트를 보내 이름표와 선택 카드 명령의 추가·해제를 확인했다. Windows 도구는 Shift를 누른 채 마우스를 클릭하는 입력을 지원하지 않아 이 동작의 실제 장치 입력은 미검증이다. 재현은 `Automation RunTests OrbitalVanguard`와 에디터의 `Tools/ValidatePlayScenarioFleets.py`, `Tools/VerifyFleetCommandHUD.py`를 사용한다. [검사 결과](validation/ScenarioHeroDeployment/results.json) · [조작 안내](PLAY_SCENARIOS_GUIDE.md)

다음 플레이 점검은 전략미사일함의 전용탄이 명령창에서 눈에 띄는지, 선택 카드만 보고 영웅 승선함을 구별할 수 있는지, 50코스트전에서도 지휘 역할을 체험할 필요가 있는지다.

## 이전 작업 · 2026-11-23 수리·정찰·시설 경보·함대 배치

개발 브랜치 `codex/phase1-playground`, 시작 `3620185`. 보급수리함은 선체가 온전해도 손상된 아군 시설을 복구한다. 자가 수리는 실제 승무원을 차출하고 자체 화물을 소비한다. 시설 파괴 경보는 확인할 때까지 남고 클릭하면 해당 층과 슬롯을 연다. 레이더함의 정찰은 관측 시점의 층별 정보를 보존한다. 함대전은 양측 최전방이 최장 사거리 밖에서 시작한다.

UE 5.8.4 Win64 Development Editor 빌드 성공. 프로젝트 자동 검사 151/151 통과. 신규 검사에서 유상 시설 재건, 수리반 해제·인원 보존, 속도와 자원당 복구량 각각 30%, 정찰 기록 고정·재충전·재밍을 확인했다. 기존 한국어 엔진 초기 자체 검사 메시지 15건은 별도다. PIE 20개 항목에서 5개 편성의 시작 거리와 정찰·경보 경로를 확인했다. 별도 플레이 창에서 실제 마우스로 시설 경보를 눌러 전함 10의 1층 엔진을 여는 것도 확인했다.

재현은 UE 출력 로그에서 `py <프로젝트>/Tools/VerifyDamageControl.py`, 자동 검사는 `Automation RunTests OrbitalVanguard`다. 프로젝트 `Saved/Logs/DamageControlFinalBuild.log`, `DamageControlFinalAuto.log`, `DamageControlFinalPIE.log`에 실행 결과가 있다. 다음 플레이 점검은 200코스트전에서 수리함의 재료 소모량과 전투당 정찰 사용 횟수를 기록해 300초 충전의 적정성을 평가하는 것이다.

[조작과 우선순위](PLAY_SCENARIOS_GUIDE.md) · [PIE와 실제 마우스 경보 검사](validation/DamageControl/pie.json) · [기존 함대 명령 24건과 시나리오 70건 통과](validation/DamageControl/regression.json)

## 이전 작업 · 2026-11-23 진형과 함재기 보충

개발 `codex/phase1-playground`, 시작 `6b0959d`, 구현 `d1624c6`·`2d70797`, 확인한 기획 `6d32a1f`. 균형 전열·항모 호위·수송 호위, 초계함 단일 함포 2문과 쉴드, Fleet50 방공함, 함재기 사거리 100m, 유상 병렬 생산과 집결 일제 출격을 적용했다. 실행 안내는 [시나리오 가이드](PLAY_SCENARIOS_GUIDE.md)에 있다.

- UE 5.8.4 Win64 Development Editor 빌드와 C++ 149/149, 함대 PIE API 70/70, HUD API·렌더 15/15 통과. 실제 마우스·키보드 입력은 미검증이다.
- 시드 126·127·128의 격납고 2개/4개 교전에서 1척·3척의 방공 성공과 2척 방어 실패를 확인했다. 개별 잔여 선체와 공격·요격 수, 스크린샷, 재실행 명령은 [검증 기록](validation/WingDoctrine_20261123/README.md)에 있다.
- 관련 파일은 `OVFormation`, `OVController`, `OVShip`, `OVCalibration`, `OVCarrierSubsystem`, `OVLogisticsSubsystem`, `OVShipSystemsComponent`, `OVPlayScenarioSubsystem`, `OVDevelopmentSubsystem`, `OVHUD` 계열, `OVCarrierTests`·`OVD126SyncTests` 및 Tools의 함대·HUD 검사다. PD 무장 수치와 기존 검증 자료를 보존했다.
- 다음 직접 확인은 200코스트 임무에서 진형 미리보기·적용, 항모의 수동 출격·자동 재개·항공 보급이다. 전체 캠페인 밸런스와 대규모 성능 측정은 이 검증 범위 밖이다.

## 2026-11-23 · HUD 해상도와 선택 함대 이름

기준은 개발 브랜치 `6b0959d`다. Windows 게임의 고해상도 표시를 켜고 전장 HUD 글리프를 최종 표시 크기로 그린다. 함선·무장 상세 미리보기는 표시 영역의 픽셀 폭에 맞춰 크기를 갱신하며 긴 축의 상한은 4,096픽셀이다. 선택 카드의 함종별 초상은 384픽셀 원본과 축소 단계 이미지를 캐시한다. 함명과 번호는 카드 아래, 도약 표시는 그림 위에 둔다. 좁은 창에서는 열 수를 줄이고 페이지를 넘긴다.

- UE 5.8.4 Win64 Development Editor 빌드 성공, 프로젝트 자동 143/143. DX11 별도 PIE 창에서 960×540·UI 150%(32개), 1920×1080·100%(29개), 2560×1440·125%(29개) 통과. 아군 10척 전체 선택과 전 페이지 이름·카드 입력 영역·선택 해제, 확대된 상세창의 실제 렌더 타깃 폭을 검사했다. 같은 1080p 장면의 보정 전후를 원본 크기로 잘라 비교했다. 수동 입력·패키징 배포본·다른 Windows DPI 모니터 간 이동은 미검증이다. 한국어 엔진 시작 자체 검사 출력은 기존 기록대로 별도다.
- 주요 변경은 `DefaultEngine.ini`, `OVHUD`, `OVHUDPlay`, `OVShipPreview`와 `Tools/VerifyFleetRosterDisplay.py`다. 재현은 ControlRange 에디터 출력 로그에서 `py <프로젝트>/Tools/VerifyFleetRosterDisplay.py`. 화면과 배율은 환경변수 `OV_ROSTER_SIZE`, `OV_ROSTER_SCALE`을 사용한다. 로그는 `Saved/Logs/FleetRosterBuild.log`, `FleetRosterFinalAuto.log`, `FleetRosterFinal_<해상도>.log`에 있다. [화면 전후 비교](validation/FleetCommandHUD/fleet-roster-before-after.png) · [검사별 결과](validation/FleetCommandHUD/fleet-roster-checks.json).
- 다음 제안은 선택 함대에 적용하는 **균형 전열 / 항모 호위 / 수송 호위** 세 가지다. 그림을 누르면 현재 편성으로 예상 위치를 먼저 보여주고, 적용 시 각 함선이 이동한다. 특수 임무 시작 위치와 정지·FTL 고정, 기존 사격 자동화 설정을 보존한다. 이번 작업에서 진형 기능을 구현하지 않았다.

## 2026-11-23 · 함대 명령·수리·화면 점검

시작 HEAD는 fc9e4f3, 기획은 work의 6d32a1f9dd96349563e30a51eb4d457a7397a836이다. 기존 미커밋 변경 위에 이어서 작업했다. 변경 경로는 OVHUD·OVHUDPlay, OVController, OVShip·OVShipPreview, OVCalibration·OVWeaponVisualComponent, OVLogisticsSubsystem, OVPlayScenarioSubsystem·OVPlayScenarioEscort, OVTitleScreenWidget과 해당 검사 도구다.

50코스트 편성, 수리 접근과 실제 자원 소비, 원본 외형 선택 카드, 출항 목적지, 개별 경보 설정, 시나리오 초기 편제·재고를 연결했다. 시험장 초기 재료를 채굴 실적으로 세지 않도록 별도 추적한다. 직전 별도 창에서 ESC, 재개, 아군 7척 드래그, 목적지 선택을 직접 확인했다. 지도 확인 클릭이 전장에 새어 선택을 해제하는 결함을 찾아 입력 해제까지 소비하도록 수정했다. 최종 검증 결과는 아래 이력보다 상단의 이번 실행 기록을 우선한다.

### 최종 검증과 재현

- Win64 Development Editor 빌드 성공. MSVC 14.51.36260 및 Windows SDK 10.0.26100.0. 최종 프로젝트 자동 검사 143/143. 초계함 재질 이름을 고정한 기존 검사에서 1건 실패해 원본 재질 선택과 새 전장 재질 선택을 각각 검사하도록 수정했다. 기존 피격·포구·장착 검사도 함께 재실행했다. 한국어 엔진 시작 자체 검사의 오류 출력은 별도로 남아 있다.
- PIE에서 함대 명령·수리·화물·영웅·도약 24/24, 임무 카드·결과 26/26, 4개 규모 함대전 64/64, 채굴·수송 32/32, 공습·퇴각 41/41, 자유 시험장 58/58을 확인했다. 후자의 다섯 묶음은 초계함의 최종 색상 계수 조정 전 실행했다. 색상 조정 뒤에는 24개 검사와 두 재질의 동일 구도 렌더를 다시 실행했다.
- 별도 DX11 창에서 ESC와 재개, 아군 7척 드래그와 카드 7개 표시, 지도 목적지 클릭 후 7척 선택 유지·충전, 이탈 결과와 재시작을 확인했다. 전체 수리 클릭 흐름과 모든 해상도·배율 조합, 배포본은 수동 미검증이다.
- 빌드 로그는 프로젝트의 `Saved/Logs/HUDDeliveryFinalBuild.log`, 자동은 `HUDDeliveryFinalAuto.log`, 명령은 `HUDDeliveryCommands.log`에 있다. 재현은 ControlRange 에디터 출력 로그에서 `py <프로젝트>/Tools/VerifyFleetCommandHUD.py`를 실행한다. 검사용 에디터는 결과를 남기고 닫힌다. [항목별 실제 검사](validation/FleetCommandHUD/results.json) · [초계함 보정 전후](validation/FleetCommandHUD/corvette.jpg) · [화물과 수리 명령](validation/FleetCommandHUD/cargo.jpg) · [작전 결과](validation/FleetCommandHUD/debrief.jpg)
- 다음 점검은 실제 주 사용 해상도에서 배율·알림 필터 선호를 맞추고 손상된 전함에 직접 수리 명령을 내려 보는 것이다. 이후 기지 작업은 중앙 코어의 성계 배치·저장·재진입부터 시작한다.

## 2026-11-23 · 캠페인 전 임무 선택·종료 점검

- 현재 개발 작업 공간은 `C:\Users\user\source\repos\A1`, 브랜치는 `codex/phase1-playground`, 기준 커밋은 `fc9e4f3`이다. 이 항목의 검증 대상은 로컬 미커밋 수정본이다.
- 일곱 장면을 DX11 게임에서 촬영해 `Content/UI/MissionCards`에 등록하고 패키징 수집 경로에 포함했다. 선택과 출격은 분리된다. 타이틀과 전장 양쪽에서 같은 카드 화면을 연다. 사진·아군 편성·비용·목표를 표시하며, 채굴 편성과 브리핑은 같은 함체 정의를 읽는다.
- 기존 문제를 세 곳에서 확인했다. 브리핑이 하드코딩된 편성과 진단 문자열을 보여 주고, 공습의 이탈 기준은 격납 수치 자리에 있었다. 1280×720에서는 긴 편성의 마지막 행이 출격 버튼과 겹쳤다. 결과창 재도전 입력은 새로 선택된 첫 함선까지 해제했다. 브리핑·크기 조정·버튼 해제까지의 입력 소유권을 수정했다.
- 공통 결과는 임무가 끝나는 시점에 한 번 집계한다. 작전 시간·판정·이유와 아군 잔류/이탈/완파, 기록이 있는 항공대·운송 손실, 엄호 납품량을 표시한다. 재열람 시 집계는 고정되며 재도전 시 초기화한다. 캠페인 영속 기록이나 성계 이월은 후속이다.
- 주요 파일은 `OVTitleScreenWidget`, `OVHUD`, `OVHUDPlay`, `OVPlayScenarioSubsystem`, `OVPlayScenarioEscort`, `Config/DefaultGame.ini` 및 `Tools/VerifyMissionDebrief.py`다. [조작 안내](PLAY_SCENARIOS_GUIDE.md) · [작은 창의 카드](validation/MissionReadiness/cards.png) · [직접 플레이 결과](validation/MissionReadiness/direct-retreat.jpg) · [카드·결과 검사](validation/MissionReadiness/result.json) · [임무 회귀 검사](validation/MissionReadiness/regression.json).
- 최종 Win64 Development Editor 빌드 성공, 프로젝트 자동 143/143, 960×540 PIE 카드·결과 25/25. 같은 작업 중 입력 투과 보정 직전에 함대전 51/51, 채굴·수송 32/32(500 납품), 공습·퇴각 41/41, 자유 시험장 58/58을 재실행했다. 에디터 시작 때 한국어 엔진 자체 검사 오류가 별도로 출력된다.
- 1280×720 DX11 별도 게임 창에서 실제 마우스로 출격·3배속·구축전함 선택·도약을 지시했다. 부분 성공 결과는 작전 2분 30초, 아군 전장 2척·이탈 1척·완파 5척이었다. 수정 후 무도약 패배를 다시 플레이하고 재도전했을 때 왼쪽 목록과 명령창에 초계함 01 선택이 유지됐다. 목록으로 돌아가 직전 카드 선택도 확인했다. [재도전 직접 화면](validation/MissionReadiness/retry-selection.jpg). 전 임무 수동 완주·배포본·성능 측정은 이번 검사 범위 밖이다.
- 재현은 UE 5.8.4에서 `Build.bat OrbitalVanguardEditor Win64 Development -Project=<프로젝트>/OrbitalVanguard.uproject -WaitMutex`를 실행한 뒤, ControlRange를 연 에디터 출력 로그에서 `py <프로젝트>/Tools/VerifyMissionDebrief.py`를 실행한다. 검사용 에디터는 결과를 저장한 후 닫힌다. 자동 검사 필터는 `Automation RunTests OrbitalVanguard`다. 개별 로그는 프로젝트의 `Saved/Logs/MissionFinal{Cards,Auto,Mouse}.log`와 `MissionAudit{Fleet,Mining,Evac,Sandbox}.log`에 있다.
- 후속 첫 단위는 본기지 중앙 코어와 연결면을 실제 성계에 배치해 저장·재진입하는 것이다. 다음에는 창고/접안 한 곳과 기존 수송 납품 경로를 연결해 같은 화물을 중복 반영하지 않는지 검사한다. 자유 시험장의 중립·영웅 직접 배치, 패키징 실행 검증은 별도 미완료다. [본기지 명세](01_design/strategy/BASE_SYSTEMS.md)

---

## 2026-11-23 · 자유 전투 시험장 배치·교전 도구

- 현재 작업 공간은 `C:\Users\user\source\repos\A1`, 개발 브랜치는 `codex/phase1-playground`, 기준 HEAD는 `fc9e4f3`이다. 아래 과거 항목의 자유 시험장 예정 작업은 이번에 구현했다.
- **장면 → 자유 전투 시험장**에서 아군·적군, 등록 함체 16종, 수량 1/3/5척과 고도를 선택한다. 전장 위의 실제 선체 미리보기, 클릭 확정, 우클릭 취소, 겹침·범위 차단, 선택 제거와 재시작이 동작한다. 교전 중단은 현재 위치·손상·재고·비행 중인 공격을 보존한다. 새 자동 함선은 먼 표적을 향해 서로 다른 지점까지 접근한다. 접근·고도 증분·배치 여백은 시험장 전용값이다.
- `OVPlaySandbox.cpp`가 배치와 교전 상태를 소유한다. `OVCalibration`의 실제 메시·치수를 사용하고 `OVDevelopmentSubsystem`의 함선 등록·삭제를 공유한다. `OVPlayScenarioSubsystem`, `OVController`, `OVHUD`, `OVHUDPlay`, `OVTitleScreenWidget`에서 장면 수명과 입력·표시를 연결했다. 빈 편성에서 함선 번호키를 누르는 경우도 보호했다.
- 최종 Win64 Development Editor 빌드 성공. 프로젝트 자동 검사 143/143, 기존 함대전 PIE 51/51, 전용 PIE 58/58. 16종 모두 미리보기·생성·제거를 검사했다. 아군 3척과 적 항모의 시험은 9게임초에 발사 62회·명중 61회였다. 중단 상태에서 1/2/3배속으로 진행을 요청해도 위치·피해·기체·발사체·시간이 보존됐고 재개 후 추가 발사가 발생했다. [전용 검사 결과](validation/SandboxFleet/result.json)
- 별도 1280×720 DX11 게임 창에서 실제 마우스로 3척씩 양측 배치, 함대 목록 반영, 교전 시작, 피격 표시 및 중단 후 편집 화면 복귀를 확인했다. 16개 함종을 각각 마우스로 검사한 것은 아니며 대형 편대 성능과 패키징은 측정하지 않았다.
- 재현은 UE 에디터의 `ControlRange`에서 `py <프로젝트>/Tools/VerifySandboxFleet.py`를 실행한다. 검사용 에디터는 결과 저장 후 닫힌다. 로그는 `Saved/Logs/SandboxFleetFinalPIE.log`, `SandboxFleetFinalRegression.log`, `SandboxFleetFinalAuto.log`, `SandboxFleetFinalManual.log`다. 로그 앞부분의 엔진 자체 한국어 검사 오류는 별도로 남는다.
- 다음 공통 작업은 **임무 선택 이미지 카드와 결과 화면**이다. 중립·영웅 전용 배치 UI는 후속이다. [조작 안내](PLAY_SCENARIOS_GUIDE.md#자유-전투-시험장)

---

## 2026-11-23 · 공습 생존·FTL 퇴각과 함대 드래그 선택

- 로컬 개발 브랜치 `codex/phase1-playground`의 `fc9e4f3` 이후 작업 공간에서 구현·빌드했다. 전장 **장면 → 공습 생존·퇴각 → 시작 ▷** 또는 `-OVPlayScene=Evacuation`으로 실행한다. [임무·조작 안내](PLAY_SCENARIOS_GUIDE.md#공습-생존ftl-퇴각)
- 8척과 항모 재고 20기로 시작한다. 3개 방향 예고 뒤 측면에 실제 적 항모·호위가 출현한다. 도약 명령은 함선별 충전과 회수 대기를 거쳐 전투 시스템의 이탈 상태로 연결한다. 충전 시각, 공습 시각과 승리 비율은 이 임무의 시험값이다. 개별 도약은 성계 간 캠페인 여행으로 이어지지 않는다.
- 왼쪽 드래그와 Shift 추가 선택, 함대 목록 강조, 편대 이동·정지·표적·전체 발사·운용 모드와 항모 명령을 연결했다. 100·200·300코스트전과 E1에서 체급 중심 호위 진형을 쓰고 채굴·수송 위치는 전용 항로를 따른다. E1은 원본 렌즈를 0.8배로 표시하며 물리 반경은 1,000m/45m다.
- 수정 중심은 `OVPlayScenarioSubsystem`, `OVController`, `OVHUDPlay`, `OVHUD`, `OVTitleScreenWidget`, `OVCombatSubsystem`, `OVShipSystemsComponent`, `OVBlackHoleHazardActor`와 `Tools/VerifyEvacuation.py`다.
- Win64 Development Editor 빌드 성공. 프로젝트 자동 검사 143/143, 함대전 PIE 51/51, 채굴·수송 PIE 32/32(500단위 납품). 공습 PIE 41/41(정확히 4척·5척 이탈 경계 포함)에서 실제 발사·회수·도약, 1/2/3배속, 회수 포기·엔진 파괴·재시작·승패를 확인했다. 정상 회수로 6척 이탈·2척 완파·포기 0기 승리. 격납고 인원 중단 시험에서는 6척 이탈·1척 완파·1척 잔류·17기 포기로 승리. 무이탈은 5척 완파·3척 잔류로 패배했다. [공습 검사](validation/AirRaidRetreat/mission_checks.json) · [선택 화면](validation/AirRaidRetreat/fleet_selection.png) · [결과 화면](validation/AirRaidRetreat/mission_result.png)
- 별도 Windows 플레이 창에서 실제 마우스로 사각형 선택(5척, 역방향 7척), 왼쪽 목록 강조, 우클릭 이동, 편대 항모 20기 출격·귀환, 배속·도약·재시작을 확인했다. 직접 플레이 결과는 이탈 4척·완파 4척·포기 0기의 부분 성공이다. 잔여기 포기와 엔진 전부 파괴 경계는 PIE API로 검사했다.
- 재실행은 UE 5.8.4 에디터에서 `ControlRange`를 열고 출력 로그에 `py <프로젝트>/Tools/VerifyEvacuation.py`를 입력한다. 검사용 에디터는 결과 저장 후 종료한다. 로그는 `Saved/Logs/AirRaidFinalAuto.log`, `AirRaidFinalFleet.log`, `AirRaidFinalMining.log`, `AirRaidFinalSky.log`, `AirRaidManual.log`와 `AirRaidBoundaryPIE.log`다. E1 전후 장면·회전 검사는 렌더 8장과 일반 장면 복귀를 확인했다. 엔진 시작 때 출력되는 한국어 자체 검사 오류는 프로젝트 자동 검사와 별도다.
- **다음 작업**은 자유 시험장에 위치·편성 미리보기와 교전 시작/중단 도구를 연결하는 것이다. 이후 임무 선택 이미지 카드 및 공통 결과 화면이 남는다. 이번 검증은 로컬 개발 빌드이며 배포본과 대형 편대의 프레임 성능은 측정하지 않았다.

---

## 이전 작업 기록

## 2026-11-23 · 블랙홀 가림, 선택 함선 화물, 전방위 카메라

- `C:\Users\user\source\repos\A1`의 `codex/phase1-playground` 작업 공간에서 기존 채굴·수송 임무 위에 적용했다. E1 배경 행성의 카메라 방향과 겉보기 크기를 보존하면서, 행성 앞면을 원본 블랙홀 렌즈 메시의 뒷면보다 멀게 배치했다. 행성 표면 자체에 대한 중력 렌즈 계산은 포함하지 않는다.
- 가운데 버튼 또는 Alt+왼쪽 드래그로 전장 카메라를 위아래로 한 바퀴 돌릴 수 있다. 기존/PlayGame3 두 프로필에서 극점을 지나도 궤도 거리·회전 자세가 연속된다. 함선 이동 명령의 고도 범위는 별도로 관리한다.
- 아군 함선을 선택하면 자원 적재실이 있는 경우 하단 선택 창 위에 사용 공간/한도와 일반·고급·최고급 수량이 표시된다. 자원 배수는 1·3·8이다. 화물이 배정되지 않은 적재실은 0과 용량 미설정을 표시하며 선택만으로 재고를 생성하지 않는다. 적 함선의 재고는 비공개다.
- Win64 Development Editor 빌드 및 프로젝트 자동 검사 143/143 성공. DX11/SM5와 DX12/SM6에서 같은 방향의 [일반 행성](validation/CargoOrbit/DX11_AlignedPlanet.png)과 [E1 중심](validation/CargoOrbit/DX11_AlignedBlackHole.png)을 촬영했다. 두 프로필별 8개 각도에서 카메라의 실제 위치·상향 벡터를 검사했다. [DX11](validation/CargoOrbit/DX11.json) · [DX12](validation/CargoOrbit/DX12.json).
- 채굴 엄호 PIE 32개 확인 통과. 빈 창고, 채굴·인계·납품 중 개별 선택 표시, 수리함의 혼합 화물, 미배정 용량, 적 재고 비공개, 500/500 승리를 확인했다. 실제 36게임초의 선택 수송선은 119.5/125, 임무판의 수송선 전체 합계는 반올림 228이었다. [화면](validation/CargoOrbit/SelectedTransport.png) · [검사](validation/CargoOrbit/Cargo.json).
- 독립 DX11 창의 함대 목록에서 마우스로 수송선과 채굴선을 차례로 클릭해 각 0/125, 0/80 표시를 확인하고 장면 메뉴에서 E1을 열었다. 360도 궤도는 카메라 입력 API 및 실제 PIE 렌더로 검증했다. 물리 마우스로 한 바퀴 돌리는 조작과 패키징은 미검증이다. DX12 상주 광선 추적 메모리 예산 경고는 기존 재현과 같다.
- 주요 변경은 `OVController.cpp`, `OVHUD.h/.cpp`, `OVHUDPlay.cpp`, `Tools/VerifyBattleSky.py`, `Tools/VerifyMiningEscort.py`다. 검사용 UE 에디터에서 해당 Python 스크립트를 각각 실행한다. 빌드 명령은 [2A 가이드](PHASE2A_GUIDE.md)에 있다. 실행 로그는 `Saved/Logs/OcclusionOrbitDX11.log`, `OcclusionOrbitDX12.log`, `SelectedCargoPIE.log`, `CargoOrbitAuto.log`다.
- 다음 작업은 **공습 생존·FTL 퇴각**의 습격 예고, 실제 충전·회수·포기·탈출 판정이다. 이후 자유 시험장의 배치·교전 도구, 임무 이미지 카드와 공통 결과 화면을 진행한다. 작은 화면에서 환경 설명·피격 알림이 임무판 버튼과 겹치는 문제도 남아 있다.

---

## 2026-11-23 · 채굴·수송 엄호 플레이 임무

- 개발 브랜치 `codex/phase1-playground`. 시작 시 로컬·원격 HEAD `fc9e4f3`, 원격 기획 `work`는 `6d32a1f`. 기존 미커밋 R37 중형 설계와 전장 표시 수정을 포함한 로컬 빌드다.
- 타이틀 또는 장면 목록에서 **채굴·수송 엄호**를 선택한다. 청록색 경로가 광맥과 납품지를 연결한다. 시작 시 백터 1·호위함 2·채굴선 2·중형 수송선 2를 등록한다. 18게임초에 초계함 2척이 접근한다. 두 물류 함종은 기존 실물 함체·실제 이동·시설·화물 재고를 사용한다. 광맥 650, 납품 목표 500, 채굴·적재·하역 속도는 임무 시험값이다.
- 주요 파일은 `OVPlayScenarioEscort.cpp`(임무 프로필·항로·손실 판정), `OVPlayScenarioSubsystem.*`, `OVLogisticsSubsystem.*`(실제 거리와 남은 화물에 따른 하역), `OVHUD*.cpp`, `OVTitleScreenWidget.cpp`, `OVLogisticsTests.cpp`, `Tools/VerifyMiningEscort.py`다. [실행 및 시험값](PLAY_SCENARIOS_GUIDE.md) · [신규 검사와 시간별 결과](validation/MiningEscort/result.json) · [함대전 회귀](validation/MiningEscort/fleet-regression.json).
- Win64 Development Editor 빌드 성공. 프로젝트 자동 검사 143/143, 기존 함대전 PIE 51/51. 신규 DX11 PIE 기본 편성은 채굴 4초, 인계 30초, 첫 납품 66초, 최종 납품 146.5게임초에 500/500 승리했다. 초 단위로 검사한 광맥+채굴선+수송선+납품량 합의 최대 오차 0. 1·2·3배속 각각 36게임초에 수송선 화물 227.5, 실제 발사 131회로 일치했다. 정지, 거리 밖 인계 거부, 수송선 일부/전체 손실, 마지막 적재 후 채굴선 전멸과 승리, 재시작·빈 시험장 복귀를 검사했다.
- 재현은 UE 5.8.4 개발 에디터로 `ControlRange`에서 `py <프로젝트>/Tools/VerifyMiningEscort.py`를 실행한다. 원시 결과는 `Saved/Validation/MiningEscort_날짜_시각`, 로그는 `Saved/Logs/MiningEscortPIE.log`, `MiningEscortAuto.log`, `MiningEscortFleetRegression.log`다. 검사용 에디터는 종료된다. [출격](validation/MiningEscort/escort.png) 및 [승리](validation/MiningEscort/delivered.png) 캡처는 실제 PIE 렌더다.
- 독립 플레이 창도 실행해 화면을 확인했다. 시작 버튼 클릭은 창에서 사용자 입력을 감지해 도구가 중단했으므로 직접 입력 성공으로 집계하지 않았다. 작은 창에서 피격 알림이 잠깐 결과판 버튼을 가리는 경우가 남는다. 배포본·성능·일반 캠페인 경제는 이번 검사 범위 밖이다.
- **다음 작업은 공습 생존·FTL 퇴각**이다. 예고 파동과 실제 충전, 회수·포기·이탈 판정을 연결한 뒤 자유 시험장의 배치·교전 제어, 이미지 카드 및 공통 결과 화면을 진행한다.

---

# 2026-11-23 · 전장 전체 은하수와 E1 블랙홀 복원

- 실제 프로젝트는 `C:\Users\user\source\repos\A1\Unreal\OrbitalVanguard`다. 개발 브랜치 `codex/phase1-playground`의 `fc9e4f3`와 기존 로컬 변경 위에서 작업했다.
- 검은 원형 경계는 블랙홀 재질 내부와 전장 바깥이 서로 다른 별 배경을 사용해서 발생했다. 일반 전장과 E1의 전방위 하늘은 이제 원본 큐브 텍스처 `TC_MilkyWay`를 사용한다. 방향, 밝기 1.5, 지수 2를 원본 렌즈의 배경 샘플과 맞췄다. 은하수 띠는 카메라가 보는 방향에 따라 보인다.
- 원본 렌즈와 강착원반을 하나의 일반 메시로 그린다. E1 위험 구역과 수동 블랙홀 양쪽에 적용했다. 중복 메시 및 분홍 대체 원반의 동시 표시를 없앴다. 기본 전장 카메라에서 기울어진 원반이 보이도록 표시 방향을 잡았다. 사건의 지평선 크기는 기존 중심부 위험 반경을 따른다.
- 변경 위치는 `OVController`, `OVBlackHoleHazardActor`, `OVPlayScenarioSubsystem`, `DefaultGame.ini`, 신규 전장 재질 `M_MilkyWaySky`와 생성기 `Tools/BuildMilkyWaySky.py`다. 원본 Fab 콘텐츠는 로컬 `Content/BlackHole`에 있으며 Git 제외 대상이다. 다른 개발 PC에서 같은 화면을 재현하려면 해당 원본 팩도 프로젝트에 있어야 한다.
- Win64 Development Editor 빌드 성공. 이번 빌드에서 `Automation RunTests OrbitalVanguard` 143/143 성공. DX11/SM5, DX12/SM6 각각 별도 1280×720 플레이 창에서 일반 전장·회전·E1 시작·사선·원경 5장씩 촬영했다. 일반 → E1 → 일반 및 시험장 환경 켜기/끄기 통과. [대표 캡처와 결과](validation/BattleSky_20261123/)에 보존했다.
- 재현은 게임의 100코스트 함대전에서 카메라를 회전해 은하수 띠를 보고, E1 블랙홀 시험에서 원경으로 물러나 배경 경계를 확인한다. 검사용 에디터에서 `py <프로젝트 경로>/Tools/VerifyBattleSky.py`로 장면 전환 검사를 반복할 수 있다. 원시 기록은 `Saved/Logs/SkyMilkyWayAuto.log`, `SkyMilkyWaySM5.log`, `SkyMilkyWaySM6.log`에 있다.
- 카메라와 장면은 PIE API로 조작했다. 물리 마우스 입력과 배포 빌드는 미검증이다. DX12 렌더에는 광선 추적용 지오메트리의 상주 메모리 경고가 남아 있다. 한국어 엔진 초기 자기검사의 기존 `Condition failed` 로그도 별도로 남는다.

# 2026-11-23 · 전장 포탑·쉴드·투사체 표시 교정

작업 경로는 `C:\Users\user\source\repos\A1`이며, `codex/phase1-playground`의 기존 D126 변경 위에 적용했다.

- 도면에 정의한 슬롯은 그대로 사용한다. 추가 무장과 PD는 UE에 임포트된 16종 선체의 LOD0 삼각형 위에서 얻은 후보를 사용한다. 후보는 장착 방향과 기존 포탑 간 여유를 고려해 선택한다. 생성과 재현 도구는 `Tools/BakeHullPresentationSurface.py`이며 원본 FBX를 수정하지 않는다.
- 쉴드는 선체 정점과 포탑 회전 여유를 포함한다. 기본 쉴드, 피격 파동, 쉴드 충돌이 같은 반경을 읽는다. 대형/초대형 장착물의 선형 표시 계수는 각각 0.45/0.32(종전 0.70)다. 소형/중형은 1. 전투 능력치는 원래 프로필을 사용한다.
- 무장 9종, 대함미사일 모듈, 구형 BF120 분할 재질 3개에서 전체 도색의 자체 발광을 0.025로 낮추고 포탑 그림자를 활성화했다. 원본 도색·법선·금속성·거칠기 텍스처는 유지한다.
- 미사일 두 종류의 모델과 추진 불꽃은 1.5배다. 포탄에는 0.70을 적용하고 짧은 쪽 미사일 실측 길이의 85%를 상한으로 둔다. 비행 중 포탄의 중복 메시를 제거하고 발사음 처리는 보존했다. ControlRange의 옛 경계 기둥 4개를 맵과 생성 도구 양쪽에서 제거했다.
- DX12/SM6 시작 오류에서 `Ray tracing requires skin cache to be enabled`를 확인하고 프로젝트에서 스킨 캐시 셰이더 컴파일을 활성화했다.
- Win64 Development Editor 빌드 성공. `Automation RunTests OrbitalVanguard` 143/143 성공. 신규 `Presentation.FittedHullAndWeapons`는 16종의 실제 선체·장착물 정점과 추가 슬롯 접촉을 검사한다. 쉴드 방정식 좌변의 가장 큰 측정값은 0.9760(경계 1)이다. 엔진의 한국어 초기 자기검사 메시지 `Condition failed`는 별도로 남는다.
- DX11 실제 PIE에서 대표 6종을 캡처했다. 실제 공격 29회가 발생한 시험 편성에서 표시 길이는 포탄 228.4cm, 일반 미사일 268.7cm, 대함미사일 350.5cm였다. 입력은 PIE API로 수행했다. 기본 조작은 게임에서 100코스트 함대전을 열고, 함선을 선택한 뒤 추적과 휠로 확대해 확인한다.
- 재실행은 `Unreal/OrbitalVanguard/Tools/VerifyHullPresentation.py`를 프로젝트 에디터의 Python 명령으로 실행한다. 스크립트가 자체 PIE를 열고 종료하므로 검사용 에디터에서 실행한다. 결과는 `Saved/Validation/HullPresentation_날짜_시각`에 기록한다. 로그는 `Saved/Logs/HullFitRegression.log`, `HullFitDX11.log`에 있다.

- DX12/SM6(RTX 5070)에서 레이 트레이싱 활성 로그, 대표 6종의 쉴드 켠 화면, 호위함·전함·구축전함의 쉴드 끈 화면을 확인했다. DX11과 DX12에서 각각 무장 재질 9종의 조명 입력을 검사하고 실제 발사체 3종의 월드 표시 길이를 측정했다. DX12 최초 검사에서 에디터 창이 캡처된 사례가 있어 별도 PIE 창 크기 확인과 재시도를 추가한 뒤 다시 확인했다. [6종 화면](validation/HullPresentation_20261123/함선_6종.jpg) · [쉴드를 끈 전함 원본 화면](validation/HullPresentation_20261123/battleship_unshielded.png) · [DX11 결과](validation/HullPresentation_20261123/DX11.json) · [DX12 결과](validation/HullPresentation_20261123/DX12.json).
- 추가 관찰. DX12의 혼성 함대에서는 레이 트레이싱 지오메트리 요청량이 400 MiB 예산을 초과했다(전함 화면에서 약 459 MiB 측정). 1280×720 전장 원경에서는 여러 함선 이름표가 겹친다. 두 항목은 후속 성능·가독성 과제로 남긴다. 직접 마우스·키보드, 패키징 빌드, 장시간 성능은 이번 검사 범위에서 미검증이다. 렌더 로그는 `Saved/Logs/HullLightingDX11Final.log`, `Saved/Logs/HullLightingDX12Proof.log`다.

## 이전 작업 이력

# 최신 진행: 원본 함재기 표시와 포탑 접합 작업

## 2026-11-19 · 플레이 임무 6종 개편 — 함대전 및 공통 세션

- 브랜치 `codex/phase1-playground`, 시작 코드 `37c181f`, 읽기 전용으로 확인한 `work` 기획 `f0ac7fbd51f1888e1d74552e6ff302e8a464acfa`. 시작 로컬/원격 코드가 일치했고 미추적 `Unreal/OrbitalVanguard/launch.log`만 있었으며 그대로 보존했다.
- `OVPlayScenarioSubsystem`의 데이터 목록과 공통 초기화 경로를 추가했다. 100·200·300코스트 대칭 편성과 빈 자유 시험장이 실행된다. 실제 D116 무장, 쉴드, 함체, PD, 항공대, 선내 그래프를 재사용한다. 기존 시험과 강습 API는 회귀 경로로 유지하며 F5/F6/F7은 정상 플레이에서 새 함대전을 연다. 새 임무는 자원 생산 시간을 진행하지 않고, 기본 편성에 영구 영웅을 배치하지 않는다.
- Win64 Development Editor 빌드 성공 (`PlayScenarios_Fleet_Build.log`), 기존 자동 134/134 (`PlayScenarios_Fleet_Automation.log`), 새 [PIE API 51/51](validation/PlayScenarios/Fleets_PIE.json) (`PlayScenarios_Fleet_PIE2.log`), 기존 [2C API 83/83](validation/PlayScenarios/Legacy2C_PIE.json) (`PlayScenarios_Fleet_2C.log`). 세 함대전의 기본 편성, 양측 이동·발사·명중·첫 출격, 이탈 이벤트에 따른 승리/패배, 120게임초 교착, 1·2·3배속 같은 게임 시간, 재시작·목록 복귀·기존 F6 API 복구를 확인했다. 이탈 시나리오는 판정 경계용 이벤트 직접 호출이다. 실제 플레이어 입력·전투 자연 종결·공습 FTL·최대 부하 성능은 미검증이다.
- 미완료: 채굴·수송과 공습·퇴각은 목록의 준비 중 항목이며 런타임은 미작성. 자유 시험장은 빈 상태, 일시정지·배속 및 기존 개발 도구 진입까지만 지원한다. 이미지 카드, 편성 상세, 중립·위치 미리보기·교전 제어, 실제 영웅 편성과 별도 세션 명단은 후속이다. 임무 전환 시 일반 명단 UI와 캠페인 명령의 경계도 추가 확인한다.
- **다음 작업:** `OVPlayScenarioSubsystem.cpp`의 `Scenes`에서 Logistics에 별도 프로필을 추가한다. `OVCalibration.cpp`의 `transport`는 길이만 중형 보정돼 있고 `OVCalibrationData.inl` 및 `GetHullMetadata`/`ConfigureHull`은 과거 소형이다. 역사 교정값을 덮지 않고 이번 임무의 중형 후보를 명시적으로 생성·검증한다. `OVLogisticsSubsystem`의 `AddDevNode`, `DevMine`, `DevTransfer`를 재사용해 채굴 지점, 집하점, 납품을 실제 위치·화물 차감으로 연결한다. 두 척 이상의 손실 사례에서 목표 달성 가능 자원·운송 용량을 검사한다. 그 뒤 공습/FTL, 자유 시험장, 카드·결과 UI, 실전·부하 검증 순서로 진행한다.
- 재실행: `E:\UE_5.8\Engine\Build\BatchFiles\Build.bat OrbitalVanguardEditor Win64 Development -Project=<절대 경로의 uproject> -WaitMutex -NoHotReload`. 자동 검사는 `UnrealEditor-Cmd.exe <uproject> -unattended -nullrhi -ExecCmds="Automation RunTests OrbitalVanguard" -TestExit="Automation Test Queue Empty"`. PIE는 `OV_FLEET_RUN`에 고유 ID를 설정하고 `UnrealEditor.exe <uproject> /Game/Maps/ControlRange -unattended -ExecCmds="py <프로젝트>/Tools/ValidatePlayScenarioFleets.py"`를 실행한다. 보고서는 `Saved/Validation/PlayScenarioFleets_<ID>.json`에 저장된다. 수동 조작, 편성 및 판정 설명은 [실행 안내](PLAY_SCENARIOS_GUIDE.md) 참조.

**ML 미사일 지지대 재구성 시험 — 미채택:** MM24 원본 발사 상자·받침은 유지하고 지지대·축·절단면 덮개를 새로 만든 후보를 별도 복사본에서 시험했다. [중립](validation/PlayUIR2/ML_MM24_새지지대_중립.png)과 [90도](validation/PlayUIR2/ML_MM24_새지지대_90도.png)에서 대체 지지대와 큰 덮개가 원본 형상을 가려 채택하지 않았다([입력 해시·시험 기록](validation/PlayUIR2/ML_MM24_새지지대_시험.json)). 원본 FBX와 본 프로젝트 자산은 수정하지 않았다. 단일 메시 자동 절단, 접합부 축소, 전체 회전, 가중 변형, 대체 지지대는 모두 실제 가동 기본 모델로 승인할 수 없었다. 화면 캡처가 계속 시간 초과여서 Blender에서 지지대 경계를 직접 편집하는 방법도 이 세션에서는 검증하지 못했다. 다음 재개는 분리된 발사 상자·회전 지지대·받침이 있는 원본이 있는지 확인하거나, 원본 FBX를 직접 리깅·접합 수정할 수 있는 화면 제어 환경에서 두 모델을 작업하는 것이다. 이후 포구·상하좌우 접합·VLS와 유도탄 발사·간섭·회귀를 검증해야 한다. 현 단계는 요청 전체 완료가 아니다. 최신 검증은 바로 아래 MK 기록을 따른다.


**MK 최신 상태 — 통합 임무·기존 회귀 통과, 원본 무장 전체 적용 미완료:** 코드 체크포인트 `1f1b18a`에서 Win64 Development Editor `MarkedModule_Main_Build3.log` 성공, 시험 무장 7종 활성 자동 `MarkedModule_All_Automation3.log` 132/132, [일반 슬롯 교체 포함 2C API 83/83](validation/PlayUIR2/MJ_일반슬롯교체_시설검사_API.json), [2A API 57/57](validation/PlayUIR2/MK_모듈코드_2A_API.json), [D116 API 79/79](validation/PlayUIR2/MK_모듈코드_D116_API.json), [통합 임무 29사례·268검사](validation/PlayUIR2/MK_모듈코드_통합임무_API.json) 통과. 임무 결과는 1승·8패·20사례 진행 중이며 승패를 검사 통과와 혼동하지 않는다. 한국어 엔진 자체 검사 오류는 기존과 별개다.

별도 게임 창을 실행했지만 Windows 캡처가 두 번 모두 `window capture timed out: timed out waiting on channel`로 실패했다([기록](validation/PlayUIR2/MK_직접화면_검증.json)). 실제 키보드·마우스 입력은 수행하지 않았다. 창은 열어두었다. 사용자 기존 UI 변경 `OVHUD.cpp`, `OVHUD.h`, `ValidatePlayWindows.py`는 보존했고 검증 빌드에는 포함되지만 커밋에는 넣지 않았다.

**미완료와 재개:** 도면 슬롯·근사 충돌은 기본 활성화됐지만 MM24·MM48 원본 발사기는 실제 게임에 연결되지 않았다. 나머지 7종도 원본 기반 분리와 별도 시험 연결부를 사용하는 기본 0의 실험이다. 단일 메시를 절단하면 큰 캡과 간섭이 생기고, 분리하지 않는 가중 관절 시도도 [90도에서 심각하게 변형](validation/PlayUIR2/MK_MM24_가중변형_90도.png)돼 폐기했다. 다음은 원본 발사구와 받침·지지대의 실제 경계에 맞는 새 가동부를 수작업으로 재구성하고 MM24/48의 축·포구·발사·상하좌우 접합 및 90도 간섭을 각각 검증하는 것이다. 이후 프로필별 명시 선택·전체 모델 기본 적용, 통합 임무 재검사·실제 입력·화면 및 성능 검증이 필요하다. 미사일 경로와 기존 VLS/유도 규칙을 억지로 바꾸지 않는다. 기본 충돌은 실제 선체에 대한 근사 박스이며 최종 충돌 메시가 아니다.


**MJ 도면 일반 슬롯 모듈 교체 — 검증 진행 중:** 파란 일반 슬롯에서 기존 슬롯 티어와 함체 제한을 유지하며 보정 데이터의 무장 HP가 있는 함포·빔·미사일로 계열을 교체할 수 있다. 전용 빨간 슬롯과 요격 슬롯은 이 경로로 변경하지 않는다. 새 무장에 필요한 시설이 없는 함선은 교체를 거부하며, 시설이 파괴·무인 상태면 장착 후에도 기존 발사 차단을 따른다. 함선별 레이아웃을 복제하고 시설별 무장 수·개별 무장 최대 HP를 갱신하며 현재 HP는 이전 값과 새 최대치 중 작은 값으로 유지한다. 명령·살보는 취소하고 이미 발사된 공격 정보는 보존한다. 이는 DEV 무장 창의 기존 시험 장착 경로이며 일반 플레이의 전체 장비·경제 시스템이나 티어 간 교체 구현은 아니다.

Win64 Development Editor `MarkedModule_Main_Build3.log` 성공, 시험 무장 7종 활성 전체 자동 `MarkedModule_All_Automation3.log` 132/132(새 검사는 무장 계열·HP·필수 시설·전용 슬롯·기발사 탄 확인), 2C PIE API [83/83](validation/PlayUIR2/MJ_일반슬롯교체_시설검사_API.json)(함포→빔 및 시설별 개수·HP 포함). 이전 코드 `1dbaed1`의 7종 시험 활성 통합 임무는 [29사례·268검사 성공](validation/PlayUIR2/MJ_무장7종_통합임무_API.json), 1승·8패·20사례 시간제한까지 진행 중이다. 최신 모듈 코드의 같은 임무는 `MarkedModule_FullMission.log`와 `IntegratedMission_Source7_modules1.json`으로 실행 중이므로 결과를 확인하기 전 성공으로 기록하지 않는다. 직접 마우스·키보드 입력은 수행하지 않았다.

미사일 후보: 원본 상부를 통째로 기울이면 [MM24](validation/PlayUIR2/MJ_MM24_전체회전_간섭검사.json)·[MM48](validation/PlayUIR2/MJ_MM48_전체회전_간섭검사.json)의 0도 외 표본마다 받침과 수백~수만 쌍의 표면 교차가 발생한다. 분리 후 지지대를 다듬은 MM24 역시 [90도 표면 교차](validation/PlayUIR2/MJ_MM24_절단축_간섭검사.json)와 [절단면 노출](validation/PlayUIR2/MJ_MM24_절단축_90도.png)이 남아 전장에 적용하지 않았다. 다음: 최신 임무 결과 저장·회귀 확인 후 두 미사일의 발사구·가동 축·접합을 다시 제작하고 실제 VLS/유도 경로와 맞춘다. 9종 기본 적용·모듈별 원본 선택·모든 함체의 시각 접합·직접 입력·대규모 성능·패키징은 미완료다. 사용자가 수정한 `OVHUD.cpp`, `OVHUD.h`, `ValidatePlayWindows.py` 3파일은 보존·커밋 제외한다.


**MI 원본 무장 7종 시험 — 기본 적용 미완료:** 기존 5종에 RG200 쌍포·플라즈마 외형을 실제 함포·빔 공격에 선택적으로 연결했다. `ov.Presentation.RG200Trial 1`, `ov.Presentation.PlasmaTrial 1`의 기본값은 0이며 공격 수치나 특수 무장 규칙을 추가하지 않는다. 원본을 보존하고 별도 복사본에서 포신을 분리했으며 시험 연결부를 별도 형상으로 추가했다. 플라즈마 절단에서 생성된 81·67·11개 정점 조각만 복사본에서 제거했고 [처리 내역](validation/PlayUIR2/MI_플라즈마_절단파편처리.json)에 전후 해시를 남겼다. 두 후보의 각각 40개 각도 표본 간섭 0과 UE 재반입·재로드는 `MI_*` 증거를 참조한다. 포구는 경계 기반 후보이며 연속 각도·텍스처·측면 접합의 실제 화면 판정은 미완료다.

검증: Win64 Development Editor `Source7_Main_Build2.log` 성공, 6개 시험 스위치 활성 전체 자동 `Source7_Enabled_Automation2.log` 131/131, 2C PIE API [86/86](validation/PlayUIR2/MI_무장7종_2C_API.json). 첫 자동 실행은 시험 CVar 우선순위 충돌로 130/131 실패해 검사에서 값을 복원하도록 수정했다. 첫 격리 반입도 FBX 선행 재검증 파일 누락으로 차단됐고 재검증 후 성공했다. [API F6 캡처](validation/PlayUIR2/MI_무장7종_F6.png)는 정지 화면이며 실제 입력 검증이 아니다. 한국어 엔진 시작 자체 검사 오류는 별개로 남는다. 사용자 기존 UI 미커밋 3파일은 유지했다.

**다음 작업:** MM24/MM48을 피치 축에 맞게 분리하고 실제 미사일의 VLS·유도 방향과 포구를 연결한다. 현 수평 절단 시도는 [MM24](validation/PlayUIR2/MI_MM24_절단실패.png)·[MM48](validation/PlayUIR2/MI_MM48_절단실패.png)처럼 고각에서 큰 절단면이 노출되어 폐기 후보이며 기본 적용하지 않는다. 전 9종의 모듈 선택, 모든 면의 선체 접합, 기본 활성화, 통합 임무 전체 재실행·직접 입력·대규모 성능·패키징은 미완료다. 기본 도면/충돌 및 통합 임무 29사례·268검사의 마지막 성공은 `cc75c24` 기록이다. 재실행: `E:\UE_5.8\Engine\Build\BatchFiles\Build.bat OrbitalVanguardEditor Win64 Development -Project=<프로젝트 uproject> -WaitMutex -NoHotReload`; `Source7_Enabled_Automation2.log` 명령과 `Tools/ValidateCIWSBTrial.py` 환경 변수는 각 로그·스크립트에 있다.


**MH SHC400 대구경 함포 시험 (기본 적용 아님):** `ov.Presentation.SHC400Trial 1`에서 원본 기반 대구경 몸체·포신·받침과 시험 연결부를 기존 함포에 연결한다. BF120 시험도 함께 켜면 임시로 1티어는 BF120, 2티어 이상은 SHC400 외형을 고르며 공격 수치는 바꾸지 않는다. 이는 시험 배치일 뿐 사용자가 원하는 모듈 선택 기능이나 최종 기획이 아니다. 기존 명시적 `BF120Trial`은 항상 우선한다. 원본 후보의 40개 회전 표본 교차 0과 원본 재질/LOD의 새 에디터 재로드는 MG 기록 참조. 본 프로젝트 `SHC400_Main_Build.log` 성공, 실제 포탄·발사점 `SHC400_Main_Targeted.log` 성공, 네 시험 스위치를 켠 `Source5_Enabled_Automation.log` 자동 129/129, 다섯 모델을 켠 2C PIE [84/84](validation/PlayUIR2/MH_무장5종_2C_API.json), [F6 API 캡처](validation/PlayUIR2/MH_무장5종_F6.png). 포구는 경계 상자의 중심 후보이며 원본 개구부, 모든 각도·면의 선체 접합·Boolean 면 재질, 실제 마우스 입력·대규모 성능·패키징 미검증이다. 현재 원본 기반 실제 공격 연결은 5종이지만 모두 시험 스위치 기본 0이다. RG200·플라즈마·MM24·MM48의 정확한 동작과 선택, 9종 기본 적용은 미완료다. 기존 사용자 UI 3파일은 보존했다.


**MG BF120 쌍포 원본 연결 시험 (기본 적용 아님):** `ov.Presentation.BF120SourceTrial 1`에서 새 원본 기반 BF120 받침·몸체·두 포신과 별도 시험 연결부를 기존 함포 공격에 연결한다. 두 원본 포구 후보를 따로 측정하고 발사마다 포구가 번갈아 표시되도록 했다([포구 후보](validation/PlayUIR2/MG_BF120_쌍포_포구후보.json)). 모델 복사본의 좌우 5방향×고저 8방향 40개 표본에서 받침·몸체·포신·연결부의 표면 교차는 0이었다([측정](validation/PlayUIR2/MG_BF120_연결부_간섭검사.json)). 원본 재질 및 LOD 반입·새 에디터 재로드도 성공했다([반입](validation/PlayUIR2/MG_BF120_포신후보_UE반입.json), [재로드](validation/PlayUIR2/MG_BF120_포신후보_UE재로드.json), [경계](validation/PlayUIR2/MG_BF120_포신후보_UE경계.json)). 본 프로젝트 `BF120Source_Main_Build2.log` 빌드 성공, 세 시험 스위치를 켠 자동 `Source4_Enabled_Automation2.log` 128/128, 실제 포탄 두 발의 포구 일치·상하좌우 시험 포함. 시험 스위치 켠 2C PIE [83/83](validation/PlayUIR2/MG_무장4종_2C_API.json), [F6 API 렌더](validation/PlayUIR2/MG_무장4종_F6.png)에서 네 종류 생성을 확인했다. 첫 전체 자동 `Source4_Enabled_Automation.log`는 새 전역 시험이 기존 명시적 BF120 시험을 덮어 127/128로 실패했다. 명시적 시험을 우선하도록 수정하고 기존 검사를 그대로 통과했다. 사용자 UI 미커밋 3파일은 보존·커밋 제외했다. 원본 포구는 표면 후보 중심이고 Boolean 신규 면 재질·연속 각도·측면 접합·직접 입력·대규모 성능·패키징 미검증이다. 원본 기반 4종은 모두 시험 스위치에서만 동작하며 9종 기본 적용은 미완료다. SHC400도 40 표본 검사·UE 격리 재로드를 마쳤고 실제 공격 연결이 다음이다. 나머지 RG200·플라즈마·MM24·MM48의 포신/포드 방향과 공격 연결도 필요하다.


**MF 빔·요격 원본 3종 시험 (기본 적용 아님):** `ov.Presentation.LB30Trial 1`에서 LB30 원본 기반 몸체·포신·받침과 별도 시험 연결부를 빔 무장에 연결한다. 실제 빔 공격 원점과 화면 포구를 공유하고 상하좌우 설치의 수학적 위치를 검사한다. 기존 요격 스위치와 모두 기본 0이다. 본 프로젝트 `LB30_Main_Build.log` 빌드 성공, `LB30_Main_Automation.log` 기본 자동 127/127, `Source3_Enabled_Automation.log` 두 시험 스위치를 모두 켠 자동 127/127, 세 모델 활성 2C PIE [82/82](validation/PlayUIR2/MF_무장3종_2C_API.json)다. [F6 캡처](validation/PlayUIR2/MF_무장3종_F6.png)에서 원본 기반 빔 포탑과 요격 포탑은 보이지만 측면의 접합·간격은 확대 확인이 필요하다. 이 캡처는 API 구도이고 직접 입력이 아니다. LB30 포구는 UE 경계 기반 후보 중심이며 실제 모델 개구부·Boolean 신규 면의 UV, 전각 연속 가동과 모든 선체 접합·대량 성능·패키징은 미검증이다. 9종 받침·좌우 회전 후보는 전부 새 에디터에서 재질·LOD·UV 참조를 재로드했다([9/9](validation/PlayUIR2/MF_무장9종_회전후보_UE재로드.json), [마지막 BF120 반입](validation/PlayUIR2/MF_BF120_회전후보_UE반입.json)). 이는 전장용 가동 분리·연결이 아니다. 실제 무장 연결은 원본 기반 3종의 시험 단계뿐이며 나머지 6종과 9종 기본 적용은 미완료다. 두 시험 스위치를 켠 빌드 검증에는 사용자의 기존 미커밋 UI 3파일이 포함됐으나 커밋에는 제외한다. 엔진 시작 시 한국어 `UE::UnifiedErrorTest::Empty` 자체 검사와 `Condition failed` 15건은 게임 검사와 분리해 남는다. 다음: BF120 등 나머지 원본의 개별 포신·포구·선체 접합을 완성하고 9종 무장 프로필에 연결, 임무·전투·직접 화면 및 성능 회귀 후 기본 적용한다.


**MF LB30 빔 시험 (진행 중·기본 꺼짐):** 원본 빔포 몸체·포신·시험 연결부의 UE 격리 재로드 결과와 경계를 토대로 `ov.Presentation.LB30Trial` 기본 0의 실제 빔 표시·발사점 연결을 작업 중이다. `OVWeaponVisualComponent`, `OVShip`, `OVCombatSubsystem`, `OVWeaponVisualTests` 수정은 현재 본 프로젝트 Win64 Development Editor 빌드 중이며 결과가 나오기 전 성공으로 간주하지 않는다. 기존 요격 2종과 같은 실제 포구·발사 연결 검사를 추가했다. 마지막으로 검증된 코드는 25afe71이며 자동 126/126·시험 2C 81/81이다. 9종 회전 후보 중 마지막 BF120의 별도 UE 반입은 진행 중이다. 다음: 빌드 결과, 신규 포구·실제 빔 검사 및 기존 자동·PIE 회귀를 확인하고 실패하면 고친다. 원본 빔의 모든 시각·포구 중심과 9종 기본 적용은 아직 미완료다.


**ME 원본 요격 2종 시험·LB30 분리 후보 (기본 적용 아님):** `ov.Presentation.CIWSBTrial 1` 시험 스위치에서 빔 PD는 CIWS-B, 실탄 PD는 CIWS-6 원본 기반 받침·몸체·포신과 시험 연결부를 표시한다. 각각의 실제 요격 이벤트와 화면 포구를 일치시키고 네 면 설치 및 함선 회전의 분석 포구를 검사한다. CIWS-6 분리 시 떨어진 파편 두 개는 버리지 않고 고정부에 되돌렸으며 좌우 5방향×고저 8방향 40개 표본 교차가 0이었다([검사](validation/PlayUIR2/ME_CIWS6_연결부_간섭검사.json), [형상](validation/PlayUIR2/ME_CIWS6_연결부_시험.png)). 원본 재질과 시험 LOD의 격리 반입·새 에디터 재로드를 확인했다([반입](validation/PlayUIR2/ME_CIWS6_포신후보_UE반입.json), [재로드](validation/PlayUIR2/ME_CIWS6_포신후보_UE재로드.json), [경계](validation/PlayUIR2/ME_CIWS6_포신후보_UE경계.json)). 본 프로젝트 `CIWS6_Main_Build.log` 빌드 성공, `CIWS6_Main_Automation.log` 자동 126/126(기존 123과 새 3), 시험 스위치 2C PIE [81/81](validation/PlayUIR2/ME_요격원본2종_2C_API.json)(두 모델 실제 생성 포함), [F6 API 렌더](validation/PlayUIR2/ME_요격원본2종_F6.png). 기존 기본값 D116은 직전 코드에서 [79/79](validation/PlayUIR2/ME_D116_API.json), 기본 2C는 직전 코드에서 78/78이며 이번 코드의 자동 회귀와 시험 스위치 API는 다시 실행했다. 엔진 시작의 한국어 자체 검사 `Condition failed` 15건은 게임 테스트와 별도로 기록한다. 직접 입력·전각 연속 가동·포구 중심과 Boolean 면 텍스처·전체 장착 시각·성능·패키징은 미검증이다. 두 원본 요격은 명시 시험 스위치에서만 연결되며 기본 적용이나 9종 전체 완료가 아니다. LB30은 40 표본 교차 0([검사](validation/PlayUIR2/ME_LB30_연결부_간섭검사.json), [형상](validation/PlayUIR2/ME_LB30_연결부_시험.png)), 원본 재질/LOD 격리 반입·재로드 성공([반입](validation/PlayUIR2/ME_LB30_포신후보_UE반입.json), [재로드](validation/PlayUIR2/ME_LB30_포신후보_UE재로드.json))이지만 실제 무장 연결 전이다. 회전 후보 MM48까지 8종이며 BF120은 격리 반입 중이다. 다음: LB30 포구 측정 및 실제 빔 공격 연결, 나머지 원본 6종 포신·미사일 포드 축과 무장 프로필별 모델 연결, 선체/장면 전체 회귀와 직접 화면 검증을 진행한다. 사용자 미커밋 UI 3파일은 보존한다.


**MD CIWS-B 실전 표시 시험 (기본값 꺼짐, 원본 9종 미완료):** `ov.Presentation.CIWSBTrial 1`에서 원본 기반 받침·몸체·포신과 시험용 별도 연결부를 실제 PD에 조립한다. 상하좌우 표면 및 함선 회전에서 실제 표시 포구와 계산 포구를 비교하고, 실제 요격 발사 이벤트가 같은 위치에서 시작하도록 시험 구현했다. 기본값 0으로 기존 플레이를 보존한다. 본 프로젝트 Win64 Development Editor `CIWSB_Main_Build.log` 성공, 자동 `CIWSB_Main_Automation.log` 125/125(기존 123과 신규 포구 2개), 기본 2C PIE API [78/78](validation/PlayUIR2/MD_2C_API.json), 시험 스위치 활성 2C PIE API [80/80](validation/PlayUIR2/MD_CIWSB_2C_API.json)(기존 78과 실제 메시 생성·캡처 파일 확인 2개)다. 재질 분류를 바로잡은 2차 포신 후보는 별도 UE 프로젝트에서 원본 본체·포신 재질 및 시험 연결부 재질·LOD 재로드 성공([반입](validation/PlayUIR2/MC_CIWSB_포신후보_UE반입.json), [재로드](validation/PlayUIR2/MC_CIWSB_포신후보_UE재로드.json)), 새 본 프로젝트 경로에 해시 대조 후 복사했다. 첫 시험 API의 화면 조회가 잘못돼 [실패](validation/PlayUIR2/MD_CIWSB_2C_화면조회실패.json), 수정한 첫 캡처는 큰 함체 안쪽이라 [시야 가림](validation/PlayUIR2/MD_CIWSB_근접화면_가림.png), F6 장면의 [재캡처](validation/PlayUIR2/MD_CIWSB_F6_시험화면.png)에서 검은 원본 기반 포탑을 확인했다. 캡처는 API 구도이며 실제 마우스/키보드나 포탑 모든 각도의 시각 검증이 아니다. 양쪽 로그에서 엔진 시작 시 한국어 `UE::UnifiedErrorTest::Empty` 자체 검사와 `Condition failed` 15건은 게임 자동 검사와 별도로 남는다. 원본 텍스처/Boolean 면의 근접 시각·실제 포구 중심, 모든 각도·접합·대량 성능·패키징 미검증이다. 원본 기반 시험 포탑은 CIWS-B 1종뿐이고 나머지 8종의 실제 적용은 미완료다. 원본 회전 후보는 7종 반입됐으며 MM48·BF120은 별도 프로젝트에서 순차 처리 중이다. 기존 사용자 UI 3파일은 커밋에서 제외한다. 다음: 시험 CIWS-B 포구 중심·측면·실제 발사 렌더와 성능을 확인하고 무장 프로필별 9종 선택, 나머지 모델별 피치/포구를 완성한다.


**MC CIWS-B 실제 연결 시험 (코드 미빌드·미검증):** 수정한 v2 부품은 별도 UE 프로젝트에서 3/3 반입 후 새 에디터에서 원본 재질·LOD·UV 참조를 다시 읽었다([반입](validation/PlayUIR2/MC_CIWSB_포신후보_UE반입.json), [재로드](validation/PlayUIR2/MC_CIWSB_포신후보_UE재로드.json), [UE 경계](validation/PlayUIR2/MC_CIWSB_포신후보_UE경계.json)). 해시 일치 확인 후 세 파일을 본 프로젝트의 새 `WeaponsPitchTrial/ciws_beam_b`에 복사했다. 현재 `OVWeaponVisualComponent.cpp/.h`, `OVShip.cpp`, `OVPointDefenseSubsystem.cpp`, `OVWeaponVisualTests.cpp`에 `ov.Presentation.CIWSBTrial` 기본 0인 표시·발사점 실험을 작성 중이다. **아직 빌드·자동 검사·실제 발사·화면·패키징 검증 전이므로 활성화하거나 완성으로 판단하지 않는다.** 상하좌우 및 함선 회전에서 실제 표시 포구와 계산 발사점을 비교하는 새 테스트를 추가했다. 현재 원본 회전 후보 플라즈마·MM24 반입 에디터 두 개가 완료될 때까지 빌드 DLL을 변경하지 않는다. 다음: 해당 에디터 완료 보고와 생성 자산을 확인하고 닫힌 뒤 UBT 빌드, 새 시험 1개와 기존 전체 자동·2C·실제 PD 발사/피격 API·화면 및 포구/선체 간섭 검증을 실시한다. 이상이 있으면 기본 0을 유지한 채 수정한다. 다른 8종의 포신·실전 적용은 미완료이고 사용자 UI 3파일은 보존한다.


**MB CIWS-B 재질 분류 오류 수정 (진행 중):** RG200까지 회전 후보 5/9종이 반입됐다([RG200](validation/PlayUIR2/MA_RG200_회전후보_UE반입.json)). 이후 플라즈마·MM24는 서로 다른 대상 폴더를 동시에 처리 중이며 두 프로세스가 끝나면 결과를 각각 확인한다. 첫 포신 UE 격리 시험 보고서는 `passed=true`였지만 FBX 내보내기에서 반복 변수 오류로 원본 몸체·포신까지 시험 연결부로 잘못 표시해 세 부품에 기본 재질이 연결됐다([오류 증거](validation/PlayUIR2/MB_CIWSB_재질분류_초기오류.json)); 이 결과는 실패로 취급하며 본 게임에 복사하지 않는다. `ExportWeaponPitchCandidate.py`를 수정하여 2차 FBX의 분류가 원본 몸체/원본 포신/시험 연결부 순서임을 확인하고 Blender 재반입했다([분류](validation/PlayUIR2/MB_CIWSB_포신FBX_v2.json), [재반입](validation/PlayUIR2/MB_CIWSB_포신FBX_v2_재반입.json)). `ImportWeaponPitchCandidate.py`에도 부품 이름·순서·분류 강제 검사를 추가했다. 2차 UE 반입은 원본 프로젝트를 건드리지 않는 별도 임시 프로젝트에서 실행 중이다. 다음: 2차의 원본 재질·LOD 재로드 검사 후 신규 폴더로만 본 프로젝트에 반입하고 실제 장착·포구·발사 및 화면 검증을 수행한다. 원본 9종의 게임 적용은 미완료다.


**LZ CIWS-B 포신 분리 FBX 준비 (전장 미적용):** LY 후보의 원본 기반 몸체·포신과 별도 시험 연결부를 각 FBX로 분리하고 Blender에 다시 반입하여 3/3 삼각형·UV 레이어·파일 해시를 확인했다([결과](validation/PlayUIR2/LZ_CIWSB_포신후보_FBX검사.json)). 연결부는 원본이 아닌 시험 형상이다. `ImportWeaponPitchCandidate.py`는 `/Game/Presentation/WeaponsPitchTrial/ciws_beam_b`에 반입할 준비 코드이며 **아직 실행·검증하지 않았다.** 현재 회전 후보의 순차 UE 반입이 끝나면 새 에디터로 `$env:OV_WEAPON_PITCH_ID='ciws_beam_b'; $env:OV_WEAPON_PITCH_RUN='first'` 설정 후 `ImportWeaponPitchCandidate.py`를 실행하고 보고서·재로드·노멀·Boolean 신규 면 UV·포구 좌표를 검사한다. 실제 부품 조립과 사격 연동, 남은 8종의 포신 분리, 직접 화면·입력은 미완료다. 기존 사용자 UI 3파일은 보존한다.


**LY 접합 대안과 4종 반입 (진행 중):** SHC400 회전 후보도 원본 재질·시험 LOD로 격리 반입되어 현재 CIWS-B·CIWS-6·LB30·SHC400의 4/9종이다([SHC400](validation/PlayUIR2/LY_SHC400_회전후보_UE반입.json)); 나머지는 순차 처리 중이다. CIWS-B 원본 복사본의 반지름 0.4 여유 공간에 작은 별도 연결부를 부착하고 회전부를 0.001 높인 후보에서 -180/-90/0/90/180도 좌우 회전과 -15~90도 고저각(15도 간격) 40개 조합을 표면 BVH로 측정했다. 덮개를 제외한 받침/본체·포신/본체·포신/받침·연결부/본체·연결부/받침 교차는 모두 0이었다([측정](validation/PlayUIR2/LY_CIWSB_연결부_간섭검사.json), [고저 30도 형상](validation/PlayUIR2/LY_CIWSB_연결부_시험.png)). 개별 부품 내부의 의도된 접합은 제외했고 이산 표본이며 연속 각도, 측면 설치, 원본 텍스처/Boolean 신규 면 UV, 포구, 실제 게임의 위치·회전·사격·성능을 확인하지 않았다. 기존 일반 피치 검사에서는 Boolean이 평면 캡을 대체해 `BODY-CAP-UV`가 실패하므로 성공으로 기록하지 않는다. 게임에는 적용하지 않았으며 작은 연결부는 원본이 아닌 시험용 추가 형상이다. 다음: CIWS-B 3부품을 별도 UE 자산으로 반입해 원본 재질·UV·포구와 실제 발사를 검증하고 다른 8종에도 모델별 축을 찾는다.


**LX 원본 회전 후보 3종 격리 반입 (진행 중):** LB30의 원본 재질 참조 받침·회전부와 100%/5%/1% 시험 LOD를 별도 UE 폴더에 추가했다([결과](validation/PlayUIR2/LX_LB30_회전후보_UE반입.json)). 현재 CIWS-B·CIWS-6·LB30 3/9종 반입, 나머지 6종은 순차 처리 중이다. 기존 결과를 덮어쓰지 않고 재개하려면 먼저 열린 UE 작업이 종료됐는지 확인한 뒤 `Unreal/OrbitalVanguard/Tools/RunWeaponYawImports.ps1 -Ids @('heavy_cannon_shc400','railgun_rg200','plasma_heavy_cannon','missile_pod_mm24','missile_pod_mm48','naval_gun_bf120') -RunId retry1`를 실행한다. 스크립트는 기존 로그·결과·에셋을 보호한다. 이들은 모두 전장 미적용이다. 회전축·피치·포구·원본 재질의 화면·실제 전투·성능 검증이 남는다. 기존 렌더 켠 D116 79/79, 2C 78/78, 통합 29사례·268검사는 LU 및 LS 기록을 참조한다. 사용자 UI 3파일은 보존한다.


**LW 회전 후보 반입과 포신 접합 대안 (진행 중):** CIWS-6 회전 후보도 원본 재질과 시험 LOD를 사용해 UE에 격리 반입됐다([결과](validation/PlayUIR2/LW_CIWS6_회전후보_UE반입.json)); 현재 CIWS-B·CIWS-6 두 종이며 나머지 순차 반입 중이다. `ValidateWeaponYawCandidatesUE.py`는 모든 반입이 끝난 뒤 새 에디터에서 원본 재질·LOD·UV를 확인할 도구다. CIWS-B의 원본 복사본에서 구형 여유 공간(반지름 0.35)을 잘라낸 시험은 표본 -30~30도에서 포신/본체 표면 교차가 0이었지만 접합부가 떠 보였다([검사](validation/PlayUIR2/LW_CIWSB_구형접합_검사.json)). 원통형 여유 공간과 임시 축을 둔 시험도 -30~30도는 0이나 -90도에서 본체 1000·받침 1400, +90도 본체 243 교차가 있고 임시 축이 눈에 띈다([검사](validation/PlayUIR2/LW_CIWSB_원통접합_검사.json), [시험 화면](validation/PlayUIR2/LW_CIWSB_원통접합_시험.png)). 두 검사에서 기존 `BODY-CAP-UV`는 평면 캡 대신 Boolean 곡면이 되어 실패한다. UV 레이어 자체는 있으나 신규 면의 UV와 화면 재질은 검증하지 않았다. `BuildPitchReliefTrial.py`의 두 시도 모두 원본과 게임에 적용하지 않았다. 다음: 잔여 7종 격리 반입 완료·재로드, 원본별 포구와 관절을 보정해 전체 각도·선체 간섭·재질·성능·게임 실제 발사를 확인한다. 단순 간격 조절로 9종 완료로 처리하지 않는다.


**LV 원본 분리 FBX·첫 UE 시험 자산 (전장 적용 미완료):** 9종을 받침과 회전부 FBX로 내보내 각각 Blender 재반입한 결과 18/18에서 삼각형 수·UV·입력 SHA가 보존됐다([결과](validation/PlayUIR2/LV_원본무장9종_분리FBX검사.json)). `ExportWeaponYawCandidate.py`와 `ValidateWeaponYawExport.py`는 원본 .blend를 저장하지 않는다. CIWS-B의 두 부분을 `/Game/Presentation/WeaponsYawTrial/ciws_beam_b/`에 격리 반입하고 기존 원본 재질 및 시험 LOD 100%/5%/1%를 연결했다([결과](validation/PlayUIR2/LV_CIWSB_회전후보_UE반입.json)). 첫 UE 반입은 기본 퇴화 삼각형 제거로 원본 삼각형 수가 191개 차이나 실패했고([기록](validation/PlayUIR2/LV_CIWSB_UE반입_초기실패.json)), 제거를 끄고 다시 실행했다. 스무딩 그룹 경고가 있어 화면 노멀·재질은 별도 확인해야 한다. CIWS-B 상하 회전 후보는 계층 구조 검사는 통과했지만 절단면 제외 표면 교차가 30도 458개, -30도 654개 등으로 나타나([검사](validation/PlayUIR2/LV_CIWSB_피치후보_간섭.json)) 미승인이다. 9종의 UE 회전 후보 격리 반입은 순차 진행 중이며 회전 후보도 실제 전장의 무장이 아니다. 다음: 완료 보고서·재로드 검증을 수집하고 포신 축/접합부·포구를 개별 수정한다. 실제 교전 장착, 시각/직접 입력, 전투 성능 및 패키징은 미검증이다. 사용자 UI 3파일은 커밋에서 제외한다.


**LU 회귀·후보 간격 검증 (원본 전장 적용 미완료):** 최신 기본 코드의 기존 D116 전투 PIE API는 렌더러를 켠 에디터에서 [79/79 통과](validation/PlayUIR2/LU_D116_API.json)했다(`AssaultDisarm_LU_D116_Rendered.log`). 선행 `-nullrhi` 실행은 상세창 뒤 클릭 영역 1건에서 실패하여 [실패 결과](validation/PlayUIR2/LT_D116_API.json)를 보존했다. 렌더 없는 실행과 렌더 실행 결과를 구분하며 물리 입력 검증은 아니다. 9종 분리 후보에서 상부를 원본 정규화 좌표로 0.001만큼 높이는 읽기 전용 시험을 추가했을 때 -90/-45/0/45/90도 45개 모두 절단 덮개를 제외한 표면 교차가 0이었다([측정](validation/PlayUIR2/LU_원본무장9종_분리간격검사.json)). 다섯 각도 표면 교차만의 결과이며 모든 각도에서의 거리, 균열·떠 보임, 적절한 회전축, 피치·포구·재질·선체 장착, 실제 게임 화면/성능 확인이 아니다. `InspectTurretIntersections.py`의 선택 인자는 후보 파일을 저장하거나 변경하지 않는다. 다음은 모델별 회전축과 피치·포구를 확정하고 원본 재질·LOD·측면 슬롯을 검증할 수 있는 시험 자산을 생성하여 실제 게임 발사점과 연결하는 것이다. 이전 [LN 2C 실패](validation/PlayUIR2/LN_2C_API.json)는 F6에 신규 PD가 생긴 것을 과거 장면의 잔여물로 본 기대값 불일치이며 LQ에서 실제 등록 여부를 검사하도록 수정해 78/78로 재검증했다. 사용자 미커밋 UI 3파일은 유지한다.


**LT 원본 무장 9종 회전 후보 (미적용):** `BuildWeaponYawCandidateBatch.py`로 준비 원본의 해시를 확인한 뒤 별도 복사본 9종의 수평 분리 후보를 만들었다. 1차에서 플라즈마 음수 지수 표기 인자 전달이 실패해 `--key=value`로 수정·재시도했고, `--resume`으로 완료 후보를 보존하며 9/9 결과를 재확인했다. Blender에서 절단면 덮개를 제외하고 -90/-45/0/45/90도 표면 교차를 검사한 [측정](validation/PlayUIR2/LS_원본무장9종_분리후보.json)은 9종 모두 0도에서 59~234개, 5종은 다른 각도에서도 1~3개를 보고했다. 0도 값에는 절단 경계의 접촉이 섞일 수 있으므로 숫자만으로 시각적 관통 깊이를 단정하지 않는다. 9종 각각 상하 분리만 한 시험이며 피치 축·포구·UV와 원본 재질·측면 장착·선체 접합·대량 렌더 성능은 미확인이다. 특히 상부만 61만~256만 면이어서 그대로 다수 포탑에 배치할 수 있다고 가정하지 않는다. 후보는 사용자 문서 `OrbitalVanguardAssets/Prepared/PlayUI_R2_WeaponYawCandidates_v1`에 있고 게임·기존 UE 자산은 변경하지 않았다. **원본 9종 전장 적용은 미완료.** 다음: 후보별 실제 결합 경계·전방·피치·포구를 보정하고 시험 LOD와 원본 재질을 유지해 UE에 격리 반입, 상하좌우 장착·발사와 실제 화면/성능을 검증한 뒤 기본 적용한다.


**LS 통합 임무 전체 회귀 및 무장 분리 준비 (진행 중):** 기본 도면·충돌과 자동 임무 지휘를 켠 최신 코드에서 `ValidateIntegratedMission.py`를 UE 에디터로 직접 실행하여 [29사례·268검사](validation/PlayUIR2/LP_FullMission_API.json) 완료·통과했다. 실제 나포 후 회수 승리 1, 패배 8, 개별 제한 시간까지 진행 중 20이며 기능 검사 통과를 밸런스 완성으로 해석하지 않는다. 로그는 `Unreal/OrbitalVanguard/Saved/Logs/AssaultDisarm_LP_FullMission.log`다. 최신 2C PIE 78/78, C++ 빌드와 자동 123/123은 LQ 기록 참조. 미커밋 사용자 UI 3파일이 빌드에 포함됐으나 커밋에서 제외한다. `RenderWeaponSourceOrthos.py`는 원본 9종의 정면·측면·상부 확인 이미지를 로컬 `Saved/Validation/WeaponSourceOrthos`에 생성한다. 원본 9종의 단일 메시는 별도 UE 폴더에 격리되어 있으며 가동 포탑으로 전장에 적용된 상태가 아니다. 다음: 복사본에서 모델별 회전부 경계·축·포구·재질을 확인하고 실제 장착 및 회전/발사/피격·성능·화면을 검증한다. 직접 마우스·키보드, 패키징, 전체 표면 충돌과 대규모 성능은 미검증이다.

**LR 원본 무장 회전축 조사 (미완료):** 9종 전체 원본 준비 FBX에서 각각 100개 높이 구간의 정점 수와 XY 범위를 비파괴 측정했다([900개 단면](validation/PlayUIR2/LR_원본무장9종_수평단면.json), `InspectWeaponSourceSlices.py`). 원본 준비본 해시를 확인했으며, 이 단면은 자동 절단면·피벗이나 가동을 확정하지 않는다. 다음은 각 모델의 접합 경계와 좌우/상하 회전축·포구를 식별하고 분리한 복사본의 원본 재질·모든 작동 각도 간섭·실제 발사와 성능을 검증하는 것이다. UE 정적 9종을 게임에 실제 무장으로 붙인 것은 아직 아니다. 최신 통합 임무 29사례는 별도로 실행 중이며 완료 전 결과를 성공으로 기록하지 않는다.

**LQ 도면 기본 설정·원본 UE 격리 반입 (진행 중):** 14종 302개 근사 충돌 상자와 도면 슬롯은 기본 활성, F6 요격 슬롯도 실제 시스템에 등록된다. 무장 무력화는 가려진 무장을 피하고 실제 접근 가능한 무장을 선택한다. 자동 임무 지휘는 강습 후 공격 무장 무력화를 한 번 지시하고 함재기 선체 공격을 보류하며 사용자의 후속 목표·수동 발사·강제 무장·기발사체를 보호한다. `AssaultDisarm_LM_Build.log` 성공, 자동 `AssaultDisarm_LM_Automation.log` 123/123, [최신 기본 2C PIE API 78/78](validation/PlayUIR2/LQ_2C_API.json). F6 정리 검사는 새 F6 PD를 이전 장면 잔여물과 구분하도록 원래 ID를 유지하며 강화했다. 초기 [LO](validation/PlayUIR2/LO_2C_API.json)는 과거 기대값, [LP](validation/PlayUIR2/LP_2C_API.json)는 검사 스크립트 변수 오류로 실패했고 LQ에서 수정·재실행했다. LH 코드의 통합 임무 대표 2사례·24검사는 성공했으나 최신 전체 29사례는 제한 없이 재실행 중이다. 원본 무장 9종의 전체 메시·원본 텍스처를 `/Game/Presentation/WeaponsFull/<id>`에 덮어쓰기 없이 격리 반입하고 새 에디터에서 9/9 재로드했다([상세·해시](validation/PlayUIR2/LP_원본무장9종_UE격리반입.json)). 54개 Git LFS 에셋 약 882.42MiB다. **정적 단일 원본 반입일 뿐 실제 포탑 회전부 분리·포구·장착·전장 적용은 미완료**다. 다음: 최신 29사례 완료 결과를 저장하고, 9종의 가동 축·메시 접합·포구와 원본 재질을 검증해 게임 무장에 연결한다. 원본 3D 전장 적용, 직접 입력/화면·패키징·대량 성능은 미검증이며 사용자 UI 미커밋 3파일은 보존한다.

**LM 도면·충돌 기본 적용 및 임무 대표 회귀 (원본 무장 미완료):** 도면 슬롯/선체별 근사 충돌을 기본 활성화하고 F6 요격 슬롯도 실제 PD에 등록했다. 측면 PD의 실제 `LocalSurfaceNormal`이 렌더 구성에서 누락되던 문제를 수정했다. 무장 무력화 명령은 새 충돌 상자에 가려진 첫 무장에 쏴 선체를 맞히지 않도록 실제 충돌 경로상 도달 가능한 관측 무장을 선택하고, 모두 가려졌으면 발사 대기와 한국어 이유를 표시한다. 기존 PC14 차폐 검사는 살아 있는 다른 무장을 선택하는 새 동작을 구분해, 유일한 무장이 가려질 때 발사와 선체 피해가 일어나지 않는지 유지 검증했다. 자동 강습 임무는 출발 시 공격 무장 무력화를 한 번 지시하고, 함재기의 목표 선체 공격을 보류한다. 사용자의 수동 사격·이후 목표 변경·강제 무장·발사된 공격을 보존하는 자동 검사가 있다. `AssaultDisarm_LM_Build.log` 성공, `AssaultDisarm_LM_Automation.log` 123/123. 이전 LH 코드의 [통합 임무 대표 2사례·24검사](validation/PlayUIR2/LH_Mission_API.json) 통과: 10명 진입·함교 점령·8명 실제 회수. 이후 추가된 표시 방향/상태 문구 변경이 적용된 최종 코드의 PIE는 재실행 필요. 최초 보류만 쓴 LB 전체 시도는 25/29사례에서 360초 제한으로 중단됐고 그 25사례에 나포 후 회수 성공은 없었다([미완료 결과](validation/PlayUIR2/LB_FullMission_API.json)). LD 무장 무력화 대안도 차폐 확인 수정 이전에는 실패했다([기록](validation/PlayUIR2/LD_Mission_API.json)). 이전 LJ 2C 실패는 F6에 실제 PD를 등록하게 된 의도된 변화와 검사 기대값 차이이며, 동일 F6 복구 ID를 유지하고 실제 등록 수를 추가 검사하도록 갱신했다. 변경된 검사로 최신 PIE 검증이 필요하다. 원본 9종 전체 메시·4종 텍스처를 별도 복사하고 Blender 재반입·원본 해시 검사는 [9/9 성공](validation/PlayUIR2/LF_원본무장9종_재반입검사.json)이다. 현재 `/Game/Presentation/WeaponsFull/`에 개별 격리 반입을 진행 중이며 원본 정적 에셋만으로 가동/전장 적용 완료가 아니다. **남음:** 반입 결과 보존, 9종의 회전부 분리·피벗·원본 포구·재질·성능 검증과 실제 무장 프로필 연결, 최신 코드의 2C/통합 전체 시드 및 직접 입력·화면 확인. 근사 충돌의 희소 표면/다른 각도·성능, 방공함 시험 구성의 일반 무장 2→1 변화, 수송선 미표시·강습선 제외는 별도 한계다. 사용자 미커밋 UI 3파일은 보존한다.

**LB 원본 무장 9종 준비:** `PrepareWeaponFullSources.py`로 BF120·LB30·CIWS-6·SHC400·RG200·플라즈마 중포·MM24·MM48·CIWS-B의 전체 메시와 각 4개 내장 텍스처를 사용자 문서의 `OrbitalVanguardAssets/Prepared/PlayUI_R2_WeaponFullSources_v1`에 별도 추출했다. 원본 FBX 해시는 9종 모두 변하지 않았고 총 준비본은 약 0.76GiB다([보고](validation/PlayUIR2/LB_원본무장9종_준비.json)). **이는 분리·가동·UE 반입·전장 적용이 아니며** 메시 대부분이 단일 연결 성분이다. 다음은 실제 피벗·베이스/회전부/포신 경계 및 각도 간섭을 보정하고 색·재질·성능·실제 포구와 무장별 연결을 검증한다. 변경된 게임 로직이나 새 빌드 검증은 없다. 도면/충돌과 자동 보류 기본값은 0으로 유지한다. 통합 임무 전체 시드 검사는 별도 실행 중이며 끝나지 않은 결과를 성공으로 기록하지 않는다.

**LA 통합 임무 회귀 후속 (미해결):** KX 코어 파괴를 막기 위해 시험 임무의 자동 지휘에서 강습 출발 후 목표에 대한 신규 자동 공격을 보류하고 함재기·함선이 다른 적을 찾는 대안을 시험했다. 수동 발사 요청·사용자 강제 무장·이미 발사된 공격과 자동화 설정을 보존하며 자동 보류 범위·실제 수동 발사 테스트가 통과했다. [KY](validation/PlayUIR2/KY_Mission_API.json)와 [KZ](validation/PlayUIR2/KZ_Mission_API.json) 대표 2사례는 쉴드 제거→10명 진입→함교 점령까지 이르렀지만 아군 항모와 수송선이 적 공격으로 완파돼 8명이 회수 대기했고 600초 내 실제 회수·승리 검사가 실패했다. KZ 로그의 적 항모 공격은 아군 항모의 `D2_X2_Y1` 코어를 파괴했다. 테스트 완화를 하지 않았으며 자동 지휘 대안 `ov.Mission.ExperimentalAssaultHold`와 도면/충돌 `ov.Calibration.MarkedMounts`는 기본값 0이다. 도면 시험 모드를 켠 F6에서도 실제 요격 제어 시설과 노란 슬롯을 생성하고 PD 시스템에 등록하도록 경로를 추가했다. `FOVMarkedEquippedMountsTest`가 시험 모드를 켜 F6의 실제 등록·무장 HP를 확인한다. `AssaultHold_LA_Build.log` 빌드 성공, `AssaultHold_LA_Automation.log` 자동 122/122(자동 보류 중 명시 수동 사격 포함), 최신 기본값 PIE [D116 79/79](validation/PlayUIR2/LA_D116_API.json), [2C 77/77](validation/PlayUIR2/LA_2C_API.json). 사용자 UI 미커밋 3파일이 빌드에 포함됐으나 커밋에서 제외한다. **남음:** 적 함대의 코어 파괴·강습선 손실 경로를 측정하고 정상 수동/자동 지휘와 실제 회수까지 기존 통합 검사를 통과해야 한다. 전용 자동 보류는 아직 검증되지 않았으므로 기본 적용하지 않는다. 양측 자동 설정·기발사체·강제 사격과 선내 보호를 유지한 해결책을 검증한 후 도면/충돌을 기본 활성화한다. 원본 무장 9종의 분리·피벗·재질·포구·적용과 사용자 화면 검증은 아직 미완료다.

**KX 임무 회귀 원인 추적:** `MarkedHit_KU_Mission.log`의 실패 직전 공격 `1258`은 아군 항모 `OVShip_0`의 `Weapon_1`이 적 항모 `OVShip_6`에 명중했고, `OVDamage event=658`은 하부 장갑 `Armor_F5_R1_C1`, 2층 중앙 `D2_X2_Y1`, 선체 피해 39, `wreck=1`로 기록됐다. `MakeTestLayout`에서 3층 함체의 코어는 `D2_X2_Y1`이고 `ApplyWorldHit`은 파괴된 상하 장갑/시설 뒤로 2층을 관통시킨다. 따라서 새 상자 접촉면으로 하부 관통·코어 파괴가 발생한 것이 목표 완파의 직접 경로라는 근거가 있다. 다만 상자 근사나 자동 교전 명령 중 어느 쪽을 조정해야 하는지는 다른 각도·기존 규칙·사용자 조작으로 추가 검증해야 하며, 피해를 일괄 낮추거나 회귀 검사를 약화하지 않는다. 도면 장착과 후보 상자는 기본 비활성으로 유지한다.

**KW 선체 충돌·피격 검증 (부분 완료, 기본 적용 보류):** KQ의 14종 302개 상자를 `GenerateHullCollisionData.py`로 런타임 데이터에 생성하고 도면 장착 시험 스위치와 연결했다. UE 실제 `RequestFire`와 발사체 시뮬레이션에서 표시점 129개 각각에 빔·포탄을 수직/사선 두 방향으로 발사한 516/516개 포탑 피격 사례가 통과했다(`MarkedHit_KT_Automation.log`). 14종 × 상하좌우 × 빔/포탄 112사례는 장갑·시설 슬롯·선체 피해 연결까지 통과했다(`MarkedHit_KW_HullDamage.log`). 이는 고정 2방향/4방향 시험이며 모든 각도·표면·성능을 보장하지 않는다. 선체별 후보와 표시점은 기존 데이터로 남고 시험 스위치 `ov.Calibration.MarkedMounts 1`로 적용한다. 기본값을 1로 둔 KU 코드의 전체 자동 121/121, [D116 PIE 79/79](validation/PlayUIR2/KU_D116_API.json), [2C PIE 77/77](validation/PlayUIR2/KU_2C_API.json)이 통과했다. 그러나 [통합 임무 대표 2사례](validation/PlayUIR2/KU_Mission_API.json)는 19검사 중 종단 나포·회수 검사에 실패했다. 같은 시드의 이전 KN 성공에서는 강습선 진입 후 회수됐지만 KU에서는 쉴드 제거 약 150.8초, 강습 출발 후 목표가 약 156.5초에 완파돼 진입 전에 패배했다. 피해 수치·체력을 인위적으로 조정하거나 검사를 약화하지 않았으며 기본 스위치를 0으로 되돌렸다. 재설계 시 실제 공격 궤적·포탑/선체/시설 명중 및 목표 완파 원인을 비교하고 플레이어 수동 사격·기발사 공격·내부 아군 보호를 보존해야 한다. F6 `OVCalibration::Start`는 공격 무장만 등록하며 노란 PD 장착/등록이 누락돼 별도 해결이 필요하다. 최종 기본값 KV 빌드 성공·전체 자동 121/121, 이후 시설 슬롯 확인만 강화한 KW 빌드와 해당 112사례 성공. [단일 비렌더 API 시간 비교](validation/PlayUIR2/KU_충돌후보_API시간비교.json)는 일반 장면 14.705→18.583ms, 혼성 22.405→25.686ms/게임초이며 프레임 성능 보장이 아니다. 원본 3D 무장 9종과 강습선 수정은 미완료/제외, 직접 화면·입력·패키징·대규모 성능 미검증. 기존 사용자 UI 미커밋 3파일은 보존했다. 다음: 통합 임무의 목표 완파 원인을 정확히 계측해 합당한 전투/임무 해결책을 적용하고 추가 방향·성능 회귀와 F6 PD 등록을 검증한 뒤 기본값을 켠다. 이어 원본 무장별 가동부·포구·재질·접합을 구현·검증한다.

**KQ 선체별 충돌 후보 (미적용):** `BuildMarkedHullCollisionCandidates.py`로 사용자 표시가 있는 14종 원본 선체에서 각 최대 27개의 충돌 상자 후보를 제작했다([후보·FBX 해시](validation/PlayUIR2/KQ_선체충돌_후보.json)). 훈련에 사용하지 않은 수직 표면 표본 2,092개 중 2,065개에서 상하 양 끝이 상자에 포함됐으며 27개는 누락됐다. `AuditMarkedHullCollisionCandidates.py`의 단순 표시면 수직 입사 기하 계산에서는 129개 표시점 중 상자가 무장 피격 구를 먼저 가리는 경우가 0개였다([기하 검사](validation/PlayUIR2/KQ_선체충돌_기하검사.json), 재실행 일치). 이는 Blender 표면 샘플과 단일 방향 기하 비교이고 **UE 실제 공격·포탄·장갑·시설·사선·후방·성능 검증이 아니다.** 후보는 게임에 적용하지 않았고 도면 장착의 기본 스위치는 여전히 꺼져 있다. 다음은 UE 실제 빔/고속 포탄의 표시 무장 명중과 선체·장갑·시설 경로, 누락된 표본과 측면/사선, 원본 OBB 대비 전투·성능을 14종에 검증하고 수정하는 것이다. 원본 3D 무장 9종 적용은 미완료다.

**KP 길이 변경·도면 장착 시험 (부분 완료):** 원본 선체 메시 실제 X 길이를 기준으로 강습선을 제외한 15종에 소형:중형:대형:초대형 1:4:16:32를 적용했다. 수송선은 D119에 따라 중형 크기이며 강습선은 이번 범위에서 제외해 기존 크기를 유지한다. 함체 속도·피해 수치를 변경하지 않았다. 확대된 항공모함이 겹치지 않도록 F7 혼성 장면과 통합 임무의 시작 높이를 분리하고 기존 포드 거리 제한은 유지했다. 도면 일반/전용/PD 슬롯과 기존 장비 ID를 연결하고 좌우 PD 사각·전용 슬롯 프로필 제한을 구현했다. 사용자 도면의 방공함 일반 슬롯은 하나여서 **시험 모드에서만** 기존 공격 무장 두 개 중 하나만 기본 장착한다. 수송선은 도면 표시가 없어 기존 PD를 유지한다. 일반 슬롯의 서로 다른 무기 계열 교체 UI/동작은 아직 미구현이다. 기존 OBB 내부에 반지름 18의 피격 구가 완전히 가려지는 표시점이 95/129개여서([위험 목록](validation/PlayUIR2/KO_선체상자_무장피격_위험.json)) 도면 장착은 **기본 비활성**이다. `ov.Calibration.MarkedMounts 1` 후 F6/F7을 다시 시작하면 시험할 수 있으나 포탑 피격이 잘못될 수 있다. 기존 포탑·기능을 보존하기 위한 시험 스위치이며 완료 판정이 아니다. `MarkedMount_KP_Build.log` 빌드 성공, `MarkedMount_KP_Automation.log` 자동 119/119(시험 슬롯 연결·전용 제한·측면 PD·15종 길이·장면 간격 포함). 최신 기본값 PIE API는 [D116 79/79](validation/PlayUIR2/KP_D116_API.json), [2C 77/77](validation/PlayUIR2/KP_2C_API.json). 도면 장착 기본 활성화 상태의 이전 KN 코드는 [2C 77/77](validation/PlayUIR2/KN_2C_API.json), [통합 임무 대표 2사례 24/24](validation/PlayUIR2/KN_MissionSmoke_API.json)이나 이후 전용 프로필 제한/기본 스위치가 추가돼 최종 코드 검증으로 보지 않는다. KM 혼성 장면 사거리 문제는 이후 시작 높이 수정으로 해결했고 [실패 증거](validation/PlayUIR2/KM_2C_API.json)는 보존한다. 전체 29사례는 장시간 수행 중 중단되어 미완료다. 사용자의 UI 미커밋 3파일이 빌드에 포함됐지만 커밋에서 제외한다. **남음:** 14종별 선체 표면 근사 충돌을 만들어 모든 표시 포탑의 외부 빔·고속 투사체 피격과 선체/장갑/시설 피해·기존 전투량·성능을 검증한 후 도면 장착을 기본 적용한다. 원본 무장 9종의 가동부 분리·피벗·재질·포구·선체 간섭·전용 대함미사일 모델을 실제로 적용해야 한다. 현재 임시 무장 모델을 원본 완료로 표기하지 않는다. 원본 모델 전체 적용, 직접 화면 입력·장면 시각 확인, 패키징과 대량 성능은 미검증이다. 다음은 기존 PC14 27상자 시험을 토대로 선체별 충돌 후보와 정확도/전투 회귀 검증을 확장한다.

**KE 도면 후보 데이터와 UE 표면 확인:** 사용자가 서로 다른 면의 표시는 모두 독립 슬롯으로 확정했다. `OVMarkedSlots`에 함종·면·색상·영역별 ID를 가진 후보 129개를 생성 도구와 함께 추가했다. 초계함 4개와 나머지 표시가 있는 13종 125개를 실제 UE 원본 정적 메시의 LOD0 삼각형과 대조했다. 총 129/129개가 투영 방향 기준 1cm 이내이며 최대 0.9431cm다([검사](validation/PlayUIR2/KE_표시점_UE표면검사.json)). 이 검사는 슬롯 중심 표면 좌표만 확인하며 포탑 접합·충돌·발사·피격은 검증하지 않는다. `MarkedSlots_KE_Build.log` 빌드 성공, `MarkedSlots_KE_Automation.log` 116/116; 기존 미커밋 UI 3파일이 빌드에 포함됐지만 이번 커밋에서는 제외한다. 아직 후보를 실제 함선 장착 데이터에 연결하지 않았다. 방공함은 기존 공격 무장 2개지만 표시된 일반 슬롯은 1개이고 수송선은 표시가 없다(기존 PD 2개). 강습선은 이번 범위에서 제외한다. 다음: 실제 장비와 빈 슬롯을 분리하고 도면 슬롯에 전용·일반·PD를 연계한다. 선체 OBB보다 안쪽인 슬롯이 포탑 피격보다 먼저 선체에 맞는 문제를 검증·수정하고, 원본 무장·길이 1:4:16:32와 장면 간격·카메라를 적용한 후 빌드·전투·PIE·직접 화면을 각각 검증한다.

**KB 측면 장착 기초:** 사용자는 서로 다른 면의 표시가 각각 독립 슬롯이라고 확정했다. 무장 장착면 법선을 도입해 기존 공격 무장의 발사 사각·VLS 출발 경로·시각 회전을 연결했다. 법선 미지정 기존 무장은 상하 규칙을 유지하며, 측면 BF120 원본 시험 모델은 미지원으로 임시 모델을 사용한다. 빌드 성공, 자동 113/113, 전투 API 79/79. API 검사는 최종 BF120 법선 한 줄 수정 직전의 코드이며 최종 코드의 자동 검사는 재실행했다. 사용자 UI 미커밋 3파일은 보존하고 검사 작업 트리에는 포함했다. **도면 슬롯 배치·측면 요격 판정·원본 무장 전체·길이 1:4:16:32는 미완료다.** 강습선은 이번 단계에서 제외한다. 다음: 표시별 표면 좌표를 UE 메시와 대조하고 색상별 독립 슬롯을 실제 장착·PD와 연결하며, 크기 변경에 따른 충돌·전장·카메라를 함께 검증한다.

**JX 사용자 색상 표시의 3D 후보:** `ProjectWeaponMarks.py`로 16종 사용자 도면의 색상 후보 129개 중심을 해당 원본 선체 표면에 투영했고 129개가 메시와 교차했다([결과](validation/PlayUIR2/JX_무장표시_표면투영후보.json)). 예를 들어 초계함 위의 파란 두 영역과 좌·우 노란 영역이 각각 상부와 좌·우 표면에 투영된다. 도면의 2D 영역이 반드시 하나의 독립 무장 슬롯이라는 보장은 없으며 중복·모델별 회전·UE 변환·무기 타입·기존 충돌/사각은 별도 검증해야 한다. 원본 포탑을 배치하거나 게임 크기를 변경한 것은 아니다. 사용자 최신 지시에 따라 강습선 수정은 일단 제외하고 다른 함선의 슬롯·원본 무장·길이 1:4:16:32를 함께 계속한다. 다음: UE 메시에 실제 투영 좌표가 일치하는지 검증하고 슬롯 수/종류와 기존 시뮬레이션을 통합한다. 새 빌드·PIE 검증 없음. 사용자 UI 미커밋 3파일·원본 도면 보존.

**JW 강습선 지시:** 사용자는 강습선 상단에 원본 메시로 포함된 무장 형상을 지우고 그 자리에 요격 시스템을 두도록 확정했다. 원본 조사 `PlayUI_R2_CarrierAssault_v1_Blender.json`에서 해당 메시의 586,892개 정점은 하나의 연결 성분이다. 사용자 원본이나 UE 에셋을 아직 수정하지 않았으며 기존 무장 형상과 선체의 절단 경계·표면을 측정해 복사본으로 처리해야 한다. 이 요격기는 강습선의 기존 PD 1기와 연계하며 대함 공격 무장을 새로 부여하지 않는다. 길이 1:4:16:32, 도면별 슬롯, 원본 9종 무장 적용은 모두 진행 중이고 JW에서 새 빌드나 플레이 검증은 수행하지 않았다. 사용자 미커밋 UI와 도면은 유지한다.

**JV 사용자 도면·길이 비율 조사:** 최신 사용자 지시는 소형 기준 함체 **길이 1:4:16:32**이며 기존 부피 시험 비율을 대체한다. 사용자가 칠한 노랑·파랑·빨강은 각각 요격·일반·전용 무장 슬롯이다. 기존 ZIP과 현재 16개 도면을 읽기만 하여 색상 영역을 [후보 JSON](validation/PlayUIR2/JV_무장표시_영역후보.json)으로 추출했다(`InspectWeaponMarks.py`); 사용자 파일 SHA를 기록했다. 2D 색상 연결 영역은 하나의 실제 슬롯이나 고유 ID를 보장하지 않으며, 면별 중복·원본 크기·표면 3D 위치와 사각/발사/피격 검증이 필요하다. 강습선·수송선은 기존 ZIP 대비 표시 차이가 없으므로 슬롯 없음으로 추론하지 않는다. 기존 D116 장착/PD 수량·전용 정책과 사용자 표시가 충돌할 가능성도 비교해야 한다. 조사 단계이며 새 길이 적용, 포탑 재배치, 원본 무장 전체 적용과 신규 빌드·검증은 아직 하지 않았다. 다음은 16종별 실제 표시와 기존 무장 데이터를 대조하고, 투영·길이 확대에 따른 충돌·카메라·전투 규칙을 함께 구현한다. 기존 미커밋 UI 3파일은 보존한다.

**체급 부피 시험 적용 (JU):** 소형 충돌 경계 상자의 부피를 1로 하여 중형·대형·초대형을 4·16·32로 맞추는 시험 배율을 F6·F7·통합 임무·개발 생성에 적용했다. 공통 로컬 상자에 대한 선형 배율은 6 / 9.524 / 15.119 / 19.049이며 함체 HP·무기 수치 자체는 변경하지 않았다. 사거리 내 선체 접촉 범위는 달라지므로 전투 결과가 달라질 수 있다. 수송선은 확정 D119 기준으로 크기만 중형이며 D116 전투 메타데이터·능력치는 기존 소형 후보로 남아 있다. 원본 모델의 실제 기하 부피는 16종마다 다르고 6종 표면은 닫히지 않아 상자 기준 시험 비율과 다를 수 있다. [조사](validation/PlayUIR2/JU_16함체부피_조사.json). F5와 최초 조작 시험장은 종전 가상 함선을 유지한다.

`PlayUI_R2_JU_Build.log` 성공, `PlayUI_R2_JU_Automation.log` 112/112(실제 F6·개별 함체의 충돌 상자 부피 포함), [2A API 57/57](validation/PlayUIR2/JU_조작회귀_API.json), [2B-R API 79/79](validation/PlayUIR2/JU_전투회귀_API.json), [2C API 77/77](validation/PlayUIR2/JU_2C회귀_API.json), [16종 역할 API 270/270](validation/PlayUIR2/JU_함체역할_API.json), [통합 임무 29사례·316검사](validation/PlayUIR2/JU_통합임무_API.json), [3함종 PIE 렌더/API 7/7](validation/PlayUIR2/JU_화면_API.json). 기존 미커밋 UI 3파일이 함께 빌드된 작업 트리에서 검사했다. 원본 무장 전체와 좌우 장착의 발사/피격은 아직 미구현이다. 직접 입력·실제 선체 기하 부피·장기 성능·패키징은 미검증이다.

## 이전 조사 이력

**신규 요청 JU — 부피 비율과 사용자 무장 위치 지정:** 사용자가 체급별 비율 1:4:16:32는 길이가 아니라 부피라고 명확히 답했고, 무장 위치는 함선 이미지에 직접 표시하는 방식을 선택했다. 16종 원본의 상·하·좌·우 정사영을 만들어 `C:/Users/user/Documents/OrbitalVanguardAssets/WeaponPlacementGuide_v1/도면`에 보존하고 ZIP을 만들었다. [표시 안내](무장_배치_표시_안내.md), 재생성은 `RenderWeaponPlacementViews.py`와 `ComposeWeaponPlacementGuides.py`다. 생성한 초계함 4면을 직접 확인했고 전 16개 도면의 내용과 사용자 표시 결과는 아직 확인하지 않았다.

실제 기하 부피와 충돌 상자 비율은 다르다. [16종 부피 조사](validation/PlayUIR2/JU_16함체부피_조사.json)에서 6종은 표면이 완전히 닫히지 않아 기하 부피가 근사값이다. 현재 모델·충돌 크기와 무장 가동은 아직 바꾸지 않았다. D116 코드의 수송선 소형과 최신 D119 중형 차이를 크기 적용 전에 해결한다. **정확한 다음:** 열린 메시의 시험 부피 정책과 확정 체급에 맞춰 부피 비율을 산정하고 F6/F7/통합/개발 생성의 스케일·충돌·카메라 및 무장 발사/피격을 함께 수정·검증한다. 이미지에 사용자가 표시한 위치를 받기 전에도 원본 무장의 가동 분리·형상 검증은 진행할 수 있다. 원본 무장 전체 적용과 사용자 위치 반영은 미완료다. JU는 조사·도면만 작성했고 새 게임 빌드·자동 검사·실제 입력을 수행하지 않았다. 기존 미커밋 핀 항공기 UI 3파일은 보존한다.

**원본 함재기 표시 (JQ~JT):** 원본 FBX의 755,812 삼각형과 원본 해상도 맵을 별도 UE 에셋으로 반입하고 LOD1 37,790·LOD2 7,558 삼각형을 생성했다([원본 준비](validation/PlayUIR2/JT_함재기원본_준비.json), [임포트](validation/PlayUIR2/JT_함재기원본_임포트.json), [LOD](validation/PlayUIR2/JT_함재기원본_LOD.json)). 실제 항공기 기록의 위치·방향과 충돌 반경에 맞춘 렌더 인스턴스로 표시하며 기존 삼각형 표식과 상태·피해·재고는 보존한다. 원본 메시 크기는 시험용 표시 배율이며 최종 기체 크기·발진구 정렬 확정이 아니다. 컨트롤러 소유 컴포넌트로 만든 초기 시도는 숨김 객체 때문에 모델이 보이지 않아 [초기 화면](validation/PlayUIR2/JS_함재기미표시_초기실패.png)에 남겼고, 별도 표시 객체로 수정해 [확대 렌더](validation/PlayUIR2/JT_함재기원본_확대.png)에서 확인했다. 이 화면은 통상 줌 한계보다 가까운 API 검사 화면이며 실제 마우스 조작이 아니다.

`PlayUI_R2_JT_Build.log` 성공, `PlayUI_R2_JT_Automation.log` 자동 111/111, [항공기 표시 API 11/11](validation/PlayUIR2/JT_함재기표시_API.json)(실제 위치·ID·HP·장면 전환), [2C API 77/77](validation/PlayUIR2/JT_2C회귀_API.json), [렌더/API 5/5](validation/PlayUIR2/JT_함재기렌더_API.json). 기존 미커밋 OVHUD.cpp·OVHUD.h·ValidatePlayWindows.py가 함께 빌드된 작업 트리에서 검증했으며 커밋에는 포함하지 않았다. RTX 5070/DX11/1920×1080/1배속 18초 실제 렌더에서 6척·80기 기록 시 평균 8.49ms·p95 13.16ms, 9척·320기 기록 시 가장 혼잡한 4.51초 구간에 비행 318기·평균 8.94ms·p95 12.49ms였다([80기](validation/PlayUIR2/JT_함재기80_성능.json), [320기](validation/PlayUIR2/JT_함재기320_성능.json)). 단일 단기 표본이며 지속 최대부하나 장시간 성능 보장이 아니다. 물리 입력·패키지·일반 줌에서 식별성·소속 변경/나포 후 화면 및 최종 기체 색/발진구는 미검증이다.

**다음 작업:** 사용자는 좌우 포탑 장착도 허용했다. 현재 사각·VLS 발사 방향·피격은 장착점 Z의 부호만 사용하므로 좌우를 표시만 옮기면 사격 판정과 충돌이 어긋난다. 장착 면 법선과 실제 포구·피격·발사각을 함께 확장하고 기존 상하 레이아웃과 기발사 공격을 회귀 검증한다. 선체별 무장 간섭·접합을 측정하고 BF120 등 원본 무장 가동 분리와 전장 적용을 이어간다. 포탑 접합과 원본 무장 적용은 아직 미완료다.

## 과거 진행 기록

# 최근 진행: BF120 286조합 간섭 검사

**고정 창 시설 정보 (IW~IZ):** 아군 고정 함선의 시설 칸에 마우스를 올리면 전체 시설명·가동/점령/운영 인원 없음/파괴 상태·내구·필요 시 인원을 표시한다. 적 소속으로 바뀌면 기존 칸이 남아 있는 순간에도 내부 정보를 반환하지 않는다. [창 API 206/206](validation/PlayUIR2/IX_핀시설회귀_API.json)은 실제 시설의 인원 0·점령 전환과 프라이버시를 확인했고, [1280 렌더/API 9/9](validation/PlayUIR2/IY_핀시설렌더_API.json)·[화면](validation/PlayUIR2/IY_핀시설_1280.png), [1920 렌더/API 9/9](validation/PlayUIR2/IZ_핀시설렌더_API.json)·[화면](validation/PlayUIR2/IZ_핀시설_1920.png)을 확인했다. `PlayUI_R2_IW_Build.log` 성공, `PlayUI_R2_IZ_Automation.log` 전체 자동 104/104. 커서는 API로 이동했으며 실제 마우스 입력 검증이 아니다. 고정 창 전체 상세 기능이 완성됐다는 뜻은 아니다.


## 현재 요약과 다음 작업 — 2026-11-18

- **진행 중:** PLAY UI R2. 작업 브랜치 `codex/phase1-playground`, 이번 통합 회귀에 사용한 코드 `339430b3b3c7d76475601446f1bb0cbbd314be1c`. 최신 원격 `work`는 fetch 직후 기록한 `f0ac7fbd51f1888e1d74552e6ff302e8a464acfa`이며 `b7becc4` 이후 변경은 D123~D125 환경 규칙·환경 시험 및 관련 환경 UI다. 사용자가 이번 범위에서 환경 확장을 제외했으므로 코드에 구현하거나 기획 문서 전체를 덮어쓰지 않았다. 기존 PLAY UI R2 구현의 적용 기획 기준은 `b7becc4f7c785ad64657ef771ffff1c43546b540`이다. `git fetch origin work`에서는 로컬 `origin/work` 추적 참조가 자동 갱신되지 않았으므로 비교에는 기록한 `FETCH_HEAD` SHA를 사용했다.
- **완료된 일부:** 긴 이름의 명령 카드·전장·함대 목록 가독성, BF120 원본 기반 시험 포탑의 개발 창 적용/해제와 발사 원점 연결, 시험용 PC14 복합 충돌 경계와 검증. 기존 항공대 버튼·시설 페이지 개선도 유지한다.
- **검증:** Win64 Development Editor 빌드 성공, 자동 104/104, 2A API 57/57, 2B API 50/50, 2C API 77/77, 통합 임무 29사례·316/316 및 기존 검사 ID 순서 일치. 개발 창 API 36/36, BF120 개발·기발사 탄 API 32/32. 캡처와 합성 이벤트는 직접 마우스/키보드 검증이 아니다. `tools/check_docs.py`의 기존 상대 링크와 의도적 경로 안내 충돌을 고쳐 78문서·1,433링크 검사 통과.
- **미완료:** 원본 모델의 기본 장면 적용과 9종 무장 가동·접합·재질, MM24 상하 접합, 핀별 전체 상세·무장 실시간 뷰·남은 항공대/사건 UI, 전체 성능 및 직접 입력 검증. PC14 시험 충돌 상자 체적은 기존 OBB의 17.2%여서 전투 영향 평가 없이 기본 적용하지 않았다. BF120과 MM24는 원본 기반 시험본이며 최종 원본 적용 완료가 아니다.
- **정확한 다음:** MM24 원본의 실제 회전축·접합면을 추가 조사해 큰 빈 공간 없는 형상을 제작하고 피벗/간섭/재질/전장 발사를 검증한다. 동시에 PC14 충돌 후보의 표면 오차·방향별 피해·성능을 비교해 기본 적용 가능성을 판단하고, 남은 핀 상세·무장/항공대 UI를 이어 구현한다. 전체 요청은 아직 완료되지 않았다.

## 이전 상세 기록


**MM24 원본 지지대 칼라 시험 — 적용 보류 (IP~IR):** 초기 지지대 복사본에서 회전축 주변 형상을 추출해 포드에 연결하고 더 큰 공간을 지지대에 만들었다([제작](validation/PlayUIR2/IP_MM24칼라_제작.json)). 두 입력 해시는 보존되고 지지대·포드의 경계/비다양체 간선은 0이었다. [5각도 검사](validation/PlayUIR2/IQ_MM24칼라_간섭.json)는 -30/-15/0/+15/+30도 교차 0/0/51/135/0쌍이다. [교차면 범위](validation/PlayUIR2/IR_MM24칼라_간섭위치.json)에서 +15도는 한 지지대 삼각형 중심에 집중됐으나 실제 접촉 위치와 관통은 별도 확인이 필요하다. [+15도](validation/PlayUIR2/IP_MM24칼라_15.png)·[-15도](validation/PlayUIR2/IP_MM24칼라_-15.png)에 여전히 큰 빈 공간이 보여 채택하지 않았다. 시험본 `C:/Users/user/Documents/OrbitalVanguardAssets/Prepared/PlayUI_R2_MM24_CollarTrial_v1`; 원본·기존 게임은 변경하지 않았다. 다음은 큰 절단 형상을 되돌린 복사본에서 실제 회전축·연결면을 근거로 지지 형상을 재설계하고 여러 각도/재질을 검증한다.


**MM24 접합 여유 공간 시험 — 적용 보류 (IM~IO):** [교차 위치 조사](validation/PlayUIR2/IM_MM24접합간섭위치.json)를 근거로 기존 시험 복사본의 지지부에 두 시험 공간을 불린 절단했다([제작](validation/PlayUIR2/IN_MM24여유공간_제작.json)). 입력 해시는 유지됐고 지지부 비다양체 간선은 1→0이 됐다. [5각도 교차](validation/PlayUIR2/IO_MM24여유공간_간섭.json)는 -30/-15/0/+15/+30도에서 82/5/61/214/87쌍으로 줄었으나 0이 아니며, [+15도](validation/PlayUIR2/IN_MM24여유공간_15.png)·[-15도](validation/PlayUIR2/IN_MM24여유공간_-15.png)에서 지지부가 크게 비어 보인다. 임시 단면의 접촉/관통 구별과 연속 각도는 미검증이며 이 후보는 채택하지 않았다. 시험본은 `C:/Users/user/Documents/OrbitalVanguardAssets/Prepared/PlayUI_R2_MM24_ClearanceTrial_v1`. 다음: 지지부를 보존하는 회전축·연결 칼라 및 국소 공간을 설계하고 외형/간섭/재질을 재검증한다.


**MM24 상하 분리 첫 시험 — 적용 보류 (IJ~IL):** 원본 기반 회전부 복사본을 100개 높이 구간으로 조사한 [단면](validation/PlayUIR2/IJ_MM24상하단면.json)과 측면 외형을 근거로 Z=-0.23 시험 절단·X축 피벗을 사용했다. 원본은 전후 해시가 같고 [제작](validation/PlayUIR2/IK_MM24상하시험_제작.json), [0도](validation/PlayUIR2/IK_MM24상하시험_0.png), [+15도](validation/PlayUIR2/IK_MM24상하시험_15.png), [-15도](validation/PlayUIR2/IK_MM24상하시험_-15.png) 복사본을 남겼다. [임시 절단면 제외 검사](validation/PlayUIR2/IL_MM24상하간섭.json)에서 -30/-15/0/+15/+30도 발사기·지지부 표면 교차가 4242/1248/169/713/1791쌍이며 지지부에 비다양체 간선 1개가 있다. 표면 교차는 접촉과 관통을 구분하지 않지만 화면에도 틈과 겹침이 보여 적용하지 않았다. 시험 파일은 `C:/Users/user/Documents/OrbitalVanguardAssets/Prepared/PlayUI_R2_MM24_PitchTrial_v1`. 다음: 실제 축·접합 위치 조사와 지지부/발사기 간 여유 공간 재설계, 폐합·재질·상하·좌우 및 실전 발사 검증. 최종 모델·게임 적용 완료가 아니다.


**BF120 개발 창 명령·기발사 탄 연결 (II):** 시험 버튼 이벤트로 적용→실제 포탄 발사→비행 중 해제/재적용→명중을 확인했다. 비행 중 공격의 ID·원점·소속은 보존됐고 [PIE API 32/32](validation/PlayUIR2/II_BF120비행탄_API.json), [개발 창 화면](validation/PlayUIR2/II_BF120비행탄_1280.png)이다. 재현성을 위해 시험 프로필의 명중 오차를 0으로 설정했고 발사체 속도 2,200cm/s는 유지했다. [IF](validation/PlayUIR2/IF_BF120비행탄_초기실패.json)·[IG](validation/PlayUIR2/IG_BF120비행탄_재시도실패.json)는 4,000cm 거리에서 0.5초만 진행해 명중을 잘못 기대한 실패였다. [IH 진단](validation/PlayUIR2/IH_BF120비행탄_진단.json)에서 아직 비행 중임을 확인하고 II에서 게임 시간 2.5초를 진행했다. 직접 마우스 입력·기본 원본 모델 적용은 미검증/미완료다.


**BF120 개발 창 시험 적용 (ID/IE):** 아군 함포를 선택해 개발 도구 `무장` 탭의 `BF120 시험`/`시험 해제`로 원본 기반 포탑을 시험할 수 있다. 복사한 레이아웃의 해당 무장에만 적용하고 다른 함선·원본 레이아웃·HP·발사 횟수를 바꾸지 않는다. 포구 위치는 실제 발사에 반영되므로 시험 상태임을 화면에 표시한다. [1920 API 23/23](validation/PlayUIR2/ID_BF120개발_API.json)·[화면](validation/PlayUIR2/ID_BF120개발_1920.png), [1280 API 23/23](validation/PlayUIR2/IE_BF120개발_API.json)·[화면](validation/PlayUIR2/IE_BF120개발_1280.png), [개발 창 기존 API 36/36](validation/PlayUIR2/IC_개발창회귀_API.json), `PlayUI_R2_ID_Build.log` 빌드 성공·`PlayUI_R2_IE_Automation.log` 전체 자동 104/104. 버튼 이벤트는 테스트 API로 발생시켰고 직접 마우스 클릭은 미검증이다. 첫 HW 검사는 잘못된 Python 서브시스템 API, HY는 보호된 UI 속성 조회로 실패해 [증거](validation/PlayUIR2/HW_무장개발_초기실패.json)·[증거](validation/PlayUIR2/HY_BF120개발_렌더실패.json)를 남겼다. IB 화면은 버튼이 하단에 걸려 가려져 [기록](validation/PlayUIR2/IB_BF120개발_1920.png)했고, 끝까지 스크롤한 ID 화면에서 보이는 것을 확인했다. [사용법](PLAY_UI_GUIDE.md). 여전히 시험본이고 기본 원본 적용이나 대량 성능·패키지 검증은 아니다.


**PC14 충돌 후보 교전 비교 (HV):** 같은 F6 편성·시드 260112·정지 함선·30초 API 시뮬레이션에서 기존 OBB/장착점과 측정 27상자/표면 장착점을 비교했다([결과](validation/PlayUIR2/HV_PC14충돌전투비교.json)). 두 경우 발사 178·명중 172였고 세 함선의 선체 HP는 같았으며 초계함 쉴드는 192.756/192.685였다. 무장 직접 명중은 두 경우 모두 0이다. 표본 하나이므로 충돌 범위·밸런스 동등이나 대규모 성능을 뜻하지 않는다. 기록된 시뮬레이션 벽시각은 렌더 프레임/성능 벤치마크가 아니다. 후보는 기본 적용하지 않았다. 재실행: `powershell -ExecutionPolicy Bypass -File Unreal/OrbitalVanguard/Tools/RunPlayUIValidation.ps1 -Label PlayUI_R2_HV -Validators ComparePC14Collision.py -Resolution 1280x720`.


**함대 목록 축약 표시·충돌 체적 비교 (HT/HU):** 함대 카드의 이름이 10자를 넘으면 줄임표를 표시해 축약 사실을 알리며, 동명 함선 번호와 전체 이름 툴팁은 유지한다. [창 API 200/200](validation/PlayUIR2/HT_함대이름_API.json), [명령 API 9/9](validation/PlayUIR2/HU_명령이름_API.json), [1280 화면](validation/PlayUIR2/HU_함대이름_1280.png), HT 빌드 성공. 추가로 [PC14 후보 상자 체적](validation/PlayUIR2/HT_PC14충돌체적.json)은 약 541,993cm³로 기존 OBB 3,150,000cm³의 17.2%다. 체적 차이는 명중 확률과 동일하지 않지만 전투 영향이 클 수 있으므로 시험 형상을 기본 규칙으로 적용하지 않았다. 직접 입력과 대량 성능은 미검증이다.


**PC14 후보 형상의 네 방향 장갑 경로 (HS):** 측정 기반 충돌 후보에 상부·하부·왼쪽·앞쪽에서 각각 실제 빔을 발사하고 충돌된 상자 면에 따라 장갑·시설 슬롯·선체 피해가 연결됨을 확인했다. 앞쪽에서 약간 아래로 향한 시험탄은 후보 상자의 윗면에 먼저 닿아 상부 장갑으로 처리됐다. 첫 HR 시험에서 이를 후방 장갑으로 잘못 예상해 실패했고, 접촉 면을 확인한 뒤 결과를 상부로 기록했다. 계단형 상자 근사가 원본 곡면에서의 실제 접촉 면을 재현하는지는 여전히 미검증이다. `PlayUI_R2_HS_Build.log` 성공, 전체 자동 104/104. [안내](PLAY_UI_GUIDE.md)에 명령 카드의 긴 이름 확인 방법을 추가했다.


**PC14 표면 무장 사선 피격 (HQ):** 기존 3방향에 위·앞에서 향하는 사선 1개를 추가해 빔·포탄과 기존 OBB/초기 5상자/측정 27상자를 비교했다. 측정 27상자 후보에서는 해당 사선도 무장에 직접 닿았고, 기존 OBB와 초기 5상자의 후보 위치는 선체가 가렸다. 이는 시험용 한 사선이며 모든 시야각을 의미하지 않는다. `PlayUI_R2_HQ_Build.log` 성공, PC14 관련 3개 시험 및 `PlayUI_R2_HQ_Automation.log` 전체 자동 104/104 성공. 모델·충돌의 기본 적용, 다수 함선 성능 및 직접 입력은 미완료다.


**PC14 충돌 후보의 장갑·하부 무장 시험 (HO/HP):** 측정 기반 27상자를 읽는 시험에서 실제 상부 선체 피격이 상부 장갑과 유효한 시설 슬롯을 거쳐 기존 선체 피해로 1회 연결되는 것을 확인했다. 별도 시험에서 PC14 하부 표면에 둔 BF120 후보의 무장을 아래에서 쏜 빔과 포탄이 각각 직접 명중했다. 이는 한 상부 지점과 한 하부 장착점의 통제 시험이며 최종 레이아웃이나 모든 방향 검증은 아니다. `PlayUI_R2_HP_Build.log` 성공, `PlayUI_R2_HP_PC14Combat.log` 관련 3개 성공, `PlayUI_R2_HP_Automation.log` 전체 자동 104/104. 선체 충돌 후보·원본 선체·원본 포탑은 기본 게임에 미적용이다. 다음은 사선 충돌·다른 장갑면과 실제 시설 피해, 측정 누락·성능 및 하부 외형 정합을 시험한다.


**명령 카드·전장 긴 이름 (HL/HM/HN):** 선택 함선과 표적 이름을 실제 글자 폭에 맞춰 `…`로 줄여 버튼을 가리지 않고, 잘린 이름에 마우스를 올리면 전체 이름을 표시한다. 전장 함선 이름도 제한 폭으로 표시한다. [1280 API 9/9](validation/PlayUIR2/HL_명령이름_API.json)·[화면](validation/PlayUIR2/HL_명령이름_1280.png), [1920 API 9/9](validation/PlayUIR2/HM_명령이름_API.json)·[화면](validation/PlayUIR2/HM_명령이름_1920.png), [기존 창 API 198/198](validation/PlayUIR2/HN_창회귀_API.json), HN 전체 자동 102/102, HK 빌드 성공. 첫 [HG](validation/PlayUIR2/HG_명령이름_초기실패.json)/[HI](validation/PlayUIR2/HI_명령이름_시험길이부족.json)는 실제 폭에 들어가는 이름을 강제로 잘려야 한다고 잘못 기대했고, 화면보다 충분히 긴 이름으로 다시 검증했다. HH에서는 툴팁 조회 정보도 기록했다([진단](validation/PlayUIR2/HH_명령이름_진단.json)). HK 검증 스크립트 실행 시 복수 파일명을 하나로 잘못 전달해 파일을 못 찾았고 HL/HN에서 각각 재실행했다. 직접 마우스 입력은 미검증이다.


**PC14 무장 3방향 실사격 (HD):** 표면 장착 후보를 기존 단일 OBB, 초기 5상자, 측정 기반 27상자와 비교했다. 빔·포탄 각각 상방/전방/측면에서 실제 발사한 시험에서 27상자는 세 방향 모두 무장에 닿았다. 기존 OBB는 세 방향에서 함체가 먼저 맞았고, 초기 5상자는 상방만 무장에 닿고 전방/측면은 함체가 가렸다. 최초 HC 검사는 5상자의 세 방향 성공을 잘못 기대해 실패했으며, 이를 숨기지 않고 관찰된 가림을 명시하는 비교로 수정했다. `PlayUI_R2_HD_Build.log` 성공, `PlayUI_R2_HD_Automation.log` 전체 자동 102/102. 특정 단일 장착점·세 직선 방향의 시험으로 하부·사선·전체 장갑/시설과 대량 성능은 남아 있다. 기본 모델 적용은 아직 하지 않았다.


**PC14 측정 기반 충돌 후보 (HA/HB):** UE의 1,073개 수직 표본 중 Y 10cm 간격으로 27개 상자를 구성하고 Y 5cm 중간 표본을 별도로 비교했다. [후보·원본 SHA·방법](validation/PlayUIR2/HA_PC14충돌후보.json): 중간 표본에서 메시가 있는 190개 지점의 상하면 190개를 포함했지만 메시가 없는 328개 지점 중 28개 XY 위치도 상자에 포함된다. 수직 표본과 동일 X열을 사용한 결과이며 전체 표면의 정확도나 모든 방향 명중률이 아니다. `BuildPC14CollisionCandidate.py` 재실행 결과 SHA256 `0965ee5f04e54f7f220efcb35654af6ec3e8f4bc77c8113d90c5046c2bf44907`로 일치했다. 시험장에서는 [PIE API 13/13](validation/PlayUIR2/HA_PC14측정충돌_API.json), [화면](validation/PlayUIR2/HA_PC14측정충돌_1280.png), HB 실사격 시험에서 해당 27개 상자에 대한 빔/포탄의 위쪽 무장 명중을 확인했다. HB 빌드 성공, 전체 자동 102/102. 측면·하부·비스듬한 피격, 내부 장갑/시설, 충돌 형상 성능과 직접 입력은 미검증이다. 기본 장면에는 적용하지 않았다.


**PC14 UE 표면 추가 측정 (GY/GZ):** 반입된 시험 메시의 UE 렌더 삼각형을 상하 수직 레이로 직접 검사하는 자동 시험을 추가했다. [65개 지점](validation/PlayUIR2/GY_PC14_UE표면65점.json) 중 상·하면 각 29개, [1,073개 지점](validation/PlayUIR2/GZ_PC14_UE표면1073점.json) 중 상·하면 각 378개에서 표면을 찾았다. 나머지 표본에는 메시가 없어 기존 OBB와 시험 5상자가 외형보다 넓은 곳이 있음을 보여준다. 이는 수직 표본이지 전체 삼각형의 연속 충돌 형상을 확정한 것은 아니다. GZ 빌드 및 표면 단독 시험 성공; GY 전체 자동 102/102는 65점 버전 기준이다. 다음: 이 표본과 실제 삼각형을 근거로 보수적인 복합 형상 후보를 만들고, 누락/오차·상하/측면 발사·장갑 매핑을 비교 검증한다. 기본 장면에는 적용하지 않는다.


**시험용 복합 함체 충돌 (GW/GX):** `CombatHullBoxes`가 비어 있으면 기존 단일 전투 OBB를 그대로 사용한다. 시험용으로만 기존 OBB 내부의 여러 상자를 명시하면 공격은 가장 먼저 닿은 상자/무장을 사용하고, 패인 면의 장갑 구분은 충돌 법선을 따른다. 선택과 아군 사선 차단의 기존 OBB는 변경하지 않는다. 상자는 양수·유한·기존 OBB 안·최대 32개로 검증한다. PC14 상부 한 지점을 시험값인 다섯 상자로 근사했을 때 기존 형상에서 가려지던 무장을 실제 빔/포탄이 다시 명중했다. 함체 표면 전체를 측정해 만든 최종 충돌 형상은 아니다. `PlayUI_R2_GW_Build.log` 성공, 전체 자동 101/101, [PC14 시험장 API 13/13](validation/PlayUIR2/GW_PC14충돌상자_API.json), [2B API 50/50](validation/PlayUIR2/GX_2B회귀_API.json). 추가 형상 시각 [렌더](validation/PlayUIR2/GW_PC14충돌상자_1280.png). 실제 마우스 입력·패키징·다수 함선 성능·모든 각도 및 장갑/시설 피해 매핑·하부 장착은 미검증이다. 기본 장면에는 시험 충돌 형상과 원본 무장을 적용하지 않았다. 다음: 실제 선체 표면을 여러 지점·방향에서 측정해 상자 후보를 생성하고, 상하/측면 실사격과 장갑 매핑·기존 OBB 대비 차이를 확인한다.


**PC14 무장 가림 실사격 확인 (GU):** 신규 `OrbitalVanguard.Combat.PC14TrialMountOcclusion`은 기존 OBB와 PC14 후보 장착점 높이로 구성한 시험 함체에 실제 빔·포탄을 각각 요청한다. 기존 Z=42cm에서는 두 공격이 무장에, 표면 후보 Z=3.606cm에서는 두 공격이 먼저 선체에 맞는 것을 확인했다. 이는 해당 수직 방향의 통제된 비교이며 모든 각도의 결과는 아니다. `PlayUI_R2_GU_Build.log` 빌드 성공, 신규 시험 성공, `PlayUI_R2_GU_Automation.log` 전체 자동 101/101 성공. 표면 후보는 여전히 기본 모델에 적용하지 않았다. 다음: 원본 선체 표면에 맞는 충돌 형상 후보를 별도 데이터/시험으로 만들고 상하·측면 실제 발사와 장갑/시설·선택·기존 OBB 회귀를 비교한다.


**PC14 표면 장착 실험 및 충돌상 문제 (GT):** F6 임시 레이아웃만 변경해 BF120 받침대 밑면을 측정된 선체 표면 Z=-2.551cm에 맞췄다. 장착점 Z=42→3.606cm, 발사 원점도 이동했으며 긴 임시 받침대는 시험에서만 숨겼다. [PIE API 12/12](validation/PlayUIR2/GT_PC14표면_API.json), [화면](validation/PlayUIR2/GT_PC14표면_1280.png): 실제 발사·쉴드 명중을 확인했다. 그러나 발사 원점 높이 12.906cm는 기존 선체 OBB 상단 30cm 아래이고, 무장 피격 구체의 상단도 21.606cm로 OBB 아래다. `SweepAttack`은 OBB와 무장 구체 중 먼저 맞는 표면을 선택하므로 외부 상방 피격에서 이 무장 구체가 가려질 우려가 있다(직접 피격 실험은 미실행). 이 배치를 기본값에 적용하지 않았다. 다음: 각도별 실제 포탄/빔의 무장·장갑 충돌을 시험하고 OBB-외형 차이와 별도 충돌 형상 대안을 비교, 기존 피해·선택·저장 호환성을 검증한다. 예제 실행은 `$env:OV_BF120_PC14='1'; $env:OV_BF120_FLUSH='1'; powershell -ExecutionPolicy Bypass -File Unreal/OrbitalVanguard/Tools/RunPlayUIValidation.ps1 -Label PlayUI_R2_GT -Validators ValidateBF120LiveTrial.py -Resolution 1280x720`. 직접 입력·대량 성능·모델 최종 적용은 미검증이다.


**PC14·BF120 결합 시험 (GQ):** F6 초계함의 원본 기반 선체 및 BF120 시험 포탑을 함께 표시하고 API 12/12로 실제 발사·쉴드 명중을 확인했다. [시험 결과](validation/PlayUIR2/GQ_PC14전장_API.json), [별도 PIE 화면](validation/PlayUIR2/GQ_PC14전장_적정거리.png). 첫 화면은 적 함체가 카메라를 가렸고([GN](validation/PlayUIR2/GN_PC14전장_가림.png)), 두 번째는 카메라가 시험 선체에 지나치게 가까워 포탑이 과장되어 보였다([GO](validation/PlayUIR2/GO_PC14전장_근접.png)). 거리 교정 후 포탑 크기는 확인됐으나 기존 물리 장착점과 표면 간 차이로 긴 임시 받침대가 노출된다. **원본 모델의 정상 접합·기본 적용 완료가 아니다.** 다음: 원본 면에 맞는 신규 장착점을 시험 레이아웃에서 교정하고 발사 원점·사선·피격·상하 설치 및 기존 물리/세이브 영향 비교, 적절한 어댑터 형상/재질 검증. GQ는 API와 렌더이며 실제 마우스·키보드 미검증이다.


## 2026-11-18 — BF120 F5 실제 공격 시험 (GK/GL)

`ValidateBF120LiveTrial.py`는 F5의 임시 레이아웃에만 원본 기반 시험 포탑을 설정한다. 1280·1920 별도 PIE 창에서 각각 11/11: 실제 공격 1회, 발사 원점과 표시, 쉴드 명중을 API로 검사했다. 게임 렌더를 저장했으며 직접 입력 검사는 아니다. GJ 초기 캡처는 에디터 화면이어서 제외하고 GK부터 별도 창에서 재시도했다. 기존 `ValidateWeaponPresentation.py` GM 39/39. 시험 해상도별 JSON·화면은 `docs/validation/PlayUIR2/GK_BF120전장_*`, `GL_BF120전장_*`; 기존 회귀는 `GM_포탑회귀_API.json`. 임시 함체·시험 피벗/재질·임시 좌우 포구 교대이며 기본 원본 적용, 패키징, 대량 성능, 직접 입력은 확인하지 못했다.


## 2026-11-18 — BF120 발사 연결 시험 (GI)

시험 전용 `PresentationProfile`로 원본 기반 BF120의 3부품·쌍포 발사구를 실제 함포 발사체 원점에 연결했다. 기본값은 기존 표현이며 함포가 아닌 무장과 자산 누락은 기존 경로로 되돌아간다. 탄 수·피해·발사 주기는 변경하지 않았다. GI 빌드 성공, 단일 시험 및 전체 자동 100/100 성공. 시험은 상·하부·함체 회전·양포 교대·유도탄 대체를 검증했으며 직접 입력이나 전장 화면 검사는 아니다. 로그: `Unreal/OrbitalVanguard/Saved/Logs/PlayUI_R2_GI_Build.log`, `PlayUI_R2_GI_BF120Live.log`, `PlayUI_R2_GI_Automation.log`. 다음은 전장 시험·기본 적용 적합성·충돌/성능과 나머지 원본 모델 연결이다.


**BF120 좌우·상하 추가 간섭 검사:** 시험 간격이 적용된 경량 복사본에서 좌우 -180~+180도 30도 간격, 상하 -15~+90도 5도 간격의 [286조합](validation/PlayUIR2/BF120_좌우상하_286조합.json)을 검사했다. 임시 캡을 제외한 몸체-받침대·포신-몸체·포신-받침대 표면 교차는 표본 모두 0이고 입력 해시는 보존됐다. 이는 연속 각도나 원본 표면·UV/노멀 품질, UE 실제 전장/포구 연결을 증명하지 않는다. 하부에 적용할 방향과 충돌은 실제 게임 구성에서 별도 검증해야 한다.

# 최근 진행: BF120 양포구와 상하 장착 시험

**BF120 양포구·상하 장착 시험:** [Blender 전면 정점 측정](validation/PlayUIR2/BF120_쌍포_후보좌표.json)과 UE 렌더 메시의 전면 정점을 별도 비교했다. Unreal 원본 메시 기준 좌표는 대략 (-241.143,+41.673,48.709), (-241.167,-42.358,48.477)cm이며 시험 상부를 1cm 올리면 Z도 1cm 올라간다. `PlayUI_R2_GC_Build.log`에서 새 검사 소스 컴파일을 확인했고 `PlayUI_R2_GC_BF120Muzzles.log` 단독 검사 및 GC 자동 99/99 통과. 최초 `PlayUI_R2_GB_Build.log`는 새 파일을 누락한 채 최신 상태로 잘못 판정해 검증 근거로 사용하지 않았다. [상부 UE 격리 검사 87/87](validation/PlayUIR2/BF120_UE상부v8_검사.json), [하부를 뒤집은 UE 격리 검사 89/89](validation/PlayUIR2/BF120_UE하부v7_검사.json)는 각 6개 자세에서 포신 중심선과 게임 조준 벡터를 비교한다. [상부 90도](validation/PlayUIR2/BF120_UE상부v8_90.png) / [하부 -90도](validation/PlayUIR2/BF120_UE하부v7_-90.png). Blender에서 시험 간격을 준 [좌우·상하 25조합](validation/PlayUIR2/BF120_좌우상하_25조합.json)은 임시 캡 제외 교차 0이다. 포구 후보는 전면 밴드 경계의 중심이지 실제 발사 소켓이나 발사 위치로 확정한 것이 아니다. UE 실전 부품 부착·동적 발사 원점·쌍포 사격/피격·함체 접합·성능 및 연속 각도는 미구현/미검증이며 기본 게임은 여전히 기존 무장을 사용한다.

# 최근 진행: BF120 UE 격리 반입과 방향 시험

**BF120 UE 격리 반입·방향 시험:** 원본 기반 경량 시험 3부품을 별도 FBX로 내보내고 `/Game/Presentation/BF120Trial`에 메시·시험 텍스처·재질 18개(약 41.6MB)를 반입했다. [메시 29/29](validation/PlayUIR2/BF120_UE메시검사.json), [재질 76/76](validation/PlayUIR2/BF120_UE재질검사.json), [내보내기](validation/PlayUIR2/BF120_UE내보내기.json). 게임에는 미연결이다. FBX 원본 전방이 UE 전방과 반대여서 시험 회전부에 yaw 180도와 pitch 부호 반전을 적용했으며 포신 중심선의 방향은 네 조준 조합에서 UE 전방 벡터와 일치했다. [UE 격리 렌더·축 검사 71/71](validation/PlayUIR2/BF120_UE간격v4_검사.json), [수평](validation/PlayUIR2/BF120_UE간격v4_0.png) / [상향 15도](validation/PlayUIR2/BF120_UE간격v4_15.png). 첫 [UE 검사](validation/PlayUIR2/BF120_UE피벗v1_실패.json)는 잘못된 Python API로 실패했고 v2에서 수정했다. v2는 회전만 확인했으며 포구 방향 확인은 [v3](validation/PlayUIR2/BF120_UE방향v3_검사.json)부터다. 경량 몸체와 받침대는 [15도 간격 25개 좌우 표본](validation/PlayUIR2/BF120_경량_좌우교차.json)에서 소수 교차가 있었으나 시험 간격 0.01 Blender 단위(UE 1cm)로 [25개 표본 모두 교차 0](validation/PlayUIR2/BF120_회전간격_좌우검사.json)이었다. [상하 5도 간격](validation/PlayUIR2/BF120_회전간격_상하검사.json)은 임시 캡 제외 -50~+90도 표본에서 교차 0, -55도 이하에서 교차가 남는다. 연속 각도·좌우와 상하의 모든 조합, 하부 장착 반전, 원본 포구 각각의 실제 좌표와 발사 원점, 재질 세부·최종 품질·대량 성능·전장 연결은 미검증이다. 이 결과를 원본 모델 적용 완료로 취급하지 않는다.

# 최근 진행: BF120 경량·재질 시험

**BF120 3부품 경량·재질 시험:** 원본 기반 받침대·몸체·쌍포 시험본을 각각 70,474·141,414·71,370면으로 줄이고 가중 법선을 적용했다([제작](validation/PlayUIR2/BF120_경량v2_제작.json)). 폐합된 각 부품에서 UV 레이어와 입력 해시 보존을 확인했고 [5도 간격 검사](validation/PlayUIR2/BF120_경량v2_5도검사.json)는 임시 캡 제외 -50~+90도 표본의 몸체·받침대 교차 0, -55도 이하 교차를 유지한다. 새 UV에 원본 색상과 노멀·거칠기·금속도 시험 맵을 구웠다([색상](validation/PlayUIR2/BF120_색상시험_제작.json), [재질](validation/PlayUIR2/BF120_재질시험_제작.json)). 최초 색상 굽기는 불린 면의 빈 재질에서 실패했고 시험용 별도 재질로 다시 수행했다. 동일 조명의 [원본](validation/PlayUIR2/BF120_원본재질_비교.png)과 [시험본](validation/PlayUIR2/BF120_시험재질_비교.png)은 주요 색과 표식이 유사하나 세부·노멀 재현은 미승인이다. 재질 복사로 절단면 이름에 번호가 붙자 [초기 검사](validation/PlayUIR2/BF120_재질시험_초기검사실패.json)가 캡을 못 찾아 실패했고, 이름 접미사를 처리한 [재검사](validation/PlayUIR2/BF120_재질시험_5도검사.json)는 구조 12/12와 같은 표본 간섭 범위다. 하부 장착·UE 축/포구·실전 발사·성능은 미검증이고 게임에는 적용하지 않았다.

# 최근 진행: BF120 접합 공간 재가공

**BF120 접합 공간 재가공 시험 — 부분 개선:** 원본 기반 복사본에서 두 포신이 움직이는 몸체 공간을 불린으로 깎았다. [v1](validation/PlayUIR2/BF120_불린v1_검사.json)은 5개 각도에서 교차 0이지만 원본 포신 연결부가 사라져 [큰 틈](validation/PlayUIR2/BF120_불린v1_틈.png)이 생겼다. v1의 기존 평면 캡 검사는 불린으로 캡이 대체되어 실패했으며 폐합·UV 레이어는 별도 확인했다. 원본 접합부를 추출해 포신과 같이 움직인 [v3](validation/PlayUIR2/BF120_불린v3_검사.json)은 외형이 개선됐으나 5개 각도 모두 간섭했다. 포신 접합부 크기와 몸체 여유 공간을 분리한 [v4 제작](validation/PlayUIR2/BF120_불린v4_제작.json)·[화면](validation/PlayUIR2/BF120_불린v4_30.png)은 구조·부모 축 검사 12/12, [5도 간격 37개 각도](validation/PlayUIR2/BF120_불린v4_5도검사.json) 중 임시 캡 제외 -50~+90도 표본에서 몸체·받침대 교차 0, -55도 이하에서는 교차가 있다. 기존 게임 상부 사각 기준은 -15도지만 Blender·UE 축 대응과 하부 장착 반전이 미검증이므로 실제 허용 범위 통과나 원본 적용 완료가 아니다. UV·노멀·재질, 쌍포 포구, 경량화, 조합된 좌우·상하 전각도, UE와 실전 연결도 남았다. 원본과 입력 복사본은 보존했다.

# 최근 진행: 상세창 시설 페이지

**상세창 시설 페이지:** 한 층이 15칸을 넘으면 시설을 15칸씩 표시하고 이전·다음으로 나머지 시설을 선택할 수 있다. 다른 함선이나 층으로 바꾸면 페이지를 초기화하고, 적 함선에는 내부 시설을 공개하지 않는다. 런타임 상태와 정의의 개수가 다를 때 범위를 벗어나지 않도록 표시 범위를 함께 제한했다. `PlayUI_R2_EY_Build.log` 성공, EZ 자동 98/98, [창 API 198/198](validation/PlayUIR2/EZ_상세시설_API.json), 렌더/API [1280 4/4](validation/PlayUIR2/EZ_상세시설_렌더.json) / [1920 4/4](validation/PlayUIR2/FA_상세시설_렌더.json), [1280 화면](validation/PlayUIR2/EZ_상세시설_1280.png) / [1920 화면](validation/PlayUIR2/FA_상세시설_1920.png). 검사는 PIE에서만 16번째 시설을 추가하고 종료 전에 제거했다. 직접 마우스 입력은 미검증이다.

# 최근 진행: BF120 접합 소켓 시험

**BF120 접합 소켓 시험 — 실패·미적용:** 포신 절단 경계의 두 구멍을 확장하고 안쪽 벽과 후면을 가진 소켓을 복사본에 만들었다. v1은 입구 1.3배·깊이 0.3, v2는 안쪽을 추가로 1.8배 넓힌 시험값이다. 두 복사본은 폐합·부모 축 검사 12/12지만, 캡 제외 -30/-15/0/+15/+30도 표면 교차가 [v1](validation/PlayUIR2/BF120_소켓v1_검사.json) 228/462/0/449/170, [v2](validation/PlayUIR2/BF120_소켓v2_검사.json) 456/483/0/520/526쌍으로 기존 단순 절단보다 나빠졌다. [v1 접촉 위치](validation/PlayUIR2/BF120_소켓v1_접촉.json)·[화면](validation/PlayUIR2/BF120_소켓v1_30.png), [v1 제작](validation/PlayUIR2/BF120_소켓v1_제작.json) / [v2 제작](validation/PlayUIR2/BF120_소켓v2_제작.json). 회전 중 안쪽 벽과 포신이 겹치므로 이 방식은 채택하지 않았다. 단면 기반 축·관절 형상 재설계, 실제 포구·양 포신 동기화, UV/법선·재질·실전 검증이 남았다. 원본과 입력 복사본은 보존했다.

# 최근 진행: BF120 간섭 위치 분석

**BF120 상하 간섭 위치:** 기존 x=0 및 절단면 축과 함께 몸체 쪽 x=0.35와 x=0.08을 비교했다. [-30/-15/0/+15/+30도 교차](validation/PlayUIR2/BF120_상하v4_검사.json)는 x=0.35에서 315/0/146/6/4쌍, [x=0.08](validation/PlayUIR2/BF120_상하v5_검사.json)에서 0/0/129/5/13쌍이다. 0도 접촉과 관통은 구별하지 않는다. x=0.08의 [접촉 면 위치](validation/PlayUIR2/BF120_상하v5_접촉위치.json)는 양의 각도에서 절단 경계 x≈-0.136~-0.129에 집중된다. 이는 접합 틈과 연결부를 실제로 가공해야 할 근거이며 단순 축 이동만으로 해결된 것은 아니다. [시험 화면](validation/PlayUIR2/BF120_상하v5_15.png). 이 시험들은 원본을 변경하지 않았고 게임에 적용하지 않았다.

# 최근 진행: BF120 쌍포 상하 시험

**BF120 쌍포 상하 분리 시험 — 채택 보류:** [X축 단면](validation/PlayUIR2/BF120_포신_X단면.json)에서 x=-0.136 부근까지 포신의 좁은 범위가 이어지고 이후 몸체 범위가 커지는 점을 확인해 시험 복사본을 분리했다. 첫 [v1 화면](validation/PlayUIR2/BF120_상하v1_실패.png)은 Blender 부모 변환 갱신 전 좌표를 읽어 포신이 이탈해 실패했다. 갱신 순서를 고친 v2와 축을 절단면으로 옮긴 v3은 각각 메시 폐합·부모 축·좌우 회전의 상하축 추종 등 구조 검사 12/12이나, 캡을 제외한 몸체-포신 표면 교차가 -30/-15/0/+15/+30도에서 [v2](validation/PlayUIR2/BF120_상하v2_검사.json) 0/1/140/6/16쌍, [v3](validation/PlayUIR2/BF120_상하v3_검사.json) 513/469/6/469/583쌍이다. 0도 수치는 접촉/관통 구별이 안 되며 회전 시 교차는 해결되지 않았다. [v2 화면](validation/PlayUIR2/BF120_상하v2_15.png) / [v3 화면](validation/PlayUIR2/BF120_상하v3_15.png), [v2 제작](validation/PlayUIR2/BF120_상하v2_제작.json) / [v3 제작](validation/PlayUIR2/BF120_상하v3_제작.json). 시험 피벗·캡·접합부 수작업, 양 포신 포구, 재질·경량화·실제 발사 연결은 남았다. 원본과 입력 시험본은 변경하지 않았다.

# 최근 진행: 상세창 긴 이름 확인

**상세창의 긴 이름:** 함선명이 창 제어 버튼을 가리지 않도록 제목을 줄이고, 제목에 마우스를 올리면 전체 이름을 표시한다. 제목 클릭은 선택을 바꾸지 않고 창 드래그 동작을 유지한다. 처음 렌더는 한 글자가 다음 줄로 떨어져 [기록](validation/PlayUIR2/EN_상세제목_1280.png)했으며, 글자 수 대신 실제 폭으로 줄을 나누도록 수정했다. `PlayUI_R2_EO_Build.log` 성공, EO 자동 98/98, [창 API 191/191](validation/PlayUIR2/EO_상세제목_API.json), 렌더/API [1280 10/10](validation/PlayUIR2/EO_상세제목_렌더.json) / [1920 10/10](validation/PlayUIR2/EP_상세제목_렌더.json), [1280 화면](validation/PlayUIR2/EO_상세제목_1280.png) / [1920 화면](validation/PlayUIR2/EP_상세제목_1920.png). 포인터는 API로 이동했으며 직접 마우스 입력은 미검증이다.

# 최근 진행: BF120 좌우 분리 시험

**BF120 좌우 분리 시험:** [원본 측면](validation/PlayUIR2/BF120_원본측면.png)·[60개 높이 구간](validation/PlayUIR2/BF120_원본단면.json)의 받침대 경계를 근거로 z=-0.42, 피벗 (0.995,-0.025)에 복사본을 분리했다. [구조 13/13](validation/PlayUIR2/BF120_좌우분리_구조.json), [교차 검사](validation/PlayUIR2/BF120_좌우분리_교차.json)는 캡 제외 -90/-45/+45/+90도 각 0쌍, 0도 158쌍이다. 0도 접합의 접촉/관통과 모든 각도는 미확정이다. [-45도 시험 화면](validation/PlayUIR2/BF120_좌우분리_-45.png). [연결성 검사](validation/PlayUIR2/BF120_포신_연결성.json)에서 좌우부 367,209개 정점이 단일 표면이므로 두 포신의 상하 분리·동기화, 포구·재질·게임 적용은 미완료다. 원본은 변경하지 않았다.

# 최근 진행: 핀 항공대 명령

**핀에서 항공대 명령:** 아군 모함 핀의 `항공대`에서 출격·귀환을 누르면 다른 선택 함선은 유지하면서 해당 모함의 실제 기체를 제어한다. 통합 임무와 2C의 기존 버튼도 같은 컨트롤러 명령 경계를 사용한다. 적 핀의 명령은 차단되며 기체 ID·HP·재고는 재생성하지 않는다. `PlayUI_R2_EL_Build.log` 성공, EL 자동 98/98, [명령 PIE API 15/15](validation/PlayUIR2/EL_핀항공명령_API.json), [창 API 188/188](validation/PlayUIR2/EL_핀명령_창API.json), [2C API 77/77](validation/PlayUIR2/EL_핀명령_2C.json), 렌더/API [1280 4/4](validation/PlayUIR2/EL_핀명령_렌더.json) / [1920 4/4](validation/PlayUIR2/EM_핀명령_렌더.json), [1280 화면](validation/PlayUIR2/EL_핀명령_1280.png) / [1920 화면](validation/PlayUIR2/EM_핀명령_1920.png). 도킹은 항공대 시간만 API로 진행한 시험이며 실제 마우스·장기 성능은 미검증이다. [통합 임무 29사례·316검사](validation/PlayUIR2/EL_통합임무_요약.json) 통과, 기존 검사 ID 순서 일치.

# 최근 진행: MM48 원본 좌우 분리 시험

**MM48 좌우 분리 시험 — 채택 보류:** 원본 측면과 단면의 지지대 경계에 근거해 복사본을 z=-0.79에서 나눴다. [v1 구조 13/13](validation/PlayUIR2/MM48_분리v1_구조.json), [v2 구조 13/13](validation/PlayUIR2/MM48_분리v2_구조.json)이지만 이는 폐합·높이 검사일 뿐 외형 승인이 아니다. 주 절단면 범위는 x=-0.899~0.897, y=-0.999~0.608([단면](validation/PlayUIR2/MM48_절단면_분석.json))이므로 v2 축을 (-0.001,-0.1955)로 옮겨 비교했다. 캡 제외 표면 교차는 [v1](validation/PlayUIR2/MM48_회전v1_교차.json) -45도 3쌍·0도 239쌍, [v2](validation/PlayUIR2/MM48_회전v2_교차.json) -90/-45/+45/+90도 1/3/1/1쌍·0도 229쌍이다. 0도는 접촉인지 관통인지 구분하지 못한다. [v1 화면](validation/PlayUIR2/MM48_회전v1_-45.png) / [v2 화면](validation/PlayUIR2/MM48_회전v2_-45.png) 모두 접합부 빈틈이 보이며 축 이동으로 해결되지 않았다. 수작업 접합·정확한 피벗·상하 관절·재질·성능·게임 연결이 남았다. 원본은 보존되고 두 시험본은 Prepared에만 있다.

# 최근 진행: MM48 원본 구조 관찰

**MM48 회전 구조 관찰:** [원본 측면](validation/PlayUIR2/MM48_원본측면.png)에는 경사 발사부와 측면 원형 지지대가 보이고 [정면](validation/PlayUIR2/MM48_원본정면.png)과 [높이 단면](validation/PlayUIR2/MM48_원본단면.json)을 함께 기록했다. 원본 해시는 변경되지 않았다. 회전축·분리선·가동 범위를 입증한 것은 아니며 세 개의 연결 성분 중 큰 성분은 기존 조사에서 전체 정점의 98.1%였다. 원본 분리나 게임 적용 완료가 아니다.

# 최근 진행: 통합 임무 항공대 버튼

**통합 임무 항공대 버튼 결함 수정:** 통합 임무에서 화면의 `출격`/`귀환` 명령은 기존 임무 전용 명령과 이름이 달라 실행되지 않았다. [수정 전 재현](validation/PlayUIR2/EG_임무항공대_수정전.json)에서는 출격 40기 중 귀환 0기였다. 임무 시스템이 두 명령 이름을 같은 실제 항공대 경로로 처리하고 출격 0대와 아군 모함 미선택을 알린다. `PlayUI_R2_EH_Build.log` 성공, [새 PIE API 11/11](validation/PlayUIR2/EH_임무항공대_API.json): 격납고/하단 버튼, 40기 실제 귀환·도킹·재출격, ID·HP 보존, 0대 알림, 적 모함 차단. 도킹 검사는 항공대 서브시스템 시간만 직접 30초씩 진행한 시험이며 실제 마우스 입력이 아니다. [통합 임무 회귀 29사례·316검사](validation/PlayUIR2/EH_통합임무_요약.json), `PlayUI_R2_EH_Automation.log` 자동 98/98, [2C API 77/77](validation/PlayUIR2/EI_2C_API.json) 통과. 2C 첫 실행은 NullRHI에서 HUD 버튼 좌표가 생성되지 않아 [68번째 검사에서 실패](validation/PlayUIR2/EH_2C_API.json)했고 Direct3D 11로 재실행해 통과했다.

# 최근 진행: 핀의 항공대 현황

**핀의 항공대 현황:** 아군 모함 핀의 `항공대`에서 실제 격납고 가동 수와 생존·손실·보관·출격·귀환·관제 상실 수를 조회한다. 다른 함선 선택은 바꾸지 않으며 적 모함과 세력 변경 시 내부 재고 조회를 차단한다. 표시 갱신은 재고·HP·시간을 변경하지 않는다. 이는 조회 요약이며 개별 기체 카드나 출격·귀환 명령을 핀에 구현한 것은 아니다. `PlayUI_R2_EE_Build.log` 성공, EE 자동 98/98, [창 API 186/186](validation/PlayUIR2/EF_핀항공대_API.json), 렌더/API [1280 4/4](validation/PlayUIR2/EE_핀항공대_렌더.json) / [1920 4/4](validation/PlayUIR2/EF_핀항공대_렌더.json), [1280 화면](validation/PlayUIR2/EE_핀항공대_1280.png) / [1920 화면](validation/PlayUIR2/EF_핀항공대_1920.png). 세력 변경 검사는 API 시험이며 실제 마우스 입력·대량 항공대에서 이 화면의 성능은 미검증이다.

# 최근 진행: 함대 목록 긴 이름 확인

**함대 목록의 긴 이름:** 이름이 생략된 함대 카드를 가리키면 전체 이름을 표시하며 같은 이름의 함선은 기존 번호도 함께 보여준다. `PlayUI_R2_ED_Build.log` 성공, [창 API 178/178](validation/PlayUIR2/ED_함대제목_API.json). [1280 렌더/API 3/3](validation/PlayUIR2/EC_함대제목_렌더.json)과 [화면](validation/PlayUIR2/EC_함대제목_1280.png)은 마지막 조회 최적화 전 결과이며 실제 마우스 입력이 아닌 API 포인터 이동이다. `PlayUI_R2_EC_Automation.log` 자동 98/98 역시 마지막 조회 최적화 전이다.

# 최근 진행: CIWS-B 연결 표면 확인

**CIWS-B 포신 연결성:** 좌우 회전 시험부는 366,268개 정점이 하나의 연결 표면이다([연결성 검사](validation/PlayUIR2/CIWSB_포신_연결성.json)). 별도 메시가 숨어 있는 경우가 아니므로 포신 상하 관절은 수작업 접합·회전 시험이 필요하다. 이 결과만으로 원본 형상 보존이나 간섭 없음을 판정할 수 없다.

# 최근 진행: 핀의 긴 이름 확인

**핀의 긴 함선 이름:** 핀 제목이 잘릴 때 마우스를 올리면 실제 함선의 전체 이름을 표시한다. 짧은 이름과 제목 밖에는 표시하지 않으며 화면 가장자리에 제한한다. 기존 핀 선택·이동을 유지한다. Win64 `PlayUI_R2_EA_Build.log` 성공, EA 자동 98/98, [창 API 174/174](validation/PlayUIR2/EA_핀제목_API.json), [1280 렌더/API 10/10](validation/PlayUIR2/EA_핀제목_렌더.json), [1920 렌더/API 10/10](validation/PlayUIR2/EB_핀제목_렌더.json), [1280 화면](validation/PlayUIR2/EA_핀제목_1280.png) / [1920 화면](validation/PlayUIR2/EB_핀제목_1920.png). 렌더는 API로 포인터를 이동한 시험이며 실제 마우스 입력은 미검증이다.

# 최근 진행: CIWS-B 포신 단면 조사

원본 기반 회전부를 X축 100구간으로 측정했다. 정점 범위 변화만으로 상하 관절·절단선을 확정할 수 없으므로 임의로 절단하거나 적용 완료로 처리하지 않았다. 상세와 다음 단계는 `docs/WORK_STATUS.md`를 참조한다.

# 최신 작업 — 플레이 UI R2 진행 중

**검증 작업 트리:** JP 빌드와 자동·PIE 검사는 기존 미커밋 `OVHUD.cpp`, `OVHUD.h`, `ValidatePlayWindows.py`가 남아 있는 작업 트리에서 수행했다. 이 세 파일은 사용자 기존 항공기 목록 작업으로 선체 체크포인트 커밋에 포함하지 않았으므로, 커밋만 별도 체크아웃한 빌드와 완전히 동일한 검증이라고 주장하지 않는다.

**16종 원본 선체 표시 (JP):** 마지막 전함·구축전함·항공순양함의 원본 전체 형상 747,635 / 692,410 / 669,807 삼각형과 원본 해상도 맵을 해당 함종 생성에 연결해 기획에 등록된 16종 모두가 원본 선체를 표시한다([준비](validation/PlayUIR2/JP_전함3종원본_준비.json), [전함 임포트](validation/PlayUIR2/JP_전함원본_임포트.json), [구축전함 임포트](validation/PlayUIR2/JP_구축전함원본_임포트.json), [항공순양함 임포트](validation/PlayUIR2/JP_항공순양함원본_임포트.json)). 각 함종의 새 에디터 반입은 정상 종료했다. 지원함 일괄 반입 종료 오류를 해결했다고 판단할 근거는 없다. F6/F7·통합 임무와 개발 함선 생성은 해당 원본을 쓰지만 F5 및 최초 조작 시험장의 구형 가상 함선은 기존 임시 형상을 유지한다.

`PlayUI_R2_JP_Build.log` 성공, `PlayUI_R2_JP_Automation.log` 자동 111/111, [16종 생성·역할 API 270/270](validation/PlayUIR2/JP_함체역할회귀_API.json), [전함 3종 PIE 렌더/API 13/13](validation/PlayUIR2/JP_전함3종_API.json). [전함](validation/PlayUIR2/JP_전함_1280.png) · [구축전함](validation/PlayUIR2/JP_구축전함_1280.png) · [항공순양함](validation/PlayUIR2/JP_항공순양함_1280.png). 원본 선체/맵 에셋 97개 총 약 1,416.6MiB는 Git LFS를 사용한다. 원본 포탑 분리·접합, 임시 포탑이 떠 보이는 문제, 발진·접안·실제 충돌 형상 일치, 밝기·전장 가시성, LOD·대규모/장시간 성능, 패키징 및 실제 입력은 미완료 또는 미검증이다. 형상 표시를 모델 최종 적용 완료로 간주하지 않는다. 사용자 미커밋 핀 항공기 목록 3파일은 보존한다. 다음: 포탑 접합의 물리 경계와 시각 정렬을 조사하고, 항모 발진·접안 위치와 원본 함재기/무장 및 남은 PLAY UI R2 작업을 진행한다.

**보급수리함·채굴선·수송선 원본 선체 (JO):** 실제 함종 생성에서 원본 전체 형상 1,485,250 / 1,469,092 / 1,071,526 삼각형과 원본 해상도 맵을 표시한다([준비](validation/PlayUIR2/JO_지원함원본_준비.json), [임포트](validation/PlayUIR2/JO_지원함원본_임포트.json)). 선체·선택·수리/채굴/수송 처리와 무장 판정은 변경하지 않았다. [보급수리함](validation/PlayUIR2/JO_보급수리함_1280.png) · [채굴선](validation/PlayUIR2/JO_채굴선_1280.png) · [수송선](validation/PlayUIR2/JO_수송선_1280.png), [PIE 렌더/API 13/13](validation/PlayUIR2/JO_지원함_API.json). `PlayUI_R2_JO_Build.log` 성공, 재실행 에디터의 자동 110/110과 [16종 함체 역할 API 270/270](validation/PlayUIR2/JO_함체역할회귀_API.json) 통과. 최초 반입 보고서는 성공했지만 반입용 `UnrealEditor-Cmd`는 로그 종료 뒤 `0xC0000005`로 종료됐다. 로그에서 원인을 확정하지 못했으며 15건의 기존 한국어 엔진 자체 검사 오류는 별개다. 이후 새 에디터에서 에셋 로드·자동 검사·PIE 렌더는 성공했지만 반입 종료 오류가 해결됐다는 뜻은 아니다. 원본 포탑 접합, LOD·대량 성능·패키징·직접 입력은 미완료다. 다음은 전함·구축전함·항공순양함 원본과 판정·표시를 확인한다.

**호위함·순양함·레이더함 원본 선체 (JM~JN):** 실제 해당 함종 생성 시 원본 전체 형상 370,972 / 657,078 / 2,025,027 삼각형과 원본 해상도 맵을 표시한다([준비](validation/PlayUIR2/JM_호위순양레이더원본_준비.json), [임포트](validation/PlayUIR2/JN_호위순양레이더원본_임포트.json)). 함체의 전투·선택 충돌과 수치는 바꾸지 않았으며 원본 포탑·접합·최종 조명은 미완료다. 특히 레이더함 에셋은 약 166MiB로 LOD·다수 운용 성능 검증이 필요하다. `PlayUI_R2_JM_Build.log` 성공, 자동 109/109, [16종 함체 역할 API 270/270](validation/PlayUIR2/JN_함체역할회귀_API.json), [3함종 생성·PIE 렌더/API 13/13](validation/PlayUIR2/JN_호위순양레이더_API.json). [호위함](validation/PlayUIR2/JN_호위함_1280.png) · [순양함](validation/PlayUIR2/JN_순양함_1280.png) · [레이더함](validation/PlayUIR2/JN_레이더함_1280.png). 첫 [JM](validation/PlayUIR2/JM_함선생성_초기실패.json)은 개발 모드 없이 생성 요청을 해서 실패했고 검사 준비를 바로잡은 JN에서 통과했다. 직접 입력·대량 성능·패키징은 미검증. 다음은 나머지 6개 기획 함체의 원본 확인과 적용, 이후 임시 무장·발진/접안 접합을 진행한다.

**미사일함·방공함 원본 선체 (JL):** F7의 전략 미사일함·방공함 및 해당 함종 생성에 원본 전체 형상 841,572 / 455,991 삼각형과 원본 해상도 텍스처를 기본 표시한다([준비](validation/PlayUIR2/JL_미사일방공원본_준비.json), [임포트](validation/PlayUIR2/JL_미사일방공원본_임포트.json)). 선체·선택·무장 판정은 바꾸지 않았다. [미사일함](validation/PlayUIR2/JL_미사일함_1280.png) · [방공함](validation/PlayUIR2/JL_방공함_1280.png) 화면에서 원본 선체를 확인했으나 기존 임시 포탑 다수가 선체에서 떨어져 있어 접합 미완료다. `PlayUI_R2_JL_Build.log` 빌드 성공, `PlayUI_R2_JL_Automation.log` 자동 108/108, [F7 API 77/77](validation/PlayUIR2/JL_2C회귀_API.json), [2함종 PIE 렌더/API 7/7](validation/PlayUIR2/JL_미사일방공_API.json). 직접 입력·패키징·대량 부하는 미검증이다. 다음은 나머지 9개 기획 함체 중 실제 원본과 매칭 가능한 함체를 이어 적용하고, 기존 7함종의 무장·발진·접안 정렬을 해결한다.

**항공모함·강습선 원본 선체 추가 (JJ~JK):** F7·통합 임무 및 해당 함종 생성에서 항공모함 1,158,715·강습선 1,173,948 삼각형의 원본 전체 형상과 원본 해상도 질감을 표시한다([준비](validation/PlayUIR2/JJ_항모강습선원본_준비.json), [임포트](validation/PlayUIR2/JK_항모강습선원본_임포트.json)). 전투·선택 경계, 실제 출격·도킹·승객·무장은 수정하지 않았다. 원본 형상과 발진·접안 위치의 정렬, 무장 접합과 항모의 앞뒤 최종 시각 승인은 미완료다. F7 [항공모함 전장](validation/PlayUIR2/JK_항공모함_1280.png) 및 [강습선 상세](validation/PlayUIR2/JK_강습선_1280.png), [PIE 렌더/API 7/7](validation/PlayUIR2/JK_항모강습선_API.json), `PlayUI_R2_JJ_Build.log` 성공, 자동 107/107, [2C API 77/77](validation/PlayUIR2/JK_2C회귀_API.json). 직접 마우스·키보드 및 패키징은 미검증이다.

같은 RTX 5070·DX11·1920×1080 통합 임무 6척·기체 80기·1배속·18초 렌더는 원본 항모/강습선 적용 전 평균/p95/최대 10.104/15.191/28.471ms, 적용 후 9.820/15.793/25.189ms였다. 시작 물리 메모리는 2,062.5→2,322.9MB다([전](validation/PlayUIR2/JI_원본선체_렌더성능.json), [후](validation/PlayUIR2/JK_원본선체_렌더성능.json)). 동일 설정의 각 1회 단기 표본이며 부하가 동적으로 변하므로 성능 개선이나 장기·대규모 보장은 아니다. 원본 100만 삼각형 이상 함선의 LOD와 대량 성능은 별도 검증해야 한다. 다음은 F7 미사일함·방공함 등 나머지 함체의 원본 적용과 가동 무장/발진구 접합을 이어간다.

**원본 함선 적용 후 짧은 렌더 표본 (JI):** 코드 `6ed5ce3`에 기존 사용자 미커밋 UI 변경이 함께 빌드된 상태에서 `MeasureIntegratedPerformance.ps1 -Seconds 18 -Label R2OriginalHulls_JH -Mission -Speed 1 -UI preview`를 PowerShell 7로 실행했다. RTX 5070, DX11, 1920×1080, 통합 임무 6척(원본 바스티온 2척 포함)·기체 기록 80기 조건에서 실제 렌더 18.015초, 1,783프레임 평균 10.104ms·p95 15.191ms·최대 28.471ms다. 구간 시작/끝 물리 메모리 2,062.5/2,085.4MB, UObject 추정 53,940/53,940. [성능 요약](validation/PlayUIR2/JI_원본선체_렌더성능.json) · [프로세스](validation/PlayUIR2/JI_원본선체_프로세스.json). 시작·종료 포함 프로세스 샘플 CPU 전체코어 평균 18.07%·최대 29.99%, GPU 3D 평균 21.07%·최대 36%다. 18초·한 편성의 단일 표본이며 이전/이후 동조건 비교나 장시간·대규모 성능 보장이 아니다. Windows PowerShell 5의 첫 실행은 UTF-8 스크립트 해석 오류로 시작하지 못했고 PowerShell 7에서 재실행했다. 직접 입력은 하지 않았다. 항공모함·강습선 원본 조사를 시작했으며 두 원본 모두 100만 삼각형 이상이므로 실제 적용 전 자원 비용과 전장 가시성을 확인한다.

**함선 원본 우선 — 백터·바스티온 추가 (JF~JH):** F6에서 초계함·백터·바스티온에 각각 원본 전체 메시(300,142 / 361,894 / 421,678 삼각형)와 원본 해상도 맵을 기본 적용했다. 백터·바스티온의 색상 8192², 법선·거칠기·금속 4096²를 별도 UE 에셋으로 가져왔으며 입력 해시를 보존했다([준비](validation/PlayUIR2/JG_구축함원본_준비.json), [임포트](validation/PlayUIR2/JH_구축함원본_임포트.json)). 원본 뱃머리 방향을 게임의 전방 +X에 맞게 돌리고 초계함 양쪽 임시 연결부의 표면을 재측정했다. 함체 외형만 바꿨으며 선택·전투 충돌과 실제 장착점·수치는 유지한다. 기존 레이아웃의 포탑은 원본이 아니고 백터·바스티온의 장착 외형 및 발진구는 미정렬이다. 발광 1.2는 가시성 시험값이며 최종 아트 완성이 아니다. 다른 함종·F5 초기 형상은 여전히 미적용이다.

`PlayUI_R2_JH_Build.log` 성공, `PlayUI_R2_JH_Automation.log` 자동 106/106, [2A API 57/57](validation/PlayUIR2/JH_2A조작_API.json), [교정·전투 API 79/79](validation/PlayUIR2/JH_전투교정_API.json), [3함종 PIE 렌더/API 7/7](validation/PlayUIR2/JH_3함종원본_API.json). [백터](validation/PlayUIR2/JH_01_백터_모델.png) · [초계함](validation/PlayUIR2/JH_02_초계함_모델.png) · [바스티온](validation/PlayUIR2/JH_03_바스티온_모델.png). 직접 입력·전후 성능·패키징 검증은 하지 않았다. 대형 에셋은 새 경로에 한해 Git LFS를 사용한다. 기존 미커밋 핀 항공기 목록 3파일은 보존하고 이 체크포인트에서 제외한다. 다음은 무장과 함체의 실제 접합·전장 가시성 및 성능을 확인하고 나머지 함종 원본을 동일한 방식으로 연결한다.

**함선 모델 우선 — PC14 원본 형상 적용 (JC~JE):** 사용자 요청에 따라 함선부터 진행한다. F6 및 `corvette` 생성에 원본 전체 300,142 삼각형 메시와 원본 해상도 텍스처(색상·법선 4096², 거칠기·금속 2048²)를 기본 표시한다. 원본은 보존하고 새 UE 에셋을 만들었으며, 원본 지오메트리는 중심·크기만 변환했다([준비](validation/PlayUIR2/JC_PC14원본메시_준비.json), [메시 임포트](validation/PlayUIR2/JD_PC14원본메시_임포트.json), [재질](validation/PlayUIR2/JD_PC14원본재질_임포트.json)). 장착 위치와 전투·선택 충돌은 유지하며 상하 임시 연결부는 원본 표면 측정에 맞췄다. 최종 접합·원본 포탑·조명은 미완성이고 발광 1.2는 시험값이다. 다른 함종은 여전히 임시 형상이다. 개발 콘솔 `ov.Presentation.ImportedHull 0` 후 장면 재생성으로 기존 형상을 비교할 수 있다.

`PlayUI_R2_JD_Build.log` 성공, `PlayUI_R2_JD_Automation.log` 자동 106/106. F6 원본 표면·선택 충돌·무장 위치 보존 포함. [PIE 렌더/API 83/83](validation/PlayUIR2/JE_PC14원본화면_API.json), [1280 화면](validation/PlayUIR2/JE_PC14원본_1280.png). 첫 JD 렌더는 상세 미리보기 메시가 0개여서 실패했고 재실행 JE는 통과했다. 원인은 확정하지 못했으며 직접 입력·대량 성능·패키지 빌드는 미검증이다. 새 대형 에셋만 Git LFS로 추적한다. 사용자 기존 미커밋 핀 항공기 목록 세 파일은 보존하며 이 체크포인트에 포함하지 않는다. 다음은 백터/바스티온 원본 구조와 축·재질을 확인해 전장에 적용하고 부착점·가시성·성능을 검증한다.

## 현재 상태와 재개 지점 (2026-11-18)

- 기획 `b7becc4f7c785ad64657ef771ffff1c43546b540`, 코드 기준은 Git HEAD. 이 문서는 PLAY UI R2 **진행 중**이며 아래 세부 내역은 작업 당시의 완료·미완료 기록이다.
- 현재 구현: 선택 상세·영웅 접근·기체 카드, 선내/개발 창 제스처, 핀 시설 페이지·독립 이동·크기 조절, 경고 강도 설정, 임시 무장 확대와 실제 사건 일부 알림. `PlayUI_R2_DW_Build.log` 빌드 성공, DW 자동98/98, 창 API171/171(DU), 1280 전체 렌더/API79/79(DV, 마지막 이름 폭 조정 전), 최종 핀 단독 1280 렌더/API7/7(DW). D116 79/79·2C 77/77(DM). 코드 5a378b1에서 기존 통합 API 29사례316검사를 재실행했고 D116·2C는 적 관측 변경 뒤 통과했다. 실제 Windows 입력은 캡처 제한으로 미검증이다.
- 원본 적용 미완료: PC14는 원본 형상·질감에서 만든 경량 시험 메시와 축소 질감이 콘솔 한정 상태다. Blender 측정에서 시험 OBB·균일 스케일을 적용한 상부 Weapon_0 원점과 경량 선체 표면의 수직 차이는 약 44.55cm, 하부 Weapon_1은 약 12.61cm다(함선 로컬 기준; 무장 받침대 크기 미포함). [측정](validation/PlayUIR2/PC14_임시장착점_표면측정.json)은 FBX→UE 축 변환 전 결과다. UE 메시에서 표면·축·선수 방향·상하 장착·선택·피격·도킹 위치를 검증하고 발사 원점과 충돌 불변을 유지하며 접합한 뒤 기본 장면 적용 여부를 결정한다. MM24는 받침대·좌우부와 시험 재질을 UE 격리 경로에 반입하고 정지·좌우 시험 렌더를 확인했으나 상하부 분리·전장 적용은 남았다. 9종 원본 무장의 완전 가동·기본 게임 적용이 남았다. 임시 형상은 원본 적용 완료가 아니다.
- 다음: UE에서 PC14 표면·축과 실제 포구 정합 검사, 9종 원본 관절별 분리·UV/피벗 검증, 핀별 전체 상세·긴 이름 툴팁과 모든 창의 겹침 처리, 무장 확대의 상태/표적/실제 발사·피격과 해제/성능, 기체 경보의 실제 렌더 장기 부하와 재시작 검증, 나머지 실제 사건/검색/경보 설정, 전체 회귀·렌더·성능 측정. 임무·경제 범위는 확장하지 않는다.

**PC14 시험 연결부:** Blender 경량 메시에서 측정한 장착 간격을 UE 임포트 메시의 삼각형 표면 검사로 재확인했다(상부 원점-표면 44.55cm, 하부 12.61cm). 기존 `ov.Presentation.ImportedHull 1` 시험 경로에 충돌 없는 임시 연결부를 추가해 장착부와 표면을 잇는다. 실제 포구 위치·함선 HP는 불변이며 다른 선체 전환/반복 적용 시 연결부를 정리한다. [1280 화면](validation/PlayUIR2/PC14_시험연결부_1280.png)에서 상부 연결부가 길고 단순해 최종 외형으로 승인하지 않았다. 기본 옵션은 꺼져 있으며 선체 원본 텍스처/피벗, 최종 표면·발진구, 원본 무장 분리는 미완료다. `PlayUI_R2_BV_Build.log` 성공, BV 자동92/92(상·하 접합 수치·충돌·반복·포구/HP 불변), BU 1280 렌더/API41/41. BT 빌드는 TObjectPtr 반복 선언 오류로 실패했고 BU에서 수정했다. 화면 직접 조작·시각 품질·실제 전장 피격 비교는 미검증이다.
**실제 영웅 구조 대기 알림:** 실제 영웅의 비행 포드 격추·귀환 목적지 상실·탑승 중 강습선 완파에 따른 구조 대기 상태를 연결했다. 마지막 포드/강습선 위치를 저장하고 중복 처리·DEV 영웅형 토큰·일반병을 실제 영웅으로 표시하지 않는다. 수송선 나포/FTL 이탈은 완파나 구조 성공으로 표시하지 않는다. 구조 자체는 미구현이다. `PlayUI_R2_BY_Build.log` 성공, BY 자동93/93: 실제 운송 상태 전이, 저장 위치, 표류, 반복·DEV 구분과 수송선 완파/나포/이탈 포함. BW의 포드 검사는 이미 도착한 포드에 격추를 시도해 실패했고 BX에서 비행 중 시점으로 수정해 통과했다. 실제 PD 발사 연동 알림·화면·직접 입력은 이 검사에 포함되지 않는다.
**함재기 손실 경보:** 시험 정책으로 모함 등록 시 실제 아군 생존 기체 ID 집단을 모함별·함대별 분모로 기록한다. 기체가 실제 완파될 때만 50% 미만, 10% 이하, 0기 전멸을 판단한다. 발진·도킹·관제 상실·FTL만으로는 손실을 만들지 않는다. 모함 소유권 변경 시 이전 ID 집단을 함대 분모에서 제거하고 새 아군 보유 생존 기체로 다시 구성하며, 손실이 아닌 별도 편제 변경 사건으로 남긴다. 실제 격추로 여러 기준을 한 번에 넘으면 최고 경보 하나와 통과 기준 비트·생존/분모를 보존한다. 포로·이송·생산 시스템이 없는 현재 지원 경계의 시험 정책이며, 나포 직후 첫 고정 단계 이전의 동시 출격/피격과 장시간 부하는 추가 확인이 필요하다. `PlayUI_R2_CD_Build.log` 빌드 성공, CD 자동94/94(정확한 50%/10%, 0분모, 다중 모함, 실제 전멸, 동시 기준, 나포/탈환/이탈과 중복 방지), CB 2C API77/77, CD 1280 렌더/API46/46. [시험용 직접 피해로 만든 화면](validation/PlayUIR2/항공대_위기알림_1280.png)은 실제 PD 사격 검증이 아니다. CB 화면 검사의 첫 시도는 이미 자동 출격한 기체를 새 출격 수에 중복 기대해 실패했고 CC에서 전체 실제 비행 상태 기준으로 수정했다. 직접 입력·1920 렌더·대량 경보 성능은 미검증이다.
**나포 직후 항공대 동기화:** 소유권 변경의 기존 고정 단계 동기화를 공통 함수로 옮겨 출격·기체 피격 직전에도 실행한다. 따라서 나포/탈환 직후 다음 고정 단계 이전의 손실이 이전 세력 분모에 잘못 들어가지 않는다. 이미 발사된 항공탄의 발사 소속은 유지한다. `PlayUI_R2_CE_Build.log` 성공, CE 자동94/94(고정 단계 이전 나포/탈환 후 피격 포함), 2C API77/77, 무장 표시 API39/39. 실제 OS 입력 및 재편 중 대량 부하는 미검증이다.
**실제 PD 요격 경보 검사:** 적 요격 무장이 실제 발사·명중으로 아군 함재기를 격추할 때 모함/함대 전멸 경보가 발생하고, 실제 영웅의 개인 포드 격추 시 마지막 포드 위치의 구조 대기 경보와 실제 영웅 상태가 이어지는 자동 검사를 추가했다. 위치·HP·명중률은 재현 가능한 시험 배치이며 플레이 화면을 직접 조작한 결과는 아니다. `PlayUI_R2_CH_Build.log` 성공, CH 자동96/96. CG 최초 실행에서 선내 고정 간격 1/60초보다 짧은 1/120초만 진행해 상태 동기화 검사가 실패했고 CH에서 실제 고정 간격으로 수정했다. 실제 1920 화면·장기 부하·OS 입력은 미검증이다.
**핀 동시 비교·시설 보기:** 두 고정 함선은 현재 선택이 바뀌어도 유지되고 상세창 옆에서 동시에 표시된다. 핀별 외부/층 탭과 아군 시설 선택·실제 HP, 개별 닫기 및 배경 클릭 소비를 추가했다. 적 내부 탭은 열 수 없고 핀 조작은 현재 전장 선택을 바꾸지 않는다. 알림과 겹치면 비교 카드를 아래로 배치한다. 각 층은 현재 최대15칸만 표시하며 초과 시 일부 표시임을 알린다. 핀별 무장 선택/확대, 전체 시설 스크롤, 창 이동·크기, 좁은 공간에서 모든 창 배치 및 캡처 부하는 남아 있으므로 독립 전체 상세 완료가 아니다. `PlayUI_R2_CN_Build.log` 성공, CN 자동96/96. CL 창 API149/149, CL 1920 렌더/API54/54, CM 1280 렌더/API54/54(마지막 CN 변경은 15칸 초과 안내 문구다). [1280](validation/PlayUIR2/핀_시설비교_1280.png) / [1920](validation/PlayUIR2/핀_시설비교_1920.png). OS 직접 입력은 미검증이다.
**핀별 실제 장착 무장 보기:** 각 핀의 `무장 +`로 해당 함선의 장착점을 독립적으로 순환하고, 동일 무장 ID의 읽기 전용 표시 부품과 종류·티어·사거리·HP·가동 상태를 표시한다. `외부`를 누르면 함선 외형으로 복귀한다. 적 무장 운용 상태는 기존 관측 제한대로 숨기며, 함선 완파 시 확대 캡처를 해제한다. 전장 선택·다른 핀·공격/피해는 변경하지 않는다. 형상은 아직 임시 포탑이다. `PlayUI_R2_CO_Build.log` 성공, CP 자동96/96, CO 창 API152/152·무장 표시 API39/39, CO 1280·CP 1920 렌더/API 각각57/57. [1280](validation/PlayUIR2/핀_무장비교_1280.png) / [1920](validation/PlayUIR2/핀_무장비교_1920.png). 핀별 이동·크기 조절, 모든 시설 스크롤과 장착 무장 전체 UI, 동시 캡처 성능, 실제 OS 입력은 미완료/미검증이다.
**PC14 원본 질감 시험:** 원본 FBX에서 보존한 Base Color·Normal·Roughness·Metallic을 각각 1024px 시험 복사본으로 만들어 새 UE 텍스처/재질로 임포트했다. 원본과 기존 UE 메시를 덮어쓰지 않았으며, 단색 재질로 되돌리는 옵션을 보존하고 함선 전환 시 기존 재질을 복원한다. 어두운 시험 장면에서 식별을 돕는 발광 1.2는 교체 가능한 시각 시험값이며 최종 조명 결정이 아니다. UE 시험 메시와 질감은 `ov.Presentation.ImportedHull 1`에서만 사용하고 `ov.Presentation.PC14SourceMaterial 0`으로 단색을 비교한다. 원본 4K 질감·모델 품질, 무장 원본, 접합 외형·발진구, 전장 구도의 작은 크기와 기본 장면 적용은 미완료다. [화면](validation/PlayUIR2/PC14_원본질감시험_1920.png), [텍스처 해시](validation/PlayUIR2/PC14_시험텍스처_해시.json), [임포트 검사](validation/PlayUIR2/PC14_시험재질_임포트.json), [밝기 시험](validation/PlayUIR2/PC14_시험재질_밝기.json). CT 빌드·자동96/96, 1920 렌더/API57/57. 최초 CQ 캡처는 첫 텍스처 빌드 시 스크린샷 파일이 준비되기 전에 실패했고 CR부터 대기 후 성공했다. 현재 Git LFS 추적 패턴은 없고 시험 텍스처 UE 에셋은 개별 약0.37~2.10MB다. 실제 OS 입력·1280 시험 재질 화면·성능은 미검증이다.
**전투 기록 탐색:** 최근 알림을 시간·대상·종류와 함께 보여 주고 `이전`/`다음`으로 보존된 최대64건을 3건씩 탐색한다. 잘린 기록 수를 표시하며 클릭 시 그 사건의 마지막 확인 위치로 이동한다. 각 사건에 장면 재시작에도 재사용하지 않는 ID를 부여해 목록이 밀려 다른 사건을 선택하는 일을 막고, 화면에서 사라진 사건 클릭은 거부한다. [1280 화면](validation/PlayUIR2/전투기록_페이지_1280.png)은 실제 손실 상태를 시험용 피해 API로 만든 장면이다. CU 빌드 성공, 자동96/96(사건 ID 고유성·재시작 미재사용), 1280 렌더/API61/61(이전/다음과 과거 위치 이동), 창 API152/152. 유형/대상 필터·검색, 위급 우선 정렬, 알림 설정과 직접 OS 입력은 미구현/미검증이다.
**전투 기록 필터:** 기록을 전체·위기·피해·강습·항공·현재 선택 함선으로 전환한다. 빈 결과에서도 필터 버튼을 유지하고, 함대 범위 사건은 마지막 손실 모함의 개별 사건으로 잘못 포함하지 않는다. 종류를 바꾸면 첫 페이지로 돌아가며, 기록 클릭은 안정적인 사건 ID와 마지막 확인 위치를 사용한다. [1280](validation/PlayUIR2/전투기록_선택필터_1280.png) / [1920](validation/PlayUIR2/전투기록_선택필터_1920.png). CV 빌드·자동96/96·창 API152/152, CV 1280 및 CW 1920 렌더/API 각각67/67(빈 필터 복구·선택 함선/함대 구분 포함). 자유 검색·위급 우선 정렬·사용자별 경보 설정, 장기 성능과 OS 직접 입력은 미완료/미검증이다.
**MM24 원본 받침대·좌우 회전부 시험 분리:** 원본 FBX의 정면/측면 5방향 화면과 60개 높이 구간의 형상 분포에서 하단 회전 고리 후보를 확인한 뒤, 원본을 건드리지 않고 Blender 좌표 z=-0.975에서 시험 분리했다. [원본 측면](validation/PlayUIR2/MM24_원본_측면.png), [0도](validation/PlayUIR2/MM24_시험_정면각.png), [45도](validation/PlayUIR2/MM24_시험_좌우회전.png). 기존 원본 SHA-256은 전후 동일하며, 각 부품의 경계/비다양체 간선 0, 원래 UV 레이어와 4개 내장 텍스처, 임시 절단면 각17개를 확인했다. -180~180도 7개 각도의 절단면 높이 차는 약 0.000016 Blender 단위다. [제작 결과](validation/PlayUIR2/MM24_회전부_시험.json), [기하 검사](validation/PlayUIR2/MM24_회전부_기하검사.json). 원본 복사본은 `C:/Users/user/Documents/OrbitalVanguardAssets/Prepared/PlayUI_R2_MM24_YawTrial/MM24_YawTrial.blend`에 있다. 절단면은 임시 단색 재질이고 UV 품질·측면 접촉/간섭·기계 피벗은 승인되지 않았다. 포신/발사관 상하 관절은 여전히 융합 상태이고 UE 임포트·실제 조준/발사 적용도 미완료이므로 원본 무장 적용 완료가 아니다. 시험 메시가 매우 크므로 UE 적용 전 품질을 보존하는 경량화와 화면 검증이 필요하다.
**MM24 경량화 시험 — 적용 보류:** 좌우 회전 시험 복사본을 가중 노멀을 사용해 두 밀도로 줄였다. v3은 받침대 40,446면·회전부 120,380면, v4는 각각 151,674면·601,900면이다. 두 결과 모두 닫힌 메시·UV 레이어·텍스처 사본 해시·회전 시 높이와 원본 시험본 불변의 구조 검사 25/25를 통과했다. 그러나 [원본 비교](validation/PlayUIR2/MM24_원본질감_비교.png)와 [v3](validation/PlayUIR2/MM24_경량v3_질감왜곡.png)·[v4](validation/PlayUIR2/MM24_경량v4_질감왜곡.png)를 보면 발사관 문양이 왜곡된다. 구조 검사 통과는 UV 모양 보존이 아니며 둘 다 UE 적용을 보류한다. [v3 검사](validation/PlayUIR2/MM24_경량v3_검사.json) / [v4 검사](validation/PlayUIR2/MM24_경량v4_검사.json). FBX 출력 때 Blender가 기존 roughness 외부 경로를 찾지 못한다는 경고를 남겼지만 패킹 이미지와 별도 추출 사본의 해시는 확인했다. UE 재질 연결은 확인하지 않았다. 초회 v1은 텍스처 동봉도 빠졌다. 상하 회전부 분리·피벗·실제 조준·발사·게임 성능은 미검증이며 원본 무장 적용 완료가 아니다. 다음 단계는 UV 경계 및 텍스처 세부를 보존하는 메시 제작과 상하 관절의 근거 기반 분리다.

**고정 함선 시설 페이지:** 층의 시설이 15칸을 넘으면 핀의 `<`·`>`로 나머지를 확인하고 실제 시설을 선택한다. 핀별 페이지가 독립적이고 층 전환 시 첫 페이지로 돌아가며 함선 삭제·이탈 때 해당 페이지 상태도 정리한다. 기존 적 내부 정보 제한을 유지한다. Win64 Development Editor `PlayUI_R2_CX_Build.log` 성공, `PlayUI_R2_CY_Automation.log` 자동 96/96, `PlayUI_R2_CY_ValidatePlayWindows.log` 창 API 157/157. [검사 결과](validation/PlayUIR2/핀_시설페이지_API.json): PIE 전용 16칸 시험으로 다음 페이지 버튼·시설 선택·이전 페이지 복귀 검증. 첫 CX 검사는 읽기 전용 속성을 교체하려 해 실패했으며 CY에서 PIE 배열 변경으로 수정했다. 실제 마우스 조작·두 아군 핀의 동시 페이지 이동·페이지 장면 렌더 검사는 미검증이며 전체 상세창 완성은 아니다.

**MM24 UV 재투영 추가 시험 — 실패:** v4와 같은 면 수에서 원본 시험 메시의 UV를 가장 가까운 면으로 재투영한 v5는 [비교 화면](validation/PlayUIR2/MM24_UV재투영_실패.png)처럼 다수의 표면에 심한 왜곡이 생겼다. [구조 검사](validation/PlayUIR2/MM24_UV재투영_구조검사.json)는 25/25이나 화면 품질은 실패다. 자동 재투영은 적용하지 않았으며 피벗·상하 관절과 UE 재질·실제 게임 시험도 미완료다. Blender가 원본 외부 텍스처 경로 경고 및 종료 시 미해제 메모리 0.81MB를 기록했으며 텍스처 사본 해시 및 입력 시험본 불변은 구조 검사에서 확인했다. 원본 UV 경계와 세부를 보존하는 별도 제작이 필요하다.

**위급 화면 경고 설정:** 전투 알림을 열어 `화면 경고`를 누르면 붉은 외곽의 기본·약하게·꺼짐을 전환한다. 실제 사건·피해는 바꾸지 않으며 현재 플레이 창에만 적용되고 영구 저장은 아직 없다. Win64 `PlayUI_R2_DA_Build.log` 성공, `PlayUI_R2_DC_Automation.log` 자동96/96, [1280 렌더/API 74/74](validation/PlayUIR2/화면경고_1280_API.json), [1920 렌더/API 73/73](validation/PlayUIR2/화면경고_1920_API.json). 1280 검사는 버튼의 전장 입력 소비까지 확인했으며 1920 검사는 해당 항목 추가 전이다. [1280 화면](validation/PlayUIR2/화면경고_1280.png) / [1920 화면](validation/PlayUIR2/화면경고_1920.png)은 시험용 피해로 만든 장면이며 실제 마우스 입력·약하게/꺼짐의 픽셀 비교와 장기 부하는 미검증이다.

**MM24 UV 경계 보호 시험 — 적용 보류:** UV 불연속 경계 정점을 식별해 가중치를 주는 두 시험을 추가했다. 강한 보호 v6은 495,752/1,682,684면이 남아 목표 150,000/600,000면을 넘어서 구조 검사 23/25였고, 중간 강도 v7은 151,674/601,900면으로 구조 검사 25/25였다. [v6 화면](validation/PlayUIR2/MM24_UV경계v6.png), [v7 화면](validation/PlayUIR2/MM24_UV경계v7.png), [v6 검사](validation/PlayUIR2/MM24_UV경계v6_검사.json), [v7 검사](validation/PlayUIR2/MM24_UV경계v7_검사.json). 둘 다 발사관 표식이 원본과 다르게 왜곡돼 실제 게임에 적용하지 않았다. Blender가 Python 예외 후에도 프로세스 종료 코드 0을 반환할 수 있어 검사 JSON의 `passed`와 상세 결과로 판정한다. 원본 시험본 해시는 불변이다. UV 경계만 보호해도 문양 보존이 해결되지 않으므로 표면 텍스처 재베이크/수작업 리토폴로지 및 상하 관절 분리가 다음 작업이다. UE 임포트와 실제 무장 적용은 미완료다.

**MM24 색상 재베이크 1차 — 시각 검사 실패:** 고면 원본 시험 메시의 색을 v7 경량 메시의 기존 UV에 2048px로 선택 객체→활성 객체 베이크했다. 입력 고면/경량 시험본 해시는 전후 동일하고 각 결과 텍스처 해시를 [시험 기록](validation/PlayUIR2/MM24_색재베이크_시험.json)에 저장했다. [결과 화면](validation/PlayUIR2/MM24_색재베이크_실패.png)에 넓은 흰 빈 영역과 문양 손상이 있어 적용하지 않았다. 광선 거리·기존 UV 중첩·표면 대응 중 어떤 것이 주원인인지는 아직 구분하지 못했다. 색 외 normal/roughness/metallic 베이크, 상하 관절 분리, UE 임포트·전투 테스트는 미실시다. 출력은 `C:/Users/user/Documents/OrbitalVanguardAssets/Prepared/PlayUI_R2_MM24_BakeTrial_v1`의 별도 시험본이다. 다음에는 UV 중첩 및 베이크 적중률을 먼저 측정한 뒤 교체 UV 또는 표면 대응을 수정한다.

**MM24 재베이크 절단면 분리:** 1차 베이크의 흰색 대형 삼각형이 임시 절단면의 UV 영역을 원본 표면과 같은 출력 이미지에 굽는 과정에서 생겼음을 텍스처와 분리 시험으로 확인했다. 표면과 절단면을 별도 이미지로 구운 [v2](validation/PlayUIR2/MM24_색베이크v2_비교.png)는 큰 흰 영역이 사라졌다. 표면 광선 거리를 줄인 [v3](validation/PlayUIR2/MM24_색베이크v3_비교.png)도 일부 발사관 표식은 원본과 다르다. [v2 기록](validation/PlayUIR2/MM24_색베이크v2_시험.json) / [v3 기록](validation/PlayUIR2/MM24_색베이크v3_시험.json), 두 입력 시험본 해시는 각 전후 동일하다. 색상만의 Blender 시험이며 원본 노멀·거칠기·금속도, 가동부 분리, UE 실제 조준·발사와 성능은 미검증이다. 원본 적용 완료가 아니며 기본 장면에는 넣지 않았다. 다음에는 표식 오전사의 표면 대응 원인과 나머지 맵을 검증한다.

**MM24 새 UV 색상 베이크:** 기존 UV 대신 시험용 UV를 새로 만들고 절단면을 별도 이미지로 구운 결과, 비교 화면에서 발사관 8개 마크가 다시 표시됐다. [정면](validation/PlayUIR2/MM24_새UV베이크_정면.png) / [측면](validation/PlayUIR2/MM24_새UV베이크_측면.png), [베이크·원본 해시](validation/PlayUIR2/MM24_새UV베이크_시험.json), [회전 뷰 검사](validation/PlayUIR2/MM24_새UV베이크_뷰검사.json). 결과는 2048px 색상과 151,674/601,900면 시험 메시이며, 원본 화면보다 일부 글자·모서리가 흐리고 절단면 표시도 임시다. 세 각도 Workbench 화면 확인이지 최종 외형 승인이 아니다. 노멀·거칠기·금속도 맵, UE 임포트·조명·발사·피격·성능, 상하 가동부 및 9종 무장 적용은 미검증/미완료다. 기본 장면에는 적용하지 않았다. 새 시험본은 `C:/Users/user/Documents/OrbitalVanguardAssets/Prepared/PlayUI_R2_MM24_BakeTrial_v4`에 있다. 다음은 나머지 맵 베이크·가동부 분리와 UE 축/발사점 검증이다.

**MM24 재질 맵과 조명 비교:** 시험용 새 UV에 노멀·거칠기·금속도와 절단면용 별도 맵을 생성하고, 입력 두 시험본의 불변 해시와 출력 12개 해시를 확인했다. 같은 Blender 시험 조명의 [원본](validation/PlayUIR2/MM24_원본재질_조명비교.png) / [시험본](validation/PlayUIR2/MM24_시험재질_조명비교.png), [맵 기록](validation/PlayUIR2/MM24_재질베이크_시험.json), [원본 뷰 검사](validation/PlayUIR2/MM24_원본재질_뷰검사.json), [시험 뷰 검사](validation/PlayUIR2/MM24_시험재질_뷰검사.json). 시험본은 대략적인 색·형상을 유지하지만 일부 표식이 흐리고 표면·절단면에 밝은 흔적이 있다. 노멀 베이크가 원본 노멀 맵의 세부를 보존했는지, 다른 각도·조명, UE 재질·축·조준·성능은 미검증이다. 받침대·좌우부 시험 분리만 됐고 상하부는 미분리이며 기본 게임 미적용이다. 시험 출력은 `C:/Users/user/Documents/OrbitalVanguardAssets/Prepared/PlayUI_R2_MM24_MaterialTrial_v1`. 다음은 원본 노멀 세부와 캡 흔적·상하 관절을 해결한 뒤 UE 시험에 연결한다.

**MM24 UE 격리 시험 에셋:** 새 경로 `Unreal/OrbitalVanguard/Content/Presentation/MM24Trial`에 받침대와 좌우부 메시·시험 색상/노멀/거칠기/금속도 재질을 반입했다. [메시 검사 20/20](validation/PlayUIR2/MM24_UE메시_검사.json)은 151,674/601,900 삼각형, UV 1채널, 자동 충돌 없음 및 FBX 해시를 확인했고, [재질 반입 검사 51/51](validation/PlayUIR2/MM24_UE재질_검사.json)은 새 에셋 생성·텍스처 연결·원본 시험 이미지 불변을 확인했다. UE 녹색 노멀 채널 전환은 시험 설정이다. 총 12개 UE 에셋 약50.3MB, 최대 개별 약28.7MB이며 이 저장소에는 Git LFS 추적 규칙이 없다. 기존 전투·기본 장면에는 연결하지 않았다. 실제 UE 화면·재질·피벗·상하 가동·발사점·성능은 미검증이고 완성 에셋이 아니다. 다음은 UE 렌더 및 회전축 검증, 색/노멀 품질·상하부 분리다.

**MM24 UE 격리 렌더:** 저장하지 않는 빈 시험 레벨에 두 시험 부품과 조명·카메라를 만들어 [UE 렌더](validation/PlayUIR2/MM24_UE렌더_시험.png)를 얻었다. [검사](validation/PlayUIR2/MM24_UE렌더_검사.json) 6/6은 에셋 로드와 이미지 파일 생성 확인이며 화질·게임 성공 판정이 아니다. 요청은 1024×1024였으나 실제 파일은 1024×576px다. 정지 각도에서 두 메시 경계는 약 0.008cm 겹친다. 화면은 흰 면이 밝고 일부 장착부가 어두워 조명/재질 보정이 필요하다. 처음 렌더는 구도가 잘렸고 비동기 콜백 재진입으로 동일 검사가 중복됐으며, 두 번째에서 요청을 한 번으로 제한하고 구도를 조정했다. 상하 가동·좌우 간섭·포구·전장 적용·실제 입력 및 성능은 미검증이다. 시험 레벨은 저장하지 않았다.

**R2 추가 후 기존 API 회귀:** 코드 `37c6150` 기준 실행. [2A 57/57](validation/PlayUIR2/DE_2A.json), [명령·보호 60/60](validation/PlayUIR2/DE_명령보호.json), [D116 종합 79/79](validation/PlayUIR2/DE_D116종합.json), [2C 77/77](validation/PlayUIR2/DE_2C.json), [선내 36/36](validation/PlayUIR2/DE_선내.json), [통합 임무 29사례·316검사](validation/PlayUIR2/DE_통합임무.json) 통과. D116 79에는 명령·보호 60과 기존 2B 검사가 포함되므로 합산하지 않는다. `Saved/Logs/PlayUI_R2_Regression_*.log`, 이전/새 결과는 `Saved/Validation/Regression_20261118_013646`에 보존했다. 통합 검사 실행 관리 명령에서 결과 파일명을 잘못 기대해 `MISSING_OR_STALE`을 출력했으나 실제 `IntegratedMission.json`의 성공·완료와 29/316을 별도로 검증했다. 이는 API 시뮬레이션이며 직접 입력·실시간 10분 렌더 성능은 아니다.

**MM24 UE 좌우 회전 화면:** 저장하지 않는 UE 시험 레벨에서 상부 시험 메시를 0·+45·-45도로 각각 회전했다. 회전 값·에셋·파일 생성 [15/15](validation/PlayUIR2/MM24_UE좌우회전_검사.json), [0도](validation/PlayUIR2/MM24_UE좌우회전_0.png) / [+45도](validation/PlayUIR2/MM24_UE좌우회전_45.png) / [-45도](validation/PlayUIR2/MM24_UE좌우회전_-45.png). 받침대는 고정됐으며 화면상 큰 이탈은 보이지 않지만 어두운 부분이 많아 관통·틈이 없다고 판정할 수 없다. 이는 직접 입력과 실제 전장 조준·피격 검사가 아니다. 상하 관절 분리·포구 정합·애니메이션·원본 품질 및 성능은 남았다.

**위급 알림 우선 표시:** 전투 기록을 닫았을 때 일반 피격이 이어져도 최근 위급 사건을 실시간 3초간 우선 표시한다. 그 후 최신 일반 사건으로 돌아가며, 전체 기록의 순서·사건·피해는 바꾸지 않는다. Win64 `PlayUI_R2_DH_Build.log` 성공, `PlayUI_R2_DH_Automation.log` 자동97/97. 신규 `CriticalToastPriority`는 순서·시간 만료·기록 보존을, 기존 `ActualAircraftKillsTriggerWarnings` 확장 검사는 실제 적 PD 격추 후 일반 편제 알림을 추가한 경계를 확인했다. [1280 렌더/API 74/74](validation/PlayUIR2/DG_알림_UI.json)은 실제 사건을 표시하나 직접 입력은 아니다. 초기 DF 빌드는 새 C++ 파일이 캐시된 파일 목록에 빠져 자동96개만 실행됐고 DG에서 빌드 목록 재생성 후 신규 검사가 실행됨을 확인했다. 다수 위급 사건을 각각 보장하는 대기열과 장기 알림 부하는 여전히 미완료다.

**관측된 적 피해 알림:** 실제 충돌 직전에 아군의 정식 탐지 상태를 기록해 관측된 적 쉴드 고갈·장갑 파괴·완파를 일반 알림으로 표시한다. 이름에 `적`을 중복하지 않으며 아군 위급 테두리는 켜지 않는다. 미탐지 적 피해와 적 내부 시설 정보는 표시하지 않는다. 발사 후 탐지가 끊겨도 공격은 계속되지만 명중 시점에 관측하지 못하면 피해 알림을 만들지 않는다. DEV 전지 탐지 설정일 때는 일반 레이더 탐지를 구분할 수 없어 적 알림을 보수적으로 생략한다. Win64 `PlayUI_R2_DM_Build.log` 성공, DK 자동98/98(마지막 이름 처리·테스트 보강 전), DM `ObservedEnemyNoticePrivacy` 단독 통과(실제 적 쉴드·장갑·완파, 중복 이름, 탐지 상실 뒤 기발사 포탄 명중과 비공개), [D116 79/79](validation/PlayUIR2/DM_D116.json), [2C 77/77](validation/PlayUIR2/DM_2C.json), [1280 렌더/API 77/77](validation/PlayUIR2/DM_적피해_UI.json). [화면](validation/PlayUIR2/적_쉴드고갈_실제전투.png)은 시험용으로 적 쉴드를 낮춘 뒤 실제 공격으로 고갈시킨 것이다. 적 시설 관측 권한/알림, 1920 재검증, 다수 함선 피격 시 탐지 조회 비용, 실제 입력은 미완료/미검증이다.

**적 관측 추가 후 60초 실제 렌더:** 코드 `81ff24c`, RTX 5070·DX11·1920×1080·기본 화면. `MeasureIntegratedPerformance.ps1 -Seconds 60 -Label R2EnemyObserved60 -UI play`가 성공했다. 자동 진단기가 3~9척·기체 기록 최대320기, 1/3배속의 출격·교전·귀환과 장면 전환을 진행했다. 측정 구간 60.082초·8,525프레임의 가중 평균 7.048ms, 최대 30.770ms다. 별도의 준비·전환 포함 CSV 전체 10,944프레임은 평균 7.138ms·p95 10.822ms·최대 84.516ms다. 단일 프로세스 표본의 CPU(전체 코어 대비) 평균20.38%·최대27.56%, GPU 3D 카운터 평균33.28%·최대45%는 시작/종료 구간을 포함한다. UObject 추정 53,556→55,175, 물리 메모리 1,898.6→1,985.5MB는 여러 장면·기체 수 변경을 포함하므로 누수 판정이 아니다. [구간](validation/PlayUIR2/DM_성능60초_구간.json) / [프로파일](validation/PlayUIR2/DM_성능60초_프로파일.json) / [프로세스](validation/PlayUIR2/DM_성능60초_프로세스.json), 원본 CSV·로그는 `Saved/Validation/IntegratedPerformance/R2EnemyObserved60`. 기존 기본60초는 부하와 UI 조건이 달라 이 수치만으로 변경에 따른 증감을 단정하지 않는다. 관측 조회 단독 비용, 실제 사람 입력, 지속 최대부하와 장기 안정성은 미검증이다.

**핀 비교 카드 독립 이동:** 각 카드의 `이동` 버튼을 잡아 끌면 다른 핀·전장 선택을 바꾸지 않고 이동한다. 화면 밖으로 끌면 경계에서 멈추고 드래그가 끝날 때까지 입력을 소비하며, 포커스 상실 등에 연결된 취소 함수로 중단한다. 이동 버튼은 게임 명령을 발행하지 않는다. Win64 `PlayUI_R2_DR_Build.log` 성공, DS 자동98/98, [창 API 166/166](validation/PlayUIR2/DQ_핀독립이동_API.json)(마지막 제목 문구 조정 전), [전체 1280 렌더/API 78/78](validation/PlayUIR2/DQ_화면_API.json)(마지막 제목 문구 조정 전), 최종 제목의 [1280](validation/PlayUIR2/핀_이동_1280.png)·[1920](validation/PlayUIR2/핀_이동_1920.png) 핀 단독 렌더/API 각6/6. API로 이동·화면 밖 해제·경계·다른 핀·선택·취소 경로를 확인했으나 실제 OS 포커스 상실·직접 마우스는 미검증이다. 크기 조절·핀별 전체 상세와 창 간 겹침 처리도 미완료다.

**핀 비교 카드 크기 조절:** 각 핀의 오른쪽 아래 대각선 표시를 끌어 크기를 바꾸면 프리뷰와 시설 칸이 함께 조정된다. 최소 266×158, 최대 550×400 논리 픽셀이며 화면 경계에 제한된다. 뒤에 겹친 핀의 조절점이 위 카드의 몸통을 통해 눌리지 않는다. 이름이 길면 표시 폭에 맞춰 줄인다. Win64 `PlayUI_R2_DW_Build.log` 성공, DW 자동98/98, [창 API 171/171](validation/PlayUIR2/DU_핀크기_API.json), [전체 1280 렌더/API 79/79](validation/PlayUIR2/DV_전체화면_API.json)(마지막 이름 폭 조정 전), 최종 [1280 화면](validation/PlayUIR2/핀_크기_1280.png)과 [1920 화면](validation/PlayUIR2/핀_크기_1920.png)(1920은 마지막 이름 폭 조정 전). 크기·최소값·다른 핀·선택·겹침 차단은 API로 확인했다. 직접 마우스·OS 포커스·모든 창 동시 배치와 긴 이름 툴팁은 미검증/미완료이며, 핀은 아직 모든 상세를 갖춘 창이 아니다.

**CIWS-B 원본 좌우 분리 시험 — 적용 보류:** 원본 해시를 보존하고 [측면](validation/PlayUIR2/CIWSB_원본측면.png)과 [60개 높이 단면](validation/PlayUIR2/CIWSB_원본단면.json)을 근거로 z=-0.69·-0.60·-0.39에서 별도 복사본을 시험했다. [v1 회전](validation/PlayUIR2/CIWSB_회전_v1.png) / [v2 회전](validation/PlayUIR2/CIWSB_회전_v2.png) / [v3 회전](validation/PlayUIR2/CIWSB_회전_v3.png). v3은 [닫힌 메시·UV·높이 검사 13/13](validation/PlayUIR2/CIWSB_분리v3_구조검사.json)이지만 회전 시 비원형 임시 절단면이 노출돼 외형 검사는 실패다. 상하 포신과 포구도 미분리이며 원본 무장 적용 완료가 아니다. 다음은 실제 베어링 경계와 접합부를 수작업으로 보정하고 가동 범위를 검증한다.

**적 피해 관측 이후 통합 회귀:** 코드 `5a378b1`에서 [29사례·316검사 통과 요약](validation/PlayUIR2/DX_통합임무_요약.json); 기존 316개 검사 ID의 순서도 일치한다. 전체 원시 결과는 `Saved/Validation/Regression_20261118_013646/after_observed_IntegratedMission.json`, 로그는 `Saved/Logs/PlayUI_R2_DX_Integrated.log`. API 시간 진행이며 실제 직접 입력이나 실시간 성능 검사가 아니다.

**CIWS-B 회전축 보정 시험:** z=-0.39 단면이 원점이 아니라 x=0.010~0.800, y=-0.378~0.379에 있어 시험 피벗을 약 (0.405, 0.00027, -0.39)로 옮겼다. [축 보정 회전](validation/PlayUIR2/CIWSB_축보정_회전_v5.png)은 기존 원점 회전보다 접합이 개선됐고 [구조 검사 13/13](validation/PlayUIR2/CIWSB_축보정_구조검사.json)이다. [표면 교차 검사](validation/PlayUIR2/CIWSB_축보정_교차검사.json)는 임시 캡을 제외하고 -90/-45/+45/+90도에서 0쌍, 0도에서 54쌍을 보고했다. 0도 접합 경계의 접촉인지 실제 관통인지는 미확정이며 전 각도 무간섭을 뜻하지 않는다. [원점 지지 v4](validation/PlayUIR2/CIWSB_임시원형지지_v4.png)는 치우쳤고, [축 보정 지지 v6](validation/PlayUIR2/CIWSB_축보정_지지_v6.png)의 인공 원판은 원본을 가려 채택하지 않았다. 피벗은 단면 기반 시험값이다. 상하 포신·포구 분리, 재질·경량화·UE 및 실제 전장 연결은 미완료다.

**MM24 고면 시험의 표면 교차:** [교차 검사](validation/PlayUIR2/MM24_고면_표면교차.json)는 임시 캡을 제외한 원본 기반 시험 메시에서 -90/-45/+45/+90도에 0쌍, 0도에 252쌍을 보고했다. 원본 시험본 해시는 불변이다. 0도 쌍은 절단 경계의 접촉인지 실제 관통인지 미확정이며, 5개 각도만으로 틈·관통이 없다고 판정하지 않는다. 단면 중심 y≈0.049 Blender 단위도 피벗 검토 대상으로 남는다. 상하 가동부와 전장 연결은 미완료다.

**CIWS-B 경량·재질 시험:** 피벗 보정 복사본을 받침대 150,340면·회전부 250,370면으로 줄이고 새 UV에 원본 색·시험 노멀·거칠기·금속도를 구웠다. [경량 구조 25/25](validation/PlayUIR2/CIWSB_경량_검사.json), [색상](validation/PlayUIR2/CIWSB_색베이크_시험.json) / [재질 맵 해시](validation/PlayUIR2/CIWSB_재질베이크_시험.json); 입력 시험본 해시는 불변이다. 동일 Blender 조명의 [원본](validation/PlayUIR2/CIWSB_원본재질_비교.png)과 [시험본](validation/PlayUIR2/CIWSB_시험재질_비교.png)은 유사하지만 접합부 흰 흔적·세부 품질과 노멀 맵 보존 여부가 미해결이다. 약40만 면은 대량 요격 무장에 대한 성능이 검증되지 않았다. 상하 포신 분리·포구·UE·전장 적용은 미완료다. MM24용 준비 도구에 접두어 옵션을 추가해 CIWS-B에 재사용했으며 기본 접두어는 MM24로 유지했다.

**CIWS-B UE 격리 시험 에셋:** 원본 기반 시험 받침대·회전부와 시험 재질을 `Unreal/OrbitalVanguard/Content/Presentation/CIWSBTrial`에 반입했다. [메시 20/20](validation/PlayUIR2/CIWSB_UE메시_검사.json), [재질 51/51](validation/PlayUIR2/CIWSB_UE재질_검사.json), 빈 시험 레벨의 [0도](validation/PlayUIR2/CIWSB_UE회전_0.png) / [+45도](validation/PlayUIR2/CIWSB_UE회전_45.png) / [-45도](validation/PlayUIR2/CIWSB_UE회전_-45.png) 및 [값·렌더 파일 15/15](validation/PlayUIR2/CIWSB_UE회전_검사.json). 총 12개 UE 에셋 약34.9MB이며 최대 개별 약11.6MB, 저장소의 Git LFS 추적 규칙은 없다. 2048px 시험 맵과 40만 면은 최종 품질·성능 승인이 아니다. 원본과 다른 밝기·어두운 영역, 회전 간섭, 상하 포신·포구, 실제 PD 조준/발사·피격과 대량 성능은 미검증이다. 기존 전투와 기본 장면에는 연결하지 않았다. 시험 도구는 접두어 옵션으로 MM24와 재사용한다.

**UE 회전축 검증 정정:** FBX StaticMesh 임포트가 Blender 객체의 피벗 이동을 메시 정점에 적용하므로, CIWS-B의 시험 축은 UE 좌표 약 (40.5, -0.027, -39)cm에 별도 부모를 두어야 한다. 최초 축 보정 v2는 정적 메시의 부모 부착이 UE에서 거부됐는데도 피벗만 검사해 [잘못 통과](validation/PlayUIR2/CIWSB_피벗v2_잘못된통과.json)했다. 실제 메시 회전 증거가 아니며 정정한다. 메시를 이동 가능하게 해 부모 부착·메시 회전·축 주위 위치를 검사한 [CIWS-B v3 25/25](validation/PlayUIR2/CIWSB_피벗v3_검사.json), [0도](validation/PlayUIR2/CIWSB_피벗v3_0.png) / [45도](validation/PlayUIR2/CIWSB_피벗v3_45.png); 같은 방법의 [MM24 v4 25/25](validation/PlayUIR2/MM24_피벗v4_검사.json), [45도](validation/PlayUIR2/MM24_피벗v4_45.png). 시험 레벨은 저장하지 않았다. 이 결과는 좌우 시험 축·메시 변환에 한정되며 모든 각도의 간섭·상하 포신·실제 사격/포구·원본 완성이나 전장 적용을 증명하지 않는다.

## 이전 작업 기록

**아군 영웅 실제 피격:** 선내 전투의 실제 HP 감소를 아군 영웅 피격 알림에 연결했다. 일반 병력과 숨은 적 피해는 영웅 알림으로 기록하지 않으며 치명타는 중복 피격 대신 전사 사건으로 기록한다. 같은 함선의 서로 다른 영웅은 실행 중 개인 ID로 구분하고 같은 영웅의 연속 피격만 2초 게임시간 안에 묶는다. `PlayUI_R2_BQ_Build.log` 빌드 성공, `PlayUI_R2_BQ_Automation.log` 자동90/90: 실제 적 공격에 따른 HP 감소·묶음·적 비공개 포함. 실제 표시 화면·장기 경보 부하·직접 입력은 미검증이다. 함재기 임계 경보는 아직 미구현이며 소유권 변경과 실제 손실을 구분하는 시험이 필요하다.

**쉴드 재가동 전이 보완:** 자연 충전 외에 허용된 수동 재가동과 제어실 가용량 변화로 보유 충전량이 기준을 넘는 실제 전이도 같은 알림에 연결했다. 새 함선 초기화와 이미 활성화된 쉴드의 반복 설정은 알리지 않는다. 회복량·피격 지연·쉴드 규칙은 변경하지 않았다. `PlayUI_R2_BP_Build.log` 빌드 성공, `PlayUI_R2_BP_Automation.log` 자동89/89: 자연 회복, 수동 토글, 용량 변화, 초기화·중복 방지 포함. 새 전이의 실제 화면·직접 입력은 미검증이다.

**선내 사건 알림 및 무장 내구도:** 아군 실제 강습 진입·시설 장악·원 운송수단 귀환·영웅 전사를 알림에 연결했다. 실제 아군 함선 내부에 적이 진입하면 적 종류/수치를 공개하지 않고 침입 경보를 표시하며 출발만으로 알리지 않는다. 일반병을 영웅 전사로 표시하지 않는다. 선택 무장 확대 화면에 실제 장착 HP 비율 막대를 추가했고 요격 무장은 실제 PD 상태도 반영한다. `PlayUI_R2_BN_Build.log` 성공, BN 자동89/89(적 포드 실제 진입·중복 방지·영웅/일반병 구분·적 비공개 포함), BN 1280 렌더/API41/41 (`Saved/Validation/PlayUI/20261117_225618/report.json`). 선내 API36/36과 통합 API 29사례·316검사는 BM 코드 시점으로 적 침입 경보·내구 막대 추가 직전 실행했다. 실제 OS 입력·새 사건 화면 및 캡처 성능은 미검증이다.

**선택 무장 확대 화면 1차:** 함선 상세의 외부 화면에 선택 장착점의 표시 부품을 별도 SceneCapture로 읽는 실시간 확대 화면을 추가했다. 함선·공격·피해를 복제하지 않으며 장착점 교체 시 표시를 전환하고 상세 닫기·최소화·함선 완파/이탈 시 자원을 해제한다. 원본 모델이 아닌 기존 임시 포탑 표시다. 현재 작은 외부 화면 안에 표시하며 별도 HP색·상태 아이콘·표적·실제 사격/피격 시각의 전 구간 검증과 확대 화면 성능 측정은 남았다. `PlayUI_R2_BK_Build.log` 성공, 1280 렌더/API 40/40 (`Saved/Validation/PlayUI/20261117_224300/report.json`), 1920 렌더/API 40/40 (`20261117_224440/report.json`), 창 API 136/136 (`Saved/Validation/PlayWindows.json`). 장착점 변경·표시 부품 분리·HP 불변·닫기 해제 검사 포함. [1280](validation/PlayUIR2/선택무장_실시간_1280.png) / [1920](validation/PlayUIR2/선택무장_실시간_1920.png). OS 직접 입력은 미검증이다.

**쉴드 재가동과 실제 전투 렌더:** 아군 쉴드가 자연 회복으로 재가동할 때 알림을 한 번 기록한다. 수동 전환이나 시설 용량 변화로 인한 재가동 알림은 아직 연결하지 않았다. 시설 파괴 집계는 실제 시설이 있는 슬롯만 대상으로 한다. `PlayUI_R2_BG_Build.log` 빌드 성공, `PlayUI_R2_BG_Automation.log` 자동 88/88(실제 회복·중복 방지 포함), `Saved/Validation/PlayUI/20261117_223446/report.json` 1280 렌더·API 35/35. [실제 전투 쉴드 고갈](validation/PlayUIR2/실제전투_쉴드고갈_1280.png)은 시험용으로 쉴드를 미리 낮춘 후 실제 적 공격으로 고갈시킨 장면이다. 직접 Windows 입력은 미검증이다. 이전 BF 캡처는 읽기 전용 Shield를 직접 설정하려 해 실패했으며 피해 API를 이용하는 시험 준비로 수정했다.

실제 대함 피격의 쉴드 고갈·장갑/시설 HP 파괴 전이를 알림에 연결했다. 핵심 시설 경보는 일반 피격으로 조기 소거되지 않는다. 빌드·자동88/88, 이전 BD 회귀 창136·2A57·2B-R79·2C77. 추가 유형의 화면·실입력/성능과 기타 전투 알림 및 원본 모델은 미완료다. [WORK_STATUS.md](WORK_STATUS.md).

대함 공격의 실제 아군 피격·완파에 한정한 중앙 알림/반복 묶기/저장 위치 이동/유한 기록을 추가했다. 빌드·자동88/88·창 API136/136·2A57/2B-R79·실제 발사 후 1280 렌더31/31. 나머지 사건·전체 로그/경보 설정은 미구현이며 실마우스는 미검증이다. [WORK_STATUS.md](WORK_STATUS.md).

격납고 표시에서 함선 완파와 시설 물리 파괴를 분리했다. 빌드·자동87/87, 코어 파괴 경계 포함. 표시 렌더/직접 입력은 미검증이다.

개발창 접기/펼치기·확대/복원·배치 초기화를 추가했다. 빌드·자동87/87·창 API136/136·개발 API36/36·1280 렌더27/27. 새 메모장 실제 캡처는 채널 timeout으로 실패해 OS 직접 입력 미검증. 나머지는 [WORK_STATUS.md](WORK_STATUS.md).

개발창 제목/모서리에 UMG 이벤트 캡처 경로를 추가했다. 빌드·창 API130/130·개발 API36/36. 테스트는 뷰포트/DPI 기반 합성 이벤트이며 OS 마우스는 미검증이다. AJ~AN 실패와 준비 수정은 [WORK_STATUS.md](WORK_STATUS.md)에 기록했다.

개발창 제목줄/우하단 조절을 HUD 포인터에 연결하고 화면 안내를 추가했다. 빌드·창 API125/125·개발 API36/36, 1280 렌더23/23. 실제 UMG 마우스 이벤트 전달·최소화/최대화는 미검증/미완료다. [WORK_STATUS.md](WORK_STATUS.md).

선내 창 접기/복원·확대/이전 크기 복원을 추가했다. 빌드·창 API122/122·2A57/57·1280 렌더23/23. 실제 OS 입력, 가장자리별 조절, 개발창 등은 미완료다. [WORK_STATUS.md](WORK_STATUS.md).

선내 창 제목줄 이동/우하단 크기 조절과 화면 경계·드래그 취소를 구현했다. 빌드·자동87/87·창 API118/118·2A57/57, 이동/크기 후 실제 인물 표식 API 선택 확인. 물리 입력·새 렌더, 선내 최소화/최대화와 개발창 프레임은 미완료/미검증. [WORK_STATUS.md](WORK_STATUS.md).

격납고 시설 가동/정지/파괴를 운용 판정에 연결하고 소형함 수납/출격 미지원을 명시했다. 빌드·자동87/87·2C77/77·창 API112/112. 소형함 실제 운송과 시설 화면 직접 조작은 미검증이다. [WORK_STATUS.md](WORK_STATUS.md).

항공대 현황의 선택 모함/아군 함대 범위 전환을 추가했다. 변수명 충돌 U 빌드 실패 후 V/W 성공, W 창 API109/109. 다중 모함·나포 수치 및 실입력 검증과 R2 나머지는 미완료다. [WORK_STATUS.md](WORK_STATUS.md).

함대 목록에 배치 비율 기반 임시 도식과 같은 이름의 목록 순번을 표시하고 선택 글자 대비를 수정했다. 빌드·창 API105/105·2A57/57·1280 렌더23/23 성공. 순번은 영구 ID가 아니며 실제 모델 썸네일/긴 이름 툴팁은 미구현이다. [WORK_STATUS.md](WORK_STATUS.md).

격납고 선택 기체의 실제 위치 찾기를 추가했다. 숨김 창 실행 차단, 보관 중 모함 위치/비행 위치 구분을 검사했다. 빌드·자동86/86·창 API103/103·2A57/57 통과, 실마우스 미확인. 나머지는 [WORK_STATUS.md](WORK_STATUS.md).

격납고 전체/생존/손상/손실 필터를 추가하고 실제 피해·완파로 포함/제외를 시험했다. 빌드 성공, 창 API101/101, 1280 렌더23/23. MM48 복사본의 기존 연결 성분3개를 Blender에서 분리했지만 주 성분이 전체를 포함해 실제 가동 관절·UE 적용은 미완료다. [WORK_STATUS.md](WORK_STATUS.md) 참조.

격납고에 실제 기체의 페이지별 상태/HP 카드와 선택을 연결하고 기존 시설 목록 전환을 보존했다. 빌드 성공, 창 API91/91, 2C API77/77, 1280 렌더23/23. 필터/소형함 개체 카드/직접 입력과 원본 모델 등 R2는 미완료다. [WORK_STATUS.md](WORK_STATUS.md) 참조.

선택 아군 모함의 실제 기체 상태별 요약을 읽기 전용으로 연결했다. 빌드·자동86/86·창 API83/83·1280 렌더23/23 성공. 함대 전체/개체 카드와 소속 변경 등 통합 검증은 별도이며 원본 모델은 미적용이다. [WORK_STATUS.md](WORK_STATUS.md) 참조.

좌하단과 선내 창에서 영웅 창을 바로 여는 고유 버튼을 추가하고 빌드·창 API83/83·1280 렌더23/23을 확인했다. 기존 3종 외 원본 무장6종을 Blender로 비파괴 조사했으며 5종 단일 성분, MM48 3성분도 최대 성분이 전체를 포함한다. 원본 관절 분리/기본 적용은 완료가 아니다. 상세·다음은 [WORK_STATUS.md](WORK_STATUS.md).

하단 전폭 명령을 좌하단 카드로 정리하고 함대 목록/전장 입력 영역을 조정했다. 빌드 성공, 자동85/85, 창 API76/76, 2A API57/57, 1920/1280 실제 렌더 각23검사. 직접 입력과 다른 해상도·성능은 미검증이며 원본 에셋·R2 나머지 UI는 미완료다. [WORK_STATUS.md](WORK_STATUS.md) 상단과 캡처를 참조한다.

명시적 함선 클릭/목록 선택 시 상세 자동 열기·재선택·선택 해제·다중 선택 대표 함선을 연결했다. 일반 상태 갱신으로 닫힌 창을 다시 열지 않는다. 빌드 성공, 자동85/85, 창 API66/66, 2A API57/57. 실마우스/새 렌더는 미검증, 원본 에셋과 나머지 R2 UI는 미완료다. [WORK_STATUS.md](WORK_STATUS.md) 상단의 다음 작업을 따른다.

2026-11-17: D121 항모4·항공순양함8 설치 상한을 함종별 배치 검증과 모함 등록에 연결했다. 기본 장착/기체 수는 바꾸지 않았다. 빌드 성공, 자동85/85, 개발 PIE96/96, 함종 PIE270/270. 경계 테스트 초기 B/C 실패(기존 격납고 미집계)를 수정하고 D에서 전부 통과했다. 편집/저장 UI 전체 강제 여부와 원본 모델·화면 개편 등 R2 잔여 범위는 미완료다. [WORK_STATUS.md](WORK_STATUS.md) 상단 참조.

시작 `b7e5c10`, work 기획 고정 `b7becc4f7c785ad64657ef771ffff1c43546b540`. D121 항공순양함 무장을 T3 8문/T4 2문으로 조정하는 코드 및 유폭 기대값을 작성했다. 원본 D116 생성기 대조 성공, 컴파일 성공, 링크는 이전 플레이 창 PID 26100의 DLL 점유로 실패했다. 실행 중인 사용자 창을 임의로 종료하지 않았다. 창 종료 후 빌드와 자동/API 검사를 다시 실행해야 한다. 격납고 상한·실제 원본 모델·R2 UI·알림·전체 검증은 미착수다. 정확한 재개 순서와 로그는 [WORK_STATUS.md](WORK_STATUS.md) 상단을 따른다.

사용자 승인으로 창 종료 후 빌드 성공, 자동85/85·개발 PIE API96/96 통과. 한국어 엔진 자체 검사 오류15건은 별도다. 위 실패는 최초 시도의 이력이다. 설치 상한 및 그 외 R2 기능은 미착수이며 다음 단계는 기획 안전 병합과 상한 검증 경계 구현이다.

---

# 이전 작업 — 플레이 UI·영웅 카드·가동 포탑 (2026-11-17)

현재 진행은 [PLAY_UI_PROGRESS.md](PLAY_UI_PROGRESS.md) 상단을 따른다. 시작 `f8f4d7a`, 기획 `ce06643`, 기능/성능 코드 `a0d0915`, 최종 표시 코드 `374508a`다. 기본 HUD·영웅 카드·간소 개발창·실제 3D 프리뷰·가동 포탑을 구현했다. 최종 빌드 성공, M 자동85/85, 기존2A57/2B-R79/2C77·선내36·통합29사례316과 추가 영웅56·포탑39·창60·개발36·보유임무21을 통과했다. 정상 선내 이동/교전16검사, 해상도별 렌더와 포탑128프레임 영상도 남겼다. 실제600초는 평균6.240/p95 8.273/최대24.357ms, 중복 HitBox 경고0이었다. 후반에는 생존 기체가 줄어 최대부하 지속 측정은 아니다. D/I 자동84성공1실패는 fixture 수정 후 J/M85성공으로 별도 기록했다. 직접 입력은 메모장 capture timeout으로 미검증이며 원본 모델 관절·장착점 정합은 후속이다. [실행과 직접 확인](PLAY_UI_GUIDE.md), [검증과 증거](PLAY_UI_VALIDATION.md)를 따른다. 다음은 사용자 직접 플레이 확인과 피드백이다. 아래는 이전 단계 완료 이력이며 현재 작업을 되돌리는 지시가 아니다.

---

# 현재 작업 — 2026-11-17 개발 현황·영웅 운용 확장

구현 `261159c`, 기획 `035a4fba81d26f1d67daa1f44bded0f7e8d3a434`. 빌드18.76초·자동80/80, 기존57/79/77·선내36·통합29사례316검사, 새 개발96·함종270·명단70·강습33·필터96·반복33·보유 임무17 통과. 실제 1920×1080 60초 성능2조건과 작은/큰 PIE 화면 캡처 완료. 직접 OS 입력은 캡처2회 timeout으로 미검증이며, 최신10분 실행/연구·경제·포로 후속/PD 직접 교체 등 제한이 남는다. 전체 콘텐츠 완료가 아니다. [PHASE4_PROGRESS.md](PHASE4_PROGRESS.md)의 최신 상태·다음 단계, [검증](PHASE4_VALIDATION.md), [실행](PHASE4_GUIDE.md)을 따른다. 아래 과거 ‘다음 작업’은 당시 완료 이력이다.

---

# Codex 진행 기록

## 2026-11-17 통합 임무 구현·검증 완료 / 직접 입력 미검증

A 함재기 기동 → B 품질/성능 → C 실제 영웅·선내전 → D 통합 임무를 구현·검증했다. 시작873fd71, 기획035a4fba81d26f1d67daa1f44bded0f7e8d3a434, 구현6d547c855bdaee742e5e1c43cb3a14f9b3452f4e. A626a5b6/B52f62a8/C·D6d547c8을 코드 브랜치에 푸시했다. 최종 UE5.8.4 Win64 Development Editor 빌드17.33초, 자동69/69, 기존API57/79/77, 새선내36, 통합29사례316검사 성공. B9척320기3배속600초 및 최종 통합6척80기·인원60명1배속600초 실제 렌더를 각각 완료했다. 실제 영웅·선내 경로·점령/나포·원운송수단 회수는 새 임무이며 F7의 DEV승객은 그대로 보존한다. 직접 OS입력은 캡처timeout으로 미검증,300코스트와 무제한 장기세션은 미보장이다. 실행은 Tools/RunMission.ps1 -Mode Attack → F1. 다음은 사용자 직접 플레이 확인과 피드백이며 후속 범위를 자동 확장하지 않는다. [최신 재개](PHASE3_PROGRESS.md), [검증·한계](PHASE3_VALIDATION.md), [실행/직접 확인](PHASE3_GUIDE.md)을 따른다. 아래 과거 미지원·미착수 문구는 역사 기록이다.

## 2026-11-16 플레이 품질·2C 구현 및 API 검증 완료

브랜치 `codex/phase1-playground`, 기획 `035a4fba81d26f1d67daa1f44bded0f7e8d3a434`, 검증 코드 `3d641fc344ba50bce818826b605eda0fbe8c328c`. 단계 커밋 `af0e395` → `127c6a6` → `3d641fc`. 기존 2B-R을 보존하고 한국어 기본 HUD/표식/구도, PD, 함재기·격납고, DEV 개인 포드·강습선 운송, F7 6장면을 구현했다. 최종 빌드12.13초 성공. 자동53/53(기존36포함), 2A API57/57, 기존 종합79/79(2B/R1포함), 별도2C API77/77. 검사별 시각/코드 차이는 검증 문서에 기록했다.

직접 OS 입력은 캡처2회timeout으로 미검증. 한국어 엔진 자체 검사15건 별도 보존. 화면8조합/960×640/API6초영상 및 독립Editor 성능3/5/9척·80/160/320기 평균8.35/8.37/18.18ms를 저장했다. 대규모 성능·실제 조작감 합격을 주장하지 않는다. 에디터는 혼성 교전 PIE 일시정지 상태로 남겼다.

실행: `Unreal/OrbitalVanguard/Tools/RunEditor.ps1` → Play → F7 → F1, 또는 `RunPlay.ps1 -Scene 5`. Insert DEV, F 추적, Home 전체 보기. [실행/직접 확인](PHASE2C_GUIDE.md), [검증/임시 정책/증거](PHASE2C_VALIDATION.md), [상세 재개](PHASE2C_PROGRESS.md). 다음 작업은 사용자 직접 플레이 확인·피드백 대응이다. 실제 영웅/선내전/나포, 연구/경제, 소형함 실제 격납 운용, 다른 모함 회수, 최종 모델 등은 명시된 미지원 범위다. 새로운 기능 범위를 임의 확장하지 않는다. 아래2B-R 및 과거 미구현 문구는 역사 기록이다.

## 2026-11-16 R2·R3 체크포인트

기획 `035a4fba81d26f1d67daa1f44bded0f7e8d3a434`, 검증 코드 `329518e`. D116 v0.6 후보 이식과 F6 교정 장면, 공간 범위, R3 교전 비교 및 기존 회귀를 완료했다. Win64 Editor 빌드 성공, 자동 **36/36**, 2A API **57/57**, 종합 API **79/79**. 종합 API 수에 기존 2B와 R1 명령 검사를 포함한다. 직접 입력은 캡처 재시도 시간 초과로 미검증이다. 다음 확인은 F6/F5 실제 입력·조작감이다. 데이터 해시/매핑, 남은 제약, 검증 로그, 실행법은 [D116 교정 가이드](PHASE2BR_D116_CALIBRATION.md). 아래는 이전 단계 증거다.

## R1 명령·보호 재개 단위 완료

`8228f04`에 목적 명령·세력별 내부 보호/DEV 입력을 구현했다. 빌드 성공, 자동35/35, 2A API57/57, 기존2B50+새10 API60/60. 직접 입력 미수행. R2 데이터/공간 교정과 R3 종합 비교는 미완료이며 **다음 재개 지점은 R2**다. 정확한 설정/검증/제약은 [2BR_PROGRESS](2BR_PROGRESS.md) 최신 항목과 [명령 가이드](PHASE2BR_COMMANDS.md)를 따른다. 아래는 이전 진행 기록이다.

## 최신 2B-R / D118 작업 (부분 완료)

최신 기획 `035a4fba81d26f1d67daa1f44bded0f7e8d3a434`를 적용했다. R0 동기화와 R1 쉴드·부분 인원 피해 단위를 구현했다. **2B-R 전체는 미완료**이며 목적 명령·세력별 보호·R2 교정·R3 종합 검증이 남아 있다. 코드/검증/정확한 다음 단계는 [2BR_PROGRESS](2BR_PROGRESS.md)를 먼저 읽는다. 아래 기록은 이전2B의 역사 증거다.

## 2026-11-16 최신 정책 실행 체크포인트

`80eaf88`에 중단 상태를 보존하고 최신 기획 `cac0a6f`를 `505e424`로 병합했다. D083/084/085/087/088/089/090/101의 전투 관련 변경을 기존 시스템에 연결했다. 주요 소스와 다음 명령은 WORK_STATUS 최신 항목을 따른다. 독립 MOVE/FIRE 자동화, 탐지 상실 기억, 연속 조준 오차, 고정 VLS, 실제 외장 무장 피격과 비활성 쉴드 회복을 추가했다. 카메라 감도·함선 성능·2A Content는 유지했다.

정책 전체 빌드 80.60초 성공, 숨은 표적 위치에 대한 선체 자동 조준 방지/명시적 표적 변경 시 기억 초기화까지 반영한 후속 빌드 6.01초 성공. 구현 커밋 `3cdda73`을 검증하여 **자동31/31·2A PIE57/57·2B PIE50/50** 성공(11월16일13:28~13:31 KST). 실제 프레임의 양방향 발사·일시정지·전면 UI 차단까지 검사했다. `docs/validation/Phase2B-Policy-*`와 `PHASE2B_VALIDATION.md`에 실행 증거를 보존한다.

Windows 직접 입력은 `FrameArrived timed out`, 창 재선택/활성화 후 `window capture timed out`으로 미검증이며 입력은 주입하지 않았다. 엔진 스크린샷으로 UI·3척 배치를 확인했고 에디터는 새 2B 전투 PIE 일시정지 상태로 남겼다. 다음 작업은 가이드의 사용자 입력 확인과 피드백 대응이다. 최신 적용 기획 `cac0a6f`, 미정 시험값·환경 자체 검사15건은 WORK_STATUS와 가이드에 별도 기록했다. 코드 브랜치만 제출하며 기획 work는 덮어쓰지 않는다.

## 2026-11-16 중단 복구와 최신 기획 비교

27개 자동·57개 2A PIE 통과 이후 HUD 차단 검사에서 Python 읽기 전용 속성 쓰기 오류로 2B 검사가 중단됨을 확인했다(39개 통과, 전체 실패). 이를 기존 HandlePointer 드래그 API로 수정했다. 미커밋 소스/가이드/증거를 보존 후 최신 work `cac0a6f`와 비교했다. 새 D083~D102의 확정된 2B 변경만 이어서 구현한다. WORK_STATUS의 재개 항목이 현재 기준이며 이전 성공을 새 규칙 완료로 취급하지 않는다.

## 2026-11-12 2B 실제 함대 전투

사용자가 2A 직접 조작을 확인하고 다음 단계를 승인했다. 깨끗한 `be544d7`에서 시작, 코드·기획 원격 fetch 결과 이후 변경 없음 (`work=bca769f`). DECISIONS/FLEET_COMBAT/SHIP_SYSTEMS/PHASE2_PLAN/UE5_IMPLEMENTATION_CONTRACT/PLANNING_REVIEW 및 2A 가이드·검증 기록을 실제 소스와 대조했다.

설계: 기존 `ApplyWorldHit`과 개별 시설/무장 상태를 재사용하며, 전투 활성 시 공통 고정 게임 시간으로 탐지·포탑·발사·투사체를 진행한다. 기본 2A 시험장은 비활성 전투 상태로 유지하고 F5로 전투 시험을 명시 시작한다. 카메라·이동 성능은 변경하지 않는다. R10 살보 중단, R14 포탑 피해 전달, 유도탄 추적 수명은 미정과 시험 설정을 구분한다.

2026-11-13 재개: 중단 때 저장된 cpp/h·테스트·Controller/HUD를 보존했다. 원격 재fetch 후 변화 없음. 첫 빌드 성공 29.70초, 실제 빔 피해 연결 자동 검사 1/1 통과 (`OrbitalVanguard.Combat.LaunchedDamageChainAndSingleImpact`). `Saved/Logs/CombatBuild.log`, `CombatBeamAutomation.log`; 제출 증거는 `docs/validation/Phase2B-Beam-*`. 정식 탐지는 이미 사용 중(`bDevelopmentOmniscient=false`). 한국어 엔진 자체 검사 오류 15건은 별도 유지.

첫 체크포인트 `4981302` 이후 함포/일반·유도 미사일/살보/추적 수명/자동 교전, 함교 상실 정지, 이탈 충돌 제외, 읽기 전용 발사/포탑 표시를 추가했다. 2026-11-13 14:24~14:26 KST 빌드 성공 26.97초, 자동 27/27, 기존 2A PIE 57/57, 새 2B PIE 37/37. 실제 입력은 아직 미검증이다. 후속 검토 중인 티어 상한/유폭 데이터·자유 자동 기동 진입·이탈 선택 정리는 WORK_STATUS와 검증 문서에 남겼다.

## 2026-11-12 조작 보완

`6d67970`의 깨끗한 `codex/phase1-playground`에서 시작했다. 디스크에서 적용할 AGENTS.md를 찾지 못해 대화에 제공된 개발 지침을 적용했다. `origin/work`의 `bca769f`를 fetch하고 검토 문서와 참조 자료를 `823dca3`에 반영했다.

`OVController`, `OVHUD`, `DefaultInput.ini`에 PlayGame3 기본 프로필과 Legacy 비교, 우클릭 XY 고정 및 단일 해제 확정, 뷰포트별 회전 제스처 소유권을 연결했다. 기존 V/Enter를 유지한다. 프로필 수치와 재현 절차는 가이드에 기록했다.

Win64 Development Editor 성공. 자동 17/17, PIE API 57/57 통과. Windows 화면 캡처 실패로 직접 입력은 확인 대기다. `P`로 프로필을 전환할 수 있는 ControlRange PIE를 일시정지 상태로 열어두었다. 다음 재개 시 직접 조작 4단계를 먼저 확인한다. [검증 결과](PHASE2A_VALIDATION.md#2026-11-12-조작-보완-검증)


갱신: 2026-11-12 (KST). 사용자 제공 CODEX DEVELOPMENT RULES v1.0을 적용한다.

## 목표와 완료 상태

최신 기획 `cb96d2c`의 2A-0 → 2A-1 → 2A-2를 기존 시험장 위에 구현하고 검증한다. **구현·빌드·자동 테스트·PIE API 검증 완료 / 실제 입력 검증 대기**다. 세부 기능·파일·남은 규칙은 [WORK_STATUS.md](WORK_STATUS.md), 실행법은 [PHASE2A_GUIDE.md](PHASE2A_GUIDE.md), 결과와 명령은 [PHASE2A_VALIDATION.md](PHASE2A_VALIDATION.md)에 있다.

- 저장소 `C:\Users\user\source\repos\A1`, 브랜치 `codex/phase1-playground`.
- 보존 이력: `c2f6627` 최초 구현, `4a32446` 부분 헤더, `274a55e` 최신 기획 병합, `873308c` 첫 2A 통합, `bc95a68` 보완된 소스·자산·검사 도구, **`379414d` 초광폭 카메라/포커스 보완**.
- 최종 빌드: UE 5.8.4 Win64 Development Editor 성공 6.27초. MSVC 14.51.36260 / Windows SDK 10.0.26100.0.
- 자동 테스트: 기존 이동 3개를 포함해 **15/15 통과**, 종료 0. 쉴드 부분 용량·층별 장갑·잘못된 데이터 거부 회귀 3개 추가.
- 실제 PIE API: **45/45 통과** (2026-11-12 07:45 KST), 오류 없음. 시간·이동·피해·선택·UI 입력 경계를 실제 PIE 월드에서 검사. OS 입력을 주입한 검사가 아니다.
- 1/2/3층 DataAsset을 UE AssetTools로 저장·검증. 기존 Content 맵과 이전 검증 자료 보존.

## 수정 파일과 기술적 결정

`OVShipLayout.*`, `OVShipSystemsComponent.*`, `OVShip.*`, `OVController.*`, `OVHUD.*`, `OVOrderInput.*`, `OVSystemsTests.cpp`, Config 2개, Content/Layouts 3개, Tools의 자산 생성/PIE 검사 스크립트를 추가·수정했다. 정의 자산과 개체 상태 분리, 단일 시뮬레이션 시간, 별도 장갑/슬롯/무장 ID, 표시 전용 프리뷰를 유지한다. 임시 수치는 DefaultGame.ini의 Tuning에 분리한다.

검사로 발견한 읽기 전용 Velocity 변경 오류는 테스트/DEV API 사용으로 고쳤다. 게임 결함인 Canvas 수명에 따른 입력 누출, 대표 함선 교체 시 배열 범위, 프리뷰 클리핑·리사이즈 상한, 부분 쉴드 재가동, 층별 장갑 파괴를 수정하고 해당 API/회귀 검사로 재확인했다. Blueprint/C++ 직렬화 이름은 유지하고 Python 이름 충돌만 ScriptName으로 분리했다.

## 미해결과 다음 순서

1. Windows computer-use 화면 캡처가 시간 초과하여 **직접 마우스·키보드 검증은 미실행**이다. 가이드의 8단계 체크리스트를 실행하고 결과를 별도로 추가한다. 렌더 화면은 엔진 Shot SHOWUI로 확인했다.
2. 한국어 엔진 자체 검사 오류 15건은 별도 기록하며 프로젝트 테스트 성공과 혼동하지 않는다.
3. R11/R13/R14와 1/2층 장갑 연동 임시 규칙은 정식 확정처럼 바꾸지 않는다. 실제 사격/탐지/포탑은 2B부터다.
4. 새 작업 전 Git 상태/소스 커밋/검증 증거를 비교한다. 기존 게임과 UE584BuildSmokeTest는 건드리지 않는다. 생성물은 커밋하지 않고 원격 push는 사용자 요청이 없으므로 하지 않는다.

## 2026-12-02 기지 조선 운영 개정

SSD 작업본의 시작 커밋은 `e8bb100`이다. 기존 HUD·프리뷰·설정 변경과 인덱스를 별도로 백업했다. OVBaseBuildState, OVBaseOperations, OVBasePresentation, OVBaseTrialSave, OVHUDBase와 ValidateBaseStage4에서 선착순 미지불 대기 주문, v3 시험 저장, 건조 높이, 베이 작업등, 시험 전용 세 가지 배치 옵션을 연결했다. 기존 저장 v1/v2도 읽는다. 1차 에디터 컴파일에서 컴포넌트 포인터 타입을 수정했고 2차 Development Editor 빌드가 통과했다. 이후 출구 차단 안내 변경을 포함한 최종 빌드·PIE·패키지 검증이 남았다.

- 자동 검사 170개 통과(성공 120, 경고 포함 성공 50). 기지 4단계 PIE 127/127, 3단계 PIE 41/41. 1단계 회귀 검사는 NullRHI에서 화면 캡처 단계까지 76개 통과 후 중단돼 GPU 렌더로 다시 실행한다.
- 첫 렌더에서 베이 충돌면 탐색으로 생성된 작업등이 0개임을 발견했다. 8종 원본 FBX의 벽면을 측정한 조명 위치 32곳으로 교체했다. 수정한 Win64 Development 게임 빌드 통과. 현재 Windows 콘텐츠 쿠킹이 이전 에디터 DLL을 사용하므로 쿠킹 프로세스 종료 후 최종 에디터 재링크와 렌더 검사를 다시 실행한다. 기존 16종 함체에서 생성한 건조 재질의 엔진 검사는 오류·경고 0개다.

## 2026-12-02 기지 하단 메뉴와 함선 명령

기준 개발 커밋 e8bb100. 기지에서 함대 입력과 도크 우클릭을 연결했다. 선택 함선 전체의 체급·점수·실제 베이 공간을 미리 검사한 후 가능한 함선만 예약한다. 빈자리 변경 시 다시 확인하고 나머지 함선의 기존 명령을 보존한다. 기지·함대에서 이동·표적·사격 명령 버튼을 공유한다.

하단 운영·건설·연구·저장을 각각 열고 닫을 수 있다. 처음 열면 해당 버튼 위에 창을 띄우고 이동·크기·핀·최소화를 지원한다. 건설 6개 범주와 원본 FBX 19종의 사시도 카드를 연결했다. 카드는 RenderBaseCatalog.py와 ImportBaseCatalog.py로 다시 생성할 수 있다. Win64 Development Editor와 게임 빌드가 통과했다. 앞선 기지 4단계 PIE 142개와 C++ 170개 통과 기록을 확인했다. 이 변경의 최종 검사와 패키지 조작은 BaseTrial4 검증 기록에서 확인한다.

최종 기지 PIE 153/153, Win64 Development 패키징 및 커밋 대상 소스 격리 에디터 빌드 통과. 시험장 실행 옵션은 `-OVPlayScene=BaseTrial`이다.

### 2026-12-02 기지 연구 계통도와 시설별 조작

연구소 한 동 제한, 실제 기술 선행 관계를 사용하는 수평 연구 계통도, 배타적인 하단 메뉴, 개별 시설 창과 흰색 선택 윤곽을 구현했다. 변경은 OVBaseBuildState, OVBaseOperations, OVBasePresentation, OVHUDBase, OVController와 선택 재질에 있다. 에디터·게임·격리된 에디터 빌드, PIE 162/162, Windows Development 패키징과 시험장 실행을 확인했다. 패키지에서 휠 이동과 윤곽 시인성 직접 확인이 남았다. 실행 위치와 범위는 docs/validation/BaseTrial4/README.md에 있다.

### 2026-12-02 건물 개별 창 후속

기준 af30093. 조선소 함체 카드, 도크 함선 선택과 서비스 상태, 연결 시설 간 이동, 코어·창고 증설 비교, 연구소 작업과 계통도 연결, 운영 주의 목록을 연결했다. 연구 중 철거 차단과 복수 선행 기술을 명령과 표시에서 대조한다. 검증 스크립트는 Unreal/OrbitalVanguard/Tools/ValidateBaseStage4.py. 결과는 BaseTrial4 검증 기록에 남긴다.

시설 창 최종 검증은 전체 자동 170/170, 기지 PIE 172/172, Windows Development 패키징 통과. 패키지에서 HUD를 통해 조선소 주문과 연구 창을 렌더했다. 화면과 재현 범위는 docs/validation/BaseTrial4/FacilityPanels와 같은 단계의 README에 있다.

### 2026-12-02 기지 연결부·하부 외장과 원거리 그림자

16종의 기지 모듈에 연결 트러스 또는 하부 장갑을 추가하고 기지 주광의 그림자 범위와 전환을 조정했다. OVBasePresentation, OVController, OVHUDBase 및 Base/Exterior 자산과 Tools의 외장 생성·검사 스크립트에 반영했다. Q/E 카메라·배치 회전과 하단 버튼 입력 우선순위를 검증했다. 에디터·게임 빌드, Windows Development 패키징, 기지 PIE 172/172, 접합 80/80, 초계함 출입 공간 32/32, Q/E 입력 5/5가 통과했다. DX12 패키지를 열었고 사용자 입력이 우선되어 패키지에서의 수동 클릭 재현은 미완료다. 재생성 방법·전후 화면·검증 범위는 docs/validation/BaseExterior/README.md에 있다.

### 2026-12-02 기지 실물 출입구 정렬과 하부 부양 장치

기준 2317e9c. 논리 주소와 실측 소켓을 분리하고 건물 본체를 옮겨 통로와 외벽의 중심축을 맞췄다. 방어·방호·인원 지원 시설의 기본 메시 회전도 수정했다. 평평한 13종의 하부에 방어 플랫폼에서 가져온 장치 62개를 분산 배치했다. 수정 지점은 OVBasePresentation, MeasureBasePorts, PrepareBaseTrim, 관련 UE 반입 및 PIE 검사와 Base 외장 자산이다. 검증·이미지·재현 방법은 docs/validation/BasePortSeats/README.md에 있다.


## 솔라리스 수복 전역 · 1차 통합
- 시작점 개발 32b146b, 기획 d07deb5. 로컬 UI와 설정, 기존 스테이징 유지. 수정 전 접점 파일을 Saved/OVCampaignWork/Baseline에 보관.
- 목표는 타이틀에서 도입 8장, 자유 전역, 독립 전술전으로 진입하여 동일 월드의 기지·함대·은하 지도를 사용하고 재개하는 것.
- 기존 실습과 시험장 세션의 생성·해제 코드를 공유하고 캠페인 상태와 저장 슬롯은 분리한다. 신규 OVCampaign, OVCampaignMap, OVCampaignAtlas, OVCampaignBase, OVCampaignCombat 작업을 분리했다.
- 미검증. 다음 단계는 조작·자원·전투 연결, 에디터 빌드와 실제 플레이 검사.

### 솔라리스 · 전역 연결 중간 점검
- OVCampaign 계열과 OVHUDCampaign, OVController, OVHUD, OVPlayScenarioSubsystem, OVTitleScreenWidget, 기지·전투 접점에 타이틀 선택, 전술/전략/기지 전환, 저장·재개를 연결했다. /Game/UI/Title/Solaris에 전용 주제화와 지휘관 초상 세트를 반입했다.
- UE 5.8 OrbitalVanguardEditor Win64 Development 첫 빌드 통과. 별도 -OVCampaignQA 슬롯으로 Tools/ValidateSolaris.py 실행. 5개 모드 시작, 자유 전역 저장·복원, 도입부 C01–04 진행 확인. 첫 검사에서 호위함 베이 대기로 C05 중단, 카메라·베이·출항 검사 수정 후 재검사 중.
- 1차 Campaign 자동 검사 7/8. IndustryCheckpoint의 월드 초기화를 수정하고 실제 출항과 후속 작전을 재검사한다. Win64 게임 첫 빌드는 작성 중인 헤더와 사용처 시점 불일치로 실패, 최종 소스로 재빌드 필요.

### 솔라리스 · 조선과 7장 점검
- 에디터와 게임 Win64 Development 빌드에 성공했다. 베이 높이·깊이 재탐색, 세계 컨텍스트와 출항 상태를 수정한 뒤 Campaign 자동 검사 10/10. 도입 PIE는 1~6장, 7장 안전 궤도 도달과 강습 전 수동 저장까지 확인했다. 해당 수동 저장을 불러와 재시험 중이다.
- 실제 -game 캡처로 임무 선택과 은하 전역도, 1장 HUD를 확인했다. 첫 행성 재질의 비동기 컴파일 중 기본 셰이더가 표시되어 -NoAsyncShaderCompile로 다시 캡처해 대기와 지표를 확인했다. 새 재질은 Tools/BuildSolarisWorld.py, Content/UI/Title/Solaris/M_CampaignWorld. 기존 비캠페인 재질은 유지한다.
- 보급수리함의 중력 경고 자동 정지, 자유 전역 시작 편성, 3막 인계 저장 접근 및 기지 저장 후 종료를 보완했다. 이 변경은 새 빌드에서 다시 검증한다.

### 2026-12-19 솔라리스 · 플레이 가능한 1차 Windows 패키지

- 도입 8장과 지휘권 인계, 자유 전역, 아이기스·특이점·오메가 진입, 기지·함대·전역도 연동과 저장을 연결했다. 주요 변경은 OVCampaign 계열, OVHUDCampaign, OVController, OVHUD, OVBase, OVPlayScenarioSubsystem, OVTitleScreenWidget, 시스템 저장용 접근점, Tools/BuildSolarisWorld.py와 ValidateSolaris.py, Content/UI/Title/Solaris 세 자산이다. 기존 작업과 Git 스테이징은 유지했다.
- UE 5.8.4 Editor 및 게임 Win64 Development 빌드, Windows BuildCookRun 종료 코드 0. 전체 자동 검사 181/181(경고 동반 50, Campaign 11개 포함), PIE 명령 68/68, 후속 18/18. 이전 5장·7장 중단 경로는 8장 인계와 3막 복원까지 재검사했다. 독립 특이점 강습은 결과 도달 5개 검사 통과, 실제 전투 패배. 나포 후 탈출 성공은 미검증이다.
- Windows에서 타이틀 진입, 선택, 저장, 재실행, 수동 복원, Space 재개를 직접 확인했다. 시험 패키지 로컬 Engine.ini에서 레이 트레이싱 지오메트리 예산을 2560MiB로 변경한 뒤 목표를 가리던 경고가 사라졌다. 종료 시 ini가 정리되어 테스트 패키지 Windows 폴더에 Solaris.cmd 실행 옵션으로 유지했다. 실행 경로와 명령, 화면 및 차이점은 docs/validation/Solaris/README.md와 Command.png, Atlas.png, Orbit.png에 남겼다.
- 다음 단계는 독립 강습의 호위 세력 격파와 나포·이탈, 3~5막 수동 완주 및 두 방면 진격, 전초기지·수송선 세분화, 음성과 GPU별 점검이다. 첫 배포 테스트는 OrbitalVanguard-Playtests/Solaris-FirstCommand/Windows에서 진행한다.

### 솔라리스 3~5막 · 착수

- 첫 플레이 버전 72개 파일을 cc3d4f6으로 커밋하고 개발 원격과 일치 확인. 로컬 Vulkan 설정과 조리 로그는 제외했다. 기획 work d07deb5의 CAMPAIGN_TUTORIAL_SCENARIO, OUTPOST_GALAXY_SYSTEMS를 기준으로 진행한다.
- 우선 목표는 지휘권 인계 후 실제 방면 선택과 봉쇄 해제, 코어 IV와 두 초대형 시설의 유료 건설, 오메가 양익 전개와 기함·생산망 무력화 분기, 독립 특이점 강습의 나포 후 실제 탈출이다. 기존 캠페인 저장 불러오기, 기지 회귀, 패키지 진입을 따로 확인한다.
- 기준 문제는 기함 방공 8문이 남은 독립 강습 자동 패배, 5막이 양익 진입 없이 HQ에서 개시, 최초 허가가 단절 뒤에도 남는 현상이다.

### 솔라리스 3~5막 · 플레이 경로 점검

- OVCampaign 계열의 성도·전투·산업·저장·작전 카드, OVHUD와 Tools/ValidateSolaris.py를 갱신했다. 일반 전역의 방면 선택과 독립 오메가의 양익 전개를 분리했다. 특이점은 임무 내 방공 제압과 탑승·공작·나포·이탈 순서를 바꿨다.
- 에디터 빌드 후 OrbitalVanguard.Campaign 14건 통과. UE PIE에서 -OVCampaignQA 전용 저장으로 이전 3막 인계 및 오메가 북익 전투 후 저장·복원, 남익·성채 승리 포함 31건 통과. 독립 특이점 강습에서 실제 나포·이탈 7건 통과. 결과 파일은 Saved/Validation/Solaris 아래 Front.json, Cygnus.json.
- 추가한 유료 산업 인계와 분기 단위 검사를 포함해 재빌드, 전체 회귀, Windows 패키지 실행이 남았다.

### 솔라리스 3~5막 · 빌드 점검과 패키징

- 에디터 재빌드 후 17/17 통과. 유료 산업 검사는 이전 기지·함선 인계 후 관문과 베가 승리를 주입하고 습격을 끈 조건에서 실제 셔틀, 연구, 비용과 건설 시간을 사용했다. 초대형 시설 가동과 헬릭스 전투 시작을 확인했다.
- 추가로 회랑 전초의 구버전 이관, 인접 포대 등급과 습격 방어, 잠긴 관문 출발 차단, OVCampaignMenu의 별도 3막 실습 기록 읽기를 반영했다. 새 Win64 Development Editor와 게임 빌드 성공. 전체 자동 검사와 습격을 켠 실제 추격 경로, Solaris-FinalFront Windows 패키지 검증을 진행 중이다.

### 솔라리스 3~5막 · 인계 기록 연속 플레이에서 발견한 결함

- 자동 회귀 ActsFinal에서 188/188 통과, 성공 137건, 경고 동반 51건. 기지와 캠페인 18건을 포함한 전체 결과이며 추천 배치 보완 전 기준이다.
- 추가 PIE 검사 -OVSolarisPursuit에서 3막 실제 기록으로 S1-G1 강화, S3-G1 우회 격파, S4-G1 요새와 S4-A 자원 전초·셔틀, 일반 습격 방어 및 코어 IV를 통과했다. 이후 초대형 조선소 위치에 귀환한 보급수리함 06이 남아 추천 배치가 계속 거절됐다.
- OVCampaignBase.cpp의 추천 명령에서 해당 위치가 함선으로 막힌 경우에만 다른 높이의 연결 경로를 탐색한다. 수동 배치와 같은 함선·포트·출입로·자원 검사를 적용한다. 첫 UAT 아카이브는 성공했으며 변경한 프로그램의 재빌드와 재스테이징 및 같은 경로 재검사가 필요하다.

### 솔라리스 3~5막 · 실제 남서 관문으로 진행

- 추천 위치 보완 뒤 동일한 3막 인계 저장에서 양쪽 전초의 포대를 강화하고 습격을 막으며 정상 비용으로 코어 IV·초대형 조선소·접안 모듈을 완공했다. 산업 검사 4/4도 재통과했다. 저장·복원 뒤 S5-A 해방과 S6-G2 남서 요새 돌파를 확인했다.
- 북서 요새가 적 소유일 때 S6-A는 기함 구역을 통과해야 했다. OVCampaignMap.cpp의 추적 순서를 S6-C 경유 S6-B → S6-A로 수정했다. 최종 에디터·게임 빌드와 UAT 재스테이징 성공. 항로 검사 7/7 통과. Windows 실행 파일과 샘플 저장의 해시 일치 확인. 실제 1920×1080 전역 사령부에서 왼쪽 아래 ‘3막부터 실습’이 표시됐다. 시스템 방화벽 창은 사용자에게 처리를 요청했다.
- 보강 없는 2척으로 S6-B를 공격한 경우 패퇴했다. 후반을 장기 재현할 수 있도록 초대형 조선소에서 구축전함을 실제 발주·출항시키는 경로를 검사 중이다.

### 솔라리스 3~5막 · 두 결말 검증 및 Windows 테스트 빌드

- 선행 개발분은 cc3d4f6으로 먼저 푸시했다. 후속 변경은 OVCampaign 계열의 전역 항로·작전·산업·저장·전투·진입 메뉴, OVHUD 및 OVHUDCampaign, C++ 검사와 Tools/ValidateSolaris.py에 반영했다. 실행법과 검증 명령 및 한계는 [LateFront.md](validation/Solaris/LateFront.md), DX12 오메가 전역 화면은 [Wings.png](validation/Solaris/Wings.png)에 보존했다.
- 최종 PIE Pursuit 35/35 통과. 실제 3막 인계에서 시작해 정상 비용과 습격을 유지하고, 중간 저장·복원 후 구축전함을 건조했다. 함선을 옮겨 출항로를 확보하고 증원한 뒤 S6-B 기함과 S6-A 생산 거점을 차례로 격파했다. 적 본거지가 살아 있는 상태에서 항복 승리와 전역 종료를 확인했다. 별도 PIE Front 31/31, Cygnus 7/7, Sample 3/3 통과.
- 마지막 SolarisRelease 전체 자동 검사 188/188 통과. 캠페인 18개 포함, 경고 동반 성공 51개, 실패·미실행 0개, 종료 코드 0. Win64 Development Editor 및 Game, Windows 패키징 성공. 새 패키지 전역 선택 화면을 열어 두었다. 기존 로컬 DefaultEngine.ini와 빌드 로그는 그대로 두었다.
- 남은 검증은 방화벽 대화상자가 해소된 뒤 Windows 패키지에서 마우스로 두 결말까지 플레이하고 특이점 강습의 반복 승률을 측정하는 것이다. 독립 오메가의 관문 전투는 순차 처리된다. 성채의 시설별 공간 방호막과 비상 접안 연출은 후속 과제다.

### 수직 이동 · 첫 입력 위치와 고도 분리

- 시작 기준은 개발 브랜치 codex/phase1-playground의 로컬·원격 15945ad, UE 5.8이다. 사용자 설정 DefaultEngine.ini와 Build/ 아래 로그는 제외한다.
- 실습 목표는 40m 상공에 있지만 기존 조준은 함선 고도에만 투영해 시선 하향각 30도에서 수평으로 69.3m 벗어난다. 고도 8픽셀 전환 시 최대 12.32m 점프와 적 표적 25픽셀 우선 판정, V 경로의 오래된 좌표 확정을 함께 점검한다.
- 목표는 선택 함선 수직 이동, 표식 수평 좌표 고정 및 먼 투영 거부, 확대·정밀 감도와 공통 미리보기, 편대 상대 좌표 유지다. OVController·OVOrderInput·OVControlProfile, HUD 및 선체 미리보기, 실습과 검사를 수정하고 에디터·PIE·패키지 검증 후 기록한다.

### 수직 이동 · 구현 및 검증 결과

- `OVControllerMove.cpp`, `OVController`, `OVMoveInput.h`, `OVOrderInput.h`, `OVControlProfile.h`에 최초 수평점 고정, 제자리 이동, 표식 좌표 보정, 불안정한 투영 거부, 확대율과 Shift에 따른 감도를 반영했다. V와 우클릭에서 같은 수평 기준과 고도 조작을 사용한다.
- `OVHUDMove.cpp`, `OVMoveGhosts`, `OVHUD`와 캠페인·실습·전장 안내에 편대별 실제 선체, 수평 고리, 높이, 예상 시간을 연결했다. 이동 불가 함선을 제외하고 편대 전체가 들어가는 범위에서 높이를 조절한다.
- UE 5.8.4 Win64 Development Editor와 Game 빌드 성공. 입력·선체 검사 포함 자동 190/190 통과(경고 동반 51). `Tools/ValidateAltitude.py`의 실습 1장 PIE 최종 42/42 통과. 두 척의 수직 상승, 사선 하강, V 이동 시 실제 도착 좌표와 상대 간격을 확인했다.
- Windows 패키징 성공. `I:/2026_2/GDD/OrbitalVanguard-Playtests/Flight-Altitude/Windows`에서 50코스트 전투를 열었다. Windows 보안 경고로 직접 입력 확인은 남아 있다. 별도 구형 `Tools/ValidatePhase2A.py`는 이전 시험 함선의 선미 엔진 배치 조건에 걸려 입력 검사 전에 중단됐다. 후속 점검 시 원본 배치 호환성을 검토한다.
- [재현 순서, 빌드 명령과 검사 범위](validation/Altitude/README.md)와 [도착 좌표 기록](validation/Altitude/PIE.json)을 남겼다.

### 솔라리스 전역 3회 점검 · 기준과 순서

- 로컬 및 원격 개발 기준 d6c2db6, 기획 work d07deb5. 기존 DefaultEngine.ini와 Build 로그는 유지한다. 기존 QA 저장을 Saved/Validation/Solaris/Review/PreReview로 복사하고 개인 저장과 분리했다.
- 이전 빌드에서 ValidateSolaris.py의 도입부 1~8장과 모드 전환 68/68을 확인했다. 기본 순서에 포함되지 않는 선격파, 현장 수리 중단과 저장 구분을 1회차에서 보완한다. 2회차는 전역 항로와 습격 및 분할 전대, 3회차는 조작과 안내를 수정한 뒤 전체 회귀를 실행한다.

#### 1회차 · 도입부와 복구

- OVCampaignCombat, Orders, Save, OVLogisticsSubsystem을 수정했다. C01 선격파와 생존 전투함 선택, C05 무피해 통과, 수리 대상의 실제 상태와 명령 취소를 처리한다. OVCampaignSave와 Menu에서 후반 정규 전역과 자유 전역을 구분하고 다른 시나리오 자동 기록으로 재시작하는 것을 막는다. 세이브 형식은 유지했다.
- 신규 검사의 함선 포인터 형식 오류를 수정한 뒤 Editor와 캠페인 21/21 통과. 여기에 재고 소진과 이동 불가 시 다른 수리함을 찾고, 필요하면 한 차례만 지원하는 보완과 검사 한 건을 추가했다. ValidateSolaris.py에 저장·작전 전환 확인을 추가했다.
- 보완 후 Win64 Editor 재빌드 성공, 수리 검사 2/2와 독립 작전·정규 도입부 PIE 72/72 통과. 세이브를 바꿔도 인계 기록의 바이트가 유지되고 재개 시 원래 전략으로 복귀했다.

#### 2회차 · 후반 분기와 거점 방어

- OVCampaignMap과 Brief에서 외곽 성계의 아이기스 우회 기점을 안내하고 기초 전초를 자원망 완성으로 보던 조건을 수정했다. 오메가 협공 중 북익이 철수했을 때 남익도 차단과 복귀 항로를 유지한다. 이전 저장에서 누락된 귀환 항로도 복구한다.
- OVCampaignCombat, Orders, Map, Atlas에서 점령한 관문·조선소를 방어할 때 적 요새와 공성 배치를 재사용하지 않게 했다. 수동 나포 시 이전 목표로 돌아가지 않고 독립 작전의 3.6 km 탈출 조건은 유지한다.
- 새 검사 포함 25/26에서 조선소 소유와 관문 상태가 양립하지 않던 검사 구성을 발견했다. 관문 개방을 반영하고 이미 도착한 함대가 초대형 지원망 단절 중에도 방어할 수 있도록 보완했다. 재빌드 및 해당 검사 1/1 성공. 전체 회귀는 3회차에서 재실행한다.
- PIE Front 31/31, Pursuit 35/35 성공. 1회차에서 생성한 3막 인계본을 사용해 봉쇄 해제, 독립 아이기스 S3-C 점령, 독립 오메가 성채 격파와 정규 전역 항복 유도를 확인했다. 독립 오메가와 정규 전역은 별도 플레이 경로다.

#### 3회차 · 조작 안내와 명령 복구

- OVCampaign, Atlas, OVHUDCampaign에서 축소한 브리핑을 다시 펼치고, 지도 이동 시 이전 명령을 정리하고, 일시정지·이동·차단 상태와 실패 이유를 구분하도록 수정했다. 전투 종료 시 남은 명령 메시지를 정리한다.
- OVCampaignCombat, Orders, OVTransportSubsystem에서 수동 조종 중인 강습선에 접안 재개를 제공한다. 같은 기체·인원·표적을 유지하며 함교와 엔진, 기존 쉴드 검사를 적용한다. OVCampaignCombatTests, OVTransportTests, Tools/ValidateSolaris.py에 회귀 검사를 추가했다.
- Build3 Win64 Development Editor 통과. 전체 자동 검사와 전역지도 렌더 검증, Windows 게임 빌드를 진행 중이다. 이전 두 회차 커밋은 912a57b, 9a582fc이다.

#### 3회차 완료 · 로컬 인수 결과

- Win64 Development Editor·Game 성공. 전체 자동 199/199 중 캠페인 27개는 경고 없이 통과했다. 타 영역의 50개는 경고 동반 성공이다. PIE 도입·인계 72/72, 강습 직전 복원 11/11, 독립 나포 및 탈출 7/7, D3D12 전역지도·봉쇄·브리핑 10/10을 확인했다.
- Windows Development 패키징과 실행 파일 해시 대조에 성공했다. 시험 패키지는 `I:/2026_2/GDD/OrbitalVanguard-Playtests/Solaris-Review3/Windows/Solaris.cmd`로 실행한다. 패키지의 1920×1080 전역 사령부에서 3막부터 실습 항목을 확인했다. 4096 MiB 레이 트레이싱 지오메트리 예산은 이 PC용 실행 인수로만 적용했다.
- [검증 범위와 명령](validation/Solaris/Review.md)과 [검사 결과](validation/Solaris/ReviewChecks.json)를 기록했다. 실제 마우스·키보드 전역 완주와 저사양 PC 검증은 남았다. 이후 전장 HUD를 다룰 때 밀집한 잔해의 함명 중첩을 확인한다. 기존 로컬 설정과 Build 폴더는 보존했다. 세 회차 변경은 로컬에 기록했다.

### 2026-12-23 · 솔라리스 후속 개선

- 작업 시작 시 SSD 개발 브랜치 c8ae3e3, 원격 d6c2db6, 기획 d07deb5. 직전 로컬 3개 커밋과 이번 변경을 함께 제출한다. 기존 DefaultEngine.ini와 Build/는 제외한다.
- 밀집한 침몰 표시가 고정 크기로 겹치는 문제, 양익 동시 도약 뒤에도 순차 전투만 가능한 문제를 확인했다. HUD 실측 배치, 한 게임 시계로 양쪽 전투를 갱신하는 방식, 별도 공격·지휘 구역과 저장 복원을 구현 중이다.
- 함대 코스트 50으로 네 편성과 세 지역을 비교하는 OVCampaignBalanceTests를 준비했다. 신규 파일이 이전 UBT 캐시에 포함되지 않아 에디터 Makefile.bin만 Saved/Validation/Solaris/Twin으로 보관하고 다시 수집한다. 다음 단계는 조정 전후 측정과 PIE 양면전, 패키지 확인이다.

- 조정 전 고정 시드 36회 중 아이기스 혼성 3회가 480초를 초과했다. 헬릭스는 교전 12회가 끝났으나 병렬 에디터가 캐시를 동시에 갱신해 해당 자동화 프로세스가 오류를 보고했다. 이후 병렬 검사에는 -NoAssetRegistryCacheWrite를 사용한다.
- 자동 공성 전열을 방향·고도별로 나누고 단독 관문에만 예비 수비대를 추가했다. OVShip·OVControllerMove·OVCombatSubsystem·OVTransportSubsystem·OVLogisticsSubsystem에서 전선 경계를 처리한다. OVCampaignFronts.inl로 양쪽 전투를 묶고 OVCampaignCombatSave.inl 및 OVCampaignSave.cpp에 구 저장 호환 처리를 추가했다. OVHUD와 OVWorldLabelLayout에서 잔해 표시를 분리한다. 컴파일 중 발견한 DressFortress 이름공간을 수정했다. Unreal 5.8.4 EditorC 빌드 성공, 추가 전투 36회와 Tools/ValidateSolaris.py -OVWings 실행 중.

- Pre·Post 총 72전의 시드별 수치와 집계 기준을 docs/validation/Solaris/WingBalance.csv 및 WingBalance.md에 기록했다. 33승·3시간 초과 → 36승, 오사 9.31% → 0.154%, 단독 북서 관문 12전에서 누적 손실 0 → 10척. 실제 3막 인계본을 불러온 PursuitA는 연구·승급·접안 시설·남서 관문·구축전함 건조·크렐 격파·항복까지 35/35, WingsA는 양쪽 전진과 저장 복원 포함 20/20, UIA는 10/10. D3D12 렌더에서 밀집한 잔해 네 척의 이름과 시간이 분리됐다.
- 추가 검토에서 두 요새의 재로딩 직후 이동 속도·사격 설정 차이, 관문 간 표적 명령의 잘못된 성공 안내, 반대편 격납고 접근, 수납함 출격 후 전력 누락, 무인 요새의 교전 종료를 수정했다. OVCampaignDualTests.cpp로 한쪽 전투가 끝난 저장 검사를 추가했다. GameC·EditorD 빌드 성공, 전체 회귀 및 패키지 실행을 확인 중이다.

- 3475ac1에 양익 전술·정규 집결 경로·잔해 배치·자동 공성·시험 코드를 기록했다. 전체 OrbitalVanguard 자동화 205/205(경고 포함 51, 실패 0, 미실행 0), 캠페인 31개 통과. EditorD에서 혼성 3개 전장을 한 번씩 추가 대조하고 FrontD 38/38, FinishD 24/24, WingsD 21/21 통과. HTTP 시간 초과와 테스트 월드 정리, 콘솔 변수 경고는 별도 사항으로 남겼다.
- D3D12 화면에서 협공 중 표시하던 선행 과제 대사를 고쳤다. EditorE 및 GameE 재빌드와 UAT 콘텐츠 재사용 스테이징 성공. 패키지 해시와 내부 실행 파일 일치, 1920×1080 패키지 전역 사령부의 오메가 총공세와 3막부터 실습을 확인했다. 실행 경로는 `I:/2026_2/GDD/OrbitalVanguard-Playtests/Solaris-TwinFront/Windows/Solaris.cmd`. 패키지 수동 완주와 다른 PC의 성능은 미검증이다.
- 최종 협공 렌더 및 재실행 WingsE 21/21 성공. [검증 기록과 실행 명령](validation/Solaris/WingBalance.md), WingBalance.csv, WingChecks.json 및 Wing-*.png에 근거를 남겼다. 후속 확인은 추가 편성·시드 확대, 실제 조작 피드백과 월드 정리 경고 분리다.
