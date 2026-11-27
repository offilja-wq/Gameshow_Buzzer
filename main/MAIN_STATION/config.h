#pragma once

#include <Arduino.h>

#include <Adafruit_NeoPixel.h>

#define IDENTITY TEAM_CONTROLLER

#define BUTTON_PIN 10
#define NEOPIXEL_PIN 2

#define NEOPIXEL_AMOUNT_LEDS 8
#define NEOPIXEL_BRIGHTNESS 0.5
#define NEOPIXEL_CAL_RED 1
#define NEOPIXEL_CAL_GREEN 1
#define NEOPIXEL_CAL_BLUE 1

Adafruit_NeoPixel strip(NEOPIXEL_AMOUNT_LEDS, NEOPIXEL_PIN, NEO_GRB + NEO_KHZ800);

typedef enum : u_int8_t
{
    GAME_STATE_WAITING_FOR_PLAYERS,
    GAME_STATE_ACTIVE_QUESTION,
    GAME_STATE_WAITING_FOR_ANSWER,
    GAME_STATE_ANSWERED
} GAME_STATE_CONTROLLER;

GAME_STATE_CONTROLLER LiveState = GAME_STATE_WAITING_FOR_PLAYERS;

typedef enum : u_int8_t
{
    STRIP_MODE_OFF,
    STRIP_MODE_CONNECTING,
    STRIP_MODE_CONNECTED,
    STRIP_MODE_READY,
    STRIP_MODE_ACTIVE_QUESTION
} STRIP_MODE;

STRIP_MODE StripMode;

// NETWORKING
#define deadConnectionInterval 3000
#define pingInterval 500

unsigned long lastButtonPingResponse[4];
bool buttonOnline[4];
