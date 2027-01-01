# STM32F429I-DISC1 TFT LCD 예제

STM32F429I-DISC1의 온보드 LCD에 8색 가로 막대를 표시하는 프로젝트입니다. STM32는 **SPI5로 ILI9341을 설정**하고, **LTDC로 외부 SDRAM의 픽셀 데이터를 출력**합니다.

## 1. 사용된 하드웨어

| 구성품 | 사양 및 역할 |
| --- | --- |
| 개발 보드 | STM32F429I-DISC1 |
| MCU | STM32F429ZITx, Cortex-M4, 시스템 클럭 180 MHz |
| TFT LCD | ILI9341 컨트롤러, 240 × 320 픽셀, RGB565 |
| 외부 SDRAM | IS42S16400J-7TL, 8 MiB, FMC SDRAM Bank 2, 16비트 데이터 버스 |
| 터치 컨트롤러 | STMPE811, I2C3 연결. 색상 막대 예제에서는 사용하지 않음 |
| 펌웨어 다운로드 | 보드 내장 ST-LINK와 데이터 통신용 USB 케이블 |

온보드 LCD와 SDRAM을 사용하므로 별도 배선이 필요하지 않습니다.

## 2. 프로젝트 설정 방법

### 2.1 개발 환경

- Git, CMake 3.22 이상, Ninja
- Arm GNU Toolchain (`arm-none-eabi-gcc`, `arm-none-eabi-g++`, C11 및 C++20 지원)
- STM32CubeProgrammer 또는 ST-LINK를 지원하는 디버거
- 주변장치 설정을 변경할 경우 STM32CubeMX와 STM32Cube FW_F4 V1.28.3

저장소에 CubeMX 생성 코드가 포함되어 있어 바로 빌드할 수 있습니다. 설정을 확인하거나 변경하려면 [F429ZI_DISC_test.ioc](F429ZI_DISC_test.ioc)를 엽니다.

### 2.2 소스 및 서브모듈 가져오기

ILI9341과 STMPE811 드라이버는 Git 서브모듈입니다. 처음 내려받을 때는 두 드라이버를 함께 가져옵니다.

```sh
git clone --recurse-submodules https://github.com/MainForm/F429ZI_DISC1_TFT_LCD.git
cd F429ZI_DISC1_TFT_LCD
```

이미 저장소를 복제했다면 프로젝트 루트에서 다음 명령으로 서브모듈을 준비합니다.

```sh
git submodule update --init --recursive
```

### 2.3 빌드 및 보드 실행

CMake, Ninja, Arm GNU Toolchain이 PATH에 등록된 터미널에서 실행합니다.

```sh
cmake --preset Debug
cmake --build --preset Debug
```

