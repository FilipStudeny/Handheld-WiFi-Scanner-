#pragma once

#include "constants.h"
#include "types.h"
#include <Arduino.h>
#include "services/DnsResolver/DnsResolver.h"

// Tests TCP connectivity without blocking
class TcpConnectService {
public:
    using Status = TcpStatus;
    TcpConnectService() = default;
    TcpConnectService(const TcpConnectService&) = delete;
    TcpConnectService& operator=(const TcpConnectService&) = delete;
    ~TcpConnectService() {
        ClearTcpTest();
    }
    bool TestTcpConnection(const String& targetHostname, uint16_t connectionPort);
    bool CheckTcpConnection();
    void ClearTcpTest();
    bool IsBusy() const { return status == Status::Resolving || status == Status::Connecting; }
    Status GetStatus() const { return status; }
    const String& GetMessage() const { return connectionStatusMessage; }
    IPAddress GetAddress() const { return resolvedIpv4Address; }
    uint32_t GetDurationMs() const { return connectionDurationMs; }

private:
    DnsResolver dnsResolver;
    Status status = Status::Idle;
    String connectionStatusMessage = Messages::Common::MSG_READY;
    IPAddress resolvedIpv4Address;

    int socketFd = -1;

    uint16_t connectionPort = 0;
    uint32_t connectionStartedAtMs = 0;
    uint32_t connectionDurationMs = 0;
    bool TryToOpenTcpConnection();

    void CloseSocket();
    bool FinishTcpTest(Status connectionResult, const String& text);

    bool ReportTcpConnectionError(int socketErrorCode);
};
