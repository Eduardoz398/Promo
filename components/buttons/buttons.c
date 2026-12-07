#include "buttons.h"
#include "board.h"
#include "driver/gpio.h"
#include "esp_timer.h"
#include "esp_err.h"

#define BUTTON_COUNT 6
#define DEBOUNCE_US 30000

static const int pins[] = BOARD_BUTTON_PINS;
static int stable[BUTTON_COUNT], raw[BUTTON_COUNT];
static int64_t changed[BUTTON_COUNT];
static unsigned pending;

void buttons_init(void) {
    pending = 0;
    for (int i = 0; i < BUTTON_COUNT; i++) {
        gpio_config_t c = {.pin_bit_mask = 1ULL << pins[i],
                           .mode = GPIO_MODE_INPUT,
                           .pull_up_en = GPIO_PULLUP_ENABLE,
                           .pull_down_en = GPIO_PULLDOWN_DISABLE,
                           .intr_type = GPIO_INTR_DISABLE};
        ESP_ERROR_CHECK(gpio_config(&c));
    }
    int64_t now = esp_timer_get_time();
    for (int i = 0; i < BUTTON_COUNT; i++) {
        /* A button held during boot must be released before its next press. */
        stable[i] = raw[i] = gpio_get_level(pins[i]);
        changed[i] = now;
    }
}

int buttons_poll(void) {
    /* Drain simultaneous actions before sampling again; none is lost to an early return. */
    if (!pending) {
        int64_t now = esp_timer_get_time();
        for (int i = 0; i < BUTTON_COUNT; i++) {
            int r = gpio_get_level(pins[i]);
            if (r != raw[i]) {
                raw[i] = r;
                changed[i] = now;
            }
            if (r != stable[i] && now - changed[i] >= DEBOUNCE_US) {
                stable[i] = r;
                if (!r)
                    pending |= 1U << i;
            }
        }
    }
    for (int i = 0; i < BUTTON_COUNT; i++) {
        if (pending & (1U << i)) {
            pending &= ~(1U << i);
            return i;
        }
    }
    return -1;
}
