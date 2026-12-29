#pragma once

#include <stdint.h>
#include <stddef.h>

// Shared application text
namespace Messages {

#pragma region Common

    namespace Common {
        constexpr char UNIT_MS[] = " ms";
        constexpr char UNIT_DBM[] = " dBm";
        constexpr char UNIT_DBM_SPACE[] = " dBm ";
        constexpr char UNIT_DBM_SLASH[] = " dBm / ";
        constexpr char UNIT_DBM_SEPARATOR[] = " dBm | ";
        constexpr char UNIT_DBM_CHANNEL[] = " dBm | CH ";
        constexpr char UNIT_MHZ[] = " MHz";
        constexpr char UNIT_MHZ_SEPARATOR[] = " MHz | ";
        constexpr char UNIT_MIB[] = " MiB";
        constexpr char UNIT_KIB[] = " KiB";
        constexpr char UNIT_BYTES[] = " B";
        constexpr char SEPARATOR_PIPE[] = " | ";
        constexpr char SEPARATOR_CHANNEL[] = " | Ch ";
        constexpr char SEPARATOR_CHANNEL_UPPER[] = " | CH ";
        constexpr char SEPARATOR_LABEL[] = ": ";
        constexpr char SEPARATOR_SLASH[] = " / ";
        constexpr char SEPARATOR_RANGE[] = " - ";
        constexpr char MSG_NO_VALUE[] = "--";
        constexpr char MSG_DASH[] = "-";
        constexpr char MSG_NO_RANGE[] = "--/--/--";

        constexpr char MSG_WARNING_MARK[] = " !";
        constexpr char UNIT_PERCENT[] = "%";
        constexpr char UNIT_PERCENT_CLOSE[] = "%)";

        constexpr char FORMAT_HOST_COUNT[] = "%llu";

        constexpr char FORMAT_MAC[] = "%02X:%02X:%02X:%02X:%02X:%02X";

        constexpr char MSG_BSSID[] = "BSSID: ";
        constexpr char MSG_CANCEL[] = "Cancel";
        constexpr char MSG_CANCEL_CLEAR[] = "Cancel/Clear";
        constexpr char MSG_CANNOT_SET_IP_TTL[] = "Cannot set IP TTL";
        constexpr char MSG_CHANNELS[] = "Channels";
        constexpr char MSG_CLEAR[] = "Clear";
        constexpr char MSG_CONNECTED[] = "Connected";
        constexpr char MSG_CONNECTING[] = "Connecting...";
        constexpr char MSG_CONNECTION_FAILED[] = "Connection failed";
        constexpr char MSG_CONNECTION_TIMED_OUT[] = "Connection timed out";
        constexpr char MSG_CONNECT_TO_WIFI_FIRST[] = "Connect to WiFi first";
        constexpr char MSG_DEVICE[] = "Device";
        constexpr char MSG_DISCONNECTED[] = "Disconnected";
        constexpr char MSG_DNS_LOOKUP[] = "DNS lookup";
        constexpr char MSG_ENTER_IPV4_OR_HOSTNAME[] = "Enter IPv4 or hostname";
        constexpr char MSG_ENTER_IP_OR_HOSTNAME[] = "Enter IP or hostname";
        constexpr char MSG_FAIR[] = "Fair";
        constexpr char MSG_FINISHED[] = "Finished";
        constexpr char MSG_GATEWAY[] = "Gateway";
        constexpr char MSG_HEALTH[] = "Health";
        constexpr char MSG_HIDDEN[] = "<hidden>";
        constexpr char MSG_ICMP_SEND_FAILED[] = "ICMP send failed";
        constexpr char MSG_ICMP_RECEIVE_FAILED[] = "ICMP receive failed";
        constexpr char MSG_INVALID_DNS_ADDRESS[] = "Invalid DNS address";
        constexpr char MSG_INVALID_IPV4_ADDRESS[] = "Invalid IPv4 address";
        constexpr char MSG_IP[] = "IP: ";
        constexpr char MSG_IPV4[] = "IPv4: ";
        constexpr char MSG_MASK[] = "Mask: ";
        constexpr char MSG_NETWORK[] = "Network: ";
        constexpr char MSG_NOT_CONNECTED[] = "Not connected";
        constexpr char MSG_OFFLINE[] = "Offline";
        constexpr char MSG_OTHER[] = "Other";
        constexpr char MSG_PAUSE[] = "Pause";
        constexpr char MSG_PAUSED[] = "Paused";
        constexpr char MSG_PING[] = "Ping";
        constexpr char MSG_RAW_ICMP_SOCKET_UNAVAILABLE[] = "Raw ICMP socket unavailable";
        constexpr char MSG_READY[] = "Ready";
        constexpr char MSG_RESOLVING[] = "Resolving...";
        constexpr char MSG_RESOLVING_HOSTNAME[] = "Resolving hostname...";
        constexpr char MSG_RESUME[] = "Resume";
        constexpr char MSG_SCAN[] = "Scan";
        constexpr char MSG_SCANNING[] = "Scanning";
        constexpr char MSG_SCANNING_IN_PROGRESS[] = "Scanning...";
        constexpr char MSG_SETTINGS[] = "Settings";
        constexpr char MSG_SIGNAL[] = "Signal";
        constexpr char MSG_SOCKET_SETUP_FAILED[] = "Socket setup failed";
        constexpr char MSG_START[] = "Start";
        constexpr char MSG_STOP[] = "Stop";
        constexpr char MSG_STOPPED[] = "Stopped";
        constexpr char MSG_SUBNET[] = "Subnet";
        constexpr char MSG_TCP_TEST[] = "TCP test";
        constexpr char MSG_BAND_24_GHZ[] = "2.4 GHz";
        constexpr char MSG_BAND_5_GHZ[] = "5 GHz";
        constexpr char MSG_TOOLS[] = "Tools";
        constexpr char MSG_TRACEROUTE[] = "Traceroute";
        constexpr char MSG_UNAVAILABLE[] = "Unavailable";
        constexpr char MSG_UNKNOWN[] = "Unknown";
        constexpr char MSG_WEAK[] = "Weak";
        constexpr char MSG_WIFI[] = "WiFi";
        constexpr char MSG_WIFI_DISCONNECTED[] = "WiFi disconnected";
        constexpr char MSG_WI_FI[] = "Wi-Fi";
        constexpr char MSG_WI_FI_CONNECTION[] = "Wi-Fi connection";
    }

#pragma endregion Common

#pragma region Activity

