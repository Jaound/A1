# 함대 이동 · 수평 기준점과 고도

## 조작

기본 카메라 기준이다. 함선이나 여러 척을 선택하고 일시정지 상태에서도 명령을 내릴 수 있다.

- **평면 이동**은 빈 공간을 우클릭한다. 오른쪽 버튼을 누른 곳에서 수평 위치가 정해진다. 위아래로 마우스를 움직이면 고도만 바뀌며 놓을 때 한 번 확정한다. 선택 함선 위에서 시작하면 제자리 상승·하강이 가능하다.
- **조준 보정**은 실습의 마름모, 캠페인 알파 고지, 아래쪽 기준 고리, 선택한 함선의 기존 목적지에 적용한다. 목표의 수평 좌표만 고정하며 고도는 직접 맞춘다. 수평에 가까운 시점에서 유효한 교점이 없거나 전장 경계를 넘어가면 명령을 거부한다. 시점을 조금 더 위로 올려 아래를 내려다보면 된다.
- **미세 조절**은 Shift를 누르고 움직인다. 추가로 움직인 거리의 25%만 반영한다. 첫 8픽셀은 고도에 더하지 않는다. Shift를 누른 채 적함을 우클릭하면 기존의 강제 이동 우선권도 유지한다. 일반 적함 우클릭은 짧게 놓으면 표적 지정, 세로로 8픽셀을 넘기면 이동으로 구분한다. Ctrl 우클릭은 방향 지정이다.
- **정밀 모드**는 V 또는 이동 버튼으로 시작한다. 커서로 수평 위치를 잡고 오른쪽 버튼을 누른 채 또는 Shift를 누른 채 위아래로 움직인다. Z는 상승, C는 하강이며 기본 5m, Shift와 함께 누르면 1m 간격이다. 왼쪽 클릭 또는 Enter로 확정하고 Esc로 취소한다. 휠은 줌 기능을 유지한다.
- **편대 이동**은 드래그 선택하거나 Shift로 함선을 추가한다. 각 함선의 현 위치 차이를 목적지에 반영한다. 상승·하강 한도는 이동 가능한 구성원이 모두 들어갈 수 있는 범위다. 격납 중이거나 도약을 충전 중인 함선, 기동 불능 함선은 이동 수에서 제외한다.
- 청록색 고리는 수평 기준점, 금색 십자와 수직선은 목표와 높이 차이다. 반투명 선체는 실제 모델을 사용하며 선택과 충돌에 참여하지 않는다. 예측 시간은 기준함의 직선 이동을 전제로 계산한 게임 시간이다. 충돌 회피, 중력과 전투 중 시설 손상에 따라 실제 도착은 달라진다.

## 재현

1. 시스템 실습 1장의 고도 이동에서 시선을 낮춘다. 함선보다 40m 위에 있는 목표를 누른다. 기존 방식에서는 시선 하향각 30도일 때 수평 위치가 약 69.3m 벗어나 20m 허용 범위를 넘었다. 상공과 기준점 양쪽의 수평 목적지가 일치하는지 확인한다.
2. 초계함과 호위함을 선택하고 정지한다. 초계함 위에서 시작하여 위로 움직이고 옆으로 흔든 뒤 놓는다. 재개 후 두 척이 각자의 수평 좌표에서 동일한 높이만큼 이동하는지 확인한다.
3. 두 척을 다시 선택하고 빈 공간을 우클릭한 채 아래로 움직인다. 두 척의 반투명 선체와 간격을 확인한 뒤 놓고 실제 도착 위치와 비교한다.
4. 시점을 수평으로 맞추고 먼 빈 공간을 가리킨다. 명령을 확정해도 기존 목적지를 잘못된 좌표로 바꾸지 않아야 한다.

## 실행한 검사와 범위

- UE 5.8.4 프로젝트는 `Unreal/OrbitalVanguard`다. 에디터 빌드 첫 회에는 새 번역 단위가 빠져 연결에 실패했다. 빌드 목록을 재생성해 성공했다. 에디터·게임 빌드와 패키징은 각각 별개로 실행했다.
- 에디터 플레이 검사 `Tools/ValidateAltitude.py`는 실습 1장을 타이틀에서 실행했다. 뷰포트 1545×942에서 실제 목표를 화면 픽셀로 투영하고 컨트롤러 입력 함수에 누름과 해제를 전달했다. 게임 상태를 진행시켜 실제 도착을 확인했고 첫 실행 37/37 및 정밀 모드 편대 이동을 추가한 최종 실행 42/42를 통과했다. OS 마우스 이벤트를 주입하는 검사는 아니다.
- 목표 (140, 90, 60)m에서 상공 표식으로 입력된 좌표는 (140, 90, 61.614)m였다. 높이는 테스트가 주변 정수 픽셀로 직접 조절한 결과이며 목표에 자동으로 맞추지 않는다. 같은 48픽셀 입력에서 일반 33.97m, 정밀 8.49m 상승을 측정했다. 편대 결과는 아래와 같다.

