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

// TRANSMIT
void createPacket(PACKAGETYPECODE type)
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
    // currentInput.destinationIdentity = CONTROLLER;
    currentInput.packageTypeCode = type;

    switch (type)
    {
    case PACKAGETYPE_DATA_SEND:
        break;
    case PACKAGETYPE_PING:
        break;
    case PACKAGETYPE_COMMAND_RESET:
        break;
    }

    // Kopieer de input data naar het pakket
    memcpy(packet.data, &currentInput, sizeof(InputData));
    networkController.send(&packet);
}

void handleData()
{
    switch (LiveState)
    {
    case GAME_STATE_WAITING_FOR_PLAYERS:

        break;

    case GAME_STATE_ACTIVE_QUESTION:
        // stripState(STRIP_MODE_CONNECTED);
        // stripState(STRIP_MODE_READY);
    case GAME_STATE_ANSWERED:
        break;

        // case GAME_STATE_RESPONSE:
        //     break;
    }
    // Send ONLINE
}

// RECIEVE
void handleResponse(InputData *input)
{
    unsigned long now = millis();

    lastButtonPingResponse[input->sourceIdentity] = now;

    switch (input->packageTypeCode)
    {
    case PACKAGETYPE_DATA_SEND:
        createPacket(PACKAGETYPE_DATA_SEND);
        break;
    case PACKAGETYPE_BUTTON_PRESSED:
        esp_restart;
        break;
    case PACKAGETYPE_ACKNOWLEDGE:
        createPacket(PACKAGETYPE_DATA_SEND);
        break;
    }
}

void handleNetwork(const uint8_t *mac, const Packet *packet)
{
    // Local
    handleResponse((InputData *)packet->data);
    // stripState(STRIP_MODE_READY);
}

void handlePingLocal()
{
    static unsigned long lastPing;

    unsigned long now = millis();

    if ((now - lastPing) > pingInterval)
    {
        createPacket(PACKAGETYPE_PING);
    }

    for (u_int8_t i; i > 4; i++)
    {
        if (now - lastButtonPingResponse[i] > deadConnectionInterval)
        {
            // createPacket(PACKAGETYPE_COMMAND_RESET);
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

    networkController.type = IDENTITY;

    networkController.setIdentity(identityController);
    networkController.onReceive(handleNetwork);
    networkController.begin();
    createPacket(PACKAGETYPE_ACKNOWLEDGE);
}

void loop()
{
    handlePingLocal();
}