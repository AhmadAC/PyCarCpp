#pragma once
#include <stdint.h>
#include <stdbool.h>

// Shared Joystick Data matching the Python Controller Packet format
struct JoyMsg {
    uint8_t magic; // 67
    uint8_t lx;
    uint8_t ly;
    uint8_t rx;
    uint8_t ry;
    uint8_t btns;
};

// Packet structure sent by the EspWatch Car app (robot_link.h)
struct __attribute__((packed)) WatchCarPacket {
    uint8_t magic[2];   // 'W', 'C'
    uint8_t seq;
    int8_t  throttle;   // -100 (backward) .. +100 (forward)
    int8_t  steer;      // -100 (left) .. +100 (right)
    uint8_t lights;     // 0 = off, 1 = on
    uint8_t cmd;        // 0 stop, 1 forward, 2 back, 3 left, 4 right
    uint8_t speed;      // 0..100
};

extern volatile JoyMsg global_joy;
extern volatile bool has_espnow_peer;
extern volatile bool is_ap_mode_active;
extern volatile int64_t last_remote_cmd_time;

// Export states so they can be accessed by the Wi-Fi remote controls
extern bool headlight_state;
extern bool line_follower_state;

// Subsystem initializers
void car_hardware_init();
void car_hardware_loop();
void car_set_headlight(bool enable);
void car_set_line_follower(bool enable);
void display_init();
void display_update(bool wifi_on, bool ble_on, bool line_on, bool light_on, float dist, float gap, bool fw, bool bw, bool lt, bool rt, bool espnow_on);

void comms_espnow_init();
void comms_ble_init();
void comms_wifi_ap_init();
void comms_wifi_sta_connect(const char* ssid, const char* pass);
void process_remote_command(const char* payload);
void process_serial_command(const char* cmd);