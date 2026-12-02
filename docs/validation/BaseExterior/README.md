# 기지 외장과 거리별 그림자 · 2026-12-02

기지 건설 시험장에서 Q/E는 카메라를 회전한다. 건설 창을 펼치면 Q/E 입력을 배치 방향에 사용하며 한 번에 90°씩 돌린다. 창을 최소화하거나 다른 하단 메뉴를 열면 다시 카메라가 회전한다. 기지 창을 제목줄로 화면 아래 끝까지 옮길 수 있다. 하단 네 버튼과 그 사이 여백은 뒤에 놓인 창보다 먼저 입력을 받는다.

## 모델과 조명

16종에 원래 메시의 좌표계를 따르는 외장 메시를 추가했다. 13종의 장거리 연결부는 지지 테두리와 반복되는 보강 구간 84개로 나뉜다. 바닥에서 위로 쏜 광선으로 낮고 평평한 외피를 찾은 13종에는 단차가 있는 정비 패널을 배치했다. 3종(연구소·방어·방호 모듈)은 조건에 맞는 하부가 없어 연결부만 적용했다. 공사 중에는 외장도 기존 건설 높이에 맞춰 드러난다. 원본 FBX와 기존 소켓, 충돌 형상은 보존했다.

주광의 기존 동적 그림자 거리 400m는 시험장이 열려 있는 동안 1,200m까지 확장한다. 보조광의 범위는 400m이며 두 광원의 거리 감쇠 구간을 범위의 최소 30%로 설정한다. 임무 종료 시 기존 설정을 복원한다. 캐스케이드 수와 모델 LOD는 기존 값을 사용한다.

왼쪽은 새 외장을 숨기고 주광 범위를 400m로 맞춘 대조 장면, 오른쪽은 적용 상태다. 카메라와 기지 위치는 양쪽이 같다. DX11 그림은 위부터 185m, 470m, 하부 200m다. DX12 그림은 470m와 하부 200m다. 장거리 장면에서는 세부 보강재보다 전체 윤곽이 주로 보인다. 하드웨어별 GPU 시간 및 최대 줌 거리까지의 연속 성능은 측정하지 않았다. [연결부 확대](Port.jpg) · [DX11 전후](Comparison.jpg) · [DX12 SM6 전후](SM6.jpg)

## 검증

- Win64 Development Editor, Game, 커밋 대상 소스만 사용하는 별도 Editor 빌드가 성공했다. Windows Development BuildCookRun의 cook·stage·archive가 종료 코드 0으로 완료됐다.
- ControlRange PIE에서 실제 통로를 예약하고 소켓 20곳 × 네 방향을 검사했다. 80개 조합의 중심 오차는 기록 정밀도 0.0001cm에서 0, 팔각 림 기준 꼭짓점 최대 오차는 0.0031cm였다.
- 초계함 메시에서 잰 반크기 810.96 × 250.89 × 180cm로 조선소 네 종류와 도크 네 종류의 왕복 통과와 바닥을 확인했다(8종 × 4방향). 비충돌 외장에도 별도로 LOD0 삼각형 경계와 통행 상자를 대조했다. 8종 모두 실제 장식이 시험 통로를 침범하지 않았다. 기지 운영 PIE의 172개 검사도 통과했다. [형상과 출입 검사 결과](Geometry.json)
- 기지 C++ 자동화의 운영·성장·연결망 3종 통과. 창 입력 검사 첫 실행은 비활성 PIE 뷰포트의 갱신을 기다리다 시간 초과했다. 검사에서 뷰포트를 그린 뒤 같은 시험을 재실행해 통과했다. 파일 창을 아래로 드래그한 뒤 뒤쪽 창과 겹치는 저장 탭 좌표를 UE 클릭 이벤트로 눌러 파일 창이 닫히는 것까지 확인했다.
- Enhanced Input으로 Q/E를 누르고 카메라 방위각을 전후 비교한 5개 상태가 통과했다. 건설 창을 연 상태와 최소화에서 복원한 상태의 변화는 모두 0°였다. [입력 기록](Keys.json)
- 최신 DX12 SM6 Windows 패키지에서 일시정지한 기지 시험장과 하단 네 버튼을 확인했다. 데스크톱에서 직접 키·마우스 입력을 시도하던 중 사용자 입력이 우선되어 패키지의 수동 클릭 전 과정은 확인하지 못했다.

## 재생성·실행

`OV_BASE_STAGE3_PREPARED`는 13종 본체와 FittedPorts 측정 자료, `OV_BASE_DETAIL`은 Stage1/Stage2 고밀도 형상 폴더, `OV_BASE_TRIM_OUTPUT`은 생성물 전용 폴더로 지정한다. Blender의 백그라운드 모드로 `Tools/PrepareBaseTrim.py`를 실행하고 UE 에디터 Python으로 `Tools/ImportBaseTrim.py`를 실행한다. 결과 자산은 `/Game/Presentation/Base/Exterior`에 있다. 게임 실행에는 원본 폴더가 필요하지 않다.

`Build.bat OrbitalVanguardEditor Win64 Development`와 `Build.bat OrbitalVanguard Win64 Development`에 프로젝트 경로를 전달해 빌드한다. ControlRange 에디터에서 `Tools/ValidateFittedBasePorts.py`, `Tools/ValidateBaseCameraKeys.py`, `Tools/ValidateBaseStage4.py`, `Tools/CaptureBaseExterior.py`를 각각 별도 세션에서 실행한다. 창 입력 시험은 `Automation RunTests OrbitalVanguard.Base.WindowInput`이다. 캡처는 `-dx11`과 `-dx12`에서 각각 실행한다. 새 실행본은 `OrbitalVanguard-Playtests/BaseExterior-20261202/Windows/OrbitalVanguard.exe -OVPlayScene=BaseTrial`이다.
