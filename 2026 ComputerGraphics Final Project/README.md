# 2026 Computer Graphics Final Project - Framework

Ace Combat 스타일 게임의 출발점. 현재 단계는 **빌드 환경 + 창 + OpenGL 컨텍스트 + 카메라 + 기본 렌더링**까지만 포함한다.

## 현재 구현 범위

- Visual Studio 2026 / x64 Debug, Release 설정
- GLFW 창 생성, OpenGL 3.3 Core 컨텍스트
- GLEW 초기화, OpenGL 디버그 메시지 출력 (Debug)
- 프레임 루프, FPS 표시, VSync
- 마우스/키보드 입력 처리
- 자유 카메라 (마우스 회전, WASD 이동)
- 셰이더 파일 로딩/컴파일/링크, 에러 로그
- 큐브/그리드 메시, VAO/VBO/EBO
- 기본 방향광 + 앰비언트 + 스페큘러
- HDR 씬 렌더 타깃 (`RGBA16F` + depth)
- 블룸: 밝기 추출 → 가로/세로 가우시안 블러 → ACES 톤매핑 합성
- HDR emissive 비콘으로 블룸 확인
- 향후 FXAA/디퍼드/SSAO를 붙일 수 있는 후처리 구조

## 렌더 파이프라인

```text
Scene -> HDR FBO (linear color)
      -> bright pass (half resolution)
      -> separable Gaussian blur (3 iterations)
      -> ACES tone map + vignette + gamma -> default framebuffer
```

- `Framebuffer`가 씬/HDR/블러 타깃을 관리한다.
- `Bloom`이 밝기 추출, 블러, 합성 패스를 관리한다.
- 씬 셰이더(`basic.frag`)는 선형 HDR 값을 출력하고, 감마는 최종 합성에서만 적용한다.
- 현재 FBO 경로에서는 창의 4x MSAA를 사용하지 않는다. 필요하면 FXAA 또는 multisample resolve를 추가한다.

## 조작

| 입력 | 동작 |
|---|---|
| 오른쪽 마우스 (누르고 있기) | 시점 회전 |
| W / S | 앞 / 뒤 이동 |
| A / D | 좌 / 우 이동 |
| E / Q | 위 / 아래 이동 |
| Shift | 빠른 이동 |
| ESC | 커서 해제, 한 번 더 누르면 종료 |

## 빌드

Visual Studio에서 `2026 ComputerGraphics Final Project.slnx`를 열고 **x64** 구성으로 빌드한다.

```powershell
& "C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe" `
  "2026 ComputerGraphics Final Project.slnx" `
  /p:Configuration=Debug /p:Platform=x64
```

- 빌드 후 `x64\Debug\`에 `glfw3.dll`, `glew32.dll`이 자동 복사된다.
- 실행 파일은 작업 디렉터리나 실행 파일 위치를 기준으로 `assets/`를 찾는다.
- 현재 Win32/x86 구성은 라이브러리가 x64만 있으므로 지원하지 않는다.

## 다음 단계

1. OBJ/MTL 로더와 기체 파츠 애니메이션
2. 비행 모델, 1인칭/3인칭 카메라
3. 지형 충돌, 기관총, 미사일
4. 적 AI, 알파/스케일 연출
5. 파티클, HUD
6. FXAA, 그림자, SSAO (선택)
7. PBR (선택)
