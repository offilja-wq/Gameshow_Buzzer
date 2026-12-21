#include <Arduino.h>

#include <config.h>

#include <ESP_Now_Networking.h>

static const char *TAG = "MAIN";

Networking &networkController = Networking::getInstance();
Identity identityController;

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
        break;
    }
}

void setStrip(u_int8_t PIXEL, u_int8_t RED, u_int8_t GREEN, u_int8_t BLUE)
{
    switch (PIXEL)
    {
    case 1 ...(NEOPIXEL_AMOUNT_LEDS):
        strip.setPixelColor(
            PIXEL + NEOPIXEL_PIXEL_SHIFT - 1,
            (RED * NEOPIXEL_CAL_RED * NEOPIXEL_BRIGHTNESS),
            (GREEN * NEOPIXEL_CAL_GREEN * NEOPIXEL_BRIGHTNESS),
            (BLUE * NEOPIXEL_CAL_BLUE * NEOPIXEL_BRIGHTNESS));
        break;
    case 100:
        strip.fill(strip.Color(
                       (RED * NEOPIXEL_CAL_RED * NEOPIXEL_BRIGHTNESS),
                       (GREEN * NEOPIXEL_CAL_GREEN * NEOPIXEL_BRIGHTNESS),
                       (BLUE * NEOPIXEL_CAL_BLUE * NEOPIXEL_BRIGHTNESS), 0),
                   NEOPIXEL_PIXEL_SHIFT, (NEOPIXEL_AMOUNT_LEDS + NEOPIXEL_PIXEL_SHIFT));
        break;
    }
}

