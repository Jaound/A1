# 솔라리스 전역 3회 점검

2026-12-20 · codex/phase1-playground · UE 5.8.4 · 시작점 d6c2db6

정규 캠페인과 독립 작전의 저장은 서로 분리한다. 타이틀의 전역 사령부에서 정규 전역을 시작할 수 있다. 3막 인계본은 정규 진행 중 한 번 생성되며 직접 저장과 구분된다. 독립 작전은 각 전투의 규칙과 승리 조건을 따로 시험할 수 있다.

## 1. 도입부가 실제 결괏값을 따라가는가

- 문제점은 정찰대를 미리 격파하거나 정비 전에 아군의 손상이 없을 때 지시와 실제 상황이 어긋나고 수리 명령이 중단돼도 진행 중으로 남는 경우였다.
- 912a57b에서 생존 전투함과 남은 적을 확인하고 수리 대상, 지원함 가용성, 실제 정비 명령을 추적한다. 대체 수리함을 먼저 찾고 필요할 때 구호 지원은 한 번만 제공한다. 계속 진행할 수 없을 때 재도전할 수 있다.
- 정규 전역 후반 기록에 올바른 작전 이름을 표시한다. 다른 임무의 자동 기록을 패배한 임무에 덮어 불러오지 않는다. 기존 저장 형식은 유지했다.
- 변경 전 PIE 68/68. 첫 수정 뒤 캠페인 21/21, 구호 보완 뒤 수리 검사 2/2와 도입부 PIE 72/72. 3막 인계본이 수동 저장 뒤에도 동일한지 바이트 단위로 비교했다.

## 2. 3~5막 우회, 방어, 철수, 결말이 이어지는가

- 우회 기점을 지나면 목표 표시가 어긋나거나 전초만 지어도 자원망을 완성한 것으로 보는 조건을 수정했다. 협공 중 북익이 철수했을 때 남익의 봉쇄와 복귀 경로를 복원한다.
- 9a582fc에서 해방한 관문과 조선소를 방어할 때 공성용 적 요새의 재생성을 막았다. 증원망이 끊겨도 이미 현지에 있는 함대로 방어할 수 있다. 직접 나포가 끝나면 그 결과를 반영하고 독립 강습의 탈출 조건을 유지한다.
- 처음 25/26에서 실패한 조선소 방어 검사의 초기 관문 조건을 실제 진행에 맞추고 재검사했다. 아래 두 경로 모두 1회차에서 만든 인계본으로 시작했다.
  - Front 31/31. 정규 봉쇄 해제 후 별도로 독립 아이기스 점령과 독립 오메가 양익 진격, 저장·복원, 합류, 중앙 성채 격파에 성공했다.
  - Pursuit 35/35. 정규 전역에서 습격을 받으며 연구·증설, 기지 복원, 헬릭스, 남부 관문, 초대형함 건조·출항, 크렐과 조선소 무력화로 이어졌다. 본부를 남긴 채 항복을 유도했다.

## 3. 지금 상태를 읽고 중단한 명령을 복구할 수 있는가

- 화면 높이가 작거나 다른 패널이 열려 자동으로 접힌 브리핑에 펼침을 제공한다. 지도에서 작전 변경을 보다가 함대 위치, 목표 위치, 다른 구역, 전체 지도를 고르면 이전 명령 창을 닫는다. 항로, 다음 구역 정지, 시간 정지, 봉쇄 경보와 작전 시한을 구분한다.
- 강습선이 수동 명령으로 멈추면 접안 재개를 표시한다. 같은 인원과 표적으로 접근을 이어간다. 함교·엔진·쉴드 등 실제 조건은 그대로 검사한다. GuidedBoarding은 조종 중단, 재개, 상륙, 함교 점령을 순서대로 검증한다.
- 사용자 입력을 대신하는 에디터 테스트에서는 실제 컨트롤러 명령과 시뮬레이션을 호출했다. 지도 버튼의 상태 전환은 Slate 위젯의 명령 경로로 검사했다. 운영체제의 마우스·키보드로 전 과정을 플레이하지 않았다.

## 3회차 종료 시 검증과 재현

