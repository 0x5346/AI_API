#pragma once

#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

// ============================================================================
// 1. Сеть и адреса (Chasing M2 Pro)
// ============================================================================
#define ROV_IP                      "192.168.1.88"
#define ROV_MAVLINK_PORT            14550
#define ROV_STATUS_PORT             8500
#define ROV_HTTP_PORT               80
#define ROV_RTSP_URL                "rtsp://admin:admin@192.168.1.88:8554/stream/0/0"

#define ROV_HEARTBEAT_INTERVAL_MS   1000
#define ROV_RC_SEND_INTERVAL_MS     50      // 20 Hz отправки RC_CHANNELS_OVERRIDE
#define ROV_TIMEOUT_MS              3000    // Потеря связи при отсутствии пакетов > 3s

#define ROV_STATUS_PKT_ID           0x03
#define ROV_STATUS_PKT_TYPE         0x01

#define ROV_API_CAPTURE             "/v1/capture"
#define ROV_API_MEDIAS              "/v1/medias"

// ============================================================================
// 2. Протокол MAVLink v1
// ============================================================================
#define MAVLINK_V1_STX              0xFE
#define MAVLINK_SYS_ID              0xFF
#define MAVLINK_COMP_ID             0xBE
#define ROV_TARGET_SYS_ID           1
#define ROV_TARGET_COMP_ID          1

#define MAVLINK_MSG_ID_HEARTBEAT            0
#define MAVLINK_MSG_ID_RC_CHANNELS_OVERRIDE 70
#define MAVLINK_MSG_ID_COMMAND_LONG         76

#define MAV_CMD_COMPONENT_ARM_DISARM        400
#define MAV_MODE_FLAG_SAFETY_ARMED          0b10000000

#define ROV_CMD_LOCK                1.0f
#define ROV_CMD_UNLOCK              0.0f

// ============================================================================
// 3. Каналы RC_CHANNELS_OVERRIDE (1100..1900, нейтраль 1500)
// ============================================================================
#define RC_MIN                      1100
#define RC_NEUTRAL                  1500
#define RC_MAX                      1900
#define RC_IGNORE                   UINT16_MAX
#define RC_RELEASE                  0

#define RC_UPWARD                   RC_MAX
#define RC_DOWNWARD                 RC_MIN

#define RC_PITCH_UP                 RC_MIN
#define RC_PITCH_DOWN               RC_MAX

#define RC_FORWARD                  RC_MAX
#define RC_BACKWARD                 RC_MIN

#define RC_PAN_LEFT                 RC_MIN
#define RC_PAN_RIGHT                RC_MAX

#define RC_LEFT                     RC_MIN
#define RC_RIGHT                    RC_MAX

#define RC_ROLL_LEFT                RC_MAX
#define RC_ROLL_RIGHT               RC_MIN

// ============================================================================
// 4. Бинарные структуры (packed) и состояние
// ============================================================================
#pragma pack(push, 1)

struct MavlinkV1Header {
    uint8_t stx;
    uint8_t len;
    uint8_t seq;
    uint8_t sysid;
    uint8_t compid;
    uint8_t msgid;
};

struct MavlinkHeartbeat {
    uint32_t custom_mode;
    uint8_t  type;
    uint8_t  autopilot;
    uint8_t  base_mode;
    uint8_t  system_status;
    uint8_t  mavlink_version;
};

struct MavlinkCommandLong {
    float    param1;
    float    param2;
    float    param3;
    float    param4;
    float    param5;
    float    param6;
    float    param7;
    uint16_t command;
    uint8_t  target_system;
    uint8_t  target_component;
    uint8_t  confirmation;
};

struct MavlinkRcChannelsOverride {
    uint16_t chan1_raw; // up / down
    uint16_t chan2_raw; // pitch
    uint16_t chan3_raw; // forward / backward
    uint16_t chan4_raw; // yaw (pan)
    uint16_t chan5_raw; // left / right
    uint16_t chan6_raw; // unused
    uint16_t chan7_raw; // roll
    uint16_t chan8_raw; // unused
    uint8_t  target_system;
    uint8_t  target_component;
};

struct RovStatusHeader {
    uint8_t  id;            // 0x03
    uint8_t  version;
    uint8_t  reserve1[2];
    uint32_t len;           // Длина JSON
    uint8_t  type;          // 0x01
    uint8_t  reserve2[3];
};

#pragma pack(pop)