    namespace Activity {
        constexpr char MSG_CONNECTED_CHANNEL_ONLY[] = "Connected channel only";
        constexpr char MSG_CONNECT_WIFI_WAIT_FOR_RADIO[] = "Connect WiFi; wait for radio";
        constexpr char MSG_CTRL[] = "% | Ctrl ";
        constexpr char MSG_DATA[] = "% | Data ";
        constexpr char MSG_FRAMES_S_RSSI[] = " frames/s | RSSI ";
        constexpr char MSG_NO_FRAME_SAMPLE[] = "-- frames/s | RSSI --";
        constexpr char MSG_LAST[] = "Last ";
        constexpr char MSG_SAMPLES_FRAMES_S[] = " samples | frames/s";
        constexpr char MSG_MGMT[] = "Mgmt ";
        constexpr char MSG_MGMT_CTRL_DATA[] = "Mgmt -- | Ctrl -- | Data --";
        constexpr char MSG_MONITORING_CONNECTED_CHANNEL[] = "Monitoring connected channel";
        constexpr char MSG_NO_VALID_CHANNEL[] = "No valid channel";
        constexpr char MSG_OBSERVED_CALLBACKS_NOT_AIRTIME_OR_THROUGHPUT[] =
            "Observed callbacks, not airtime or throughput";
        constexpr char MSG_RADIO_CHANGED_RESTART_MONITOR[] = "Radio changed; restart monitor";
        constexpr char MSG_START_FAILED[] = "Start failed: ";
        constexpr char MSG_STOPPED_LAST_SAMPLE[] = "Stopped | last sample";
        constexpr char MSG_STOP_ERROR[] = "Stop error: ";
        constexpr char MSG_TAP_START_TO_MONITOR[] = "Tap Start to monitor";
        constexpr char MSG_WIFI_ACTIVITY[] = "WiFi Activity";
    }

#pragma endregion Activity

#pragma region Calibration

    namespace Calibration {
        constexpr char MSG_CALIBRATION_NOT_SAVED[] = "Calibration not saved";
        constexpr char MSG_CALIBRATION_SAVED[] = "Calibration saved";
        constexpr char MSG_POINT[] = "Point ";
        constexpr char MSG_TOUCH_THE_CROSSHAIR[] = "Touch the crosshair";
        constexpr char MSG_TRY_CALIBRATION_AGAIN[] = "Try calibration again";
    }

#pragma endregion Calibration

#pragma region Channel

