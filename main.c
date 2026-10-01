//make led blink code to show unmounted/mounted/suspended states with blinking at different speeds per state

//******************THIS IS ALL THE HID USB FW */

/*#include "pico/stdlib.h"
#include "bsp/board.h"
#include "tusb.h"

// Seeed XIAO RP2040: D0 = GPIO26, D10 = GPIO4
//#define BUTTON_SENSE_PIN 26
//#define BUTTON_RETURN_PIN 4

/*#define NUM_ROWS 3
#define NUM_COLS 4

// Seeed XIAO RP2040 silkscreen -> GPIO
// Columns D0..D3, rows D10, D9, D8 (top to bottom)
static const uint8_t column_pins[] = { 26, 27, 28, 29 };
static const uint8_t row_pins[] = { 4, 2, 1 };

//these are all the keys mapped to each key switch
static const uint8_t keymap[NUM_ROWS][NUM_COLS] =
{
    { HID_KEY_A, HID_KEY_B, HID_KEY_C, HID_KEY_D },
    { HID_KEY_E, HID_KEY_F, HID_KEY_G, HID_KEY_H },
    { HID_KEY_I, HID_KEY_J, HID_KEY_K, HID_KEY_L }
};

//array for handling key switch states (pressed or unpressed to avoid unwanted inputs)
bool key_pressed_last[NUM_ROWS][NUM_COLS] = { false };

int main(void)
{
    board_init();
    tusb_init();

    //init all rows (every row starts HIGH)
    for (int i = 0; i < NUM_ROWS; i++)
    {
        gpio_init(row_pins[i]);
        gpio_set_dir(row_pins[i], GPIO_OUT);
        gpio_put(row_pins[i], 1);
    }

    //init the columns (every column is pulled HIGH internally)
    for (int i = 0; i < NUM_COLS; i++)
    {
        gpio_init(column_pins[i]);
        gpio_set_dir(column_pins[i], GPIO_IN);
        gpio_pull_up(column_pins[i]);
    }

    while (1)
    {
        tud_task();

        for (int row = 0; row < NUM_ROWS; row++)
        {
            gpio_put(row_pins[row], 0);

            sleep_us(5);

            for (int col = 0; col < NUM_COLS; col++)
            {

                bool pressed = !gpio_get(column_pins[col]);

                if (pressed && !key_pressed_last[row][col])
                {
                    uint8_t keycode[6] = { keymap[row][col] };

                    tud_hid_keyboard_report(0, 0, keycode);
                }

                if (!pressed && key_pressed_last[row][col])
                {
                    tud_hid_keyboard_report(0, 0, NULL);
                }

                key_pressed_last[row][col] = pressed;
            }

            gpio_put(row_pins[row], 1);
        }
    }
}

uint16_t tud_hid_get_report_cb(uint8_t instance, uint8_t report_id, hid_report_type_t report_type,
                               uint8_t *buffer, uint16_t reqlen)
{
    (void) instance;
    (void) report_id;
    (void) report_type;
    (void) buffer;
    (void) reqlen;
    return 0;
}

void tud_hid_set_report_cb(uint8_t instance, uint8_t report_id, hid_report_type_t report_type,
                           uint8_t const *buffer, uint16_t bufsize)
{
    (void) instance;
    (void) report_id;
    (void) report_type;
    (void) buffer;
    (void) bufsize;
}
*/
/**
 * Copyright (c) 2020 Raspberry Pi (Trading) Ltd.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */


#include <stdio.h>
#include <stdarg.h>
#include <string.h>

#include "pico/stdlib.h"
#include "hardware/i2c.h"
#include "bsp/board_api.h"
#include "tusb.h"

// ============================================================
// Pin definitions
// ============================================================

#define I2C_PORT    i2c1
#define SDA_PIN     6       // XIAO D4
#define SCL_PIN     7       // XIAO D5

#define ENC_A       2       // XIAO D8
#define ENC_B       4       // XIAO D9
#define ENC_SW      3       // XIAO D10

#define OLED_ADDR   0x3C

// ============================================================
// OLED dimensions
// ============================================================

#define OLED_WIDTH  128
#define OLED_HEIGHT 64

static uint8_t oled_buffer[OLED_WIDTH * OLED_HEIGHT / 8];

// ============================================================
// SSD1306 low-level functions
// ============================================================

static void oled_command(uint8_t command)
{
    uint8_t data[2];

    data[0] = 0x00;     // Command mode
    data[1] = command;

    i2c_write_blocking(
        I2C_PORT,
        OLED_ADDR,
        data,
        2,
        false
    );
}

