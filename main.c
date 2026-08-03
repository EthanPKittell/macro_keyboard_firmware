#include "pico/stdlib.h"
#include "bsp/board.h"
#include "tusb.h"

// Seeed XIAO RP2040: D0 = GPIO26, D10 = GPIO4
//#define BUTTON_SENSE_PIN 26
//#define BUTTON_RETURN_PIN 4

#define NUM_ROWS 3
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
