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

    strip.show();
}

void updateEffects()
{
    unsigned long now = millis();
    float progress;

    switch (FXMode)
    {
    case FX_MODE_STARTUP: // Blocking
        for (u_int8_t i = 0; i <= 128; i++)
        {
            setStrip(100, i, i, i);
            delay(5);
        }
        for (u_int8_t i = 128; i > 0; i--)
        {
            setStrip(100, i, i, i);
            delay(5);
        }
        break;
    case FX_MODE_SHOW_PLAYERS:
        CurrentWinner = CONTROLLER;

        for (u_int8_t i = 1; i <= 4; i++)
        {
            setTeamColor((IdentityType)(i)); // 1..4 = RED..YELLOW

            if (ButtonOnline[i])
            {

                setStrip((i * 2), TEAM_COLOR[0], TEAM_COLOR[1], TEAM_COLOR[2]);
            }
            else
            {
                setStrip((i * 2), 0, 0, 0);
            }
        }
        break;
    case FX_MODE_ACTIVE_QUESTION:
        // WIP: Timer
        break;
    case FX_MODE_OFF:
        setStrip(100, 0, 0, 0);
        break;
    case FX_MODE_SHOW_WINNER:
        setTeamColor(CurrentWinner);
        setStrip(100, TEAM_COLOR[0], TEAM_COLOR[1], TEAM_COLOR[2]);
        break;
    }
}

void setEffectsMode(FX_MODE NewMode)
{
    FXMode = NewMode;
    updateEffects();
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
        setEffectsMode(FX_MODE_SHOW_PLAYERS);
        if (checkButtonState())
        {
            for (int i = 0; i < 3; i++)
            {
                createPacket(PACKAGETYPE_ACTIVE_QUESTION, ALL_TEAMS, CONTROLLER);
            }

            LiveState = GAME_STATE_ACTIVE_QUESTION;
        }
        break;
    case GAME_STATE_ACTIVE_QUESTION:
        setEffectsMode(FX_MODE_ACTIVE_QUESTION);
        break;
    case GAME_STATE_ANSWERED:
        setEffectsMode(FX_MODE_SHOW_WINNER);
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

        createPacket(PACKAGETYPE_FINAL_ANSWER, ALL_TEAMS, CurrentWinner); // Declare winner

        LiveState = GAME_STATE_ANSWERED;
    }
}

void printInput(InputData *input)
{
    Serial.println(
        String(checkButtonState()) + "\t" +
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

void handlePingLocal()
{
    static unsigned long lastPing;
    static unsigned long lastButtonReset[IDENTITY_SLOTS];

    unsigned long now = millis();

    PACKAGETYPECODE message = PACKAGETYPE_PING;

    if ((now - lastPing) > PING_INTERVAL)
    {

        // switch (LiveState)
        // {
        // case GAME_STATE_ACTIVE_QUESTION:
        //     message = PACKAGETYPE_ACTIVE_QUESTION;
        // case GAME_STATE_ANSWERED:
        //     message = PACKAGETYPE_FINAL_ANSWER;
        // }

        createPacket(message, ALL_TEAMS, CurrentWinner);
        lastPing = now;
    }

    for (u_int8_t i = TEAM_RED; i <= TEAM_YELLOW; i++)
    {
        ButtonOnline[i] = (now - LastButtonPingResponse[i] < DEAD_CONNECTION_INTERVAL);

        if ((!ButtonOnline[i]) && (now - lastButtonReset[i] >= OFFLINE_FORCE_RESTART_INTERVAL))
        {
            Serial.print("RESET SEND: ");
            Serial.println(i);
            for (int n = 0; n < 3; n++) // broadcast has no ack/retry, so send a few times
            {
                createPacket(PACKAGETYPE_COMMAND_RESET, (IdentityType)i, CONTROLLER);
            }
            lastButtonReset[i] = now;
        }
    }
}

void setup()
{
    Serial.begin(115200);

    pinMode(BUTTON_PIN, INPUT);

    setEffectsMode(FX_MODE_STARTUP);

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
    updateEffects();
}