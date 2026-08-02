#include "pico/stdlib.h"
#include "bsp/board.h"
#include "tusb.h"

// Seeed XIAO RP2040: D0 = GPIO26, D10 = GPIO4
#define BUTTON_SENSE_PIN 26
#define BUTTON_RETURN_PIN 4

int main(void)
{
    board_init();
    tusb_init();

    gpio_init(BUTTON_RETURN_PIN);
    gpio_set_dir(BUTTON_RETURN_PIN, GPIO_OUT);
    gpio_put(BUTTON_RETURN_PIN, 0);

    gpio_init(BUTTON_SENSE_PIN);
    gpio_set_dir(BUTTON_SENSE_PIN, GPIO_IN);
    gpio_pull_up(BUTTON_SENSE_PIN);

    bool pressed_last = false;

    while (1)
    {
        tud_task();

        bool pressed = !gpio_get(BUTTON_SENSE_PIN);

        if (pressed && !pressed_last)
        {
            uint8_t keycode[6] = { HID_KEY_A };

            tud_hid_keyboard_report(
                0,
                0,
                keycode);
        }

        if (!pressed && pressed_last)
        {
            tud_hid_keyboard_report(
                0,
                0,
                NULL);
        }

        pressed_last = pressed;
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
