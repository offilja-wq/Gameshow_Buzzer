#include <Arduino.h>

#include <config.h>

#include <ESP_Now_Networking.h>

static const char *TAG = "MAIN";

Networking &networkButton = Networking::getInstance();
Identity identityButton;

bool checkButtonState()
{
    static unsigned long lastButtonTrigger;
    unsigned long now = millis();
    bool buttonState;

    buttonState = (analogRead(BUTTON_PIN) < BUTTON_ANALOG_THRESHOLD); // Button has a pullup resistor of 22KΩ to 3.3V

    if (buttonState && (now - lastButtonTrigger > BUTTON_REBIND_TIME))
    {
        lastButtonTrigger = now;
        return 1;
    }

    return 0;
}

void setTeamColor(IdentityType ID)
{
    switch (ID)
    {
    case TEAM_RED:
        TEAM_COLOR[RED] = 255;
        TEAM_COLOR[GREEN] = 0;
        TEAM_COLOR[BLUE] = 0;
        break;
    case TEAM_GREEN:
        TEAM_COLOR[RED] = 0;
        TEAM_COLOR[GREEN] = 255;
        TEAM_COLOR[BLUE] = 0;
        break;
    case TEAM_BLUE:
        TEAM_COLOR[RED] = 0;
        TEAM_COLOR[GREEN] = 0;
        TEAM_COLOR[BLUE] = 255;
        break;
    case TEAM_YELLOW:
        TEAM_COLOR[RED] = 255;
        TEAM_COLOR[GREEN] = 255;
        TEAM_COLOR[BLUE] = 0;
        break;
    default:
        TEAM_COLOR[RED] = 0;
        TEAM_COLOR[GREEN] = 0;
        TEAM_COLOR[BLUE] = 0;
    }
}

void setStrip(u_int8_t PIXEL, u_int8_t RED, u_int8_t GREEN, u_int8_t BLUE)
{
    switch (PIXEL)
    {
    case 1 ... NEOPIXEL_AMOUNT_LEDS:
        strip.setPixelColor(
            PIXEL - 1,
            (RED * NEOPIXEL_CAL_RED * NEOPIXEL_BRIGHTNESS),
            (GREEN * NEOPIXEL_CAL_GREEN * NEOPIXEL_BRIGHTNESS),
            (BLUE * NEOPIXEL_CAL_BLUE * NEOPIXEL_BRIGHTNESS));
        break;
    case 100:
        strip.fill(
            strip.Color(
                (RED * NEOPIXEL_CAL_RED * NEOPIXEL_BRIGHTNESS),
                (GREEN * NEOPIXEL_CAL_GREEN * NEOPIXEL_BRIGHTNESS),
                (BLUE * NEOPIXEL_CAL_BLUE * NEOPIXEL_BRIGHTNESS), 0),
            0, NEOPIXEL_AMOUNT_LEDS);
        break;
    }
}

void updateFX()
{
#if TEST_MODE
    digitalWrite(BUZZER_PIN, checkButtonState());
    setStrip(100, checkButtonState(), checkButtonState(), checkButtonState());
    strip.show();
    return;
#endif
    static unsigned long blinkStarted;
    static bool blinkActive;
    unsigned long nowInternal = millis();
    long nowExternal = millis() + RelativeFXReference;
    // static unsigned long buzzerStart;

    // if ((now - buzzerStart) < BUZZER_DURATION)
    // {
    //     digitalWrite(BUZZER_PIN, 1);
    // }
    // else
    // {
    //     digitalWrite(BUZZER_PIN, 0);
    // }

    switch (FXMode)
    {
    case FX_MODE_CONNECTING:
        if (nowInternal < 1750)
        {
            setStrip(100, 0, 0, 0);
            return;
        }

        for (u_int8_t i = 0; i <= (NEOPIXEL_AMOUNT_LEDS - 1); i++)
        {
            u_int8_t brightness = pow((sin((nowExternal + i * 100) / 200.0f) + 1.0f) / 2.0f, 8) * 255;
            setStrip(NEOPIXEL_AMOUNT_LEDS - i, brightness, brightness, brightness);
        }
        break;
    case FX_MODE_READY:
        CurrentWinner = CONTROLLER;
        setTeamColor(IDENTITY);

        float progress;
        progress = (sin(nowExternal / 500.0f) + 1.0f) / 2.0f;
        setStrip(100, progress * TEAM_COLOR[RED], progress * TEAM_COLOR[GREEN], progress * TEAM_COLOR[BLUE]);
        break;
    case FX_MODE_ACTIVE_QUESTION:
        // setStrip(100, 255, 255, 255);

        if (TimerProgress <= 1.00f)
        {
            for (u_int8_t i = 1; i <= NEOPIXEL_AMOUNT_LEDS; i++)
            {
                float progress = constrain(i - TimerProgress * NEOPIXEL_AMOUNT_LEDS, 0.0f, 1.0f);
                setStrip(i, progress * 255, progress * 255, progress * 255);
            }
        }
        else
        {
            bool ledState = (nowExternal / 500) % 2;
            setStrip(100, ledState * 255, ledState * 255, ledState * 255);

            if (!blinkActive)
            {
                blinkStarted = nowInternal;
                blinkActive = 1;
            }

            if ((nowInternal - blinkStarted) > 5000)
            {
                setStrip(100, 255, 255, 255);
            }
        }

        break;
    case FX_MODE_OFF:
        setStrip(100, 0, 0, 0);
        break;
    case FX_MODE_SHOW_WINNER:
        setTeamColor(CurrentWinner);
        setStrip(100, TEAM_COLOR[RED], TEAM_COLOR[GREEN], TEAM_COLOR[BLUE]);
        break;
    }

    strip.show();
}