1. 보드의 ST-LINK USB 단자를 PC에 연결합니다.
2. STM32CubeProgrammer에서 ST-LINK와 SWD를 선택하고 보드에 연결합니다.
3. `build/Debug/F429ZI_DISC1_TFT_LCD.elf`를 열어 다운로드한 뒤 보드를 리셋합니다.
4. LCD에 [예상 화면](#43-예상-화면)과 같은 색상 순서가 나타나는지 확인합니다.

[CMakeLists.txt](CMakeLists.txt)에서 프로젝트 루트 폴더 이름을 실행 파일 이름으로 사용합니다. 폴더명을 변경했다면 ELF 파일명도 달라집니다. Release 빌드는 두 명령의 `Debug`를 모두 `Release`로 바꾸면 됩니다.

### 2.4 주요 주변장치 설정

| 주변장치 | 현재 설정 | 소스 |
| --- | --- | --- |
| SPI5 | Master, 8비트, Mode 0, MSB 우선, 분주비 32, 소프트웨어 NSS | [spi.c](Core/Src/spi.c) |
| FMC | SDRAM Bank 2, 12행 주소 비트, 8열 주소 비트, 내부 뱅크 4개, SDCLK = HCLK / 2 | [fmc.c](Core/Src/fmc.c) |
| LTDC | 픽셀 클럭 6 MHz, 레이어 0, RGB565, 시작 주소 `0xD0000000` | [ltdc.c](Core/Src/ltdc.c) |
| FreeRTOS | CMSIS-RTOS API를 사용해 기본 태스크 `StartDefaultTask` 실행 | [freertos.c](Core/Src/freertos.c) |

LTDC의 수평 단위는 픽셀 클럭이고 수직 단위는 라인입니다. 아래 표는 [ltdc.c](Core/Src/ltdc.c)의 누적 설정값을 실제 구간 길이로 환산한 결과입니다.

| 방향 | Sync | Back Porch | 표시 영역 | Front Porch | 합계 |
| --- | ---: | ---: | ---: | ---: | ---: |
| 수평 | 10 | 20 | 240 | 10 | 280 |
| 수직 | 2 | 2 | 320 | 4 | 328 |

한 프레임에는 표시 영역 밖의 동기화 구간까지 포함됩니다. 설정값으로 계산한 LTDC 출력 주파수는 `6,000,000 / (280 × 328) ≈ 65.3 Hz`입니다.

## 3. 사용된 디바이스 드라이버

| 드라이버 | 역할 |
| --- | --- |
| [IS42S16400J-7TL](Drivers/SDRAM) | FMC를 통해 SDRAM 초기화 명령을 전송하고 리프레시 카운터를 설정합니다. |
| [ILI9341](Drivers/ILI9341) | SPI5로 LCD 레지스터를 설정하고 프레임 버퍼에 사각형, 문자 등을 그리는 API를 제공합니다. |
| [STMPE811](Drivers/STMPE811) | 터치 컨트롤러 드라이버입니다. 빌드에 포함되며 현재 예제에서는 초기화하거나 터치 입력을 읽지 않습니다. |
| [STM32F4 HAL](Drivers/STM32F4xx_HAL_Driver) | SPI, GPIO, FMC, LTDC 등 MCU 주변장치를 제어합니다. |

### LCD 제어와 화면 출력 경로

```mermaid
flowchart LR
    A["StartDefaultTask"] -->|"LCD 설정"| B["SPI5 + GPIO"]
    B -->|"명령 및 파라미터"| C["ILI9341"]
    A -->|"drawRectangle()"| D["외부 SDRAM의 프레임 버퍼"]
    D -->|"FMC를 통해 픽셀 읽기"| E["LTDC 레이어 0"]
    E -->|"RGB565, DOTCLK, HSYNC, VSYNC, DE"| C
    C --> F["240 × 320 TFT LCD"]
```

[ILI9341.cpp](Drivers/ILI9341/Src/ILI9341.cpp)의 `writeCommand()`와 `writeData()`는 각각 D/CX 핀을 Low와 High로 설정해 명령과 파라미터를 구분합니다. LCD 초기화 이후에는 LTDC가 프레임 버퍼를 반복해서 읽어 RGB 신호를 출력합니다.

## 4. 예제 코드 설명

[main.c](Core/Src/main.c)에서 주변장치를 초기화하고 FreeRTOS 스케줄러를 시작합니다. 화면을 그리는 코드는 [App/Src/MainTask.cpp](App/Src/MainTask.cpp)의 `StartDefaultTask()`에 있습니다.

### 4.1 SDRAM과 LCD 초기화

```cpp
BSP_SDRAM_IS42S16400J_7TL_Init(&hsdram1, REFRESH_COUNT);

lcd.initalize(
    reinterpret_cast<uint16_t*>(
        hltdc.LayerCfg[0].FBStartAdress
    )
);
```

SDRAM 초기화 후 LTDC 레이어 0의 시작 주소를 LCD 드라이버에 전달합니다. 드라이버의 `FrameBuffer` 객체와 LTDC가 같은 메모리를 사용하므로 그린 화면을 별도로 복사할 필요가 없습니다.

RGB565는 픽셀 하나를 16비트로 저장합니다. 한 화면에 필요한 메모리는 **240 × 320 × 2 = 153,600바이트(150 KiB)**입니다.

### 4.2 색상 막대 그리기

먼저 화면 전체를 빨간색으로 채웁니다. 이어서 `colors` 배열에 정의한 8가지 색으로 화면을 위에서부터 덮어씁니다.

```cpp
int sizeColors = sizeof(colors) / sizeof(colors[0]);

for (int iy = 0; iy < sizeColors; iy++) {
    lcd.drawRectangle(
        0, iy * (lcd.LCD_HEIGHT / sizeColors),
        lcd.LCD_WIDTH, lcd.LCD_HEIGHT / sizeColors,
        colors[iy]
    );
}
```

`drawRectangle(x, y, width, height, color)`는 시작 좌표부터 지정한 크기만큼 색을 채웁니다. 막대 하나의 높이는 `320 / 8 = 40`픽셀입니다. 예를 들어 세 번째 막대는 `iy = 2`이므로 좌표 `(0, 80)`에서 시작해 240 × 40 영역을 파란색으로 채웁니다.

[FrameBuffer.cpp](Drivers/ILI9341/Src/FrameBuffer.cpp)의 `drawRectangle()`은 CPU가 `setPixel()`을 반복 호출해 픽셀을 기록합니다. 이 예제의 사각형 그리기에는 DMA2D를 사용하지 않습니다.

### 4.3 예상 화면

| 위에서부터 | Y 좌표 | 색상 | RGB565 |
| ---: | ---: | --- | --- |
| 1 | 0–39 | 빨강 | `0xF800` |
| 2 | 40–79 | 초록 | `0x07E0` |
| 3 | 80–119 | 파랑 | `0x001F` |
| 4 | 120–159 | 노랑 | `0xFFE0` |
| 5 | 160–199 | 자홍 | `0xF81F` |
| 6 | 200–239 | 청록 | `0x07FF` |
| 7 | 240–279 | 흰색 | `0xFFFF` |
| 8 | 280–319 | 검정 | `0x0000` |

색상 막대는 한 번만 그립니다. 이후 기본 태스크는 무한 루프에서 `osDelay(33)`을 반복하고, LTDC는 계속 같은 프레임 버퍼를 읽습니다. 따라서 이 지연 시간은 LCD의 화면 주사율을 결정하지 않습니다.
