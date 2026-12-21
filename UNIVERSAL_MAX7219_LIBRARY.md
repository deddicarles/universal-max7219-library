# Universal MAX7219 7-Segment Library for STM8 & STM32

## Library Design Philosophy

This library aims to provide a **single, consistent API** that works across:
- **STM8** (SDCC, Cosmic, IAR compilers)
- **STM32** (HAL, LL, bare-metal, various IDEs: CubeIDE, Keil, VS Code)
- **SPI modes** (hardware SPI or bit-banged GPIO)

### Key Design Principles

1. **Hardware Abstraction Layer (HAL)** - Minimal platform-specific code
2. **SPI Agnostic** - Works with hardware SPI or software bit-banging
3. **IDE-Neutral** - No dependency on specific framework headers
4. **Font Data Included** - Ready-to-use 7-segment font tables
5. **Configurable** - Number of digits, pin mapping, SPI instance

## API Specification

### Core Functions (Universal)

```c
// Initialize MAX7219 with specified parameters
// displays: number of daisy-chained modules (typically 1 for 4-digit)
void max7219_init(uint8_t displays, uint8_t intensity);

// Set display intensity (0-15, where 15 is brightest)
void max7219_set_intensity(uint8_t intensity);

// Clear all display digits
void max7219_clear(void);

// Turn display on/off
void max7219_on(void);
void max7219_off(void);

// Write raw data to MAX7219 register
// addr: register address (1-8 for digit positions, 0 for decode/intensity/etc.)
// data: 8-bit data to write
void max7219_write_register(uint8_t addr, uint8_t data);

// Print a single digit at specified position
// position: 1-indexed from left (1 = most left digit)
// digit: 0-9, or special characters
// point: true/false for decimal point
void max7219_print_digit(uint8_t position, uint8_t digit, bool point);

// Print string of digits
// str: null-terminated string (digits '0'-'9', 'A'-'F', '.-etc.)
// point_mask: bitmask for decimal points (bit 0 = rightmost digit)
void max7219_print_string(const char *str, uint8_t point_mask);

// Print integer number
// num: integer value
// digits: number of digits to display
// leading_zeros: true/false to show leading zeros
void max7219_print_int(int num, uint8_t digits, bool leading_zeros);

// Print float number
// num: float value
// digits: total digits including decimal point
// decimals: number of decimal places (0-4)
void max7219_print_float(float num, uint8_t digits, uint8_t decimals);
```

### Register Definitions (Universal)

```c
#define MAX7219_REG_DECODE_MODE   0x09
#define MAX7219_REG_INTENSITY     0x0A
#define MAX7219_REG_SCAN_LIMIT    0x0B
#define MAX7219_REG_SHUTDOWN      0x0C
#define MAX7219_REG_DISPLAY_TEST  0x0F

// Shorthand commands
#define MAX7219_DECODE_MODE       0x00  // No decode (use font table)
#define MAX7219_INTENSITY_MAX     0x0F
#define MAX7219_SCAN_LIMIT_8DIG   0x07  // 8 digits
#define MAX7219_SHUTDOWN_NORMAL   0x01
#define MAX7219_SHUTDOWN_OFF      0x00
#define MAX7219_DISPLAY_TEST_OFF  0x00
#define MAX7219_DISPLAY_TEST_ON   0x01
```

## Font Table (Universal - Included in Library)

```c
// 7-segment font data for common-cathode displays
// Each digit: 8 bits (a,b,c,d,e,f,g,dp)
// Bit order: a=bit7, b=bit6, c=bit5, d=bit4, e=bit3, f=bit2, g=bit1, dp=bit0
// OR (alternative convention): bit0=segment a, bit7=dp

// Standard font - bit 7=dp, bit 6=a, bit 5=b, bit 4=c, bit 3=d, bit 2=e, bit 1=f, bit 0=g
static const uint8_t font_table[] = {
    0x3F,  // 0 - all segments except dp
    0x06,  // 1 - segments b, c
    0x5B,  // 2 - a, b, d, e, g
    0x4F,  // 3 - a, b, c, d, g
    0x66,  // 4 - f, g, c, b
    0x6D,  // 5 - a, f, g, c, d
    0x7D,  // 6 - a, f, e, d, c, g
    0x07,  // 7 - a, b, c
    0x7F,  // 8 - all segments
    0x6F,  // 9 - a, b, c, d, f, g
    0x40,  // A - a, b, c, e, f, g
    0x77,  // b - c, d, e, f, g
    0x7C,  // C - a, d, e, g
    0x39,  // d - a, b, c, d, g, f
    0x5E,  // E - a, f, e, d, c, g
    0x5F,  // F - a, f, e, d, g
    0x00,  // blank / null
};
```