void setFXMode(FX_MODE NewMode)
{
    FXMode = NewMode;
    updateFX();
}

void createPacket(PACKAGETYPECODE type)
{
    static InputData currentInput;

    static Packet packet = {
        .identity = networkButton.getIdentity(),
    };

    currentInput.packageCount++;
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
        setFXMode(FX_MODE_CONNECTING);

        if (ControllerConnected)
        {
            LiveState = GAME_STATE_WAITING_FOR_QUESTION;
        }
        break;
    case GAME_STATE_WAITING_FOR_QUESTION:
        setFXMode(FX_MODE_READY);
        break;
    case GAME_STATE_ACTIVE_QUESTION:
        setFXMode(FX_MODE_ACTIVE_QUESTION);

        if (checkButtonState())
        {
            for (u_int8_t i = 0; i < 5; i++)
            {
                createPacket(PACKAGETYPE_BUTTON_PRESSED);
            }

            LiveState = GAME_STATE_ANSWERED;
        }
        break;
    case GAME_STATE_ANSWERED:
        setFXMode(FX_MODE_OFF);
        break;
    case GAME_STATE_WINNER_CHOSEN:
        setFXMode(FX_MODE_SHOW_WINNER);
        break;
    }
}

void handleResponse(InputData *input)
{
    unsigned long now = millis();
    // static bool freeMode;

    // switch (input->packageTypeCode)
    // {
    // case PACKAGETYPE_FREE_MODE_ENABLE:
    //     freeMode = true;
    //     break;
    // case PACKAGETYPE_FREE_MODE_DISABLE:
    //     freeMode = false;
    //     break;
    // }

    // if (freeMode)
    // {
    //     setStrip(input->PIXEL, input->COLOR[0], input->COLOR[1], input->COLOR[2]);
    //     strip.show();
    //     return;
    // }

    if (!(input->destinationIdentity == ALL_TEAMS || input->destinationIdentity == IDENTITY))
        return;

    LastControllerPackage = now;
    RelativeFXReference = input->FXTimeReference - now;
    TimerProgress = input->timerProgress;

    switch (input->packageTypeCode)
    {
    case PACKAGETYPE_ACTIVE_QUESTION:
        if (LiveState != GAME_STATE_ANSWERED)
        {
            LiveState = GAME_STATE_ACTIVE_QUESTION;
        }
        break;
    case PACKAGETYPE_FINAL_ANSWER:
        LiveState = GAME_STATE_WINNER_CHOSEN;
        CurrentWinner = input->winner;
        break;
    case PACKAGETYPE_RESET_STATE:
        LiveState = GAME_STATE_WAITING_FOR_QUESTION;
        break;
    case PACKAGETYPE_COMMAND_RESET:
        esp_restart();
        break;
    }

    createPacket(PACKAGETYPE_ACKNOWLEDGE);
}

void printInput(InputData *input)
{
    Serial.println(
        String(input->packageCount) + "\t" +
        String(input->packageSize) + "\t" +
        String(input->sourceIdentity) + "\t" +
        String(input->destinationIdentity) + "\t" +
        String(input->packageTypeCode) + "\t" +

        String(input->winner) + "\t" +
        String(input->PIXEL) + "\t" +
        String(input->COLOR[0]) + "\t" +
        String(input->COLOR[1]) + "\t" +
        String(input->COLOR[2]));
}

void handleNetwork(const uint8_t *mac, const Packet *packet)
{
    // Local
    handleResponse((InputData *)packet->data);
    printInput((InputData *)packet->data);
}

void checkConnection()
{
    unsigned long now = millis();

    if ((now - LastControllerPackage) > DEAD_CONNECTION_INTERVAL)
    {
        LiveState = GAME_STATE_NOT_CONNECTED;
        ControllerConnected = false;
    }
    else
    {
        ControllerConnected = true;
    }

    // digitalWrite(LED_BUILTIN, ControllerConnected);
}

void setup()
{
    pinMode(BUTTON_PIN, INPUT);
    pinMode(LED_BUILTIN, OUTPUT);
    // pinMode(BUZZER_PIN, OUTPUT);

    setTeamColor(IDENTITY);

    for (u_int8_t i1 = 1; i1 <= (NEOPIXEL_AMOUNT_LEDS); i1++) // Delay: 12 * 10 * 5 = 600ms
    {
        for (float i2 = 0.0f; i2 <= 1.0f; i2 += 0.05f)
        {
            setStrip(i1, TEAM_COLOR[RED] * i2, TEAM_COLOR[GREEN] * i2, TEAM_COLOR[BLUE] * i2);
            strip.show();
            delay(3);
        }
    }

    for (float i2 = 1.0f; i2 >= 0.0f; i2 -= 0.01f) // Delay: 100 * 1 = 100ms
    {
        setStrip(100, TEAM_COLOR[RED] * i2, TEAM_COLOR[GREEN] * i2, TEAM_COLOR[BLUE] * i2);
        strip.show();
        delay(1);
    }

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
    updateFX();
}