#include "main.h"
#include "esp_now.h"
#include "esp_wifi.h"
#include "esp_mac.h"
#include "esp_timer.h"
#include "esp_log.h"
#include <string.h>

static const char* TAG = "COMMS_ESPNOW";
static uint8_t controller_mac[6];

static void espnow_recv_cb(const esp_now_recv_info_t *info, const uint8_t *data, int len) {
    if (!data || len <= 0) return;

    // 1. Watch Car App Direct Control Packet ('W', 'C', 8 bytes)
    if (len == (int)sizeof(WatchCarPacket) && data[0] == 'W' && data[1] == 'C') {
        const WatchCarPacket *pkt = (const WatchCarPacket *)data;
        last_remote_cmd_time = esp_timer_get_time() / 1000;
        has_espnow_peer = true;

        if (!esp_now_is_peer_exist(info->src_addr)) {
            esp_now_peer_info_t peerInfo = {};
            memcpy(peerInfo.peer_addr, info->src_addr, 6);
            peerInfo.channel = 1;
            peerInfo.ifidx = WIFI_IF_STA;
            peerInfo.encrypt = false;
            esp_now_add_peer(&peerInfo);
        }

        if (pkt->cmd == 0 && pkt->throttle == 0 && pkt->steer == 0) {
            global_joy.lx = 128;
            global_joy.ly = 128;
            global_joy.rx = 128;
            global_joy.ry = 128;
            global_joy.btns = 8;
        } else {
            int drive = ((int)pkt->throttle * 127) / 100; // -127..127
            int turn  = ((int)pkt->steer * 127) / 100;    // -127..127

            if (drive > 127) drive = 127;
            if (drive < -127) drive = -127;
            if (turn > 127) turn = 127;
            if (turn < -127) turn = -127;

            // Inverted drive axis matching car_hardware.cpp: ly = 128 - drive
            global_joy.ly = 128 - drive;
            global_joy.ry = 128 - drive;
            global_joy.lx = 128 + turn;
            global_joy.rx = 128;
            global_joy.btns = 8;
        }

        car_set_headlight(pkt->lights != 0);
        return;
    }

    // 2. Legacy pyCar Discover Handshake
    if (len == 14 && memcmp(data, "pyCAR_DISCOVER", 14) == 0) {
        if (!has_espnow_peer) {
            memcpy(controller_mac, info->src_addr, 6);
            if (!esp_now_is_peer_exist(controller_mac)) {
                esp_now_peer_info_t peerInfo = {};
                memcpy(peerInfo.peer_addr, controller_mac, 6);
                peerInfo.channel = 1;
                peerInfo.ifidx = WIFI_IF_STA;
                peerInfo.encrypt = false;
                esp_now_add_peer(&peerInfo);
            }
            has_espnow_peer = true;
        }
        esp_now_send(info->src_addr, (const uint8_t*)"pyCAR_ACK", 9);
        return;
    } 

    // 3. Legacy 6-Byte Gamepad Controller Packet ('C' = 67)
    if (len == 6 && data[0] == 67) {
        last_remote_cmd_time = esp_timer_get_time() / 1000;
        has_espnow_peer = true;
        global_joy.lx = data[1];
        global_joy.ly = 255 - data[2];
        global_joy.rx = data[3];
        global_joy.ry = 255 - data[4];
        global_joy.btns = data[5];
    }
}

void comms_espnow_init() {
    esp_netif_init();
    esp_event_loop_create_default();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    esp_wifi_init(&cfg);
    esp_wifi_set_mode(WIFI_MODE_STA);
    esp_wifi_start();
    esp_wifi_set_channel(1, WIFI_SECOND_CHAN_NONE);
    
    esp_now_init();
    esp_now_register_recv_cb(espnow_recv_cb);

    // Register broadcast peer so the car can reply if needed
    const uint8_t bcast[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
    if (!esp_now_is_peer_exist(bcast)) {
        esp_now_peer_info_t bcastInfo = {};
        memcpy(bcastInfo.peer_addr, bcast, 6);
        bcastInfo.channel = 1;
        bcastInfo.ifidx = WIFI_IF_STA;
        bcastInfo.encrypt = false;
        esp_now_add_peer(&bcastInfo);
    }
    ESP_LOGI(TAG, "ESP-NOW initialized on Channel 1 (STA)");
}