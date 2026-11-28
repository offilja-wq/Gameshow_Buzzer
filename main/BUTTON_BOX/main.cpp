#include <Arduino.h>

#include <config.h>

#include <ESP_Now_Networking.h>

static const char *TAG = "MAIN";

Networking &networkButton = Networking::getInstance();
Identity identityButton;

bool checkButtonState()
{
    return (analogRead(BUTTON_PIN) < BUTTON_ANALOG_THRESHOLD); // Button has a pullup resistor
}

void setTeamColor(IdentityType ID)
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
    default:
        TEAM_COLOR[0] = 0;
        TEAM_COLOR[1] = 0;
        TEAM_COLOR[2] = 0;
    }
}

void setStrip(u_int8_t PIXEL, u_int8_t RED, u_int8_t GREEN, u_int8_t BLUE)
{
    switch (PIXEL)
    {
    case 1 ... NEOPIXEL_AMOUNT_LEDS:
        strip.setPixelColor(PIXEL - 1, (RED * NEOPIXEL_CAL_RED * NEOPIXEL_BRIGHTNESS), (GREEN * NEOPIXEL_CAL_GREEN * NEOPIXEL_BRIGHTNESS), (BLUE * NEOPIXEL_CAL_BLUE * NEOPIXEL_BRIGHTNESS));
        strip.show();
        break;
    case 100:
        strip.fill(strip.Color((RED * NEOPIXEL_CAL_RED * NEOPIXEL_BRIGHTNESS), (GREEN * NEOPIXEL_CAL_GREEN * NEOPIXEL_BRIGHTNESS), (BLUE * NEOPIXEL_CAL_BLUE * NEOPIXEL_BRIGHTNESS), 0), 0, NEOPIXEL_AMOUNT_LEDS);
        strip.show();
        break;
    }
}

void updateEffects()
{
    unsigned long now = millis();
    static unsigned long buzzerStart;
    float progress;

    digitalWrite(BUZZER_PIN, (now - buzzerStart) < BUZZER_DURATION);

    switch (FXMode)
    {
    case FX_MODE_STARTUP: // Blocking
        for (u_int8_t i = 255; i >= 0; i--)
        {
            setStrip(100, 0, i, 0);
            delay(5);
        }
        break;
    case FX_MODE_CONNECTING:
        for (u_int8_t i; i <= NEOPIXEL_AMOUNT_LEDS; i++)
        {
            progress = pow((sin((now + i * 100) / 200.0f) + 1.0f) / 2.0f, 8);
            setStrip(NEOPIXEL_AMOUNT_LEDS - i, progress * 255, progress * 255, progress * 255);
        }
        break;
    case FX_MODE_READY:
        currentWinner = CONTROLLER;
        setTeamColor(IDENTITY);

        progress = (sin(now / 500.0f) + 1.0f) / 2.0f;
        setStrip(100, progress * TEAM_COLOR[0], progress * TEAM_COLOR[1], progress * TEAM_COLOR[2]);
        break;
    case FX_MODE_ACTIVE_QUESTION:
        setStrip(100, 255, 255, 255);
        break;
    case FX_MODE_OFF:
        setStrip(100, 0, 0, 0);
        break;
    case FX_MODE_SHOW_WINNER:
        setTeamColor(currentWinner);
        setStrip(100, TEAM_COLOR[0], TEAM_COLOR[1], TEAM_COLOR[2]);

        buzzerStart = now;
        break;
    }
}

void setEffectsMode(FX_MODE NewMode)
{
    FXMode = NewMode;
    updateEffects();
}

void createPacket(PACKAGETYPECODE type)
{
    static const char *TAG = "MAIN";

    Networking &networkButton = Networking::getInstance();
    Identity identityButton;

    static InputData currentInput;

    static Packet packet = {
        .identity = networkButton.getIdentity(),
    };

    currentInput.packageSize = sizeof(Packet);
    currentInput.sourceIdentity = IDENTITY;
    currentInput.destinationIdentity = CONTROLLER;
    currentInput.packageTypeCode = type;
    // currentInput.winner // Not relevant

    memcpy(packet.data, &currentInput, sizeof(InputData));
    networkButton.send(&packet);
}

void handleData()
{
    switch (LiveState)
    {
    case GAME_STATE_NOT_CONNECTED:
        setEffectsMode(FX_MODE_CONNECTING);

        if (controllerConnected)
        {
            LiveState = GAME_STATE_WAITING_FOR_QUESTION;
        }
        break;
    case GAME_STATE_WAITING_FOR_QUESTION:
        setEffectsMode(FX_MODE_READY);
        break;
    case GAME_STATE_ACTIVE_QUESTION:
        setEffectsMode(FX_MODE_ACTIVE_QUESTION);

        if (checkButtonState())
        {
            for (int i; i > 3; i++)
            {
                createPacket(PACKAGETYPE_BUTTON_PRESSED);
            }

            LiveState = GAME_STATE_ANSWERED;
        }
        break;
    case GAME_STATE_ANSWERED:
        setEffectsMode(FX_MODE_OFF);
        break;
    case GAME_STATE_WINNER_CHOSEN:
        setEffectsMode(FX_MODE_SHOW_WINNER);
        break;
    }
}

void handleResponse(InputData *input)
{
    static bool freeMode;

    switch (input->packageTypeCode)
    {
    case PACKAGETYPE_FREE_MODE_ENABLE:
        freeMode = true;
        break;
    case PACKAGETYPE_FREE_MODE_DISABLE:
        freeMode = false;
        break;
    }

    if (freeMode)
    {
        setStrip(input->PIXEL, input->COLOR[0], input->COLOR[1], input->COLOR[2]);
        return;
    }

    if (!(input->sourceIdentity == ALL_TEAMS || input->sourceIdentity == IDENTITY))
        return;

    unsigned long now = millis();

    lastControllerPackage = now;

    switch (input->packageTypeCode)
    {
    case PACKAGETYPE_ACTIVE_QUESTION:
        LiveState = GAME_STATE_ACTIVE_QUESTION;
        break;
    case PACKAGETYPE_FINAL_ANSWER:
        LiveState = GAME_STATE_ANSWERED;
        currentWinner = input->winner;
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
}

void checkConnection()
{
    unsigned long now = millis();

    if ((now - lastControllerPackage) > DEAD_CONNECTION_INTERVAL)
    {
        LiveState = GAME_STATE_NOT_CONNECTED;
        controllerConnected = false;
    }
    else
    {
        controllerConnected = true;
    }
}

void setup()
{
    pinMode(BUTTON_PIN, INPUT);
    pinMode(BUZZER_PIN, OUTPUT);

    setEffectsMode(FX_MODE_STARTUP);

    identityButton.type = IDENTITY;

    networkButton.setIdentity(identityButton);
    networkButton.onReceive(handleNetwork);
    networkButton.begin();
    createPacket(PACKAGETYPE_ACKNOWLEDGE);
}

void loop()
{
    checkConnection();
    handleData();

    updateEffects();

    delay(5);
}

// float brightness = (sin((now + i * 10) / 100.0f) + 1.0f) / 2.0f;