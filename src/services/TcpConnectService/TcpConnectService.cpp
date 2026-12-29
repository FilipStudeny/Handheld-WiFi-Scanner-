#include "services/TcpConnectService/TcpConnectService.h"
#include "utils/Networking/socket_utils.h"
#include "utils/Networking/network_target.h"
#include "constants.h"

#include <WiFi.h>
#include <lwip/sockets.h>
#include <lwip/inet.h>
#include <fcntl.h>
#include <errno.h>
#include <unistd.h>

#pragma region Lifecycle

void TcpConnectService::CloseSocket() {
    SocketUtils::Close(socketFd);
}
void TcpConnectService::ClearTcpTest() {
    CloseSocket();
    dnsResolver.ClearDnsQuery();
    status = Status::Idle;
    connectionStatusMessage = Messages::Common::MSG_READY;
    resolvedIpv4Address = IPAddress(0, 0, 0, 0);
    connectionDurationMs = 0;
    connectionStartedAtMs = 0;
    connectionPort = 0;
}

#pragma endregion Lifecycle

#pragma region Result Handling

bool TcpConnectService::FinishTcpTest(Status connectionResult, const String& text) {
    CloseSocket();
    dnsResolver.ClearDnsQuery();
    status = connectionResult;
    connectionStatusMessage = text;
    return connectionResult == Status::Connected;
}
bool TcpConnectService::ReportTcpConnectionError(int socketErrorCode) {
    if (socketErrorCode == ECONNREFUSED) {
        return FinishTcpTest(Status::Refused, Messages::Tcp::MSG_CONNECTION_REFUSED);
    }
    if (socketErrorCode == ETIMEDOUT) {
        return FinishTcpTest(Status::Timeout, Messages::Common::MSG_CONNECTION_TIMED_OUT);
    }
    return FinishTcpTest(Status::Error, Messages::Tcp::MSG_SOCKET_ERROR + String(socketErrorCode));
}

#pragma endregion Result Handling

#pragma region Connection Setup

// Resolve the target before opening the socket
bool TcpConnectService::TestTcpConnection(const String& targetHostname, uint16_t targetPort) {
    ClearTcpTest();

    if (WiFi.status() != WL_CONNECTED || !targetPort) {
        return FinishTcpTest(Status::Error, Messages::Tcp::MSG_WIFI_AND_VALID_PORT_REQUIRED);
    }
    connectionPort = targetPort;
    const auto resolutionStatus = NetworkTarget::ResolveIpv4Address(targetHostname, dnsResolver, resolvedIpv4Address);
    if (resolutionStatus == NetworkTarget::ResolutionStatus::AddressReady) {
        return TryToOpenTcpConnection();
    }
    if (resolutionStatus == NetworkTarget::ResolutionStatus::ResolutionFailed) {
        return FinishTcpTest(Status::Error, String(dnsResolver.GetMessage()));
    }
    status = Status::Resolving;
    connectionStatusMessage = Messages::Common::MSG_RESOLVING_HOSTNAME;
    return true;
}

// Start a nonblocking TCP connection
bool TcpConnectService::TryToOpenTcpConnection() {
    socketFd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (socketFd < 0) {
        return ReportTcpConnectionError(errno);
    }
    if (!SocketUtils::SetNonBlocking(socketFd)) {
        return ReportTcpConnectionError(errno);
    }

    sockaddr_in serverSocketAddress{};
    serverSocketAddress.sin_family = AF_INET;

    serverSocketAddress.sin_port = htons(connectionPort);
    const String ip = resolvedIpv4Address.toString();
    if (inet_pton(AF_INET, ip.c_str(), &serverSocketAddress.sin_addr) != 1) {
        return FinishTcpTest(Status::Error, Messages::Common::MSG_INVALID_IPV4_ADDRESS);
    }
    connectionStartedAtMs = millis();

    const int connectionResult = connect(socketFd, reinterpret_cast<sockaddr*>(&serverSocketAddress), sizeof(serverSocketAddress));
    if (connectionResult == 0) {
        connectionDurationMs = millis() - connectionStartedAtMs;
        return FinishTcpTest(Status::Connected, Messages::Tcp::MSG_TCP_CONNECTION_ESTABLISHED);
    }
    const int socketErrorCode = errno;
    if (socketErrorCode != EINPROGRESS && socketErrorCode != EWOULDBLOCK && socketErrorCode != EALREADY) {
        connectionDurationMs = millis() - connectionStartedAtMs;
        return ReportTcpConnectionError(socketErrorCode);
    }
    status = Status::Connecting;
    connectionStatusMessage = Messages::Common::MSG_CONNECTING;
    return true;
}

#pragma endregion Connection Setup

#pragma region Update

// Check the socket result and elapsed time
bool TcpConnectService::CheckTcpConnection() {
    if (!IsBusy()) {
        return false;
    }
    if (WiFi.status() != WL_CONNECTED) {
        FinishTcpTest(Status::Error, Messages::Common::MSG_WIFI_DISCONNECTED);
        return true;
    }
    if (status == Status::Resolving) {
        const auto resolutionStatus = NetworkTarget::CheckAddressResolution(dnsResolver, resolvedIpv4Address);
        if (resolutionStatus == NetworkTarget::ResolutionStatus::AddressReady) {
            TryToOpenTcpConnection();
            return true;
        }
        if (resolutionStatus == NetworkTarget::ResolutionStatus::ResolutionFailed) {
            FinishTcpTest(Status::Error, String(dnsResolver.GetMessage()));
            return true;
        }
        return false;
    }
    fd_set writable;
    fd_set errors;
    FD_ZERO(&writable);
    FD_ZERO(&errors);
    FD_SET(socketFd, &writable);
    FD_SET(socketFd, &errors);
    timeval timeout{};

    const int ready = select(socketFd + 1, nullptr, &writable, &errors, &timeout);
    if (ready > 0) {
        int socketErrorCode = 0;
        socklen_t length = sizeof(socketErrorCode);
        connectionDurationMs = millis() - connectionStartedAtMs;
        if (getsockopt(socketFd, SOL_SOCKET, SO_ERROR, &socketErrorCode, &length) < 0) {
            ReportTcpConnectionError(errno);
        } else if (socketErrorCode) {
            ReportTcpConnectionError(socketErrorCode);
        } else if (FD_ISSET(socketFd, &writable)) {
            FinishTcpTest(Status::Connected, Messages::Tcp::MSG_TCP_CONNECTION_ESTABLISHED);
        } else {
            FinishTcpTest(Status::Error, Messages::Tcp::MSG_SOCKET_EXCEPTION);
        }
        return true;
    }
    if (ready < 0 && errno != EINTR) {
        connectionDurationMs = millis() - connectionStartedAtMs;
        ReportTcpConnectionError(errno);
        return true;
    }

    if (millis() - connectionStartedAtMs >= NetworkConfig::TCP_TIMEOUT_MS) {
        connectionDurationMs = millis() - connectionStartedAtMs;
        FinishTcpTest(Status::Timeout, Messages::Tcp::MSG_NO_RESPONSE_WITHIN +
                                    String(NetworkConfig::TCP_TIMEOUT_MS / 1000.0f,
                                           NetworkConfig::TCP_TIMEOUT_MS % 1000 ? 3 : 0) +
                                    Messages::Tcp::UNIT_SECONDS);
        return true;
    }
    return false;
}

#pragma endregion Update
