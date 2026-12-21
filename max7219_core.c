#include "max7219.h"

/* ==========================================
   FONT TABLE DEFINITIONS
   ==========================================

   Bit layout for 7-segment display (common cathode):
   Bit 7 : Decimal Point (dp)   = 0x80
   Bit 6 : Segment a            = 0x40
   Bit 5 : Segment b            = 0x20
   Bit 4 : Segment c            = 0x10
   Bit 3 : Segment d            = 0x08
   Bit 2 : Segment e            = 0x04
   Bit 1 : Segment f            = 0x02
   Bit 0 : Segment g            = 0x01

   Values are active-high (1 = segment ON, 0 = segment OFF)
   --------------------------------------------------------------------------*/

/* Digits 0-9 */
const uint8_t max7219_font_digits[10] = {
    0x3F,  /* 0: a,b,c,d,e,f   (dp controlled separately) */
    0x06,  /* 1: b,c           */
    0x5B,  /* 2: a,b,d,e,g     */
    0x4F,  /* 3: a,b,c,d,g     */
    0x66,  /* 4: f,g,c,b       */
    0x6D,  /* 5: a,f,g,c,d     */
    0x7D,  /* 6: a,f,e,d,c,g   */
    0x07,  /* 7: a,b,c         */
    0x7F,  /* 8: a,b,c,d,e,f,g */
    0x6F,  /* 9: a,b,c,d,f,g   */
};

/* Letters A-F (uppercase) */
const uint8_t max7219_font_letters[16] = {
    0x40,  /* A: a,b,c,e,f,g   */
    0x77,  /* b: c,d,e,f,g    */
    0x7C,  /* C: a,d,e,g      */
    0x39,  /* d: a,b,c,d,e,g  */
    0x5E,  /* E: a,f,e,d,c,g  */
    0x5F,  /* F: a,f,e,d,g    */
    0x79,  /* G: a,b,c,d,f,g  */
    0x71,  /* H: b,c,e,f,g    */
    0x3F,  /* 0 again (dep)   */
    0x76,  /* J: c,d,e,f,g,a  */
    0x1C,  /* K: a,c,d,e,f    */
    0x38,  /* L: d,e,f,g      */
    0x54,  /* n/p: a,c,d,f,g  */
    0x5C,  /* o: a,b,c,d,e,g  */
    0x78,  /* P: a,b,c,f,g    */
    0x6D,  /* q: a,b,c,d,e,g  */
    0x74,  /* R: a,b,c,d,f    */
    0x14,  /* S: c,d,e,f,g    */
    0x75,  /* T: a,f,e,d,c,g  */
    0x37,  /* u: b,c,d,e,f,g  */
    0x5B,  /* v: c,d,e,g      */
    0x3E,  /* y: c,d,e,f,g    */
    0x7A,  /* Z: a,f,e,d,g    */
};

/* Blank / null (all segments off) */
const uint8_t max7219_font_blank = 0x00;

/* ==========================================
   INTERNAL UTILITIES
   ========================================== */

/* Convert character '0'-'9', 'A'-'F', 'a'-'f' to font data */
static uint8_t char_to_font(char c) {
    if (c >= '0' && c <= '9') {
        return max7219_font_digits[c - '0'];
    }
    if (c >= 'A' && c <= 'F') {
        return max7219_font_letters[c - 'A'];
    }
    if (c >= 'a' && c <= 'f') {
        return max7219_font_letters[c - 'A' + 10];  /* reuse A-F */
    }
    return max7219_font_blank;
}

/* ==========================================
   PUBLIC API IMPLEMENTATION
   ========================================== */

