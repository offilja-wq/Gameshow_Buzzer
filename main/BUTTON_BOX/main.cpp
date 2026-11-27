#include <Arduino.h>

#include <config.h>

#include <ESP_Now_Networking.h>

static const char *TAG = "MAIN";

Networking &networkButton = Networking::getInstance();
Identity identityButton;

void startupButton()
{
    switch (IDENTITY)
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

    pinMode(BUTTON_PIN, INPUT);
    pinMode(BUZZER_PIN, OUTPUT);

    stripState(STRIP_MODE_STARTUP);
    LiveState = GAME_STATE_NOT_CONNECTED;
}

bool checkButtonState()
{
    return analogRead(BUTTON_PIN) < BUTTON_ANALOG_THRESHOLD // Button has a pullup resistor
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

    switch (StripMode)
    {
    case STRIP_MODE_OFF:
        setStrip(100, 0, 0, 0);
        break;
    case STRIP_MODE_STARTUP: // Blocking
        for (u_int8_t i = 255; i >= 0; i--)
        {
            setStrip(100, 0, i, 0);
            delay(5);
        }
        break;
    case STRIP_MODE_CONNECTING:
        for (u_int8_t i; i <= NEOPIXEL_AMOUNT_LEDS; i++)
        {
            progress = pow((sin((now + i * 100) / 200.0f) + 1.0f) / 2.0f, 8);
            setStrip(NEOPIXEL_AMOUNT_LEDS - i, progress * 255, progress * 255, progress * 255);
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

    digitalWrite(BUZZER_PIN, BuzzerState);
}

void stripState(STRIP_MODE NewState)
{
    StripMode = NewState;
    updateEffects();
}

// TRANSMIT
void createPacket(PACKAGETYPECODE type)
{
    static const char *TAG = "MAIN";

    Networking &networkButton = Networking::getInstance();
    Identity identityButton;

    static InputData currentInput;

    static Packet packet = {
        .identity = networkButton.getIdentity(),
    };

    currentInput.packageTypeCode = type;
    currentInput.packageSize = sizeof(Packet);
    currentInput.sourceIdentity = IDENTITY;
    currentInput.destinationIdentity = CONTROLLER;

    switch (type)
    {
    case PACKAGETYPE_DATA_SEND:
        break;
    case PACKAGETYPE_BUTTON_PRESSED:
        break;
    case PACKAGETYPE_ACKNOWLEDGE:
        break;
    }

    memcpy(packet.data, &currentInput, sizeof(InputData));
    networkButton.send(&packet);
}

void handleData()
{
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
        stripState(STRIP_MODE_READY);
        if (1) // Question?
        {
            LiveState = GAME_STATE_ACTIVE_QUESTION;
        }
        break;

    case GAME_STATE_ACTIVE_QUESTION:
        stripState(STRIP_MODE_ACTIVE_QUESTION);
        if (checkButtonState())
        {
            for (int i; i > 5; i++)
            {
                createPacket(PACKAGETYPE_BUTTON_PRESSED);
            }
        }
        break;
    case GAME_STATE_ANSWERED:
        break;

    case GAME_STATE_RESPONSE:
        break;
    }
    // Send ONLINE
}

// RECIEVE
void handleResponse(InputData *input)
{
    if (!(input->sourceIdentity == ALL_TEAMS || input->sourceIdentity == IDENTITY))
        return;

    unsigned long now = millis();

    lastControllerPackage = now;

    // Reageer op het pakket
    switch (input->packageTypeCode)
    {
    case PACKAGETYPE_ACTIVE_QUESTION:
        LiveState = GAME_STATE_ACTIVE_QUESTION;
        break;
    case PACKAGETYPE_FINAL_ANSWER:
        LiveState = GAME_STATE_ANSWERED;
        break;
    case PACKAGETYPE_RESET_STATE:
        LiveState = GAME_STATE_WAITING_FOR_QUESTION;
        break;
    case PACKAGETYPE_PING:
        createPacket(PACKAGETYPE_ACKNOWLEDGE);
        break;
    case PACKAGETYPE_COMMAND_RESET:
        esp_restart();
        break;
    }
}

void handleNetwork(const uint8_t *mac, const Packet *packet)
{
    // Local
    handleResponse((InputData *)packet->data);
    stripState(STRIP_MODE_READY);
}

void checkConnection()
{
    unsigned long now = millis();

    if ((now - lastControllerPackage) > deadConnectionInterval)
    {
        LiveState = GAME_STATE_NOT_CONNECTED;
    }
}

void setup()
{
    startupButton();

    identityButton.type = IDENTITY;

    networkButton.setIdentity(identityButton);
    networkButton.onReceive(handleNetwork);
    networkButton.begin();
    createPacket(PACKAGETYPE_ACKNOWLEDGE);
}

void loop()
{
    handleData();
    checkConnection();
    updateEffects();
}

// float brightness = (sin((now + i * 10) / 100.0f) + 1.0f) / 2.0f;