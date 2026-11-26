#include <Arduino.h>

#include "config.h"

void startup(TEAM ID)
{
    switch (ID)
    {
    case TEAM_RED:
        TEAM_COLOR[0] = 255;
        TEAM_COLOR[1] = 0;
        TEAM_COLOR[2] = 0;
        break;
    case TEAM_GREEN:
        TEAM_COLOR[0] = 0;
        TEAM_COLOR[1] = 255;
        TEAM_COLOR[2] = 0;
        break;
    case TEAM_BLUE:
        TEAM_COLOR[0] = 0;
        TEAM_COLOR[1] = 0;
        TEAM_COLOR[2] = 255;
        break;
    case TEAM_YELLOW:
        TEAM_COLOR[0] = 255;
        TEAM_COLOR[1] = 255;
        TEAM_COLOR[2] = 0;
        break;
    }
}

void setStrip(int PIXEL, float RED, float GREEN, float BLUE)
{
    switch (PIXEL)
    {
    case 1 ... NEOPIXEL_AMOUNT_LEDS: // Both strips
        strip.setPixelColor(PIXEL - 1, (RED * NEOPIXEL_CAL_RED * NEOPIXEL_BRIGHTNESS), (GREEN * NEOPIXEL_CAL_GREEN * NEOPIXEL_BRIGHTNESS), (BLUE * NEOPIXEL_CAL_BLUE * NEOPIXEL_BRIGHTNESS));
        strip.show();
        break;
    case 100: // Both strips fill
        strip.fill(strip.Color((RED * NEOPIXEL_CAL_RED * NEOPIXEL_BRIGHTNESS), (GREEN * NEOPIXEL_CAL_GREEN * NEOPIXEL_BRIGHTNESS), (BLUE * NEOPIXEL_CAL_BLUE * NEOPIXEL_BRIGHTNESS), 0), 0, NEOPIXEL_AMOUNT_LEDS);
        strip.show();
        break;
    }
}

void updateEffects()
{
    unsigned long now = millis();
    float progress;

    StripMode = STRIP_MODE_READY;

    switch (StripMode)
    {
    case STRIP_MODE_OFF:
        setStrip(100, 0, 0, 0);
        break;
    case STRIP_MODE_CONNECTING:
        for (u_int8_t i; i <= NEOPIXEL_AMOUNT_LEDS; i++)
        {
            progress = pow((sin((now + i * 100) / 200.0f) + 1.0f) / 2.0f, 8);
            setStrip(NEOPIXEL_AMOUNT_LEDS - i, progress * 255, progress * 255, progress * 255);
        }
        break;
    case STRIP_MODE_CONNECTED: // Blocking
        for (u_int8_t i = 255; i >= 0; i--)
        {
            setStrip(100, 0, i, 0);
            delay(5);
        }
        break;
    case STRIP_MODE_READY:
        progress = (sin(now / 500.0f) + 1.0f) / 2.0f;
        setStrip(100, progress * TEAM_COLOR[0], progress * TEAM_COLOR[1], progress * TEAM_COLOR[2]);
        break;
    case STRIP_MODE_ACTIVE_QUESTION:
        setStrip(100, 255, 255, 255);
        break;
    }

    digitalWrite(BUZZER_PIN, BuzzerMode);
}

void stripState(STRIP_MODE NewState)
{
    StripMode = NewState;
    updateEffects();
}

void handleData()
{
    GAME_STATE LiveState;

    switch (LiveState)
    {
    case GAME_STATE_NOT_CONNECTED:
        stripState(STRIP_MODE_CONNECTING);
        if (1) // Connected?
        {
            LiveState = GAME_STATE_WAITING_FOR_QUESTION;
        }
        break;

    case GAME_STATE_WAITING_FOR_QUESTION:
        stripState(STRIP_MODE_CONNECTED);
        stripState(STRIP_MODE_READY);
        if (1) // Question?
        {
            LiveState = GAME_STATE_ACTIVE_QUESTION;
        }
        break;

    case GAME_STATE_ACTIVE_QUESTION:
        stripState(STRIP_MODE_ACTIVE_QUESTION);
        if (digitalRead(BUTTON_PIN))
        {
            // Send Trigger
        }

        break;
    case GAME_STATE_ANSWERED:
        break;

    case GAME_STATE_RESPONSE:
        break;
    }
    // Send ONLINE
}

void setup()
{
    Serial.begin(115200);
    startup(DEVICE_ID);
}

void loop()
{
    handleData();
    updateEffects();

    if (1 == 1)
    {
        delay(1);
    }
}

// float brightness = (sin((now + i * 10) / 100.0f) + 1.0f) / 2.0f;