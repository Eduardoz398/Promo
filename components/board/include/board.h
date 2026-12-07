#pragma once
#define BOARD_LCD_MOSI 23
#define BOARD_LCD_SCLK 18
#define BOARD_LCD_CS 5
#define BOARD_LCD_DC 21
#define BOARD_LCD_RST 22
#define BOARD_LCD_HZ 10000000
#define BOARD_LCD_WIDTH 320
#define BOARD_LCD_HEIGHT 480
/* Six momentary contacts to GND; continuous internal pull-ups, active low. */
#define BOARD_BUTTON_PINS {32, 33, 25, 26, 27, 19}

/* ADC1 channel 6 = GPIO34; equal resistor divider (battery voltage / 2). */
#define BOARD_BATTERY_GPIO 34
#define BOARD_BATTERY_ADC_CHANNEL 6
#define BOARD_BATTERY_EMPTY_MV 3000
