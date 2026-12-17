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
#define SDA_PIN     6       //XIAO D4
#define SCL_PIN     7       //XIAO D5

#define ENC_A       2       //XIAO D8
#define ENC_B       4       //XIAO D9
#define ENC_SW      3       //XIAO D10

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

    data[0] = 0x00;     //Command mode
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

    //First byte tells SSD1306 this is display data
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

    oled_command(0xAE); //Display OFF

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

    oled_command(0xAF); //Display ON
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
// 5x7 ASCII font (characters 0x20 ' ' through 0x7E '~')
// Each character is 5 columns; bit 0 is the top pixel.
// ============================================================

#define FONT_FIRST_CHAR 0x20
#define FONT_LAST_CHAR  0x7E
#define FONT_WIDTH      5
#define FONT_HEIGHT     7
#define FONT_ADVANCE    6       //5 px glyph + 1 px spacing

static const uint8_t font_5x7[][FONT_WIDTH] =
{
    {0x00,0x00,0x00,0x00,0x00}, // ' '
    {0x00,0x00,0x5F,0x00,0x00}, // !
    {0x00,0x07,0x00,0x07,0x00}, // "
    {0x14,0x7F,0x14,0x7F,0x14}, // #
    {0x24,0x2A,0x7F,0x2A,0x12}, // $
    {0x23,0x13,0x08,0x64,0x62}, // %
    {0x36,0x49,0x55,0x22,0x50}, // &
    {0x00,0x05,0x03,0x00,0x00}, // '
    {0x00,0x1C,0x22,0x41,0x00}, // (
    {0x00,0x41,0x22,0x1C,0x00}, // )
    {0x08,0x2A,0x1C,0x2A,0x08}, // *
    {0x08,0x08,0x3E,0x08,0x08}, // +
    {0x00,0x50,0x30,0x00,0x00}, // ,
    {0x08,0x08,0x08,0x08,0x08}, // -
    {0x00,0x60,0x60,0x00,0x00}, // .
    {0x20,0x10,0x08,0x04,0x02}, // /
    {0x3E,0x51,0x49,0x45,0x3E}, // 0
    {0x00,0x42,0x7F,0x40,0x00}, // 1
    {0x42,0x61,0x51,0x49,0x46}, // 2
    {0x21,0x41,0x45,0x4B,0x31}, // 3
    {0x18,0x14,0x12,0x7F,0x10}, // 4
    {0x27,0x45,0x45,0x45,0x39}, // 5
    {0x3C,0x4A,0x49,0x49,0x30}, // 6
    {0x01,0x71,0x09,0x05,0x03}, // 7
    {0x36,0x49,0x49,0x49,0x36}, // 8
    {0x06,0x49,0x49,0x29,0x1E}, // 9
    {0x00,0x36,0x36,0x00,0x00}, // :
    {0x00,0x56,0x36,0x00,0x00}, // ;
    {0x08,0x14,0x22,0x41,0x00}, // <
    {0x14,0x14,0x14,0x14,0x14}, // =
    {0x00,0x41,0x22,0x14,0x08}, // >
    {0x02,0x01,0x51,0x09,0x06}, // ?
    {0x32,0x49,0x79,0x41,0x3E}, // @
    {0x7E,0x11,0x11,0x11,0x7E}, // A
    {0x7F,0x49,0x49,0x49,0x36}, // B
    {0x3E,0x41,0x41,0x41,0x22}, // C
    {0x7F,0x41,0x41,0x22,0x1C}, // D
    {0x7F,0x49,0x49,0x49,0x41}, // E
    {0x7F,0x09,0x09,0x09,0x01}, // F
    {0x3E,0x41,0x49,0x49,0x7A}, // G
    {0x7F,0x08,0x08,0x08,0x7F}, // H
    {0x00,0x41,0x7F,0x41,0x00}, // I
    {0x20,0x40,0x41,0x3F,0x01}, // J
    {0x7F,0x08,0x14,0x22,0x41}, // K
    {0x7F,0x40,0x40,0x40,0x40}, // L
    {0x7F,0x02,0x0C,0x02,0x7F}, // M
    {0x7F,0x04,0x08,0x10,0x7F}, // N
    {0x3E,0x41,0x41,0x41,0x3E}, // O
    {0x7F,0x09,0x09,0x09,0x06}, // P
    {0x3E,0x41,0x51,0x21,0x5E}, // Q
    {0x7F,0x09,0x19,0x29,0x46}, // R
    {0x46,0x49,0x49,0x49,0x31}, // S
    {0x01,0x01,0x7F,0x01,0x01}, // T
    {0x3F,0x40,0x40,0x40,0x3F}, // U
    {0x1F,0x20,0x40,0x20,0x1F}, // V
    {0x3F,0x40,0x38,0x40,0x3F}, // W
    {0x63,0x14,0x08,0x14,0x63}, // X
    {0x07,0x08,0x70,0x08,0x07}, // Y
    {0x61,0x51,0x49,0x45,0x43}, // Z
    {0x00,0x7F,0x41,0x41,0x00}, // [
    {0x02,0x04,0x08,0x10,0x20}, // backslash
    {0x00,0x41,0x41,0x7F,0x00}, // ]
    {0x04,0x02,0x01,0x02,0x04}, // ^
    {0x40,0x40,0x40,0x40,0x40}, // _
    {0x00,0x01,0x02,0x04,0x00}, // `
    {0x20,0x54,0x54,0x54,0x78}, // a
    {0x7F,0x48,0x44,0x44,0x38}, // b
    {0x38,0x44,0x44,0x44,0x20}, // c
    {0x38,0x44,0x44,0x48,0x7F}, // d
    {0x38,0x54,0x54,0x54,0x18}, // e
    {0x08,0x7E,0x09,0x01,0x02}, // f
    {0x0C,0x52,0x52,0x52,0x3E}, // g
    {0x7F,0x08,0x04,0x04,0x78}, // h
    {0x00,0x44,0x7D,0x40,0x00}, // i
    {0x20,0x40,0x44,0x3D,0x00}, // j
    {0x7F,0x10,0x28,0x44,0x00}, // k
    {0x00,0x41,0x7F,0x40,0x00}, // l
    {0x7C,0x04,0x18,0x04,0x78}, // m
    {0x7C,0x08,0x04,0x04,0x78}, // n
    {0x38,0x44,0x44,0x44,0x38}, // o
    {0x7C,0x14,0x14,0x14,0x08}, // p
    {0x08,0x14,0x14,0x18,0x7C}, // q
    {0x7C,0x08,0x04,0x04,0x08}, // r
    {0x48,0x54,0x54,0x54,0x20}, // s
    {0x04,0x3F,0x44,0x40,0x20}, // t
    {0x3C,0x40,0x40,0x20,0x7C}, // u
    {0x1C,0x20,0x40,0x20,0x1C}, // v
    {0x3C,0x40,0x30,0x40,0x3C}, // w
    {0x44,0x28,0x10,0x28,0x44}, // x
    {0x0C,0x50,0x50,0x50,0x3C}, // y
    {0x44,0x64,0x54,0x4C,0x44}, // z
    {0x00,0x08,0x36,0x41,0x00}, // {
    {0x00,0x00,0x7F,0x00,0x00}, // |
    {0x00,0x41,0x36,0x08,0x00}, // }
    {0x08,0x04,0x08,0x10,0x08}, // ~
};

