#pragma once

#include <Arduino.h>

#include <ESP_Now_Networking.h>

#include <Adafruit_NeoPixel.h>

#define TEST_MODE false

#define IDENTITY TEAM_YELLOW

#define BUTTON_PIN 10
#define BUZZER_PIN 18
#define NEOPIXEL_PIN 4

#define BUTTON_ANALOG_THRESHOLD 1024
#define BUTTON_REBIND_TIME 500
#define BUZZER_FREQUENCY 500
#define BUZZER_DURATION 250
#define NEOPIXEL_AMOUNT_LEDS 12
#define NEOPIXEL_BRIGHTNESS 0.2
#define NEOPIXEL_CAL_RED 1
#define NEOPIXEL_CAL_GREEN 1
#define NEOPIXEL_CAL_BLUE 1

Adafruit_NeoPixel strip(NEOPIXEL_AMOUNT_LEDS, NEOPIXEL_PIN, NEO_GRB + NEO_KHZ800);

typedef enum : u_int8_t
{
    RED,
    GREEN,
    BLUE
} COLOR;

u_int8_t TEAM_COLOR[3];

typedef enum : u_int8_t
{
    GAME_STATE_NOT_CONNECTED,
    GAME_STATE_WAITING_FOR_QUESTION,
    GAME_STATE_ACTIVE_QUESTION,
    GAME_STATE_ANSWERED,
    GAME_STATE_WINNER_CHOSEN
} GAME_STATE_BUTTONS;

GAME_STATE_BUTTONS LiveState = GAME_STATE_NOT_CONNECTED;

typedef enum : u_int8_t
{
    // FX_MODE_STARTUP,
    FX_MODE_CONNECTING,
    FX_MODE_READY,
    FX_MODE_ACTIVE_QUESTION,
    FX_MODE_OFF,
    FX_MODE_SHOW_WINNER
} FX_MODE;

FX_MODE FXMode;
unsigned long RelativeEffectReference;

// NETWORKING
#define DEAD_CONNECTION_INTERVAL 500
long LastControllerPackage;
bool ControllerConnected;

IdentityType CurrentWinner;