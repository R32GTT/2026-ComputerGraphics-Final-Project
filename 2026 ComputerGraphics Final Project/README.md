# Ace Combat Prototype

Ace Combat 스타일 OpenGL 전투기 프로토타입.  
브랜치: `feature/full-game-prototype`

모델 에셋이 아직 없으므로 기체와 맵은 **코드로 만든 placeholder**를 사용한다.  
모델 로딩/OBJ·MTL 파이프라인은 아직 넣지 않았고, 애니메이션 가능한 파츠 구조만 준비되어 있다.

## 현재 구현 범위

| 요구사항 | 상태 | 구현 |
|---|---:|---|
| 카메라 생성, 창, 큐브 | 완료 | GLFW 창, OpenGL 3.3, FPS 표시, 카메라 |
| 카메라 이동/회전 | 완료 | 3인칭 추적 카메라, 1인칭 콕핏 카메라 |
| 전투기 이동 | 완료 | Shift/Ctrl 스로틀, W/S 피치, A/D 롤, Q/E 요 |
| 비행 모델 | 완료 | 추력, 양력, 중력, 항력, 받음각, 실속, 뱅크 선회 |
| 충돌 | 완료 | 지형/해면 충돌, 기체-기체 충돌, 총알/미사일 충돌 |
| 마우스 피치/롤 | 완료 | 커서 캡처 + 마우스 이동으로 피치/롤 |
| 모델 로딩 | **placeholder** | 프리미티브 파츠로 기체 구성. 이후 모델 로더로 교체 |
| 애니메이션 | 완료(placeholder) | 에일러론, 승강타, 방향타, 랜딩기어 애니메이션 |
| 적 AI 단순 | 완료 | 추적, 가감속, 상승/하강, 선회 |
| 기관총 | 완료 | 실제 투사체, 명중 판정, 적 격추, 폭발 |
| 적 알파값 | 완료 | 스폰 페이드인, 주기적 스텔스 알파 |
| 적 스케일링 | 완료 | 실시간 스케일 펄스, 히트 반경 동기화 |
| 고급 적 AI | 완료 | 리드 추적, 인터셉트, 브레이크, 미사일 회피, 지형 회피 |
| 미사일 | 완료 | 락온, 추적 유도, 근접신관, 연기 트레일 |
| 셰이더/파티클/조명 | 완료 | HDR 포워드 조명, 파티클, 방향광/앰비언트/스페큘러 |
| 1인칭/3인칭 | 완료 | C 키 전환. 1인칭에서는 콕핏 파츠만 렌더 |
| 블룸 | 완료 | HDR FBO → 밝기 추출 → 가우시안 블러 → ACES 톤매핑 |

## 조작

| 입력 | 동작 |
|---|---|
| Shift / Ctrl | 스로틀 증가 / 감소 |
| W / S | 피치 다운 / 업 |
| A / D | 롤 좌 / 우 |
| Q / E | 요 좌 / 우 |
| 마우스 | 피치 / 롤 (자동 중앙 복귀) |
| LMB / F | 기관총 |
| RMB / Space | 유도 미사일 |
| Tab / T | 다음 타깃 |
| C | 1인칭 / 3인칭 |
| G | 랜딩기어 |
| H | 조작키 도움말 |
| R | 전체 리셋 |
| ESC | 일시정지 / 커서 해제 |

## 빌드

Visual Studio 2026, **x64** 기준.

```powershell
& "C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe" `
  "2026 ComputerGraphics Final Project.slnx" `
  /p:Configuration=Debug /p:Platform=x64
```

- 빌드 후 `x64\Debug` 또는 `x64\Release`에 `glfw3.dll`, `glew32.dll`이 자동 복사된다.
- 현재 Win32/x86 구성은 지원하지 않는다.
- Visual Studio에서 `2026 ComputerGraphics Final Project.slnx`를 열고 실행하면 된다.

## 렌더링

```text
Scene
  -> HDR scene framebuffer (RGBA16F + depth)
  -> bright pass (half res)
  -> separable Gaussian blur x3
  -> ACES tone map + bloom composite + vignette
  -> HUD
```

- `Framebuffer`: HDR/블러 타깃 관리
- `Bloom`: 밝기 추출, 블러, 최종 합성
- `basic.frag`: 선형 HDR 조명 출력, 감마는 composite에서 처리
- `particle.vert/frag`: 가산 블렌딩 포인트 파티클
- `hud.vert/frag`: 5x7 비트맵 폰트 + 2D HUD

## 코드 구조

```text
src/
  App                 창/프레임 루프/HDR 합성/HUD 호출
  Game                플레이어, 적, 무기, 충돌, 카메라, HUD 데이터
  FlightModel         플레이어 비행 물리
  Enemy               적 기체 + 단순/고급 AI
  AircraftVisual      placeholder 기체 파츠와 애니메이션
  Terrain             절차적 지형과 해면
  ParticleSystem      엔진/미사일/폭발 파티클
  Hud / Bloom / Framebuffer / Shader / Mesh / Input / Window / Assets
```

## Placeholder 교체 지점

- 기체: `AircraftVisual::BuildParts()`
  - 파츠 이름과 피벗/힌지 축이 정해져 있다.
  - `body`, `wing_L/R`, `aileron_L/R`, `elevator_L/R`, `rudder`, `gear_*`, `exhaust_*`, `cockpit_*`.
- 맵: `Terrain::HeightFunction()` 및 `Terrain::Initialize()`
- 나중에 OBJ/MTL 로더를 넣을 때는 `AircraftVisual`의 파츠 리스트를 모델 노드로 대체하고
  동일한 피벗/애니메이션 규칙을 유지하면 된다.

## 검증 완료

- x64 Debug/Release 빌드
- 에셋/셰이더 로딩
- 3인칭 비행과 1인칭 콕핏 전환
- W/S 피치, A/D 롤, 스로틀, 실속 경고
- 기관총 명중 → 적 격추 → 점수 증가
- 미사일 발사 → 유도 → 근접신관 → 적 격추
- 적 페이드인, 스텔스 알파, 실시간 스케일 변화
- 적 AI 상태 전환
- 지형 충돌 → 폭발 → 리스폰 카운트다운
- HDR 블룸, 파티클, HUD

## 아직 안 한 것 / 제한

- OBJ/MTL 실제 모델 로딩 (placeholder 단계)
- 적의 공격/플레이어 체력/승패 조건 (현재 충돌 시 리스폰)
- 사운드
- 디퍼드 렌더링, PBR, 그림자맵, SSAO
- FXAA/MSAA resolve (현재 HDR FBO 경로에서는 창의 4x MSAA를 사용하지 않음)
- Win32/x86 구성