| 항목 | 결과 |
|---|---|
| Win64 Development Editor 및 게임 | 둘 다 빌드 성공 |
| 전체 자동 검사 | 199/199. 경고 없는 성공 149, 경고 동반 성공 50, 실패 및 미실행 0. 캠페인 27개는 경고 없이 통과했다. 다른 검사에서 테스트 월드 액터 정리, HTTP, 콘솔 등록 경고를 별도 확인했다. |
| PIE 도입부 및 인계 | 72/72. 독립 작전과 자유 전역 진입, 정규 전역 도입부, 3막 인계와 복원, 기지 시험장 전환을 포함한다. 강습 직전 수동 저장에서 재개한 검사는 11/11이었다. |
| 독립 특이점 강습 | PIE 7/7. 함재기 출격, 방공 제압, 강습팀 투입, 함교 점령 및 나포함 탈출까지 진행했다. |
| D3D12 오프스크린 PIE | 10/10. 정지 예약 피드백, 브리핑 축소·펼침, 아이기스 봉쇄와 확인 후 공성전 진입. 두 그래픽 설정에서 각각 실행했다. |
| Windows Development | BuildCookRun 성공, 빌드·패키지 내부 실행 파일 SHA-256 일치. 패키지 실행 후 1920×1080 전역 사령부에서 3막부터 실습 표시를 확인했다. 전역 전투는 에디터에서 검증했다. |

[검사 이름 및 실행 파일 해시](ReviewChecks.json)에 회차별 항목을 분리했다. 중복 실행을 합산하지 않는다. Front와 Pursuit는 2회차의 후반부 검증이다. 이전의 [후반부 검증](LateFront.md)과 [도입부 검증](README.md)은 당시 결과다.

프로젝트 루트에서 다음처럼 재현할 수 있다. `$batch`는 UE 5.8 Engine/Build/BatchFiles, `$bin`은 Engine/Binaries/Win64, `$p`는 uproject 절대경로다. PIE 명령은 QA 저장을 함께 쓰므로 기본 실행으로 인계본과 강습 전 기록을 만든 뒤 한 번에 한 경로씩 실행한다. `-OVResumeBoarding`을 먼저 검사한 뒤 `-OVSolarisPursuit`를 실행한다. 후자는 산업 단계에서 별도의 수동 저장을 한다.

```powershell
& "$batch/Build.bat" OrbitalVanguardEditor Win64 Development "-Project=$p" -WaitMutex -NoUBTMakefiles
& "$batch/Build.bat" OrbitalVanguard Win64 Development "-Project=$p" -WaitMutex -NoUBTMakefiles
& "$bin/UnrealEditor-Cmd.exe" $p -nullrhi -unattended -nosound -OVCampaignQA '-ExecCmds=Automation RunTests OrbitalVanguard;Quit' '-TestExit=Automation Test Queue Empty' "-ReportExportPath=$PWD/Saved/Validation/Solaris/Review/Release3"
& "$bin/UnrealEditor.exe" $p /Game/Maps/ControlRange "-ExecCmds=py $PWD/Tools/ValidateSolaris.py" -OVCampaignQA -unattended -nosound -NoLiveCoding -nullrhi
# PIE 선택 인수 (하나씩)
# -OVResumeBoarding / -OVSolarisFront / -OVSolarisPursuit / -OVSoloCapture
# 화면 검사는 -nullrhi를 아래 인수로 교체
# -OVReviewUI -OVCampaignPhotos -RenderOffscreen -d3d12 -ini:Engine:[SystemSettings]:r.RayTracing.ResidentGeometryMemoryPoolSizeInMB=4096
& "$batch/RunUAT.bat" BuildCookRun "-project=$p" -target=OrbitalVanguard -platform=Win64 -clientconfig=Development -installed -noP4 -skipbuildeditor -nocompileeditor -cook -iterate -map=ControlRange -stage -pak -iostore "-applocaldirectory=$bin/../ThirdParty/AppLocalDependencies" -archive "-archivedirectory=$out" -utf8output -unattended -prereqs -nodebuginfo
```

패키지의 `Solaris.cmd`는 전역 사령부를 1920×1080으로 연다. 이 PC의 RTX 5070 12GB에서 PIE의 2560 MiB 레이 트레이싱 지오메트리 예산에 상주 메모리 경고가 나타나 실행 인수만 4096 MiB로 비교했다. 다시 찍은 PIE에서 경고가 사라졌고 2초 간격으로 측정한 PC 전체 VRAM 사용량은 최고 10036/12227 MiB였다. 이 값은 저사양 권장치가 아니다. 기존 설정은 유지했다. 패키지 메뉴 캡처는 기존 `-OVCaptureTitleScreen` 경로가 디버그 메시지를 감추므로 경고 판정에는 사용하지 않았다.

이 PC에는 별도 패키지의 `Saved/SaveGames/OVSolarisAct3Sample.sav`에 이번 도입부 검증에서 만든 3막 연습본을 복사했다. 기존 플레이 저장은 변경하지 않았다. 원본 로그와 캡처는 프로젝트 `Saved/Validation/Solaris/Review`와 상위 폴더에 있다.

### 남은 확인 사항

격침한 함선이 밀집하면 붕괴 알림의 일부 함명이 겹친다. 모든 전역 분기를 수동으로 연속 완주하거나 반복 승률을 비교하지 않았다. 독립 오메가의 두 관문 전투는 순서대로 진행된다. 다른 GPU의 메모리 사용은 확인하지 않았다.
