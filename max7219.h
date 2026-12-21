#ifndef MAX7219_H
#define MAX7219_H

#include <stdint.h>
#include <stddef.h>

/* ==========================================
   CONFIGURATION SECTION
   Edit these defines for your specific setup
   ========================================== */

/* Number of MAX7219 daisy-chained modules */
#ifndef MAX7219_NUM_DISPLAYS
#define MAX7219_NUM_DISPLAYS 1  /* 1 module = 4 digits, 2 = 8 digits, etc. */
#endif

/* Select SPI method: 1 = hardware SPI, 0 = bit-banged GPIO */
#ifndef MAX7219_USE_HARDWARE_SPI
#define MAX7219_USE_HARDWARE_SPI 1
#endif

/* Chip Select (CS) pin definition */
#ifndef MAX7219_CS_PORT
#define MAX7219_CS_PORT GPIOA  /* Change to your GPIO port */
#endif

#ifndef MAX7219_CS_PIN
#define MAX7219_CS_PIN GPIO_PIN_4  /* Change to your GPIO pin */
#endif

/* ==========================================
   PUBLIC API DECLARATIONS
   ========================================== */

/* Initialize MAX7219 displays */
void max7219_init(void);

/* Set display intensity (0-15, 15 = brightest) */
void max7219_set_intensity(uint8_t intensity);

/* Clear all display digits (blank) */
void max7219_clear(void);

/* Turn display on */
void max7219_on(void);

/* Turn display off */
void max7219_off(void);

/* Print a single digit at position (1-indexed from left) */
void max7219_print_digit(uint8_t position, uint8_t digit, bool point);

/* Print null-terminated string */
/* point_mask: bit i = 1 means decimal point on digit i (0=rightmost) */
void max7219_print_string(const char *str, uint8_t point_mask);

/* Print integer number */
void max7219_print_int(int num, uint8_t digits, bool leading_zeros);

/* Print float number */
/* digits: total digits including decimal point */
/* decimals: number of decimal places (0-4) */
void max7219_print_float(float num, uint8_t digits, uint8_t decimals);

/* ==========================================
   INTERNAL REGISTER DEFINITIONS
   (Do not modify normally)
   ========================================== */

/* MAX7219 register addresses */
#define MAX7219_REG_DECODE_MODE   0x09
#define MAX7219_REG_INTENSITY     0x0A
#define MAX7219_REG_SCAN_LIMIT    0x0B
#define MAX7219_REG_SHUTDOWN      0x0C
#define MAX7219_REG_DISPLAY_TEST  0x0F

/* Register command values */
#define MAX7219_DECODE_MODE_NO_DECODE   0x00
#define MAX7219_DECODE_MODE_ALL_DIGITS 0xFF

#define MAX7219_INTENSITY_LEVEL_MASK    0x0F
#define MAX7219_SCAN_LIMIT_4DIG         0x03  /* 4 digits visible */
#define MAX7219_SCAN_LIMIT_8DIG         0x07  /* 8 digits visible */
#define MAX7219_SCAN_LIMIT_16DIG        0x0F

#define MAX7219_SHUTDOWN_NORMAL 0x01
#define MAX7219_SHUTDOWN_OFF    0x00
#define MAX7219_DISPLAY_TEST_OFF  0x00
#define MAX7219_DISPLAY_TEST_ON   0x01

/* ==========================================
   FONT TABLE (7-segment, common cathode)
   Bit order: dp=bit7, a=bit6, b=bit5, c=bit4, d=bit3, e=bit2, f=bit1, g=bit0
   ========================================== */

/* Standard 7-segment font digits 0-9 */
extern const uint8_t max7219_font_digits[10];

/* Hex letters A-F */
extern const uint8_t max7219_font_letters[16];

/* Special characters */
extern const uint8_t max7219_font_blank;

/* ==========================================
   INTERNAL FUNCTIONS (platform-specific)
   ========================================== */

/* Write one byte to MAX7219 via SPI */
void max7219_hw_write(uint8_t byte);

/* Set chip select low */
void max7219_hw_cs_low(void);

/* Set chip select high */
void max7219_hw_cs_high(void);

/* ==========================================
   INLINE UTILITIES
   ========================================== */

/* Write register to MAX7219 (internal use) */
static inline void max7219_write_reg(uint8_t reg, uint8_t data) {
    max7219_hw_cs_low();
    max7219_hw_write(reg);
    max7219_hw_write(data);
    max7219_hw_cs_high();
}

/* Set intensity with automatic register write */
static inline void max7219_set_intensity_reg(uint8_t intensity) {
    max7219_write_reg(MAX7219_REG_INTENSITY, intensity & MAX7219_INTENSITY_LEVEL_MASK);
}

/* ---------------------------------------------------------------------------
   NOTE TO PORTERS:
   ---------------------------------------------------------------------------
   To port this library to a new platform:
   
   1. Implement these 3 functions in a platform-specific file (e.g., max7219_stm8.c
      or max7219_stm32.c):
   
      - void max7219_hw_write(uint8_t byte)   // SPI or GPIO bit-bang
      - void max7219_hw_cs_low(void)           // CS = 0
      - void max7219_hw_cs_high(void)          // CS = 1
   
   2. Include the platform file in your build (see max7219_stm8.c or
      max7219_stm32.c for examples)
   
   3. Ensure SPI configuration:
      - Hardware SPI: Initialize SPI peripheral at appropriate baud rate
        (MAX7219 max speed ~10 MHz, but 100 kHz-1 MHz is fine)
      - Bit-banged: Bit-bang MSB-first on GPIO pins
   
   4. CS pin must be GPIO push-pull output, initially high
   --------------------------------------------------------------------------- */
   
#endif /* MAX7219_H */