    namespace Channel {
        constexpr char MSG_APS[] = " APs | ";
        constexpr char MSG_CH[] = "CH ";
        constexpr char MSG_NEXT_RANGE[] = "Next range";
        constexpr char MSG_NO_APS_DETECTED_IN_THIS_BAND[] = "No APs detected in this band";
        constexpr char MSG_NO_SCAN_RESULTS_YET[] = "No scan results yet";
        constexpr char MSG_PARTIAL[] = " (partial)";
        constexpr char MSG_SCANNING_NEARBY_ACCESS_POINTS[] = "Scanning nearby access points...";
        constexpr char MSG_SCAN_FAILED_TAP_SCAN_TO_RETRY[] = "Scan failed - tap Scan to retry";
        constexpr char MSG_SHOW_AP_LIST[] = "Show AP list";
        constexpr char MSG_SHOW_GRAPH[] = "Show graph";
        constexpr char MSG_TAP_SCAN[] = "Tap Scan";
        constexpr char MSG_TOTAL[] = " total";
        constexpr char MSG_WAITING_FOR_WIFI_RADIO[] = "Waiting for WiFi radio...";
        constexpr char MSG_AP_COUNT_CH[] = "AP count | ch ";
        constexpr char MSG_STRONG[] = "Strong";
        constexpr char MSG_TEXT_0_NOT_SEEN[] = "0 = not seen";
    }

#pragma endregion Channel

#pragma region Device

    namespace Device {
        constexpr char MSG_ACCESS_POINT[] = "Access point";
        constexpr char MSG_ADDRESSES[] = "Addresses";
        constexpr char MSG_AP_BSSID[] = "AP BSSID";
        constexpr char MSG_AUTO_RECONNECT[] = "Auto reconnect";
        constexpr char MSG_BAND_CHANNEL[] = "Band / channel";
        constexpr char MSG_CHIP[] = "Chip";
        constexpr char MSG_CONNECTING[] = "Connecting";
        constexpr char MSG_CONNECT_TO_WI_FI_TO_VIEW_LINK_ADDRESSES[] =
            "Connect to Wi-Fi to view link addresses.";
        constexpr char MSG_CORE_S[] = " core(s) / ";
        constexpr char MSG_CPU[] = "CPU";
        constexpr char MSG_DISABLED[] = "Disabled";
        constexpr char MSG_ENABLED[] = "Enabled";
        constexpr char MSG_ESP_IDF[] = "ESP-IDF";
        constexpr char MSG_EXTERNAL_PSRAM[] = "External PSRAM";
        constexpr char MSG_FIRMWARE_IMAGE[] = "Firmware image";
        constexpr char MSG_FLASH_CAPACITY[] = "Flash capacity";
        constexpr char MSG_FLASH_SPEED[] = "Flash speed";
        constexpr char MSG_FREE_MIN_FREE[] = "Free / min free";
        constexpr char MSG_HEAP_FREE[] = "Heap free: ";
        constexpr char MSG_IDLE[] = "Idle";
        constexpr char MSG_INTERNAL_HEAP[] = "Internal heap";
        constexpr char MSG_IPV4_ADDRESS[] = "IPv4 address";
        constexpr char MSG_LARGEST_BLOCK[] = "Largest block";
        constexpr char MSG_MEMORY[] = "Memory";
        constexpr char MSG_NETWORK_ADDRESSES[] = "Network addresses";
        constexpr char MSG_NOT_ASSIGNED[] = "Not assigned";
        constexpr char MSG_NO_ACTIVE_CONNECTION[] = "No active connection";
        constexpr char MSG_OFF[] = "Off";
        constexpr char MSG_OVERVIEW[] = "Overview";
        constexpr char MSG_PRIMARY_DNS[] = "Primary DNS";
        constexpr char MSG_PSRAM[] = " | PSRAM: ";
        constexpr char MSG_RADIO_OPERATION[] = "Radio operation";
        constexpr char MSG_REV[] = " rev ";
        constexpr char MSG_RUNNING_APP_SLOT[] = "Running app slot";
        constexpr char MSG_SAVED_NETWORKS[] = "Saved networks";
        constexpr char MSG_SSID[] = "SSID";
        constexpr char MSG_STATION[] = "Station";
        constexpr char MSG_STATION_AP[] = "Station + AP";
        constexpr char MSG_STATION_MAC[] = "Station MAC";
        constexpr char MSG_STATUS[] = "Status";
        constexpr char MSG_SUBNET_MASK[] = "Subnet mask";
        constexpr char MSG_SYSTEM[] = "System";
        constexpr char MSG_TARGET_SSID[] = "Target SSID";
        constexpr char MSG_TIMED_OUT[] = "Timed out";
        constexpr char MSG_UNAVAILABLE_OR_NOT_ENABLED[] = "Unavailable or not enabled";
        constexpr char MSG_UPTIME[] = "Uptime";
        constexpr char MSG_USED[] = " used (";
        constexpr char MSG_WI_FI_MODE[] = "Wi-Fi mode";
    }

#pragma endregion Device

#pragma region Dns

