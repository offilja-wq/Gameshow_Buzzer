#pragma once

#include <Arduino.h>

#include <Adafruit_NeoPixel.h>

#define IDENTITY TEAM_YELLOW

#define BUTTON_PIN 10
#define BUZZER_PIN 18
#define NEOPIXEL_PIN 2

#define BUTTON_ANALOG_THRESHOLD 18
#define NEOPIXEL_AMOUNT_LEDS 12
#define NEOPIXEL_BRIGHTNESS 0.5
#define NEOPIXEL_CAL_RED 1
#define NEOPIXEL_CAL_GREEN 1
#define NEOPIXEL_CAL_BLUE 1

bool BuzzerState;

Adafruit_NeoPixel strip(NEOPIXEL_AMOUNT_LEDS, NEOPIXEL_PIN, NEO_GRB + NEO_KHZ800);

u_int8_t TEAM_COLOR[3];

typedef enum : u_int8_t
{
    GAME_STATE_NOT_CONNECTED,
    GAME_STATE_WAITING_FOR_QUESTION,
    GAME_STATE_ACTIVE_QUESTION,
    GAME_STATE_ANSWERED,
    GAME_STATE_RESPONSE
} GAME_STATE_BUTTONS;

GAME_STATE_BUTTONS LiveState;

typedef enum : u_int8_t
{
    STRIP_MODE_OFF,
    STRIP_MODE_STARTUP,
    STRIP_MODE_CONNECTING,
    STRIP_MODE_READY,
    STRIP_MODE_ACTIVE_QUESTION
} STRIP_MODE;

STRIP_MODE StripMode;

// NETWORKING
#define deadConnectionInterval 3000
unsigned long lastControllerPackage;