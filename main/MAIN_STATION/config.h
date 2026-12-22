#pragma once

#include <Arduino.h>

#include <ESP_Now_Networking.h>

#include <Adafruit_NeoPixel.h>

#define IDENTITY CONTROLLER

#define TIMER_LENGTH (60 * 1000UL) // ms

#define BUTTON_PIN 4
#define NEOPIXEL_PIN 6

#define BUTTON_ANALOG_THRESHOLD 128
#define BUTTON_REBIND_TIME 1000
#define NEOPIXEL_AMOUNT_LEDS 8
#define NEOPIXEL_PIXEL_SHIFT 1
#define NEOPIXEL_BRIGHTNESS 0.25
#define NEOPIXEL_CAL_RED 1
#define NEOPIXEL_CAL_GREEN 0.7
#define NEOPIXEL_CAL_BLUE 0.6

Adafruit_NeoPixel strip((NEOPIXEL_AMOUNT_LEDS + NEOPIXEL_PIXEL_SHIFT), NEOPIXEL_PIN, NEO_GRB + NEO_KHZ800);

typedef enum : u_int8_t
{
    RED,
    GREEN,
    BLUE
} COLOR;

u_int8_t TEAM_COLOR[3];

typedef enum : u_int8_t
{
    GAME_STATE_WAITING_FOR_PLAYERS,
    GAME_STATE_ACTIVE_QUESTION,
    GAME_STATE_ANSWERED
} GAME_STATE_CONTROLLER;

GAME_STATE_CONTROLLER LiveState = GAME_STATE_WAITING_FOR_PLAYERS;

typedef enum : u_int8_t
{
    FX_MODE_SHOW_PLAYERS,
    FX_MODE_ACTIVE_QUESTION,
    FX_MODE_OFF,
    FX_MODE_SHOW_WINNER
} FX_MODE;

FX_MODE FXMode;

// NETWORKING
#define PING_INTERVAL 30
#define DEAD_CONNECTION_INTERVAL 500
#define OFFLINE_FORCE_RESTART_INTERVAL 10000

#define IDENTITY_SLOTS 5
unsigned long LastButtonPingResponse[IDENTITY_SLOTS];
bool ButtonOnline[IDENTITY_SLOTS];
uint8_t buttonsOnline;

IdentityType CurrentWinner;
float TimerProgress;
unsigned long TimerStart;
unsigned long FXTransitionReference;

#define confine(input, min, max) ((input > max) ? max : ((input < min) ? min : input))