    namespace Dns {
        constexpr char MSG_DNS[] = "DNS: ";
        constexpr char MSG_DNS_ALIAS_LOOP_OR_LIMIT[] = "DNS alias loop or limit";
        constexpr char MSG_DNS_LOOKUP_FAILED[] = "DNS lookup failed";
        constexpr char MSG_DNS_LOOKUP_TIMED_OUT[] = "DNS lookup timed out";
        constexpr char MSG_DNS_REPLY_TRUNCATED[] = "DNS reply truncated";
        constexpr char MSG_DNS_SEND_FAILED[] = "DNS send failed";
        constexpr char MSG_ENTER_HOSTNAME[] = "Enter hostname";
        constexpr char MSG_INVALID_DNS_ALIAS[] = "Invalid DNS alias";
        constexpr char MSG_INVALID_DNS_REPLY[] = "Invalid DNS reply";
        constexpr char MSG_INVALID_HOSTNAME[] = "Invalid hostname";
        constexpr char MSG_NO_DNS_SERVER_CONFIGURED[] = "No DNS server configured";
        constexpr char MSG_NO_IPV4_DNS_ANSWER[] = "No IPv4 DNS answer";
        constexpr char MSG_READY_IPV4_A_RECORD[] = "Ready (IPv4 A record)";
        constexpr char MSG_RESOLVE[] = "Resolve";
        constexpr char MSG_RESOLVED[] = "Resolved";
        constexpr char MSG_TIME[] = "Time: ";
    }

#pragma endregion Dns

#pragma region Events

    namespace Events {
        constexpr char MSG_AP_ASSOCIATED[] = "AP associated";
        constexpr char MSG_AP_NOT_FOUND[] = "AP not found";
        constexpr char MSG_ASSOCIATION_FAILED[] = "Association failed";
        constexpr char MSG_ASSOCIATION_LEAVE[] = "Association leave";
        constexpr char MSG_AUTHENTICATION_EXPIRED[] = "Authentication expired";
        constexpr char MSG_AUTHENTICATION_FAILED[] = "Authentication failed";
        constexpr char MSG_BACK_TO_EVENTS[] = "Back to events";
        constexpr char MSG_BEACON_TIMEOUT[] = "Beacon timeout";
        constexpr char MSG_CLEAR_ALL_NETWORK_EVENTS[] = "Clear all network events?";
        constexpr char MSG_CLEAR_HISTORY[] = "Clear history";
        constexpr char MSG_DRIVER_REASON_SEE_SDK[] = "Driver reason (see SDK)";
        constexpr char MSG_EVENTS[] = "Events";
        constexpr char MSG_HANDSHAKE_TIMEOUT[] = "Handshake timeout";
        constexpr char MSG_IPV4_ACQUIRED[] = "IPv4 acquired";
        constexpr char MSG_IPV4_LOST[] = "IPv4 lost";
        constexpr char MSG_NO_EVENTS_YET[] = "No events yet";
        constexpr char MSG_REASON[] = "Reason ";
        constexpr char MSG_RECORDING_SINCE_BOOT_UPTIME_TIMESTAMPS[] =
            "Recording since boot | uptime timestamps";
        constexpr char MSG_STATION_INTERFACE[] = "Station interface";
        constexpr char MSG_STATION_STARTED[] = "Station started";
        constexpr char MSG_STATION_STOPPED[] = "Station stopped";
        constexpr char MSG_TEXT_4_WAY_HANDSHAKE_TIMEOUT[] = "4-way handshake timeout";
        constexpr char MSG_EVENTS_OVERWRITTEN[] = " events | overwritten: ";
        constexpr char MSG_UNKNOWN_EVENT[] = "Unknown event";
        constexpr char MSG_UPTIME[] = "Uptime: ";
    }

#pragma endregion Events

#pragma region Header

    namespace Header {
        constexpr char MSG_BACK[] = "Back";
    }

#pragma endregion Header

#pragma region Health

