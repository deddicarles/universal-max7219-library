/* ==========================================
   DEMONSTRATION MAIN FILE
   Shows how to use the universal MAX7219 library
   ========================================== */

#include "max7219.h"

/* ==========================================
   STM8 VERSION (SDCC)
   ==========================================*/

#ifdef __SDCC
/* STM8 specific clock/init - adjust for your setup */
void clock_stm8_init(void) {
    /* Set CPU clock to 16 MHz */
    /* CLK_HSICmd(ENABLE); */
    /* while (!CLK_GetFlagStatus(CLK_FLAG_HSIRDY)); */
    /* CLK_PCKENR1 = 0x00; */  /* Peripheral clock gating */
    /* CLK_CKDIVR = 0x00; */    /* HCLK = SYSCLK */
}

/* Main for STM8 with SDCC */
int main_stm8(void) {
    clock_stm8_init();
    max7219_init();  /* Init 1 display, medium intensity */
    
    /* Print "1234" on 4-digit display */
    max7219_print_int(1234, 4, false);
    
    /* Or print string with decimal points */
    /* uint8_t points = 0b0010; */  /* point on 2nd from right */
    /* max7219_print_string("12.3", points); */
    
    /* Float example */
    /* max7219_print_float(3.14159, 6, 2); */
    
    while (1) {
        /* Endless loop - typical for embedded */
    }
    return 0;
}
#endif

/* ==========================================
   STM32 VERSION (HAL/GCC)
   ==========================================*/

#ifdef __GNUC__  /* or __ARMCC_VERSION for Keil */
#include "stm32f1xx_hal.h"
extern SPI_HandleTypeDef hspi1;  /* Should be defined in main.c from CubeMX */

void system_clock_config(void) {
    /* System clock config from CubeMX */
    /* RCC_OscInitTypeDef OscInit = {0}; */
    /* ... */
}

int main_stm32(void) {
    HAL_Init();
    system_clock_config();
    
    /* MAX7219 init with SPI handle from CubeMX */
    max7219_stm32_init(&hspi1);
    max7219_init();  /* Init display */
    
    /* Print integer */
    max7219_print_int(-42, 4, false);  /* prints "-42" on 4 digits (with leading space) */
    
    /* Print float */
    max7219_print_float(2.71828, 6, 3);  /* prints "2.718" on 6 digits */
    
    /* Print string with points */
    /* uint8_t pts = 0b0100; */  /* point on 3rd from right */
    /* max7219_print_string("HELLO", pts); */
    
    while (1) {
        /* Infinite loop */
    }
    return 0;
}
#endif

/* ==========================================
   GENERIC/UNIVERSAL MAIN (if no specific defines)
   ==========================================*/

#ifndef __SDCC
#ifndef __GNUC__

/* Generic main - for other compilers or simulation */
int main_universal(void) {
    /* User must configure hardware manually */
    /* max7219_init(); */
    
    /* Example usage */
    /* max7219_print_int(42, 4, true); */
    /* max7219_print_string("8888", 0); */
    
    while (1) {
        /* Loop */
    }
    return 0;
}
#endif
#endif

/* ==========================================
   END OF FILE
   ==========================================*/