// ============================================================
// Drawing primitives
// `on` = true lights the pixel, false clears it (used to draw
// dark text on top of a lit highlight bar).
// ============================================================

static void oled_set_pixel(int x, int y, bool on)
{
    if (x < 0 || x >= OLED_WIDTH || y < 0 || y >= OLED_HEIGHT)
        return;

    uint8_t *byte = &oled_buffer[(y / 8) * OLED_WIDTH + x];
    uint8_t mask = (uint8_t) (1 << (y % 8));

    if (on)
        *byte |= mask;
    else
        *byte &= (uint8_t) ~mask;
}

static void oled_fill_rect(int x, int y, int w, int h, bool on)
{
    for (int py = y; py < y + h; py++)
        for (int px = x; px < x + w; px++)
            oled_set_pixel(px, py, on);
}

static void oled_draw_char(int x, int y, char c, bool on)
{
    if (c < FONT_FIRST_CHAR || c > FONT_LAST_CHAR)
        c = '?';

    const uint8_t *glyph = font_5x7[c - FONT_FIRST_CHAR];

    for (int col = 0; col < FONT_WIDTH; col++)
    {
        uint8_t bits = glyph[col];

        for (int row = 0; row < FONT_HEIGHT; row++)
        {
            if (bits & (1 << row))
                oled_set_pixel(x + col, y + row, on);
        }
    }
}

