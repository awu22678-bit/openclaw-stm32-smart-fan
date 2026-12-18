#include "ws2812.h"
#include "./SYSTEM/delay/delay.h"

uint8_t pixelBuffer[PIXEL_NUM][24] ;

// 定义 HAL 库需要的 SPI 和 DMA 句柄
SPI_HandleTypeDef hspi1;
DMA_HandleTypeDef hdma_spi1_tx;

void ws281x_init(void)
{
    // 1. 使能时钟 (GPIOA, SPI1, DMA1)
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_SPI1_CLK_ENABLE();
    __HAL_RCC_DMA1_CLK_ENABLE();

    // 2. 初始化 PA7 (SPI1_MOSI 复用推挽输出)
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin = GPIO_PIN_7;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    // 3. 初始化 SPI1 (完全对照原逻辑：主模式, 8分频, 极性低, 相位2边缘)
    hspi1.Instance = SPI1;
    hspi1.Init.Mode = SPI_MODE_MASTER;
    hspi1.Init.Direction = SPI_DIRECTION_2LINES;
    hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
    hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;
    hspi1.Init.CLKPhase = SPI_PHASE_2EDGE;
    hspi1.Init.NSS = SPI_NSS_SOFT;
    hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_8;
    hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
    hspi1.Init.TIMode = SPI_TIMODE_DISABLE;
    hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
    hspi1.Init.CRCPolynomial = 7;
    HAL_SPI_Init(&hspi1);

    // 4. 初始化 DMA (DMA1_Channel3 对应 SPI1_TX)
    hdma_spi1_tx.Instance = DMA1_Channel3;
    hdma_spi1_tx.Init.Direction = DMA_MEMORY_TO_PERIPH;
    hdma_spi1_tx.Init.PeriphInc = DMA_PINC_DISABLE;
    hdma_spi1_tx.Init.MemInc = DMA_MINC_ENABLE;
    hdma_spi1_tx.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
    hdma_spi1_tx.Init.MemDataAlignment = DMA_MDATAALIGN_BYTE;
    hdma_spi1_tx.Init.Mode = DMA_NORMAL;
    hdma_spi1_tx.Init.Priority = DMA_PRIORITY_MEDIUM;
    HAL_DMA_Init(&hdma_spi1_tx);

    // 将 DMA 句柄链接到 SPI
    __HAL_LINKDMA(&hspi1, hdmatx, hdma_spi1_tx);
		HAL_NVIC_SetPriority(DMA1_Channel3_IRQn, 1, 0);
    HAL_NVIC_EnableIRQ(DMA1_Channel3_IRQn);
    ws281x_closeAll();  //关闭全部的灯
    delay_ms(100);      //关闭全部的灯需要一定的时间  
}

void ws281x_show(void)
{
    // 【HAL库核心安全锁】：确保上一次 DMA 传输已经结束
    while (HAL_SPI_GetState(&hspi1) != HAL_SPI_STATE_READY);
    
    // 开启 DMA 传输，把显存数组送往 PA7
    HAL_SPI_Transmit_DMA(&hspi1, (uint8_t *)pixelBuffer, PIXEL_NUM * 24);
}

void ws281x_closeAll(void)
{
    uint16_t i;
    uint8_t j;
    for(i = 0; i < PIXEL_NUM; ++i)
    {
        for(j = 0; j < 24; ++j)
        {
            pixelBuffer[i][j] = WS_LOW;
        }
    }
    ws281x_show(); 
}

uint32_t ws281x_color(uint8_t red, uint8_t green, uint8_t blue)
{
    return green << 16 | red << 8 | blue;
}

void ws281x_setPixelColor(uint16_t n ,uint32_t GRBcolor)
{
    uint8_t i;
    if(n < PIXEL_NUM)
    {
        for(i = 0; i < 24; ++i)
        {
            pixelBuffer[n][i] = (((GRBcolor << i) & 0X800000) ? WS_HIGH : WS_LOW);
        }
    }
}

void ws281x_setPixelRGB(uint16_t n ,uint8_t red, uint8_t green, uint8_t blue)
{
    uint8_t i;
    if(n < PIXEL_NUM)
    {
        for(i = 0; i < 24; ++i)
        {
            pixelBuffer[n][i] = (((ws281x_color(red,green,blue) << i) & 0X800000) ? WS_HIGH : WS_LOW);
        }
    }
}

uint32_t ws281x_wheel(uint8_t wheelPos) {
    wheelPos = 255 - wheelPos;
    if(wheelPos < 85) {
        return ws281x_color(255 - wheelPos * 3, 0, wheelPos * 3);
    }
    if(wheelPos < 170) {
        wheelPos -= 85;
        return ws281x_color(0, wheelPos * 3, 255 - wheelPos * 3);
    }
    wheelPos -= 170;
    return ws281x_color(wheelPos * 3, 255 - wheelPos * 3, 0);
}

void ws281x_colorWipe(uint32_t c, uint8_t wait) {
    for(uint16_t i=0; i<PIXEL_NUM; i++) {
        ws281x_setPixelColor(i, c);
        ws281x_show();
        delay_ms(wait);
    }
}

void ws281x_rainbow(uint8_t wait) {
    uint16_t i, j;
    for(j=0; j<256; j++) {
        for(i=0; i<PIXEL_NUM; i++) {
            ws281x_setPixelColor(i, ws281x_wheel((i+j) & 255));
        }
        ws281x_show();
        delay_ms(wait);
    }
}

void ws281x_rainbowCycle(uint8_t wait) {
    uint16_t i, j;
    for(j=0; j<256*5; j++) { 
        for(i=0; i< PIXEL_NUM; i++) {
            ws281x_setPixelColor(i,ws281x_wheel(((i * 256 / PIXEL_NUM) + j) & 255));
        }
        ws281x_show();
        delay_ms(wait);
    }
}

void ws281x_theaterChase(uint32_t c, uint8_t wait) {
    for (int j=0; j<10; j++) {  
        for (int q=0; q < 3; q++) {
            for (uint16_t i=0; i < PIXEL_NUM; i=i+3) {
                ws281x_setPixelColor(i+q, c);    
            }
            ws281x_show();
            delay_ms(wait);
            for (uint16_t i=0; i < PIXEL_NUM; i=i+3) {
                ws281x_setPixelColor(i+q, 0);        
            }
        }
    }
}

void ws281x_theaterChaseRainbow(uint8_t wait) {
    for (int j=0; j < 256; j++) {     
        for (int q=0; q < 3; q++) {
            for (uint16_t i=0; i < PIXEL_NUM; i=i+3) {
                ws281x_setPixelColor(i+q, ws281x_wheel( (i+j) % 255));    
            }
            ws281x_show();
            delay_ms(wait);
            for (uint16_t i=0; i < PIXEL_NUM; i=i+3) {
                ws281x_setPixelColor(i+q, 0);        
            }
        }
    }
}
// ??======== 【新增：DMA 中断服务函数（当数据发完时自动调用解锁）】 ========??
void DMA1_Channel3_IRQHandler(void)
{
    HAL_DMA_IRQHandler(&hdma_spi1_tx);
}

// ??======================================================================??