| 동작 | 초계함 도착 좌표 m | 호위함 도착 좌표 m | 두 함선 상대 위치 m |
| --- | --- | --- | --- |
| 동시 수직 상승 | (140, 90, 98.981) | (−90, 95, 43.779) | (−230, 5, −55.20) |
| 사선 하강 | (225, 22.586, 77.749) | (−5, 27.586, 22.548) | (−230, 5, −55.20) |
| V 정밀 이동 | (240, 33.586, 96.433) | (10, 38.586, 41.231) | (−230, 5, −55.20) |

- 초기 입력 단위 검사의 예상값을 고쳤다. 20픽셀에서 8픽셀을 제외하면 12픽셀이므로 시작 높이 300cm에 120cm를 더한 값이 맞다.
- 과거 `Tools/ValidatePhase2A.py` 회귀는 4번째 검사에서 중단됐다. `DA_Test1Deck`부터 `DA_Test3Deck`까지 이전 배치의 엔진이 선미 규칙에 맞지 않아 `BeginPlay`에서 대체 레이아웃을 쓰며 이전 검사가 요구하는 `/Game/Layouts/` 참조와 다르다. 원본과 해당 검사는 유지했다. 이 도구의 뒤쪽 이동 예상값은 현재 감도 수식에 맞춰 갱신했으나 그 경로까지는 실행되지 않았다.

- Win64 Development Editor와 Game 빌드가 성공했다. OrbitalVanguard 전체 자동 검사 190개가 성공했다. 이 중 51개에는 경고가 있었고 실패하거나 실행되지 않은 검사는 없었다. 실습별 측정치는 [PIE.json](PIE.json)에 기록했다. 화면 캡처는 로컬 `Saved/Validation/Altitude`의 `PracticeAim.png`, `GroupLift.png`에 남겼다.
- Windows Development 증분 쿠킹·스테이징·패키징에 성공했다. 패키지 실행 파일과 Game 빌드의 SHA-256이 일치한다. 1440×900 창에서 50코스트 전투를 일시정지 상태로 열었다. 최초 실행 시 Windows 보안 경고가 떠서 패키지의 직접 마우스·키보드 조작은 확인하지 못했다.

## 재실행 명령

프로젝트 폴더에서 PowerShell로 실행한다. 아래 엔진 및 패키지 경로는 검증 PC 기준이다. 일반 메뉴를 통한 테스트는 시스템 실습 1장에서도 가능하다.

```powershell
$ue = 'E:/UE_5.8/Engine'
$project = "$PWD/OrbitalVanguard.uproject"
$out = 'I:/2026_2/GDD/OrbitalVanguard-Playtests/Flight-Altitude'
& "$ue/Build/BatchFiles/Build.bat" OrbitalVanguardEditor Win64 Development "-Project=$project" -WaitMutex -NoUBTMakefiles
& "$ue/Build/BatchFiles/Build.bat" OrbitalVanguard Win64 Development "-Project=$project" -WaitMutex -NoUBTMakefiles
& "$ue/Binaries/Win64/UnrealEditor-Cmd.exe" $project -nullrhi -NoP4 -OVCampaignQA '-ExecCmds=Automation RunTests OrbitalVanguard;Quit' '-TestExit=Automation Test Queue Empty' "-ReportExportPath=$PWD/Saved/Validation/Altitude/AltitudeFinal" -unattended -NoSound -NoSplash
& "$ue/Binaries/Win64/UnrealEditor.exe" $project /Game/Maps/ControlRange "-ExecCmds=py $PWD/Tools/ValidateAltitude.py" -OVCampaignQA -NoP4 -unattended -NoSound -NoSplash -RenderOffscreen -d3d12
& "$ue/Build/BatchFiles/RunUAT.bat" BuildCookRun "-project=$project" -target=OrbitalVanguard -platform=Win64 -clientconfig=Development -installed -noP4 -skipbuildeditor -nocompileeditor -cook -iterate -map=ControlRange -stage -pak -iostore "-applocaldirectory=$ue/Binaries/ThirdParty/AppLocalDependencies" -archive "-archivedirectory=$out" -utf8output -unattended -prereqs -nodebuginfo
& "$out/Windows/OrbitalVanguard.exe" -windowed -ResX=1440 -ResY=900 -ForceRes -dx12 -NoSplash -OVPlayScene=Fleet50 '-ini:Engine:[SystemSettings]:r.RayTracing.ResidentGeometryMemoryPoolSizeInMB=2560'
```