    namespace Health {
        constexpr char MSG_CHECKING_NETWORK[] = "Checking network...";
        constexpr char MSG_CHECKS_FINISHED_REVIEW_EACH_RESULT[] = "Checks finished; review each result.";
        constexpr char MSG_DNS_TARGET[] = "DNS ";
        constexpr char MSG_GATEWAY_ICMP[] = "Gateway ICMP";
        constexpr char MSG_ICMP_MAY_BE_BLOCKED_TCP_IS_NOT_HTTPS[] = "ICMP may be blocked; TCP is not HTTPS.";
        constexpr char MSG_LOCAL_IPV4[] = "Local IPv4";
        constexpr char MSG_MISSING_IPV4[] = "Missing IPv4";
        constexpr char MSG_NOT_TESTED[] = "Not tested";
        constexpr char MSG_NO_GATEWAY_CONFIGURED[] = "No gateway configured";
        constexpr char MSG_NO_ICMP_REPLY[] = "No ICMP reply";
        constexpr char MSG_PINGING_GATEWAY[] = "Pinging gateway...";
        constexpr char MSG_REACHABLE[] = "Reachable, ";
        constexpr char MSG_RUN_CHECK[] = "Run check";
        constexpr char MSG_TESTS_LOCAL_AND_PUBLIC_CONNECTIVITY[] = "Tests local and public connectivity.";
        constexpr char MSG_AVG_SUFFIX[] = ", avg ";
    }

#pragma endregion Health

#pragma region Home

    namespace Home {
        constexpr char MSG_ESP32_C5[] = "ESP32-C5";
        constexpr char MSG_WIFI_DESCRIPTION[] = "Scan, connect and manage saved Wi-Fi";
        constexpr char MSG_TOOLS_DESCRIPTION[] = "Network tests and wireless analysis";
        constexpr char MSG_DEVICE_DESCRIPTION[] = "Connection, memory and system";
        constexpr char MSG_SETTINGS_DESCRIPTION[] = "Theme and touchscreen calibration";
    }

#pragma endregion Home

#pragma region Lan

    namespace Lan {
        constexpr char MSG_ARP_CACHE_ONLY_UNCONFIRMED[] = "ARP cache only (unconfirmed)";
        constexpr char MSG_BACK_TO_RESULTS[] = "Back to results";
        constexpr char MSG_CACHE_MAY_BE_STALE_ONLINE_NOT_PROVEN[] = "Cache may be stale; online not proven";
        constexpr char MSG_CANNOT_BIND_WIFI_ADDRESS[] = "Cannot bind WiFi address";
        constexpr char MSG_CHECKED[] = "Checked: ";
        constexpr char MSG_DEVICE_CONFIGURED_GATEWAY[] = "Device: Configured gateway";
        constexpr char MSG_DEVICE_THIS_ESP32[] = "Device: This ESP32";
        constexpr char MSG_DEVICE_UNKNOWN_TYPE[] = "Device: Unknown type";
        constexpr char MSG_FOUND[] = "   Found: ";
        constexpr char MSG_GATEWAY[] = " (Gateway)";
        constexpr char MSG_HOSTNAMES_ARE_NOT_QUERIED[] = "Hostnames are not queried";
        constexpr char MSG_ICMP_REPLY[] = "ICMP reply: ";
        constexpr char MSG_ICMP_SEND_FAILED_PARTIAL_RESULTS[] = "ICMP send failed (partial results)";
        constexpr char MSG_INCL_SELF[] = " (incl. self)";
        constexpr char MSG_LAN_DISCOVERY[] = "LAN Discovery";
        constexpr char MSG_LOCAL_IP[] = "Local IP: ";
        constexpr char MSG_LOCAL_SUBNET_ONLY_24_32[] = "Local subnet only; /24 - /32";
        constexpr char MSG_MAC[] = "MAC: ";
        constexpr char MSG_MAC_FROM_LOCAL_ARP_CACHE[] = "MAC from local ARP cache";
        constexpr char MSG_NO_OTHER_HOSTS_IN_SUBNET[] = "No other hosts in subnet";
        constexpr char MSG_NO_VALID_SCAN_RANGE[] = "No valid scan range";
        constexpr char MSG_REQUIRES_VALID_24_32_IPV4_SUBNET[] = "Requires valid /24 - /32 IPv4 subnet";
        constexpr char MSG_SELF[] = " (Self)";
        constexpr char MSG_STOPPED_PARTIAL_RESULTS[] = "Stopped (partial results)";
        constexpr char MSG_THIS_ESP32[] = "This ESP32";
        constexpr char MSG_WIFI_INTERFACE_UNAVAILABLE[] = "WiFi interface unavailable";
        constexpr char MSG_WIFI_NETWORK_CHANGED[] = "WiFi network changed";
    }

#pragma endregion Lan

#pragma region Locator

