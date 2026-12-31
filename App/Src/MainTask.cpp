#include "main.h"

// peripheral headers
#include "adc.h"
#include "fmc.h"
#include "gpio.h"
#include "spi.h"
#include "ltdc.h"
#include "dma2d.h"
#include "usart.h"
#include "i2c.h"

// TFT_LCD Headers
#include "ILI9341.hpp"
#include "font/fonts.hpp"

// External SDRAM Header
#include "IS42S16400J_7TL.h"

// FreeRTOS Header
#include "cmsis_os.h"

// Standard Headers
#include <cstdint>
#include <cstdio>
#include <stdint.h>
#include <string.h>

TFT_LCD::ILI9341 lcd(
    TFT_LCD::ILI9341_Config{
        .hspi = &hspi5,
        .CS = {CSX_GPIO_Port,CSX_Pin},              // CS
        .WR = {WRX_DCX_GPIO_Port,WRX_DCX_Pin},      // WR
        .RD = {RDX_GPIO_Port,RDX_Pin},              // RD
        .hltdc = &hltdc,
        .hdma2d = &hdma2d,
        .delayMs = [](uint32_t ms) { osDelay(ms); }
    }
);

extern "C"
void StartDefaultTask(void const * argument){

    // SDRAM 초기화
    BSP_SDRAM_IS42S16400J_7TL_Init(&hsdram1, REFRESH_COUNT);

    // LCD 초기화
    // STM32CubeMX에서 LTDC 레이어 0에 설정한 주소를 첫 FrameBuffer로 사용한다.
    lcd.initalize(
        reinterpret_cast<uint16_t*>(
            hltdc.LayerCfg[0].FBStartAdress
        )
    );

    lcd.drawRectangle(0, 0, lcd.LCD_WIDTH, lcd.LCD_HEIGHT, TFT_LCD::Pixel(0xFF,0,0));

    // Colorbar 색 순서
    TFT_LCD::Pixel colors[] = {
        TFT_LCD::Pixel(0xFF,0x00,0x00), // 빨강,
        TFT_LCD::Pixel(0x00,0xFF,0x00), // 초록,
        TFT_LCD::Pixel(0x00,0x00,0xFF), // 파랑,
        TFT_LCD::Pixel(0xFF,0xFF,0x00), // 노랑,
        TFT_LCD::Pixel(0xFF,0x00,0xFF), // 보라,
        TFT_LCD::Pixel(0x00,0xFF,0xFF), // 청록,
        TFT_LCD::Pixel(0xFF,0xFF,0xFF), // 하양
        TFT_LCD::Pixel(0x00,0x00,0x00)  // 검정
    };

    int sizeColors = sizeof(colors) / sizeof(colors[0]);

    for(int iy = 0; iy < sizeColors; iy++){
        lcd.drawRectangle(0, iy * (lcd.LCD_HEIGHT / sizeColors), lcd.LCD_WIDTH, (lcd.LCD_HEIGHT / sizeColors), colors[iy]);
    }

    for(;;){
        osDelay(33);
    }
}