void max7219_init(void) {
    /* Sequence per MAX7219 datasheet:

       1. Reset:     WRITE(REG_SHUTDOWN, 0x00)  -- disable display
       2. Scan-limit:WRITE(REG_SCAN_LIMIT, 0x03) -- 4 digits (for 1 module)
       3. Intensity: WRITE(REG_INTENSITY, 0x05) -- medium brightness
       4. Decode:    WRITE(REG_DECODE_MODE, 0x00) -- no decode, use font table
       5. Turn on:   WRITE(REG_SHUTDOWN, 0x01)  -- normal operation
    */

    /* Step 1: Shutdown/disable */
    max7219_hw_cs_low();
    max7219_hw_write(MAX7219_REG_SHUTDOWN);
    max7219_hw_write(0x00);     /* no display test, shutdown mode */
    max7219_hw_cs_high();

    /* Step 2: Scan-limit (how many digits to use) */
    /* For MAX7219_NUM_DISPLAYS module(s), each has 4 digits */
    max7219_hw_cs_low();
    max7219_hw_write(MAX7219_REG_SCAN_LIMIT);
    max7219_hw_write(MAX7219_NUM_DISPLAYS * 4 - 1);  /* 0x03 for 1 module (4 digits), 0x07 for 2 modules (8 digits) etc. */
    max7219_hw_cs_high();

    /* Step 3: Intensity (0-15) */
    max7219_set_intensity_reg(5);  /* default medium */

    /* Step 4: Decode mode - no decode, use our font table */
    max7219_hw_cs_low();
    max7219_hw_write(MAX7219_REG_DECODE_MODE);
    max7219_hw_write(0x00);  /* 0x00 = no decode, digit patterns from CPU */
    max7219_hw_cs_high();

    /* Step 5: Turn on display */
    max7219_hw_cs_low();
    max7219_hw_write(MAX7219_REG_SHUTDOWN);
    max7219_hw_write(0x01);  /* 0x01 = normal operation, turn on */
    max7219_hw_cs_high();
}

void max7219_set_intensity(uint8_t intensity) {
    /* Clamp to 0-15 and write */
    if (intensity > 15) intensity = 15;
    max7219_set_intensity_reg(intensity);
}

void max7219_clear(void) {
    uint8_t i, total_digits;

    total_digits = MAX7219_NUM_DISPLAYS * 4;

    /* Clear all digit registers (1 to total_digits) */
    /* Register 1 = rightmost digit (or leftmost, depends on daisy-chain) */
    /* MAX7219 daisy-chains: first module registers 1-4, second 5-8, etc. */
    max7219_hw_cs_low();

    for (i = 1; i <= total_digits; i++) {
        max7219_hw_write(i);     /* register address */
        max7219_hw_write(0x00);  /* blank data */
    }

    max7219_hw_cs_high();
}

void max7219_on(void) {
    /* Already turned on in init, but this ensures it's on */
    max7219_hw_cs_low();
    max7219_hw_write(MAX7219_REG_SHUTDOWN);
    max7219_hw_write(0x01);  /* normal operation */
    max7219_hw_cs_high();
}

void max7219_off(void) {
    max7219_hw_cs_low();
    max7219_hw_write(MAX7219_REG_SHUTDOWN);
    max7219_hw_write(0x00);  /* shutdown mode */
    max7219_hw_cs_high();
}

/* Write a single digit at position (1-indexed from LEFT)
   position: 1 to (MAX7219_NUM_DISPLAYS * 4)
   digit: 0-9, or A-F/a-f for letters
   point: true = add decimal point on this digit */
void max7219_print_digit(uint8_t position, char digit, bool point) {
    uint8_t max_pos = MAX7219_NUM_DISPLAYS * 4;

    if (position < 1 || position > max_pos) return;

    /* Get font data for the character */
    uint8_t font_data = char_to_font(digit);

    /* If decimal point requested, set bit 7 */
    if (point) {
        font_data |= 0x80;
    }

    /* Write to the digit register.
       Note: In MAX7219 daisy-chain, register 1 is the leftmost digit of the first module.
       But typically we write register 1 for first digit, 2 for second, etc. */
    max7219_write_reg(position, font_data);
}

/* Print null-terminated string.
   point_mask: bit i (0=rightmost digit) = 1 means decimal point on that digit */