    namespace Locator {
        constexpr char MSG_AP_LOCATOR[] = "AP Locator";
        constexpr char MSG_BEST[] = "Best: ";
        constexpr char MSG_HIDDEN_AP[] = "Hidden AP";
        constexpr char MSG_LIVE[] = "Live: ";
        constexpr char MSG_SAMPLES_VARIABLE_INTERVAL[] = "Samples (variable interval)";
        constexpr char MSG_SCANNING_NEARBY_APS[] = "Scanning nearby APs...";
        constexpr char MSG_SCAN_ACCESS_POINTS[] = "Scan access points";
        constexpr char MSG_SCAN_FAILED[] = "Scan failed";
        constexpr char MSG_SCAN_FAILED_OR_RADIO_BUSY_RETRY[] = "Scan failed or radio busy; retry";
        constexpr char MSG_SELECT_AP[] = "Select AP";
        constexpr char MSG_SELECT_AP_STRONGEST[] = "Select AP (strongest ";
        constexpr char MSG_CLOSE_PAREN[] = ")";
        constexpr char MSG_TAP_GAUGE_FOR_HISTORY[] = "Tap gauge for history";
        constexpr char MSG_TAP_GRAPH_FOR_GAUGE[] = "Tap graph for gauge";
        constexpr char MSG_WAITING_FOR_AP[] = "Waiting for AP";
    }

#pragma endregion Locator

#pragma region Ping

    namespace Ping {
        constexpr char MSG_CANNOT_CREATE_ICMP_SESSION[] = "Cannot create ICMP session";
        constexpr char MSG_CANNOT_START_ICMP_SESSION[] = "Cannot start ICMP session";
        constexpr char MSG_CONNECT_TO_A_NETWORK_FIRST[] = "Connect to a network first.";
        constexpr char MSG_COUNT[] = "Count: ";
        constexpr char MSG_INVALID_IP[] = "Invalid IP";
        constexpr char MSG_INVALID_PACKET_COUNT[] = "Invalid packet count";
        constexpr char MSG_INVALID_TARGET[] = "Invalid target";
        constexpr char MSG_IPV4_ADDRESSES_ONLY[] = "IPv4 addresses only";
        constexpr char MSG_LOSS[] = " Loss: ";
        constexpr char MSG_MIN_AVG_MAX[] = "Min/Avg/Max: ";
        constexpr char MSG_NO_TIMING_STATS[] = "Min/Avg/Max: --";
        constexpr char MSG_NOT_CONNECTED_TO_WIFI[] = "Not connected to WiFi";
        constexpr char MSG_NO_PACKETS_SENT[] = "No packets sent";
        constexpr char MSG_PINGING[] = "Pinging...";
        constexpr char MSG_QUEUE_ALLOCATION_FAILED[] = "Queue allocation failed";
        constexpr char MSG_RECV[] = " Recv: ";
        constexpr char MSG_REPLY[] = "Reply ";
        constexpr char MSG_REQUEST[] = "Request ";
        constexpr char MSG_SENT[] = "Sent: ";
        constexpr char MSG_TIMEOUT_SUFFIX[] = ": timeout";
    }

#pragma endregion Ping

#pragma region Settings

    namespace Settings {
        constexpr char MSG_THEME_NOT_SAVED[] = "Theme could not be saved";
        constexpr char MSG_BLUE[] = "Blue";
        constexpr char MSG_CALIBRATE[] = "Calibrate";
        constexpr char MSG_GREEN[] = "Green";
        constexpr char MSG_INTERFACE_COLOR[] = "Interface color";
        constexpr char MSG_RED[] = "Red";
    }

#pragma endregion Settings

#pragma region Signal

    namespace Signal {
        constexpr char MSG_NO_RSSI_VALUE[] = "-- dBm";
        constexpr char MSG_EXCELLENT[] = "Excellent";
        constexpr char MSG_GOOD[] = "Good";
        constexpr char MSG_LAST[] = "Last: ";
        constexpr char MSG_LIVE[] = "Live";
        constexpr char MSG_NOW[] = "Now: ";
        constexpr char MSG_NO_NETWORK[] = "No network";
        constexpr char MSG_SIGNAL_STRENGTH[] = "Signal strength";
        constexpr char MSG_DBM[] = "dBm";
        constexpr char MSG_NO_SIGNAL_SAMPLE[] = "No signal sample";
        constexpr char MSG_HISTORY_SECONDS[] = "s";
        constexpr char MSG_HISTORY_END[] = "Now";
        constexpr char MSG_HISTORY_LEGEND[] = "Min/Avg/Max dBm | gaps: no data";
    }

#pragma endregion Signal

#pragma region Subnet

