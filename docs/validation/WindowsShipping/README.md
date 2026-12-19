# 함체 텍스처와 Windows 독립 배포 검증

## 적용 범위

UE 5.8 기반 Win64 Shipping. 신규 사용자 설정은 DirectX 12, 렌더 해상도 100%, 시네마틱 등급을 사용한다. 기존 사용자가 저장한 그래픽 설정은 우선 적용된다. 타이틀의 환경 설정에서 변경할 수 있다. DX11 호환 기기에서는 `OrbitalVanguard.exe -d3d11`로 실행한다.

함체 표면을 표현하는 노멀 맵을 원본 PNG와 비교했다. 기존 15개 함종 및 함재기의 노멀 맵은 FBX에 포함된 변환본에서 반입된 것이었다. 기존 메시·UV·재질 참조를 유지한 채 원본 4096×4096 노멀 맵을 적용했다. 별도 전용 재질을 사용하는 초계함은 원래 자산을 사용한다. 출격 편성 카드와 함선 상세는 화면에 필요한 텍스처가 준비되면 다시 그린다.

- [반입 파일·원본 해시·텍스처 속성](HullSourceNormals.json)
- [에디터의 실제 출격 준비 카드 16종](HullCards.png) 및 [프리뷰 렌더 결과](HullCardQuality.json). 보급수리함 대형 프리뷰는 740×411픽셀로 별도 렌더했다.
- 최종 Windows 쿠킹 1,056개 패키지 완료. DX11/SM5와 DX12/SM6 게임 셰이더 및 복원한 16종의 메시·재질·기본색·노멀·거칠기·금속성 텍스처를 패키징 입력에서 확인했다.

## 재현

`Unreal/OrbitalVanguard/Tools/PackageWindowsRelease.ps1 -EngineRoot <엔진 경로> -OutputDirectory <새 배포 폴더> -VCRedistRoot <사용한 MSVC 버전의 Redist 폴더>`로 Win64 Development Editor 빌드와 Shipping 빌드·쿠킹·ZIP 생성을 실행한다. ZIP에 번들 런타임, Microsoft 재배포 설치 파일, 한글 시작 안내를 포함한다. 설치하는 PC에는 ZIP 전체를 풀고 최상위 `OrbitalVanguard.exe`를 실행한다.