void updateFX()
{
    static unsigned long lastFXUpdate;

    unsigned long now = millis();

    if (now - lastFXUpdate < 10)
        return;

    lastFXUpdate = now;

    switch (FXMode)
    {
    case FX_MODE_SHOW_PLAYERS:
        CurrentWinner = CONTROLLER;

        float progress;
        progress = (sin(now / 500.0f) + 1.0f) / 2.0f;

        for (u_int8_t i1 = 0; i1 <= 3; i1++) // Players
        {
            setTeamColor(ButtonOnline[i1 + 1] ? networkController.intToIdentityType(i1 + 1) : CONTROLLER);

            for (u_int8_t i2 = 1; i2 <= 2; i2++) // Pixels
            {
                setStrip(((i1 * 2) + i2), progress * TEAM_COLOR[RED], progress * TEAM_COLOR[GREEN], progress * TEAM_COLOR[BLUE]);
            }
        }
        break;
    case FX_MODE_ACTIVE_QUESTION:
        TimerProgress = (float)(now - TimerStart) / TIMER_LENGTH;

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
            bool ledState = (now / 500) % 2;
            setStrip(100, ledState * 255, ledState * 255, ledState * 255);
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

// TRANSMIT
void createPacket(PACKAGETYPECODE type, IdentityType destination, IdentityType winner)
{
    static InputData currentInput;

    static Packet packet = {
        .identity = networkController.getIdentity(),
    };

    currentInput.packageCount++;
    currentInput.packageSize = sizeof(Packet);
    currentInput.sourceIdentity = IDENTITY;
    currentInput.destinationIdentity = destination;
    currentInput.packageTypeCode = type;
    currentInput.FXTimeReference = millis();
    currentInput.timerProgress = TimerProgress;

    switch (type)
    {
    case PACKAGETYPE_FINAL_ANSWER:
        currentInput.winner = winner;
        break;
    }

    memcpy(packet.data, &currentInput, sizeof(InputData));
    networkController.send(&packet);
}

void handleData()
{
    switch (LiveState)
    {
    case GAME_STATE_WAITING_FOR_PLAYERS:
        setFXMode(FX_MODE_SHOW_PLAYERS);
        if (checkButtonState())
        {
            TimerStart = millis(); // start the timer before the first packet is sent

            for (int i = 0; i < 3; i++)
            {
                createPacket(PACKAGETYPE_ACTIVE_QUESTION, ALL_TEAMS, CONTROLLER);
            }

            LiveState = GAME_STATE_ACTIVE_QUESTION;
        }
        break;
    case GAME_STATE_ACTIVE_QUESTION:
        setFXMode(FX_MODE_ACTIVE_QUESTION);
        if (checkButtonState())
        {
            createPacket(PACKAGETYPE_RESET_STATE, ALL_TEAMS, CONTROLLER);
            LiveState = GAME_STATE_WAITING_FOR_PLAYERS;
        }
        break;
    case GAME_STATE_ANSWERED:
        setFXMode(FX_MODE_SHOW_WINNER);
        if (checkButtonState())
        {
            createPacket(PACKAGETYPE_RESET_STATE, ALL_TEAMS, CONTROLLER);
            LiveState = GAME_STATE_WAITING_FOR_PLAYERS;
        }
        break;
    }
    // Send ONLINE
}

// RECIEVE
void handleResponse(InputData *input)
{
    if (input->destinationIdentity != IDENTITY)
        return;

    if (input->sourceIdentity < TEAM_RED || input->sourceIdentity > TEAM_YELLOW)
        return; // not one of our button boxes (also protects the array)

    LastButtonPingResponse[input->sourceIdentity] = millis();

    if ((input->packageTypeCode == PACKAGETYPE_BUTTON_PRESSED) && (LiveState == GAME_STATE_ACTIVE_QUESTION))
    {
        CurrentWinner = input->sourceIdentity;

        for (u_int8_t i = 0; i < 3; i++)
        {
            createPacket(PACKAGETYPE_FINAL_ANSWER, ALL_TEAMS, CurrentWinner); // Declare winner
        }

        // Serial.print("Winner declared:" + String(CurrentWinner) + "\n");

        LiveState = GAME_STATE_ANSWERED;
    }
}

void printInput(InputData *input)
{
    // Serial.println(
    //     String(LiveState) + "\t" +
    //     String(FXMode) + "\t" +
    //     String(CurrentWinner) + "\t" +
    //     String(input->packageCount) + "\t\t" +

    //     String(input->sourceIdentity) + "\t" +
    //     String(input->packageTypeCode) + "\t" +
    //     String(input->winner) + "\t\t" +

    //     String(input->PIXEL) + "\t" +
    //     String(input->COLOR[0]) + "\t" +
    //     String(input->COLOR[1]) + "\t" +
    //     String(input->COLOR[2]));
}

void handleNetwork(const uint8_t *mac, const Packet *packet)
{
    // Local
    handleResponse((InputData *)packet->data);
    printInput((InputData *)packet->data);
}

void handlePingLocal()
{
    static unsigned long lastPing;
    static unsigned long lastButtonReset[IDENTITY_SLOTS];

    unsigned long now = millis();

    PACKAGETYPECODE repeatingMessage = PACKAGETYPE_PING;

    switch (LiveState)
    {
    case GAME_STATE_ACTIVE_QUESTION:
        repeatingMessage = PACKAGETYPE_ACTIVE_QUESTION;
        break;
    case GAME_STATE_ANSWERED:
        repeatingMessage = PACKAGETYPE_FINAL_ANSWER;
        break;
    }

    if ((now - lastPing) > PING_INTERVAL)
    {
        createPacket(repeatingMessage, ALL_TEAMS, CurrentWinner);
        lastPing = now;
    }

    for (u_int8_t i = TEAM_RED; i <= TEAM_YELLOW; i++)
    {
        ButtonOnline[i] = (now - LastButtonPingResponse[i] < DEAD_CONNECTION_INTERVAL);

        if ((!ButtonOnline[i]) && (now - lastButtonReset[i] >= OFFLINE_FORCE_RESTART_INTERVAL))
        {
            // Serial.print("RESET SEND: ");
            // Serial.println(i);

            createPacket(PACKAGETYPE_COMMAND_RESET, (IdentityType)i, CONTROLLER);

            lastButtonReset[i] = now;
        }
    }
}

void setup()
{
    // Serial.begin(115200);

    pinMode(BUTTON_PIN, INPUT);

    for (u_int8_t i1 = 1; i1 <= (NEOPIXEL_AMOUNT_LEDS); i1++) // Delay: 12 * 10 * 5 = 600ms
    {
        for (float i2 = 0.0f; i2 <= 1; i2 += 0.05)
        {
            setStrip(i1, 255 * i2, 255 * i2, 255 * i2);
            strip.show();
            delay(3);
        }
    }

    for (u_int8_t i1 = 1; i1 <= (NEOPIXEL_AMOUNT_LEDS); i1++) // Delay: 12 * 10 * 5 = 600ms
    {
        for (float i2 = 1.0f; i2 >= 0.0f; i2 -= 0.05)
        {
            setStrip(i1, 255 * i2, 255 * i2, 255 * i2);
            strip.show();
            delay(3);
        }
    }

    identityController.type = IDENTITY;

    networkController.setIdentity(identityController);
    networkController.onReceive(handleNetwork);
    networkController.begin();
    createPacket(PACKAGETYPE_PING, ALL_TEAMS, CONTROLLER);
}

void loop()
{
    handlePingLocal();
    handleData();
    updateFX();
}