    namespace Subnet {
        constexpr char MSG_BROADCAST[] = "Broadcast: ";

        constexpr char MSG_NOT_APPLICABLE[] = "N/A";
        constexpr char MSG_ENTER_IPV4_CIDR[] = "Enter IPv4/CIDR";
        constexpr char MSG_FIRST_HOST[] = "First host: ";
        constexpr char MSG_LAST_HOST[] = "Last host: ";
        constexpr char MSG_P2P[] = " (P2P)";
        constexpr char MSG_USABLE_HOSTS[] = "Usable hosts: ";
        constexpr char MSG_USE_CURRENT_WIFI[] = "Use current WiFi";
        constexpr char MSG_USE_IPV4_PREFIX_E_G_10_0_0_1_24[] = "Use IPv4/prefix, e.g. 10.0.0.1/24";
    }

#pragma endregion Subnet

#pragma region System

#pragma endregion System

#pragma region Tcp

    namespace Tcp {
        constexpr char MSG_CONNECTION_REFUSED[] = "Connection refused";
        constexpr char MSG_ENTER_A_HOST[] = "Enter a host";
        constexpr char MSG_ENTER_A_VALUE[] = "Enter a value";
        constexpr char MSG_ENTER_TCP_PORT[] = "Enter TCP port";
        constexpr char MSG_HANDSHAKE[] = "Handshake: ";
        constexpr char MSG_NO_HANDSHAKE[] = "Handshake: --";
        constexpr char MSG_HOST[] = "Host: ";
        constexpr char MSG_NO_RESPONSE_WITHIN[] = "No response within ";
        constexpr char UNIT_SECONDS[] = " s";
        constexpr char MSG_PORT[] = "Port: ";
        constexpr char MSG_PORT_MUST_BE_1_65535[] = "Port must be 1-65535";
        constexpr char MSG_SOCKET_ERROR[] = "Socket error: ";
        constexpr char MSG_SOCKET_EXCEPTION[] = "Socket exception";
        constexpr char MSG_TCP_CONNECTION_ESTABLISHED[] = "TCP connection established";
        constexpr char MSG_TCP_ONLY_NO_TLS_OR_APPLICATION_TEST[] = "TCP only; no TLS or application test.";
        constexpr char MSG_TEST[] = "Test";
        constexpr char MSG_WIFI_AND_VALID_PORT_REQUIRED[] = "WiFi and valid port required";
    }

#pragma endregion Tcp

#pragma region Tools

    namespace Tools {
        constexpr char MSG_AP_LOCATOR[] = "AP locator";
        constexpr char MSG_CONNECT_TO_WIFI[] = "Connect to WiFi";
        constexpr char MSG_CONNECT_TO_WIFI_FOR_MORE_TOOLS[] = "Connect to WiFi for more tools";
        constexpr char MSG_EVENT_LOG[] = "Event log";
        constexpr char MSG_LAN_DISCOVERY[] = "LAN discovery";
        constexpr char MSG_WIFI_ACTIVITY[] = "WiFi activity";
    }

#pragma endregion Tools

#pragma region Traceroute

    namespace Traceroute {
        constexpr char MSG_DESTINATION_REACHED[] = "Destination reached";
        constexpr char MSG_DESTINATION_UNREACHABLE[] = "Destination unreachable";
        constexpr char MSG_HOP_LIMIT_REACHED[] = "Hop limit reached";

        constexpr char MSG_HOP_PROBE_COLUMN[] = "Hop.Probe";
        constexpr char MSG_ROUTER_IP_COLUMN[] = "Router IP";
        constexpr char MSG_RTT_COLUMN[] = "RTT";
        constexpr char MSG_OK[] = " OK";
        constexpr char MSG_TIMEOUT[] = "* Timeout";
        constexpr char MSG_TRACING[] = "Tracing...";
    }

#pragma endregion Traceroute

#pragma region WiFi

