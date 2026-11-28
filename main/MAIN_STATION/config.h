#pragma once

#include <Arduino.h>

#include <ESP_Now_Networking.h>

#include <Adafruit_NeoPixel.h>

#define IDENTITY CONTROLLER

#define BUTTON_PIN 10
#define NEOPIXEL_PIN 2

#define BUTTON_ANALOG_THRESHOLD 128
#define NEOPIXEL_AMOUNT_LEDS 8
#define NEOPIXEL_BRIGHTNESS 0.5
#define NEOPIXEL_CAL_RED 1
#define NEOPIXEL_CAL_GREEN 1
#define NEOPIXEL_CAL_BLUE 1

Adafruit_NeoPixel strip(NEOPIXEL_AMOUNT_LEDS, NEOPIXEL_PIN, NEO_GRB + NEO_KHZ800);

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
    FX_MODE_STARTUP,
    FX_MODE_SHOW_PLAYERS,
    FX_MODE_ACTIVE_QUESTION,
    FX_MODE_OFF,
    FX_MODE_SHOW_WINNER
} FX_MODE;

FX_MODE FXMode;

// NETWORKING
#define PING_INTERVAL 450
#define DEAD_CONNECTION_INTERVAL 1000
#define OFFLINE_FORCE_RESTART_INTERVAL 1000

unsigned long lastButtonPingResponse[4];
unsigned long lastButtonReset[4];
bool buttonOnline[4];

IdentityType currentWinner;