struct RovTelemetry {
    float       pitch = 0.0f;
    float       roll = 0.0f;
    float       yaw = 0.0f;
    float       depth = 0.0f;
    int32_t     lat = 0;
    int32_t     lon = 0;
    float       temperature = 0.0f;
    int         battery_remain = -1;
    uint16_t    battery_volt_mv = 0;
    int16_t     gyro_x = 0;
    int16_t     gyro_y = 0;
    int16_t     gyro_z = 0;
    std::string raw_json;
};

class DronDriver {
public:
    DronDriver();
    ~DronDriver();

    DronDriver(const DronDriver&) = delete;
    DronDriver& operator=(const DronDriver&) = delete;

    // Запуск и остановка фоновых потоков (MAVLink + приём телеметрии)
    bool start();
    void stop();

    // Блокировка / разблокировка (ARM / DISARM)
    bool setArmed(bool unlock);
    bool isArmed() const { return armed_.load(std::memory_order_acquire); }
    bool isConnected() const { return connected_.load(std::memory_order_acquire); }

    // Управление каналами (1100..1900, 1500 = нейтраль)
    void setChannels(uint16_t chan1_ud,
        uint16_t chan2_pitch,
        uint16_t chan3_fb,
        uint16_t chan4_yaw,
        uint16_t chan5_lr,
        uint16_t chan7_roll);
    void neutralChannels();

    // Удобные хелперы под кнопки
    void moveForward(uint16_t pwm = RC_FORWARD);
    void moveBackward(uint16_t pwm = RC_BACKWARD);
    void moveLeft(uint16_t pwm = RC_LEFT);
    void moveRight(uint16_t pwm = RC_RIGHT);
    void moveUpward(uint16_t pwm = RC_UPWARD);
    void moveDownward(uint16_t pwm = RC_DOWNWARD);
    void stopLinear();

    void panLeft(uint16_t pwm = RC_PAN_LEFT);
    void panRight(uint16_t pwm = RC_PAN_RIGHT);
    void stopPan();

    void pitchUp(uint16_t pwm = RC_PITCH_UP);
    void pitchDown(uint16_t pwm = RC_PITCH_DOWN);
    void stopPitch();

    void rollLeft(uint16_t pwm = RC_ROLL_LEFT);
    void rollRight(uint16_t pwm = RC_ROLL_RIGHT);
    void stopRoll();

    // Последняя полученная телеметрия (:8500)
    RovTelemetry getTelemetry() const;

    // Камера через HTTP API (:80)
    bool takePhoto();
    bool listMedias(std::string& out_body);
    bool downloadMedia(const std::string& filename, std::vector<uint8_t>& out_bytes);

private:
    void mavlinkLoop();
    void telemetryLoop();

    bool sendMavlinkMessage(uint8_t msgid, const void* payload, uint8_t payload_len, uint8_t crc_extra);
    void sendHeartbeat();
    void sendRcOverride();
    void sendArmCommand(bool unlock);
    void parseMavlinkBuffer(const uint8_t* data, size_t len);
    static void parseTelemetryJson(const std::string& json, RovTelemetry& out);

    static uint16_t crcAccumulate(uint8_t b, uint16_t crc);
    static uint16_t crcCalculate(const uint8_t* buf, size_t len, uint8_t crc_extra);

    std::atomic<bool> running_{ false };
    std::atomic<bool> connected_{ false };
    std::atomic<bool> armed_{ false };
    std::atomic<uint64_t> last_rx_tick_ms_{ 0 };
    std::atomic<uint8_t> seq_{ 0 };

    std::atomic<uint16_t> chan1_{ RC_NEUTRAL };
    std::atomic<uint16_t> chan2_{ RC_NEUTRAL };
    std::atomic<uint16_t> chan3_{ RC_NEUTRAL };
    std::atomic<uint16_t> chan4_{ RC_NEUTRAL };
    std::atomic<uint16_t> chan5_{ RC_NEUTRAL };
    std::atomic<uint16_t> chan6_{ RC_IGNORE };
    std::atomic<uint16_t> chan7_{ RC_NEUTRAL };
    std::atomic<uint16_t> chan8_{ RC_IGNORE };

    // Отдельный сокет для отправки (поток MAVLink) и приёма (поток телеметрии)
    intptr_t mav_sock_ = -1; // SOCKET без тяжёлых заголовков в .h
    intptr_t tel_sock_ = -1;

    std::thread mav_thread_;
    std::thread tel_thread_;

    mutable std::mutex telem_mutex_;
    RovTelemetry telemetry_;

    mutable std::mutex http_mutex_;
};