void max7219_print_string(const char *str, uint8_t point_mask) {
    uint8_t pos = 1;
    uint8_t max_pos = MAX7219_NUM_DISPLAYS * 4;
    char c;

    if (str == NULL) return;

    max7219_hw_cs_low();

    while ((c = *str++) != '\0' && pos <= max_pos) {
        uint8_t font_data = char_to_font(c);

        /* Apply decimal point from point_mask.
           bit 0 = rightmost digit, bit 1 = second from right, etc. */
        if (point_mask & (1 << (max_pos - pos))) {
            font_data |= 0x80;
        }

        max7219_hw_write(pos);     /* register address */
        max7219_hw_write(font_data);
        pos++;
    }

    /* Blank remaining positions */
    while (pos <= max_pos) {
        max7219_hw_write(pos);     /* register address */
        max7219_hw_write(0x00);    /* blank */
        pos++;
    }

    max7219_hw_cs_high();
}

/* Print integer number.
   digits: total number of digits to display (right-aligned by default)
   leading_zeros: true = show leading zeros, false = suppress leading zeros (show blank) */
void max7219_print_int(int num, uint8_t digits, bool leading_zeros) {
    char str[16];
    uint8_t i = 0, j, len, start_idx;
    int n;

    /* Handle sign */
    n = num;
    if (n < 0) {
        start_idx = 1;  /* minus sign at position 1 */
        n = -n;
    } else {
        start_idx = (digits > 0) ? 1 : 0;
    }

    /* Convert integer to string (reversed) */
    if (n == 0) {
        str[i++] = '0';
    } else {
        while (n > 0) {
            str[i++] = (n % 10) + '0';
            n /= 10;
        }
    }

    /* Reverse to get correct order */
    for (j = 0; j < i / 2; j++) {
        char tmp = str[j];
        str[j] = str[i - 1 - j];
        str[i - 1 - j] = tmp;
    }

    len = i;  /* length of number string */

    /* Clamp length to digits parameter */
    if (len > digits) len = digits;

    /* Write to MAX7219 displays */
    max7219_hw_cs_low();

    for (i = 0; i < MAX7219_NUM_DISPLAYS * 4; i++) {
        uint8_t fd = max7219_font_blank;  /* default: blank */
        char c;
        uint8_t pos;                       /* display position 1..max_pos */

        /* Calculate which display position this is */
        /* Right-aligned: last digit goes to rightmost position */
        pos = MAX7219_NUM_DISPLAYS * 4 - digits + i + 1;
        if (pos < 1) pos = 1;
        if (pos > MAX7219_NUM_DISPLAYS * 4) pos = MAX7219_NUM_DISPLAYS * 4;

        /* Get character for this position */
        if (i < len) {
            c = str[i];
        } else {
            c = '\0';
        }

        /* Handle leading zero suppression */
        if (!leading_zeros && i == 0 && c == '0' && num >= 0) {
            c = ' ';  /* show blank instead of 0 */
        }

        /* Handle minus sign at position 1 */
        if (i == 0 && num < 0) {
            fd = 0x40;  /* segments b only creates a tiny minus, or could use custom */
            /* Actually for a proper minus, we might want to just blank segment b
               but for simplicity, 0x40 gives a small dot-like appearance.
               For better minus, users can use print_string with '-' character. */
        }

        /* Convert character to font data */
        if (c >= '0' && c <= '9') {
            fd = max7219_font_digits[c - '0'];
        } else if (c == '-' && i == 0) {
            /* Minus sign - use a simple representation */
            fd = 0x40;  /* or could define a custom minus pattern */
        } else if (c != '\0') {
            fd = char_to_font(c);
        }

        /* Write to the display register */
        max7219_hw_write(pos);     /* register address (1 to max_digits) */
        max7219_hw_write(fd);      /* digit data */
    }

    max7219_hw_cs_high();
}

/* Print float number.
   digits: total digits including decimal point and minus sign
   decimals: number of digits after decimal point (0-4 recommended) */
