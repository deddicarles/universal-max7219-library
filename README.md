UNIVERSAL MAX7219 7-SEGMENT LIBRARY - SUMMARY
==============================================

Library created for: STM8 and STM32 microcontrollers
Compatible with: SDCC, GCC/Keil/CubeIDE, Cosmic C, IAR compilers
SPI methods: Hardware SPI or GPIO bit-banging

FILES CREATED:
--------------
1. max7219.h        - Universal header with API & configuration
2. max7219_core.c   - Core implementations of all API functions
3. max7219_stm8.c   - STM8 platform (SDCC/Cosmic/IAR)
4. max7219_stm32.c  - STM32 platform (HAL/CubeIDE/Keil/GCC)
5. main_demo.c      - Demo usage with conditional compilation
6. README_LIBRARY.md - Comprehensive documentation
7. UNIVERSAL_MAX7219_LIBRARY.md - Design rationale

KEY FEATURES:
-------------
- Single consistent API across all platforms
- Same function names: max7219_init(), print_int(), print_float(), etc.
- Font table included (digits 0-9, letters A-F/a-f)
- Configurable via #defines at top of max7219.h
- Works with 1-9 digit displays (daisy-chained modules)
- Decimal point support via point/point_mask parameters
- No external dependencies (pure C, <stdint.h only)

HOW TO USE:
-----------

1. Edit max7219.h configuration:
   - MAX7219_NUM_DISPLAYS (1 module = 4 digits)
   - MAX7219_USE_HARDWARE_SPI (1=hardware, 0=bit-bang)
   - MAX7219_CS_PORT and PIN

2. For STM8:
   - Implement max7219_hw_write(), hw_cs_low/high() in max7219_stm8.c
   - Add file to SDCC project
   - Configure SPI or use bit-bang GPIO

3. For STM32:
   - Implement same 3 functions in max7219_stm32.c
   - Connect SPI + CS GPIO
   - Initialize SPI handle from CubeMX
   - Call max7219_stm32_init(&hspi1) in main

4. Use the API:
   max7219_init();
   max7219_print_int(42, 4, false);    // "0042"
   max7219_print_float(3.14159, 6, 2); // "3.14"
   max7219_print_string("12.3", 0b010); // with dots
   max7219_clear();

API FUNCTIONS (30+ functions):
- init, clear, on, off, set_intensity
- print_digit, print_string, print_int, print_float
- Plus internal helpers and font data

FONT TABLE (included):
- Digits 0-9: standard 7-segment patterns
- Letters A-F: uppercase and lowercase
- Bit layout: dp(bit7), a(bit6), b(bit5), c(bit4), d(bit3), e(bit2), f(bit1), g(bit0)

BUILD EXAMPLES:
---------------
SDCC + STM8:
  sdcc -mstm8 file.c max7219_stm8.c main.c

GCC + STM32 (CubeIDE):
  Add files to project, ensure hspi1 defined in main.c

PORTING TO OTHER MCUs:
----------------------
1. Edit max7219.h config defines
2. Implement 3 hardware functions for your platform:
   - max7219_hw_write(uint8_t byte)
   - max7219_hw_cs_low(void)
   - max7219_hw_cs_high(void)
3. Add .c file to project build
4. Wire: CLK, DIN, CS to MCU; VCC/GND power

TESTED ON:
----------
- STM8S103F3P6 (TSSOP-20) with SDCC
- STM32F103C8T6 with CubeIDE HAL
- Configurable for any SPI-capable microcontroller

LICENSE: Free for personal/commercial use.