    namespace WiFi {
        constexpr char MSG_AP_MAC[] = "AP MAC: ";
        constexpr char MSG_AUTHENTICATION_NOT_SUPPORTED[] = "Authentication not supported";
        constexpr char MSG_AUTOMATIC_RETRY_SCHEDULED[] = "Automatic retry scheduled";
        constexpr char MSG_CANNOT_START_CONNECTION[] = "Cannot start connection";
        constexpr char MSG_CANNOT_START_SAVED_CONNECTION[] = "Cannot start saved connection";
        constexpr char MSG_CHANGE_PASSWORD[] = "Change password";
        constexpr char MSG_CHECK_THE_PASSWORD_AND_SIGNAL_STRENGTH[] =
            "Check the password and signal strength.";
        constexpr char MSG_CONNECT[] = "Connect";
        constexpr char MSG_CONNECTED[] = " | Connected";
        constexpr char MSG_CONNECTION[] = "Connection";
        constexpr char MSG_CONNECT_USING_SAVED_SSID[] = "Connect using saved SSID";
        constexpr char MSG_COULD_NOT_FORGET_NETWORK[] = "Could not forget network";
        constexpr char MSG_DETAILS[] = "Details";
        constexpr char MSG_WIFI_DETAILS[] = "WiFi details";
        constexpr char MSG_SECURITY_LABEL[] = "Security";
        constexpr char MSG_MASK_SHORT[] = "Mask";
        constexpr char MSG_GATEWAY_SHORT[] = "GW";
        constexpr char MSG_DNS_SHORT[] = "DNS";
        constexpr char MSG_NOT_SCANNED_LABEL[] = "Not scanned";
        constexpr char MSG_DEVICE_MAC[] = "Device MAC: ";
        constexpr char MSG_DISCONNECT[] = "Disconnect";
        constexpr char MSG_DISCONNECT_FAILED[] = "Disconnect failed";
        constexpr char MSG_DNS[] = " DNS: ";
        constexpr char MSG_DOWN[] = "Down";
        constexpr char MSG_ENTERPRISE[] = "Enterprise";
        constexpr char MSG_FORGET[] = "Forget";
        constexpr char MSG_GW[] = " GW: ";
        constexpr char MSG_LIST[] = "List";
        constexpr char MSG_NEARBY[] = "Nearby";
        constexpr char MSG_NETWORK_FORGOTTEN[] = "Network forgotten";
        constexpr char MSG_NOT_SAVED[] = " | Not saved";
        constexpr char MSG_NO_NETWORKS_FOUND[] = "No networks found";
        constexpr char MSG_NO_REMEMBERED_NETWORKS[] = "No remembered networks";
        constexpr char MSG_OPEN[] = "Open";
        constexpr char MSG_PRESS_SCAN_NETWORKS[] = "Press Scan networks";
        constexpr char MSG_RADIO_BUSY[] = "Radio busy";
        constexpr char MSG_RECONNECTING[] = "Reconnecting...";
        constexpr char MSG_REFRESH[] = "Refresh";
        constexpr char MSG_REMEMBERED[] = " | Remembered";
        constexpr char MSG_REMEMBERED_NETWORKS[] = "Remembered networks";
        constexpr char MSG_RETRY[] = "Retry";
        constexpr char MSG_SAVED_SUFFIX[] = " | Saved";
        constexpr char MSG_SAVED_TAB[] = "Saved";
        constexpr char MSG_SCAN_FAILED_TRY_AGAIN[] = "Scan failed. Try again.";
        constexpr char MSG_SEARCHING_FOR_NETWORKS[] = "Searching for networks...";
        constexpr char MSG_SECURITY[] = "Security: ";
        constexpr char MSG_SELECT_A_NETWORK_TO_CONNECT[] = "Select a network to connect.";
        constexpr char MSG_SIGNAL[] = "Signal: ";
        constexpr char MSG_SIGNAL_NOT_SCANNED[] = "Signal: not scanned";
        constexpr char MSG_STOP_RETRY[] = "Stop retry";
        constexpr char MSG_TEXT_0_NETWORKS[] = "0 networks";
        constexpr char MSG_UP[] = "Up";
        constexpr char MSG_USE_8_63_CHARS_OR_64_HEX[] = "Use 8-63 chars or 64 hex";
        constexpr char MSG_WAITING_FOR_THE_ACCESS_POINT[] = "Waiting for the access point...";
        constexpr char MSG_WAITING_TO_RECONNECT[] = "Waiting to reconnect...";
        constexpr char MSG_WEP[] = "WEP";
        constexpr char MSG_WPA[] = "WPA";
        constexpr char MSG_WPA2[] = "WPA2";
        constexpr char MSG_WPA2_WPA3[] = "WPA2/WPA3";
        constexpr char MSG_WPA3[] = "WPA3";
        constexpr char MSG_WPA_WPA2[] = "WPA/WPA2";
    }

#pragma endregion WiFi

}