## Platform-Specific Implementation

### STM8 Implementation (SDCC example)

**File: `max7219_stm8.c`**

```c
#include <stdint.h>
#include <stddef.h>

// Platform-specific SPI write function
// This can use hardware SPI or bit-banged GPIO
static void spi_write_byte(uint8_t byte) {
#if defined(MAX7219_USE_HARDWARE_SPI)
    // Use hardware SPI - platform specific
    // Example for STM8S with SDCC:
    // SPI_DRB = byte;
    // while (!(SPI_SR & SPI_SR_TXE));
    // return SPI_DRB;
#else
    // Software bit-bang (MSB first)
    uint8_t i;
    for (i = 0; i < 8; i++) {
        // CLK low
        // if byte bit 7: DIN high else DIN low
        // CLK high
        byte <<= 1;
    }
#endif
}

// Chip select control
static void cs_low(void) { /* Platform specific: GPIO write 0 */ }
static void cs_high(void) { /* Platform specific: GPIO write 1 */ }

void max7219_hw_init(uint8_t displays, uint8_t intensity) {
    // Initialize SPI (hardware or software)
    // Set up chip select as push-pull output
    
    // Reset/disable display
    cs_low();
    spi_write_byte(MAX7219_REG_SHUTDOWN);  // scan-limit    
    spi_write_byte(0x00);                  // no display test
    cs_high();
    
    // Wake up display
    cs_low();
    spi_write_byte(MAX7219_REG_SCAN_LIMIT);  // scan-limit
    spi_write_byte(displays ? 7 : 0);        // 8 digits if 1+ display
    cs_high();
    
    // Set intensity
    cs_low();
    spi_write_byte(MAX7219_REG_INTENSITY);
    spi_write_byte(intensity);
    cs.high();
    
    // Set decode mode (no decode - use font table)
    cs_low();
    spi_write_byte(MAX7219_REG_DECODE_MODE);
    spi_write_byte(0x00);  // 0x00 = no decode, use our font table
    cs_high();
    
    // Clear display
    max7219_clear_hw();
    
    // Turn on display
    cs_low();
    spi_write_byte(MAX7219_REG_SHUTDOWN);
    spi_write_byte(MAX7219_SHUTDOWN_NORMAL);
    cs_high();
}
```

### STM32 Implementation (HAL example)

**File: `max7219_stm32.c`**

```c
#include "max7219.h"
#include "spi.h"  // HAL SPI handle

extern SPI_HandleTypeDef hspi1;  // or whatever SPI instance

void max7219_hw_init(uint8_t displays, uint8_t intensity) {
    // GPIO CS pin init (if not using hardware SS)
    // HAL_SPI_Init() called separately if using hardware SPI
    
    // Reset sequence
    HAL_GPIO_WritePin(MAX_CS_PORT, MAX_CS_PIN, GPIO_PIN_RESET);
    HAL_SPI_Transmit(&hspi1, (uint8_t[]){MAX7219_REG_SHUTDOWN, 0x00}, 2, 100);
    HAL_GPIO_WritePin(MAX_CS_PORT, MAX_CS_PIN, GPIO_PIN_SET);
    
    // Scan limit
    HAL_GPIO_WritePin(MAX_CS_PORT, MAX_CS_PIN, GPIO_PIN_RESET);
    HAL_SPI_Transmit(&hspi1, (uint8_t[]){MAX7219_REG_SCAN_LIMIT, displays ? 7 : 0}, 2, 100);
    HAL_GPIO_WritePin(MAX_CS_PORT, MAX_CS_PIN, GPIO_PIN_SET);
    
    // Intensity
    HAL_GPIO_WritePin(MAX_CS_PORT, MAX_CS_PIN, GPIO_PIN_RESET);
    HAL_SPI_Transmit(&hspi1, (uint8_t[]){MAX7219_REG_INTENSITY, intensity}, 2, 100);
    HAL_GPIO_WritePin(MAX_CS_PORT, MAX_CS_PIN, GPIO_PIN_SET);
    
    // Decode mode
    HAL_GPIO_WritePin(MAX_CS_PORT, MAX_CS_PIN, GPIO_PIN_RESET);
    HAL_SPI_Transmit(&hspi1, (uint8_t[]){MAX7219_REG_DECODE_MODE, 0x00}, 2, 100);
    HAL_GPIO_WritePin(MAX_CS_PORT, MAX_CS_PIN, GPIO_PIN_SET);
    
    // Clear and turn on
    max7219_clear();
    HAL_GPIO_WritePin(MAX_CS_PORT, MAX_CS_PIN, GPIO_PIN_RESET);
    HAL_SPI_Transmit(&hspi1, (uint8_t[]){MAX7219_REG_SHUTDOWN, 0x01}, 2, 100);
    HAL_GPIO_WritePin(MAX_CS_PORT, MAX_CS_PIN, GPIO_PIN_SET);
}

void max7219_write_register(uint8_t addr, uint8_t data) {
    uint8_t tx_buf[2] = {addr, data};
    HAL_GPIO_WritePin(MAX_CS_PORT, MAX_CS_PIN, GPIO_PIN_RESET);
    HAL_SPI_Transmit(&hspi1, tx_buf, 2, 100);
    HAL_GPIO_WritePin(MAX_CS_PORT, MAX_CS_PIN, GPIO_PIN_SET);
}
```

