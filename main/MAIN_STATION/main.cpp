#include <Arduino.h>

#include <config.h>

#include <ESP_Now_Networking.h>

static const char *TAG = "MAIN";

Networking &networkController = Networking::getInstance();

Identity identityController;

void startupController()
{
}

void setStrip(int PIXEL, float RED, float GREEN, float BLUE)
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

// TRANSMIT
void createPacket(PACKAGETYPECODE type, IdentityType destination, IdentityType winner)
{
    static const char *TAG = "MAIN";

    Networking &networkController = Networking::getInstance();
    Identity identityButton;

    static InputData currentInput;

    static Packet packet = {
        .identity = networkController.getIdentity(),
    };

    currentInput.packageSize = sizeof(Packet);
    currentInput.sourceIdentity = IDENTITY;
    currentInput.destinationIdentity = destination;
    currentInput.packageTypeCode = type;

    switch (type)
    {
    case PACKAGETYPE_ACTIVE_QUESTION:
        break;
    case PACKAGETYPE_FINAL_ANSWER:
        currentInput.winner = winner;
        break;
    case PACKAGETYPE_RESET_STATE:
        break;
    case PACKAGETYPE_PING:
        break;
    case PACKAGETYPE_COMMAND_RESET:
        break;
    }

    memcpy(packet.data, &currentInput, sizeof(InputData));
    networkController.send(&packet);
}

void handleData()
{
    switch (LiveState)
    {
    case PACKAGETYPE_ACTIVE_QUESTION:
        break;
    case PACKAGETYPE_FINAL_ANSWER:
        break;
    case PACKAGETYPE_RESET_STATE:
        break;
    case PACKAGETYPE_PING:
        break;
    case PACKAGETYPE_COMMAND_RESET:
        break;
    }
    // Send ONLINE
}

// RECIEVE
void handleResponse(InputData *input)
{
    unsigned long now = millis();

    lastButtonPingResponse[input->sourceIdentity] = now;

    if ((input->packageTypeCode == PACKAGETYPE_BUTTON_PRESSED) && (LiveState == GAME_STATE_WAITING_FOR_ANSWER))
    {
        createPacket(PACKAGETYPE_FINAL_ANSWER, ALL_TEAMS, input->sourceIdentity); // Declare winner
        LiveState = GAME_STATE_ANSWERED;
    }
}

void handleNetwork(const uint8_t *mac, const Packet *packet)
{
    // Local
    handleResponse((InputData *)packet->data);
}

void handlePingLocal()
{
    static unsigned long lastPing;

    unsigned long now = millis();

    if ((now - lastPing) > PING_INTERVAL)
    {
        createPacket(PACKAGETYPE_PING, ALL_TEAMS, CONTROLLER);
    }

    for (u_int8_t i = 1; i > 5; i++)
    {
        if (now - lastButtonPingResponse[i] > DEAD_CONNECTION_INTERVAL)
        {
            // createPacket(PACKAGETYPE_COMMAND_RESET, i, CONTROLLER);
            buttonOnline[i] = false;
        }
        else
        {
            buttonOnline[i] = true;
        }
    }
}

void setup()
{
    startupController();

    identityController.type = IDENTITY;

    networkController.setIdentity(identityController);
    networkController.onReceive(handleNetwork);
    networkController.begin();
    createPacket(PACKAGETYPE_ACKNOWLEDGE, ALL_TEAMS, CONTROLLER);
}

void loop()
{
    handlePingLocal();
}