static void oled_data(const uint8_t *data, size_t length)
{
    uint8_t buffer[17];

    // First byte tells SSD1306 this is display data
    buffer[0] = 0x40;

    while (length > 0)
    {
        size_t chunk = length;

        if (chunk > 16)
            chunk = 16;

        memcpy(&buffer[1], data, chunk);

        i2c_write_blocking(
            I2C_PORT,
            OLED_ADDR,
            buffer,
            chunk + 1,
            false
        );

        data += chunk;
        length -= chunk;
    }
}

// ============================================================
// OLED initialization
// ============================================================

static void oled_init(void)
{
    sleep_ms(100);

    oled_command(0xAE); // Display OFF

    oled_command(0xD5);
    oled_command(0x80);

    oled_command(0xA8);
    oled_command(0x3F);

    oled_command(0xD3);
    oled_command(0x00);

    oled_command(0x40);

    oled_command(0x8D);
    oled_command(0x14);

    oled_command(0x20);
    oled_command(0x00);

    oled_command(0xA1);

    oled_command(0xC8);

    oled_command(0xDA);
    oled_command(0x12);

    oled_command(0x81);
    oled_command(0x7F);

    oled_command(0xD9);
    oled_command(0xF1);

    oled_command(0xDB);
    oled_command(0x40);

    oled_command(0xA4);
    oled_command(0xA6);

    oled_command(0xAF); // Display ON
}

// ============================================================
// Clear OLED buffer
// ============================================================

static void oled_clear(void)
{
    memset(oled_buffer, 0, sizeof(oled_buffer));
}

// ============================================================
// Send framebuffer to OLED
// ============================================================

static void oled_update(void)
{
    for (uint8_t page = 0; page < 8; page++)
    {
        oled_command(0xB0 + page);

        oled_command(0x00);
        oled_command(0x10);

        oled_data(
            &oled_buffer[page * OLED_WIDTH],
            OLED_WIDTH
        );
    }
}

// ============================================================
// Very small 5x7 font
// ============================================================

static const uint8_t font_5x7[][5] =
{
    // Space
    {0x00,0x00,0x00,0x00,0x00},

    // 0
    {0x3E,0x51,0x49,0x45,0x3E},

    // 1
    {0x00,0x42,0x7F,0x40,0x00},

    // 2
    {0x42,0x61,0x51,0x49,0x46},

    // 3
    {0x21,0x41,0x45,0x4B,0x31},

    // 4
    {0x18,0x14,0x12,0x7F,0x10},

    // 5
    {0x27,0x45,0x45,0x45,0x39},

    // 6
    {0x3C,0x4A,0x49,0x49,0x30},

    // 7
    {0x01,0x71,0x09,0x05,0x03},

    // 8
    {0x36,0x49,0x49,0x49,0x36},

    // 9
    {0x06,0x49,0x49,0x29,0x1E}
};

// ============================================================
// Draw a number
// ============================================================

static void oled_draw_digit(int x, int y, int digit)
{
    if (digit < 0 || digit > 9)
        return;

    for (int col = 0; col < 5; col++)
    {
        uint8_t bits = font_5x7[digit + 1][col];

        for (int row = 0; row < 7; row++)
        {
            if (bits & (1 << row))
            {
                int px = x + col;
                int py = y + row;

                if (px < OLED_WIDTH && py < OLED_HEIGHT)
                {
                    oled_buffer[
                        (py / 8) * OLED_WIDTH + px
                    ] |= (1 << (py % 8));
                }
            }
        }
    }
}

// ============================================================
// Draw a string containing only numbers/spaces
// ============================================================

static void oled_draw_number(int x, int y, int number)
{
    if (number < 0)
        number = 0;

    if (number > 999)
        number = 999;

    if (number >= 100)
    {
        oled_draw_digit(x, y, number / 100);
        oled_draw_digit(x + 7, y, (number / 10) % 10);
        oled_draw_digit(x + 14, y, number % 10);
    }
    else if (number >= 10)
    {
        oled_draw_digit(x, y, number / 10);
        oled_draw_digit(x + 7, y, number % 10);
    }
    else
    {
        oled_draw_digit(x, y, number);
    }
}

// ============================================================
// Encoder initialization
// ============================================================

