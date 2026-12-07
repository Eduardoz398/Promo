#include "connectivity.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_netif_sntp.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include <string.h>

static portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;
static network_status_t status;
static bool initialized, started, enabled, linked, restart_sntp;
static esp_netif_t *station;
static bool driver_ready, wifi_handler, ip_handler;
static int64_t retry_at;
static void report_error(esp_err_t e) {
    portENTER_CRITICAL(&lock);
    status.error = e;
    status.phase = NETWORK_ERROR;
    portEXIT_CRITICAL(&lock);
}
static void time_received(struct timeval *tv) {
    int64_t local = (int64_t)tv->tv_sec * 1000 + tv->tv_usec / 1000 + LOCAL_UTC_OFFSET_MS;
    if (local < VALID_DATE_MIN_MS || local >= 4102444800000LL)
        return;
    portENTER_CRITICAL(&lock);
    if (!enabled) {
        portEXIT_CRITICAL(&lock);
        return;
    }
    status.local_ms = local;
    status.mono_ms = esp_timer_get_time() / 1000;
    status.generation++;
    status.phase = NETWORK_SYNCED;
    portEXIT_CRITICAL(&lock);
}
static void event(void *arg, esp_event_base_t base, int32_t id, void *data) {
    (void)arg;
    (void)data;
    portENTER_CRITICAL(&lock);
    if (enabled && base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        linked = true;
        restart_sntp = true;
        status.phase = NETWORK_WAIT_TIME;
    } else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
        linked = false;
        status.phase = enabled ? NETWORK_RETRY : NETWORK_OFF;
        retry_at = esp_timer_get_time() / 1000 + 10000;
    }
    portEXIT_CRITICAL(&lock);
}
static esp_err_t initialize(void) {
    if (initialized)
        return ESP_OK;
    esp_err_t e = esp_netif_init();
    if (e != ESP_OK)
        return e;
    e = esp_event_loop_create_default();
    if (e != ESP_OK && e != ESP_ERR_INVALID_STATE)
        return e;
    if (!station)
        station = esp_netif_create_default_wifi_sta();
    if (!station)
        return ESP_ERR_NO_MEM;
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    if (!driver_ready) {
        e = esp_wifi_init(&cfg);
        if (e != ESP_OK)
            return e;
        driver_ready = true;
    }
    e = esp_wifi_set_storage(WIFI_STORAGE_RAM);
    if (e != ESP_OK)
        return e;
    e = esp_wifi_set_mode(WIFI_MODE_STA);
    if (e != ESP_OK)
        return e;
    if (!wifi_handler) {
        e = esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, event, NULL);
        if (e != ESP_OK)
            return e;
        wifi_handler = true;
    }
    if (!ip_handler) {
        e = esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, event, NULL);
        if (e != ESP_OK)
            return e;
        ip_handler = true;
    }
    esp_sntp_config_t ntp = ESP_NETIF_SNTP_DEFAULT_CONFIG("pool.ntp.org");
    ntp.start = false;
    ntp.wait_for_sync = false;
    ntp.sync_cb = time_received;
    e = esp_netif_sntp_init(&ntp);
    if (e != ESP_OK)
        return e;
    initialized = true;
    return ESP_OK;
}
esp_err_t connectivity_configure(const network_credentials_t *c) {
    if (!network_credentials_valid(c))
        return ESP_ERR_INVALID_ARG;
    portENTER_CRITICAL(&lock);
    enabled = false;
    linked = false;
    restart_sntp = false;
    status.phase = NETWORK_OFF;
    portEXIT_CRITICAL(&lock);
    if (started) {
        esp_wifi_stop();
        started = false;
    }
    if (!c->enabled)
        return ESP_OK;
    esp_err_t e = initialize();
    if (e != ESP_OK) {
        report_error(e);
        return e;
    }
    wifi_config_t cfg = {0};
    memcpy(cfg.sta.ssid, c->ssid, strlen(c->ssid));
    memcpy(cfg.sta.password, c->password, strlen(c->password));
    cfg.sta.threshold.authmode = c->password[0] ? WIFI_AUTH_WPA_PSK : WIFI_AUTH_OPEN;
    cfg.sta.pmf_cfg.capable = true;
    cfg.sta.pmf_cfg.required = false;
    e = esp_wifi_set_config(WIFI_IF_STA, &cfg);
    memset(&cfg, 0, sizeof(cfg));
    if (e == ESP_OK)
        e = esp_wifi_start();
    if (e != ESP_OK) {
        report_error(e);
        return e;
    }
    started = true;
    portENTER_CRITICAL(&lock);
    enabled = true;
    status.phase = NETWORK_CONNECTING;
    status.error = 0;
    retry_at = 0;
    portEXIT_CRITICAL(&lock);
    return ESP_OK;
}
void connectivity_poll(void) {
    bool connect = false, ntp = false;
    int64_t now = esp_timer_get_time() / 1000;
    portENTER_CRITICAL(&lock);
    if (enabled && !linked && now >= retry_at) {
        connect = true;
        retry_at = now + 30000;
        status.phase = NETWORK_CONNECTING;
    }
    if (enabled && linked && restart_sntp) {
        ntp = true;
        restart_sntp = false;
    }
    portEXIT_CRITICAL(&lock);
    if (connect) {
        esp_err_t e = esp_wifi_connect();
        if (e != ESP_OK)
            report_error(e);
    }
    if (ntp) {
        esp_err_t e = esp_netif_sntp_start();
        if (e != ESP_OK)
            report_error(e);
    }
}
network_status_t connectivity_status(void) {
    network_status_t copy;
    portENTER_CRITICAL(&lock);
    copy = status;
    portEXIT_CRITICAL(&lock);
    return copy;
}
