#pragma once

#include <Arduino.h>

#include <WiFi.h>
#include <esp_wifi.h>
#include "esp_now.h"

#include "esp_log.h"
#include "utils.h"

const uint8_t NETWORK_CHANNEL = 3;
const uint8_t BROADCAST_ADDRESS[] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

typedef enum : uint8_t
{
    CONTROLLER,
    TEAM_RED,
    TEAM_GREEN,
    TEAM_BLUE,
    TEAM_YELLOW,
    ALL_TEAMS
} IdentityType;

typedef enum : uint8_t
{
    PACKAGETYPE_ACTIVE_QUESTION,   // Only Controller
    PACKAGETYPE_BUTTON_PRESSED,    // Only Buttons
    PACKAGETYPE_FINAL_ANSWER,      // Only Controller
    PACKAGETYPE_RESET_STATE,       // Only Controller
    PACKAGETYPE_PING,              // Only Controller
    PACKAGETYPE_ACKNOWLEDGE,       // Only Buttons
    PACKAGETYPE_FREE_MODE_ENABLE,  // Any Station
    PACKAGETYPE_FREE_MODE_DISABLE, // Any Station
    PACKAGETYPE_COMMAND_RESET      // Only Controller
} PACKAGETYPECODE;

typedef struct
{
    IdentityType type;
} Identity;

typedef struct
{
    u_int16_t packageCount;
    uint8_t packageSize;
    IdentityType sourceIdentity;
    IdentityType destinationIdentity;
    PACKAGETYPECODE packageTypeCode;

    unsigned long effectTimeReference;
    float timerProgress;
    IdentityType winner;

    // FREE MODE
    u_int8_t PIXEL;
    u_int8_t COLOR[3];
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

    IdentityType intToIdentityType(u_int8_t i);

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