/* ==========================================
   STM32 SPECIFIC IMPLEMENTATION
   For HAL library (CubeIDE/CubeMX) and other GCC-based compilers
   ========================================== */

#include "max7219.h"
#include "main.h"   /* User main header with SPI/ADC/UART defines */
#include "stm32f1xx_hal.h"  /* Adjust for your STM32 series */

/* Private variables */
SPI_HandleTypeDef *hspi;  /* Pointer to SPI handle */

/* Chip Select control */
void max7219_hw_cs_low(void) {
    HAL_GPIO_WritePin(MAX7219_CS_PORT, MAX7219_CS_PIN, GPIO_PIN_RESET);
}

void max7219_hw_cs_high(void) {
    HAL_GPIO_WritePin(MAX7219_CS_PORT, MAX7219_CS_PIN, GPIO_PIN_SET);
}

/* SPI write byte using HAL */
void max7219_hw_write(uint8_t byte) {
    uint8_t tx_buf[1] = {byte};
    HAL_SPI_Transmit(hspi, tx_buf, 1, 10);
}

/* Initialize SPI and GPIO for MAX7219 */
void max7219_stm32_init(SPI_HandleTypeDef *hspi_handle) {
    hspi = hspi_handle;
    
    /* CS pin should be initialized in main, but ensure it's output */
    /* Example: */
    /* GPIO_InitTypeDef GPIO_InitStruct = {0}; */
    /* __HAL_RCC_GPIOA_CLK_ENABLE(); */
    /* GPIO_InitStruct.Pin = MAX7219_CS_PIN; */
    /* GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP; */
    /* GPIO_InitStruct.Pull = GPIO_NOPULL; */
    /* GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH; */
    /* HAL_GPIO_Init(MAX7219_CS_PORT, &GPIO_InitStruct); */
    
    /* SPI already initialized in CubeMX, just ensure it's enabled */
    /* __HAL_SPI_ENABLE(hspi); */
}

/* Simple software CS + SPI write for systems without HAL SPI */
void max7219_sw_stm32_write(uint8_t addr, uint8_t data) {
    /* Bit-bang SPI on GPIO pins */
    /* CLK, DIN pins configured as output */
    /* CS = LOW */
    /* Shift out 8 bits MSB first on DIN with CLK pulses */
    /* CS = HIGH */
    
    /* Example for STM32F103 with PB5=CLK, PB4=DIN, PA4=CS */
    /* uint8_t i; */
    /* GPIO_WriteLow(GPIOB, GPIO_PIN_4); */  /* CS low */
    /* for (i = 0; i < 8; i++) { */
    /*     if (addr & 0x80) GPIO_SetBits(GPIOB, GPIO_PIN_5); */  /* DIN */
    /*     else GPIO_ResetBits(GPIOB, GPIO_PIN_5); */
    /*     /* CLK pulse */
    /*     GPIO_SetBits(GPIOB, GPIO_PIN_5); */  /* CLK high */
    /*     GPIO_ResetBits(GPIOB, GPIO_PIN_5); */  /* CLK low */
    /*     addr <<= 1; */
    /* } */
    /* GPIO_WriteHigh(GPIOB, GPIO_PIN_4); */  /* CS high */
}