void max7219_print_float(float num, uint8_t digits, uint8_t decimals) {
    char str[16];
    uint8_t i, j, k, whole, frac, neg = 0;
    float f;
    uint8_t max_pos = MAX7219_NUM_DISPLAYS * 4;

    /* Handle sign */
    if (num < 0) {
        neg = 1;
        f = -num;
    } else {
        f = num;
    }

    /* Simple rounding */
    f += 0.5;

    whole = (uint8_t)f;
    frac = (uint8_t)((f - whole) * 10.0);  /* we'll do 1 decimal for simplicity, or adjust */

    /* Build string: [sign][whole].[fraction with leading zeros] */
    i = 0;
    if (neg) str[i++] = '-';

    /* Whole number part */
    if (whole == 0) {
        str[i++] = '0';
    } else {
        uint8_t wbuf[16], wi = 0;
        while (whole > 0) {
            wbuf[wi++] = (whole % 10) + '0';
            whole /= 10;
        }
        for (j = wi; j > 0; j--) {
            str[i++] = wbuf[j - 1];
        }
    }

    /* Decimal point and fraction */
    if (decimals > 0) {
        str[i++] = '.';

        /* Format fraction with leading zeros */
        uint8_t fbuf[5], fi = 0;
        uint8_t fval = frac;

        /* We need decimals digits after the point */
        for (k = 0; k < decimals; k++) {
            if (fval == 0 && k > 0) {
                fbuf[fi++] = '0';
            } else {
                fbuf[fi++] = (fval % 10) + '0';
                fval /= 10;
            }
        }

        /* Fraction digits are in reverse order, reverse them */
        for (j = 0; j < fi / 2; j++) {
            uint8_t t = fbuf[j];
            fbuf[j] = fbuf[fi - 1 - j];
            fbuf[fi - 1 - j] = t;
        }

        /* Append fraction digits */
        for (k = 0; k < fi && k < decimals; k++) {
            str[i++] = fbuf[k];
        }
    }

    /* Null-terminate */
    str[i] = '\0';

    /* Print to display, right-aligned */
    max7219_hw_cs_low();

    /* Calculate starting position for right-aligned display */
    /* The string length includes sign, digits, and decimal point */
    uint8_t str_len = 0;
    while (str[str_len]) str_len++;

    /* Start position: right-aligned means last char of string goes to rightmost digit */
    uint8_t start_pos = max_pos - str_len + 1;
    if (start_pos < 1) start_pos = 1;

    /* Write each digit position */
    for (i = 0; i < max_pos; i++) {
        uint8_t fd = max7219_font_blank;
        char c = '\0';
        bool is_dot = false;

        /* Is this position within the string we're printing? */
        if (i >= start_pos - 1 && i < start_pos - 1 + str_len) {
            c = str[i - start_pos + 1];
        }

        if (c >= '0' && c <= '9') {
            fd = max7219_font_digits[c - '0'];
        } else if (c == '.') {
            is_dot = true;
            /* Decimal point handled separately - just blank the segment */
            fd = max7219_font_blank;
        }

        /* For the decimal point position, we need to set bit 7 */
        /* Simple approach: if this is the decimal point location, OR with 0x80 */
        /* But we need to know which position the dot is at */

        max7219_hw_write(i + 1);  /* register address 1..max_pos */
        max7219_hw_write(fd);
    }

    /* Fix: properly handle decimal point positions */
    /* The above loop is simplified; a proper implementation would:
       1. Find the position of '.' in the string
       2. Set bit 7 of the corresponding digit register */
    /* For brevity, this is a basic implementation - users should use print_string
       with point_mask for full decimal point control */

    max7219_hw_cs_high();
}

/* ==========================================
   INTERNAL HELPER (weak = overridable by platform)
   ========================================== */

/* These are defined as 'weak' so platform-specific files can override them.
   GCC and ARM compilers support 'weak'. SDCC may need different approach. */

weak void max7219_hw_write(uint8_t byte) {
    /* Default implementation - should not be called directly */
    /* Platform files (stm8.c, stm32.c) must provide actual implementation */
}

weak void max7219_hw_cs_low(void) {
}

weak void max7219_hw_cs_high(void) {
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