#pragma once

#include <Adafruit_NeoPixel.h>

typedef enum : byte
{
    TEAM_RED,
    TEAM_GREEN,
    TEAM_BLUE,
    TEAM_YELLOW
} TEAM;

#define DEVICE_ID TEAM_YELLOW // What team?
#define IDENTITY 0            // 0: Button Box 0: Main Station

#define BUTTON_PIN 1
#define BUZZER_PIN 3
#define NEOPIXEL_PIN 2
#define NEOPIXEL_AMOUNT_LEDS 12

#define NEOPIXEL_BRIGHTNESS 0.5
#define NEOPIXEL_CAL_RED 1
#define NEOPIXEL_CAL_GREEN 1
#define NEOPIXEL_CAL_BLUE 1

Adafruit_NeoPixel strip(NEOPIXEL_AMOUNT_LEDS, NEOPIXEL_PIN, NEO_GRB + NEO_KHZ800);

u_int8_t TEAM_COLOR[3];

typedef enum : u_int8_t
{
    GAME_STATE_NOT_CONNECTED,
    GAME_STATE_WAITING_FOR_QUESTION,
    GAME_STATE_ACTIVE_QUESTION,
    GAME_STATE_ANSWERED,
    GAME_STATE_RESPONSE
} GAME_STATE;

typedef enum : u_int8_t
{
    STRIP_MODE_OFF,
    STRIP_MODE_CONNECTING,
    STRIP_MODE_CONNECTED,
    STRIP_MODE_READY,
    STRIP_MODE_ACTIVE_QUESTION
} STRIP_MODE;

STRIP_MODE StripMode;
bool BuzzerMode;
