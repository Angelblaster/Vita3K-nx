# Vita3K-nx 한국어판

닌텐도 스위치용 PS Vita 에뮬레이터 [NaGaa95/Vita3K-nx](https://github.com/NaGaa95/Vita3K-nx) **1.5.3**에 한국어를 넣은 포크입니다. 번역과 번역을 화면에 그리는 데 필요한 코드만 더했습니다. 다만 1.5.3부터는 그래픽 라이브러리가 원본 공식 빌드와 다릅니다. 아래 [원본 빌드와 다른 점](#원본-빌드와-다른-점-153부터)을 읽어 주세요.

## 무엇이 한국어로 바뀌나요

- **런처 전체**: 라이브러리, 게임 메뉴와 게임별 설정, 설정과 각 항목의 도움말, 프레임 생성과 후처리 설정, 터치 매핑, 파일 탐색기와 SMB 네트워크 공유, 게임·펌웨어 설치, 커버와 아트워크, HOME 메뉴 바로가기, 업데이트, 오류 메시지
- **게임 중 빠른 메뉴**: 메뉴 항목과 트로피·치트·설정·프레임 생성 목록, 셰이더 준비 화면, 셰이더 컴파일 알림
- **설치 화면**: 게임이나 펌웨어를 설치할 때 나오는 진행 화면과 결과 문구
- 런처 언어 목록에 `한국어`가 추가됩니다. 본체 언어가 한국어면 자동으로 선택됩니다.
- 게임이 띄우는 Vita 시스템 대화상자와 트로피 획득 알림에서 빠져 있거나 잘못 들어가 있던 한국어 문구를 고쳤습니다. 이 둘은 Vita 시스템 언어를 따르므로 `설정 > 시스템 > 시스템 언어`가 한국어일 때 한국어로 나옵니다.

원본에서는 빠른 메뉴와 설치 화면이 어느 언어에서나 영어로만 나옵니다. 한국어 외의 언어에서는 이 포크에서도 그대로입니다.

### 아직 영어로 남는 부분

- 성능 오버레이(FPS 같은 수치 표시)
- 드물게 나오는 오류 문구 일부. 프로그램이 문장을 이어 붙여 만드는 것들로, HTTP 상태 코드가 붙는 다운로드 오류가 그 예입니다. 런처가 화면을 띄우기도 전에 실패했을 때 나오는 텍스트 콘솔 메시지도 영어입니다.
- 로그 파일
- 게임 제목이나 트로피 이름 같은 게임 데이터는 게임에 들어 있는 언어로 나옵니다. 한국어를 지원하는 게임은 `설정 > 시스템 > 시스템 언어`를 한국어로 바꾸면 한국어로 표시됩니다.
- Switch 2용 `Vita3K-NX2.nro`는 이 저장소에서 빌드하지 않습니다. Switch 2 전용 툴체인과 Mesa SDK가 따로 필요합니다. Switch 2에서만 나오는 문구도 번역은 해 두었습니다.

## 설치

1. [Actions 탭의 한국어판 빌드](../../actions/workflows/switch-ko.yml)에서 가장 최근에 성공한 실행을 열고, 아래쪽 Artifacts에서 `Vita3K-nx-1.5.3-ko`를 받습니다. GitHub에 로그인되어 있어야 받을 수 있습니다.
2. 압축을 풀어 `switch/vita3k/Vita3K.nro`를 SD 카드의 `sdmc:/switch/vita3k/Vita3K.nro`에 덮어씁니다. 원본과 같은 자리이고, 게임·저장 데이터·설정은 그대로 남습니다.
3. Vita3K를 실행합니다. 본체 언어가 한국어가 아니라면 `Settings > Launcher > Language`에서 `한국어`를 고릅니다.
4. 게임을 처음 실행하거나 설치를 처음 시작할 때 `Vita3K 준비 중...` 화면이 잠깐 나옵니다. 런처가 품고 있는 에뮬레이터 본체를 한국어판으로 바꿔 넣는 과정입니다.

> **업데이트 주의**: 런처는 원본 저장소의 새 릴리스를 확인해서 업데이트를 권합니다. 그 업데이트를 설치하면 원본(영어판)으로 바뀝니다. 한국어판을 계속 쓰려면 업데이트 안내가 떠도 설치하지 마세요. 안내가 번거로우면 `설정 > 런처 > 시작할 때 업데이트 확인`을 끄면 됩니다.

## 번역 고치기

| 화면 | 파일 | 형식 |
| --- | --- | --- |
| 런처 | [`switch-launcher/source/localization_ko.cpp`](switch-launcher/source/localization_ko.cpp) | `{"영어 원문", "한국어"},` |
| 빠른 메뉴, 시스템 대화상자 | [`i18n/lang/overlay_ko.json`](i18n/lang/overlay_ko.json) | `"키": { "message": "한국어" }` |
| 설치 화면 | [`vita3k/switch/switch_installer_text.cpp`](vita3k/switch/switch_installer_text.cpp)의 `k_korean` | `{ "영어 원문", "한국어" },` |

영어 원문은 한 글자도 바꾸면 안 됩니다. `%d`, `%s`, `{}` 같은 자리표시자는 번역에도 그대로 있어야 합니다. 설치 화면 번역에서는 원문의 `{}`를 순서대로 `{0}`, `{1}`로 적습니다.

고친 내용을 `master`에 올리면 워크플로가 검사하고 새 `Vita3K.nro`를 빌드합니다. PC에서 미리 확인하려면 다음을 실행합니다. g++, Python 3.12 이상, DejaVu·Noto CJK 글꼴이 있으면 됩니다.

```sh
git submodule update --init --depth 1 external/stb
bash tools/i18n/tests/run.sh
```

자리표시자가 맞지 않거나, 번역이 빠졌거나, 런처 도움말이 카드에 다 들어가지 않을 만큼 길면 여기서 알려 줍니다.

## 빌드 방식

[`.github/workflows/switch-ko.yml`](.github/workflows/switch-ko.yml)이 네 단계로 빌드합니다.

1. **번역 검사**: 위의 `run.sh`. 1분쯤 걸립니다.
2. **Mesa SDK**: 공개된 스위치용 Mesa([danfromtico/mesa-switch](https://github.com/danfromtico/mesa-switch), 26.2.1)의 고정한 커밋을 빌드합니다. 10분쯤 걸리고, 한 번 빌드하면 캐시에 남습니다.
3. **코어**: 에뮬레이터 본체. 처음에는 25분쯤, 그다음부터는 바뀐 부분만 다시 컴파일해서 10분 남짓 걸립니다. 런처 쪽만 고쳤다면 캐시에서 꺼내 씁니다.
4. **런처**: 코어를 품은 최종 `Vita3K.nro`. 1분쯤 걸립니다. 만들어진 파일 안에 소스의 한국어 문구가 모두 들어 있는지도 확인합니다.

### 원본 빌드와 다른 점 (1.5.3부터)

원본은 1.5.3부터 제작자의 비공개 SDK(mesa-nx: Mesa 26.3.3과 그 안의 deko3d)로 빌드합니다. 이 SDK는 공개되어 있지 않아서, 한국어판은 공개된 소스만으로 빌드되도록 다음과 같이 맞췄습니다.

- **Mesa**(Vulkan·OpenGL 렌더러): 1.5.2 한국어판과 같은 공개 Mesa 26.2.1을 씁니다.
- **deko3d**(Deko3D 렌더러): 원본이 1.5.2까지 저장소에 넣어 두었던 `external/deko3d`를 되살리고, 그 라이브러리에 맞춰 원본이 쓰던 보정 코드(블렌드 알파 계수, 클립 거리, Zcull, 작은 이미지의 타일 크기, 명령 버퍼 여유분)도 함께 되돌렸습니다. 원본 커밋 `0f175b09e`를 되돌린 것입니다.

그래서 그래픽 쪽은 원본 공식 빌드와 완전히 같지 않을 수 있습니다. 한국어판에서만 그래픽 문제가 보이면 원본 릴리스와 비교해 보시고, 차이가 있으면 알려 주세요.

한글 글꼴 파일은 넣지 않았습니다. 런처와 설치 화면은 스위치 본체에 내장된 한국어 글꼴을, 빠른 메뉴는 PS Vita 펌웨어의 한국어 글꼴을 씁니다.

## 번역 용어

닌텐도와 PlayStation의 한국어 표기를 따랐습니다: HOME 메뉴, Joy-Con, 방향 버튼, L 스틱·R 스틱, TV 모드, 터치스크린, 전면·후면 터치, 트로피, 저장 데이터, 펌웨어.

## 라이선스와 출처

- Vita3K와 Vita3K-nx는 GPLv2입니다. 이 포크에서 더한 코드와 번역도 같은 라이선스를 따릅니다.
- 원본: [Vita3K/Vita3K](https://github.com/Vita3K/Vita3K), [NaGaa95/Vita3K-nx](https://github.com/NaGaa95/Vita3K-nx)
- 빌드 결과물의 `BUILD_INFO.txt`에 빌드한 커밋과 Mesa 커밋, 파일의 SHA-256이 적혀 있습니다.

---

아래는 원본 README입니다.

# Vita3K

[![C/C++ CI](https://github.com/Vita3K/Vita3K/actions/workflows/c-cpp.yml/badge.svg)](https://github.com/Vita3K/Vita3K/actions/workflows/c-cpp.yml)
[![Release](https://img.shields.io/github/v/release/Vita3K/Vita3K-builds?include_prereleases)](https://github.com/Vita3K/Vita3K/releases)
[![Vita3K discord server](https://img.shields.io/discord/408916678911459329?color=5865F2&label=Vita3K%20&logo=discord&logoColor=white)](https://discord.gg/6aGwQzh)

## Introduction

Vita3K is an experimental PlayStation Vita emulator for Windows, Linux, macOS and Android.

* [Website](https://vita3k.org/) (information for users)
* [Wiki](https://github.com/Vita3K/Vita3K/wiki) (information for developers)
* [Discord server](https://discord.gg/MaWhJVH) (recommended)

## Nintendo Switch and Switch 2

This fork runs Vita3K on the Nintendo Switch and the Nintendo Switch 2 (kaiHEN). Each release carries both builds: `Vita3K.nro` for the Switch and `Vita3K-NX2.nro` for the Switch 2, to put in `sdmc:/switch/vita3k/`.

## Compatibility

The emulator currently runs most homebrew programs and commercial games.

- [Homebrew compatibility page](https://github.com/Vita3K/homebrew-compatibility)
- [Commercial compatibility page](https://vita3k.org/compatibility)

## Gallery

|               **Persona 4 Golden** by Atlus                   |                     **A Rose in the Twilight** by Nippon Ichi Software                         |
| :-----------------------------------------------------------: | :--------------------------------------------------------------------------------------------: |
| ![Persona 4 Golden screenshot](./_readme/screenshots/P4G.png) | ![A Rose in the Twilight screenshot](./_readme/screenshots/A%20Rose%20in%20the%20Twilight.png) |

|                  **Alone with You** by Benjamin Rivers                     |                 **VA-11 HALL-A** by Sukeban Games                    |
| :------------------------------------------------------------------------: | :------------------------------------------------------------------: |
| ![Alone with You screenshot](./_readme/screenshots/Alone%20With%20You.png) | ![VA-11 HALL-A screenshot](./_readme/screenshots/VA-11%20HALL-A.png) |

|              **Fruit Ninja** by Halfbrick Studios                  |                **Jetpack Joyride** by Halfbrick Studios                    |
| :----------------------------------------------------------------: | :------------------------------------------------------------------------: |
| ![Fruit Ninja Screenshot](./_readme/screenshots/Fruit%20Ninja.png) | ![Jetpack Joyride Screenshot](./_readme/screenshots/Jetpack%20Joyride.png) |

## License

Vita3K is licensed under the **GPLv2** license. This is largely dictated by external dependencies, most notably Unicorn.

## Downloads

You can download the latest builds from [here](https://github.com/Vita3K/Vita3K/releases/tag/continuous).

* Windows
  * Requirements:
    * [Microsoft Visual C++ 2015-2022 Redistributable](https://aka.ms/vs/17/release/vc_redist.x64.exe)
* Linux
  * Arch based:
    * [vita3k-bin](https://aur.archlinux.org/packages/vita3k-bin)<sup><small>AUR</small></sup>
    * [vita3k-git](https://aur.archlinux.org/packages/vita3k-git)<sup><small>AUR</small></sup>
  * Requirements:
    * xdg-desktop-portal
    * OpenGL or Vulkan runtime libraries
* Android
    * [Adreno drivers](https://github.com/K11MCH1/AdrenoToolsDrivers/releases/)
* Others
  * [Download Artifact](https://github.com/Vita3K/Vita3K/actions?query=event%3Apush+is%3Asuccess+branch%3Amaster)
  * [Old builds](https://github.com/Vita3K/Vita3K-builds/releases)

## Building

Please see [`building.md`](./building.md).

## Running
Check our [quickstart guide](https://vita3k.org/quickstart) to make sure your computer meets the minimum requirements to run Vita3K.  
Don't forget to have your graphics driver up to date and to install the [Visual C++ 2015-2022 Redistributable](https://aka.ms/vs/17/release/VC_redist.x64.exe) if you are a Windows user.  

## Bugs and issues
The project is in an early stage, so please be mindful when opening new issues. Expect crashes, glitches, low compatibility and poor performance.

## Thanks
Thanks go out to people who offered advice or otherwise made this project possible, such as Davee, korruptor, Rinnegatamante, ScHlAuChi, Simon Kilroy, TheFlow, xerpi, xyz, Yifan Lu and many others.

## Donations
[![ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/vita3k)
<br>
Thank you to the supporters and to all those who support us on our [ko-fi](https://ko-fi.com/vita3K).
* Among them, those who subscribed to the Nibble Tier and upper: **j0hnnybrav0, Mored4u, TacoOblivion, Undeadbob and uplush**

## Note
The purpose of this emulator is not to enable illegal activity. You can dump games from a Vita by using [NoNpDrm](https://github.com/TheOfficialFloW/NoNpDrm) or [FAGDec](https://github.com/CelesteBlue-dev/PSVita-RE-tools/tree/master/FAGDec/build). You can get homebrew programs from [VitaDB](https://www.rinnegatamante.eu/vitadb/#/).

PlayStation, PlayStation Vita and PlayStation Network are all registered trademarks of Sony Interactive Entertainment Inc. This emulator is not related to or endorsed by Sony, or derived from confidential materials belonging to Sony.
