#pragma once
#include <stdbool.h>
#include <stdint.h>
#define PREFERENCES_VERSION 1u
#define LOCAL_UTC_OFFSET_MS (-3LL * 3600000)
#define VALID_DATE_MIN_MS 1577836800000LL

typedef struct {
    uint32_t version;
    uint8_t mode;
    uint8_t reserved[3];
} app_preferences_t;

typedef struct {
    uint32_t version;
    uint8_t enabled;
    uint8_t reserved[3];
    char ssid[33];
    char password[65];
    uint8_t padding[2];
} network_credentials_t;

typedef enum {
    NETWORK_OFF,
    NETWORK_CONNECTING,
    NETWORK_WAIT_TIME,
    NETWORK_SYNCED,
    NETWORK_RETRY,
    NETWORK_ERROR
} network_phase_t;
typedef struct {
    network_phase_t phase;
    uint32_t generation;
    int64_t local_ms, mono_ms;
    int error;
} network_status_t;
bool network_credentials_valid(const network_credentials_t *config);
const char *network_phase_text(network_phase_t phase);
