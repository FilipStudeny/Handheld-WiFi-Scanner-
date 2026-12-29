#pragma once

#include <stdint.h>
#include <stddef.h>

// Network limits and timing settings
namespace NetworkConfig {
    constexpr int MAX_WIFI_NETWORKS = 60;

    constexpr int MAX_READABLE_SCAN_RESULTS = 256;

    constexpr uint32_t WIFI_CONNECT_TIMEOUT_MS = 15000;

    constexpr uint32_t WIFI_RETRY_MIN_MS = 5000;

    constexpr uint32_t WIFI_RETRY_MAX_MS = 60000;

    constexpr uint32_t WIFI_STATE_SAMPLE_MS = 500;

    constexpr uint32_t DNS_TIMEOUT_MS = 4000;
    constexpr uint32_t TCP_TIMEOUT_MS = 4000;
    constexpr uint32_t PING_INTERVAL_MS = 1000;
    constexpr uint32_t PING_TIMEOUT_MS = 1000;
    constexpr uint32_t TRACEROUTE_TIMEOUT_MS = 1000;

    constexpr uint32_t ACTIVITY_SAMPLE_MS = 1000;
    constexpr uint32_t LAN_PROBE_TIMEOUT_MS = 500;
    constexpr uint32_t LAN_MIN_PROBE_INTERVAL_MS = 35;
    constexpr char HEALTH_TCP_HOST[] = "1.1.1.1";
    constexpr uint16_t HEALTH_TCP_PORT = 443;
    constexpr uint16_t DEFAULT_TCP_PORT = 443;
    constexpr uint32_t HEALTH_PING_COUNT = 3;
    constexpr uint32_t DEFAULT_PING_COUNT = 5;
    constexpr uint32_t MEDIUM_PING_COUNT = 10;

    constexpr uint32_t MAX_PING_COUNT = 20;

    constexpr uint32_t LOCATOR_CONNECTED_SAMPLE_MS = 1000;

    constexpr uint32_t LOCATOR_SCAN_INTERVAL_MS = 5000;
    constexpr uint32_t SIGNAL_SAMPLE_MS = 1000;

    constexpr size_t SIGNAL_HISTORY_CAPACITY = 60;
    constexpr int ACTIVITY_HISTORY_CAPACITY = 60;
    constexpr int LOCATOR_HISTORY_CAPACITY = 48;
    constexpr char DEFAULT_SUBNET[] = "192.168.1.1/24";
    constexpr int EVENT_LOG_CAPACITY = 64;
    constexpr char DEFAULT_PING_HOST[] = "8.8.8.8";
    constexpr char DEFAULT_DNS_HOST[] = "example.com";

    static_assert(MAX_WIFI_NETWORKS > 0 && MAX_WIFI_NETWORKS <= MAX_READABLE_SCAN_RESULTS &&
                      MAX_READABLE_SCAN_RESULTS <= 256,
                  "Invalid scan capacity");
    static_assert(HEALTH_PING_COUNT > 0 && HEALTH_PING_COUNT <= MAX_PING_COUNT && DEFAULT_PING_COUNT > 0 &&
                      DEFAULT_PING_COUNT <= MEDIUM_PING_COUNT && MEDIUM_PING_COUNT <= MAX_PING_COUNT,
                  "Invalid ping counts");
    static_assert(SIGNAL_HISTORY_CAPACITY > 1 && SIGNAL_SAMPLE_MS > 0 && ACTIVITY_HISTORY_CAPACITY > 0 &&
                      LOCATOR_HISTORY_CAPACITY > 0 && EVENT_LOG_CAPACITY > 0,
                  "Invalid history settings");
}