## Usage Examples

### STM8 with SDCC

```c
#include "max7219.h"

void main(void) {
    max7219_init(1, 5);  // 1 display, intensity 5
    max7219_print_string("1234", 0);  // no decimal points
    while (1) {
        // endless loop
    }
}
```

### STM32 with CubeIDE/HAL

```c
#include "max7219.h"

int main(void) {
    HAL_Init();
    SystemClock_Config();
    max7219_init(1, 5);  // 1 display, intensity 5
    max7219_print_int(42, 4, false);  // print "0042" on 4 digits
    while (1) {
        // endless loop
    }
}
```

### Cross-Platform Makefile Considerations

The library source files should be compiled differently per platform:

```makefile
# For STM8 with SDCC
stm8: CFLAGS += -mstm8
stm8: SRCS += max7219_stm8.c

# For STM32 with GCC/Keil
stm32: CFLAGS += -DSTM32
stm32: SRCS += max7219_stm32.c
```

## Library Structure (Proposed)

```
max7219_lib/
├── max7219.h          # Universal header - API declarations
├── max7219_font.c     # Font table implementation
├── max7219_core.c     # Core logic (SPI agnostic)
├── max7219_stm8.c     # STM8 platform implementation
├── max7219_stm32.c    # STM32 platform implementation
└── Makefile           # Platform-specific build configs
```

## Porting Guide

### From STM8 to STM32 (or vice versa)

1. **Change the included .c file** in your build
2. **Verify pin connections**:
   - MAX7219 CLK → MCU SPI CLK or bit-bang GPIO
   - MAX7219 DIN → MCU MOSI or bit-bang GPIO
   - MAX7219 CS → MCU GPIO (any available pin)
   - MAX7219 VCC → 3.3V or 5V (depends on module)
   - MAX7219 GND → GND

3. **Update SPI configuration**:
   - STM8: SPI baud rate prescaler, mode 0 or 3
   - STM32: SPI handle init, baud rate, clock polarity/phase

4. **Font table**: Same font data works for both (may need endianness swap depending on segment ordering)

## Why This Design Is Universal

1. **No framework dependencies** - pure C with minimal includes
2. **SPI agnostic** - works with HAL, LL, bare-metal, or bit-banging
3. **Same API** - function names and parameters identical across platforms
4. **Font data included** - no need to find external font files
5. **Configurable** - #define options at top of header for easy customization
6. **IDE neutral** - works with GCC, SDCC, Cosmic, IAR, Keil, MSVC

## Testing Notes

- First-time use: Verify `max7219_init()` works by checking all segments light up
- Decimal points: Set corresponding bit in `point_mask` parameter
- Multiple modules: Daisy-chain by connecting DOUT of first to DIN of second, set `displays` parameter accordingly
- Intensity: 0-15, typical values 3-7 for visible but not blinding