static void encoder_init(void)
{
    gpio_init(ENC_A);
    gpio_set_dir(ENC_A, GPIO_IN);
    gpio_pull_up(ENC_A);

    gpio_init(ENC_B);
    gpio_set_dir(ENC_B, GPIO_IN);
    gpio_pull_up(ENC_B);

    gpio_init(ENC_SW);
    gpio_set_dir(ENC_SW, GPIO_IN);
    gpio_pull_up(ENC_SW);
}


// ============================================================
// I2C initialization
// ============================================================

static void i2c_setup(void)
{
    i2c_init(I2C_PORT, 100 * 1000);

    gpio_set_function(SDA_PIN, GPIO_FUNC_I2C);
    gpio_set_function(SCL_PIN, GPIO_FUNC_I2C);

    gpio_pull_up(SDA_PIN);
    gpio_pull_up(SCL_PIN);
}

// ============================================================
// USB CDC (virtual COM port) output
// ============================================================

static void cdc_printf(const char *fmt, ...)
{
    char buffer[128];
    va_list args;

    va_start(args, fmt);
    int length = vsnprintf(buffer, sizeof(buffer), fmt, args);
    va_end(args);

    if (length <= 0)
        return;

    if ((size_t) length >= sizeof(buffer))
        length = sizeof(buffer) - 1;

    if (tud_cdc_connected())
    {
        tud_cdc_write(buffer, (uint32_t) length);
        tud_cdc_write_flush();
    }
}

// ============================================================
// Read rotary encoder
// ============================================================

static int encoder_read(bool *a_last, bool *b_last)
{
    static bool last_a = true;

    bool a = gpio_get(ENC_A);
    bool b = gpio_get(ENC_B);

    int direction = 0;

    //if (a != *a_last && b != *b_last){

        cdc_printf("A: %d\n", a);
        cdc_printf("B: %d\n", b);
        cdc_printf("\n");

    //}

    

    

    // Detect falling edge of A
    if (last_a && !a)
    {
        if (b)
            direction = 1;
        else
            direction = -1;
    }

    last_a = a;


    return direction;
}

// ============================================================
// TinyUSB HID callbacks
// ============================================================

uint16_t tud_hid_get_report_cb(uint8_t instance, uint8_t report_id, hid_report_type_t report_type,
                                uint8_t *buffer, uint16_t reqlen)
{
    (void) instance;
    (void) report_id;
    (void) report_type;
    (void) buffer;
    (void) reqlen;
    return 0;
}

void tud_hid_set_report_cb(uint8_t instance, uint8_t report_id, hid_report_type_t report_type,
                            uint8_t const *buffer, uint16_t bufsize)
{
    (void) instance;
    (void) report_id;
    (void) report_type;
    (void) buffer;
    (void) bufsize;
}

// ============================================================
// Main
// ============================================================

// Workaround for arm-none-eabi-gcc internal compiler error (try_forward_edges,
// cfgcleanup.cc) hit at -O3 when compiling this function.
__attribute__((optimize("O1")))
int main(void)
{
    board_init();
    tusb_init();
    stdio_init_all();

    // Keep servicing the USB stack while we wait, so the host's initial
    // GET_DESCRIPTOR request doesn't time out (tud_task() is what actually
    // answers control transfers; a plain sleep_ms() here starves it and
    // Windows reports "Device Descriptor Request Failed").
    absolute_time_t startup_until = make_timeout_time_ms(2000);
    while (!time_reached(startup_until))
    {
        tud_task();
    }

    cdc_printf("Starting OLED + encoder test...\n");

    i2c_setup();
    encoder_init();

    cdc_printf("Initializing OLED...\n");

    oled_init();

    cdc_printf("OLED initialized.\n");

    int value = 0;

    while (true)
    {
        tud_task();

        // ----------------------------------------------------
        // Encoder rotation
        // ----------------------------------------------------

        bool a_last;
        bool b_last;

        int direction = encoder_read(&a_last, &b_last);

        if (direction != 0)
        {
            //cdc_printf("encoder_read(): %d\n", direction);


            value += direction;

            if (value < 0)
                value = 0;

            if (value > 999)
                value = 999;

            cdc_printf("Encoder value: %d\n", value);
        }

        // ----------------------------------------------------
        // Encoder button
        // ----------------------------------------------------

        if (!gpio_get(ENC_SW))
        {
            value = 0;

            cdc_printf("Encoder button pressed\n");

            sleep_ms(200); // Simple debounce
        }

        // ----------------------------------------------------
        // Update OLED
        // ----------------------------------------------------

        oled_clear();

        // Draw the encoder value
        oled_draw_number(50, 30, value);

        oled_update();

        sleep_ms(5);
    }
}