static void oled_draw_string(int x, int y, const char *str, bool on)
{
    while (*str)
    {
        oled_draw_char(x, y, *str++, on);
        x += FONT_ADVANCE;
    }
}

static int oled_string_width(const char *str)
{
    int len = (int) strlen(str);
    return len > 0 ? len * FONT_ADVANCE - 1 : 0;
}

static void oled_draw_string_centered(int y, const char *str, bool on)
{
    oled_draw_string((OLED_WIDTH - oled_string_width(str)) / 2, y, str, on);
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
// Rotary encoder (interrupt driven)
// ============================================================
//
// Both encoder pins fire a GPIO interrupt on every rising and falling
// edge. The ISR runs a quadrature state machine: the previous and current
// A/B states form a 4-bit index into a lookup table that yields +1, -1 or
// 0 (no movement / invalid bounce). Contact bounce produces back-and-forth
// transitions that cancel out, so no extra debounce delay is needed.
//
// Most mechanical encoders (EC11 style) go through all 4 quadrature
// states per detent "click", resting at A=1,B=1 with pull-ups. We
// accumulate quarter-steps and report one count per detent. If your
// encoder counts 2 per click, change ENC_STEPS_PER_DETENT to 2.

#define ENC_STEPS_PER_DETENT 4

//Index = (previous_state << 2) | current_state, state = (A << 1) | B
static const int8_t enc_table[16] =
{
     0, -1,  1,  0,
     1,  0,  0, -1,
    -1,  0,  0,  1,
     0,  1, -1,  0
};

static volatile uint8_t enc_state = 0;      //last (A<<1)|B seen by the ISR
static volatile int8_t  enc_substeps = 0;   //quarter-steps since last detent
static volatile int32_t enc_detents = 0;    //detents not yet consumed by main

static void encoder_gpio_isr(uint gpio, uint32_t events)
{
    (void) events;

    if (gpio != ENC_A && gpio != ENC_B)
        return;

    uint8_t current = (uint8_t) ((gpio_get(ENC_A) << 1) | gpio_get(ENC_B));

    enc_substeps += enc_table[(enc_state << 2) | current];
    enc_state = current;

    if (enc_substeps >= ENC_STEPS_PER_DETENT)
    {
        enc_detents++;
        enc_substeps = 0;
    }
    else if (enc_substeps <= -ENC_STEPS_PER_DETENT)
    {
        enc_detents--;
        enc_substeps = 0;
    }
}

static void encoder_irq_init(void)
{
    enc_state = (uint8_t) ((gpio_get(ENC_A) << 1) | gpio_get(ENC_B));

    //The RP2040 has one GPIO IRQ callback per core; register it once,
    //then enable additional pins on the same callback.
    gpio_set_irq_enabled_with_callback(
        ENC_A,
        GPIO_IRQ_EDGE_RISE | GPIO_IRQ_EDGE_FALL,
        true,
        &encoder_gpio_isr
    );

    gpio_set_irq_enabled(
        ENC_B,
        GPIO_IRQ_EDGE_RISE | GPIO_IRQ_EDGE_FALL,
        true
    );
}

//Returns the number of detents turned since the last call (signed)
//and resets the counter. Interrupts are briefly disabled so the
//read-and-clear can't race with the ISR.
static int32_t encoder_take_delta(void)
{
    uint32_t irq_state = save_and_disable_interrupts();

    int32_t delta = enc_detents;
    enc_detents = 0;

    restore_interrupts(irq_state);

    return delta;
}

// ============================================================
// Encoder push button (debounced, reports one event per press)
// ============================================================

#define BUTTON_DEBOUNCE_US 20000    //input must be stable this long

static bool button_was_pressed(void)
{
    static bool stable_down = false;            //debounced state
    static bool last_raw = false;
    static absolute_time_t last_raw_change;

    bool raw = !gpio_get(ENC_SW);               //active low
    absolute_time_t now = get_absolute_time();

    if (raw != last_raw)
    {
        last_raw = raw;
        last_raw_change = now;
        return false;
    }

    if (raw != stable_down &&
        absolute_time_diff_us(last_raw_change, now) >= BUTTON_DEBOUNCE_US)
    {
        stable_down = raw;
        return stable_down;     //fire only on the press, not the release
    }

    return false;
}

// ============================================================
// Menu / UI
// ============================================================
//
// The main menu is a vertical list. Turning the encoder moves the
// highlight (wrapping from the bottom back to the top and vice versa),
// pressing it selects the highlighted item. Items either open a screen
// (press again to come back) or perform an action immediately.

typedef enum
{
    SCREEN_MENU,
    SCREEN_ABOUT,
} screen_t;

//Presets are kept together at the top of the menu
typedef enum
{
    ITEM_PRESET_1,
    ITEM_PRESET_2,
    ITEM_PRESET_3,
    ITEM_INVERT,
    ITEM_ABOUT,
    ITEM_COUNT
} menu_item_t;

static const char *const menu_labels[ITEM_COUNT] =
{
    [ITEM_PRESET_1] = "Preset 1",
    [ITEM_PRESET_2] = "Preset 2",
    [ITEM_PRESET_3] = "Preset 3",
    [ITEM_INVERT]   = "Invert Display",
    [ITEM_ABOUT]    = "About",
};

//Menu layout: a title bar, then rows of MENU_ROW_HEIGHT pixels
#define MENU_TITLE_HEIGHT   10
#define MENU_ROW_HEIGHT     10
#define MENU_VISIBLE_ROWS   ((OLED_HEIGHT - MENU_TITLE_HEIGHT) / MENU_ROW_HEIGHT)

typedef struct
{
    screen_t screen;
    int      selected;      //highlighted menu item
    int      scroll;        //first menu item shown (for lists taller than the screen)
    int      active_preset; //1..3, marked with '*' in the menu
    bool     inverted;
} ui_state_t;

static ui_state_t ui =
{
    .screen        = SCREEN_MENU,
    .selected      = 0,
    .scroll        = 0,
    .active_preset = 1,
    .inverted      = false,
};

// ---------- Presets (stubs) ----------

//Called when a preset is selected from the menu. `preset` is 1..3.
//I will combine this with a desktop GUI to set keyboard keys to specific macro
//presets
static void preset_activate(int preset)
{
    ui.active_preset = preset;

    cdc_printf("Preset %d activated\n", preset);

    switch (preset)
    {
        case 1:
            // TODO: 
            //load preset 1 (macros, soundboard stuff, vscode macros)
            break;

        case 2:
            // TODO: 
            //load preset 2
            break;

        case 3:
            // 
            //TODO: 
            //load preset 3
            break;

        default:
            break;
    }
}

// ---------- Display settings ----------

static void oled_apply_invert(void)
{
    oled_command(ui.inverted ? 0xA7 : 0xA6);
}

// ---------- Drawing ----------

static void draw_title(const char *title)
{
    oled_draw_string_centered(1, title, true);
    oled_fill_rect(0, MENU_TITLE_HEIGHT - 1, OLED_WIDTH, 1, true);
}

static void draw_menu(void)
{
    draw_title("MENU");

    for (int row = 0; row < MENU_VISIBLE_ROWS; row++)
    {
        int item = ui.scroll + row;

        if (item >= ITEM_COUNT)
            break;

        int y = MENU_TITLE_HEIGHT + row * MENU_ROW_HEIGHT;
        bool highlighted = (item == ui.selected);

        //Highlighted row: lit bar with dark text
        if (highlighted)
            oled_fill_rect(0, y, OLED_WIDTH, MENU_ROW_HEIGHT, true);

        oled_draw_string(4, y + 2, menu_labels[item], !highlighted);

        //Right-hand marker: active preset, or the state of a toggle
        const char *suffix = NULL;

        if (item - ITEM_PRESET_1 + 1 == ui.active_preset)
            suffix = "*";
        else if (item == ITEM_INVERT)
            suffix = ui.inverted ? "On" : "Off";

        if (suffix)
        {
            oled_draw_string(OLED_WIDTH - 4 - oled_string_width(suffix),
                             y + 2, suffix, !highlighted);
        }
    }

    //Scroll indicators in the title bar when items are off screen
    //(only needed once the list is longer than MENU_VISIBLE_ROWS)
    if (ui.scroll > 0)
        oled_draw_char(2, 1, '^', true);

    if (ui.scroll + MENU_VISIBLE_ROWS < ITEM_COUNT)
        oled_draw_char(OLED_WIDTH - 7, 1, 'v', true);
}

static void draw_about(void)
{
    draw_title("ABOUT");

    oled_draw_string_centered(16, "Macro Keyboard", true);
    oled_draw_string_centered(28, "Firmware v0.1", true);
    oled_draw_string_centered(40, "XIAO RP2040", true);

    oled_draw_string_centered(OLED_HEIGHT - 8, "Press to go back", true);
}

static void ui_draw(void)
{
    oled_clear();

    switch (ui.screen)
    {
        case SCREEN_MENU:  draw_menu();  break;
        case SCREEN_ABOUT: draw_about(); break;
    }

    oled_update();
}

// ---------- Input handling ----------

static void menu_move(int delta)
{
    //Wrap around so the list behaves like a cycle
    ui.selected = ((ui.selected + delta) % ITEM_COUNT + ITEM_COUNT) % ITEM_COUNT;

    //Keep the selection inside the visible window
    if (ui.selected < ui.scroll)
        ui.scroll = ui.selected;
    else if (ui.selected >= ui.scroll + MENU_VISIBLE_ROWS)
        ui.scroll = ui.selected - MENU_VISIBLE_ROWS + 1;

    cdc_printf("Menu: %s\n", menu_labels[ui.selected]);
}

static void menu_select(void)
{
    cdc_printf("Selected: %s\n", menu_labels[ui.selected]);

    switch ((menu_item_t) ui.selected)
    {
        case ITEM_PRESET_1:
        case ITEM_PRESET_2:
        case ITEM_PRESET_3:
            preset_activate(ui.selected - ITEM_PRESET_1 + 1);
            break;

        case ITEM_INVERT:
            ui.inverted = !ui.inverted;
            oled_apply_invert();
            break;

        case ITEM_ABOUT:
            ui.screen = SCREEN_ABOUT;
            break;

        default:
            break;
    }
}

//Returns true if the screen needs to be redrawn
static bool ui_handle_input(int32_t delta, bool pressed)
{
    bool changed = false;

    if (delta != 0 && ui.screen == SCREEN_MENU)
    {
        menu_move((int) delta);
        changed = true;
    }

    if (pressed)
    {
        if (ui.screen == SCREEN_MENU)
            menu_select();
        else
            ui.screen = SCREEN_MENU;    //any sub-screen: press = back

        //Ignore turns made while the button was going down
        encoder_take_delta();
        changed = true;
    }

    return changed;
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

//Workaround for arm-none-eabi-gcc internal compiler error (try_forward_edges,
//cfgcleanup.cc) hit at -O3 when compiling this function.
__attribute__((optimize("O1")))
int main(void)
{
    board_init();
    tusb_init();
    stdio_init_all();

    //Keep servicing the USB stack while we wait, so the host's initial
    //GET_DESCRIPTOR request doesn't time out (tud_task() is what actually
    //answers control transfers; a plain sleep_ms() here starves it and
    //Windows reports "Device Descriptor Request Failed").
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

    encoder_irq_init();

    bool redraw = true;     //draw the menu once at startup

    while (true)
    {
        tud_task();

        //Encoder turns are counted in the background by the ISR;
        //the button is polled and debounced here.
        int32_t delta = encoder_take_delta();
        bool pressed = button_was_pressed();

        if (ui_handle_input(delta, pressed))
            redraw = true;

        //Only redraw when something changed: a full frame over
        //100 kHz I2C takes ~100 ms. Turns made during a redraw are
        //still caught by the ISR and applied on the next pass.
        if (redraw)
        {
            ui_draw();
            redraw = false;
        }
    }
}
