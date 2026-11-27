#pragma once

#include <Arduino.h>

#include <WiFi.h>
#include <esp_wifi.h>
#include "esp_now.h"

#include "esp_log.h"
#include "utils.h"

const uint8_t NETWORK_CHANNEL = 2;
const uint8_t BROADCAST_ADDRESS[] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

typedef enum : uint8_t
{
    TEAM_CONTROLLER,
    TEAM_RED,
    TEAM_GREEN,
    TEAM_BLUE,
    TEAM_YELLOW,
    ALL_TEAMS
} IdentityType;

typedef enum : uint8_t
{
    PACKAGETYPE_DATA_SEND,
    PACKAGETYPE_BUTTON_PRESSED,
    PACKAGETYPE_PING,
    PACKAGETYPE_ACKNOWLEDGE,
    PACKAGETYPE_COMMAND_RESET
} PACKAGETYPECODE;

typedef struct
{
    IdentityType type;
} Identity;

typedef struct
{
    uint8_t packageSize;
    IdentityType sourceIdentity;
    IdentityType destinationIdentity;
    PACKAGETYPECODE packageTypeCode;

    bool buttonState;
    IdentityType winner;
} InputData;

typedef struct
{
    Identity identity;
    uint8_t data[sizeof(InputData)];
} Packet;

typedef void (*ReceiveCallback)(const uint8_t *mac, const Packet *packet);

class Networking // Library define
{
public:
    static Networking &getInstance(); // Singleton

    void begin();
    void setIdentity(Identity identity);
    Identity getIdentity();

    bool handlePing();

    void send(Packet *packet);

    void onReceive(ReceiveCallback callback);

private:
    void handleReceive(const uint8_t *mac, const uint8_t *data, int len);

    void monitorPacket(const uint8_t *mac, const Packet *packet);

    Identity identity;
    uint8_t mac[6];

    ReceiveCallback receiveCallback;
};

void printPacket(const uint8_t *mac, const Packet *packet);