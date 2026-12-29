#pragma once

#include "constants.h"
#include "types.h"
#include <Arduino.h>
#include <lwip/sockets.h>
#include "services/DnsResolver/DnsResolver.h"

// Discovers network hops using ICMP probes
class TracerouteService {
public:
    using Status = TracerouteStatus;
    enum { MAX_HOPS = 30, PROBES = 3, MAX_RESULTS = MAX_HOPS * PROBES };
    using Result = TracerouteResult;
    ~TracerouteService() {
        CloseSockets();
    }
    TracerouteService() = default;
    TracerouteService(const TracerouteService&) = delete;
    TracerouteService& operator=(const TracerouteService&) = delete;
    bool TraceRouteToAddress(const String& targetHost);
    bool ProcessTracerouteReplies();
    void StopTraceroute();
    void ClearTracerouteResults();
    bool IsBusy() const { return status == Status::Running || status == Status::Resolving; }
    const String& GetMessage() const { return statusMessage; }
    String GetAddress() const { return destinationAddress; }
    int GetHopCount() const { return storedProbeResultCount; }
    uint32_t GetTracerouteResultsChangeCount() const { return tracerouteResultsChangeCount; }
    const Result& GetHop(int hopResultIndex) const { return tracerouteResults[hopResultIndex]; }

private:
    DnsResolver dnsResolver;
    Status status = Status::Ready;
    String statusMessage = Messages::Common::MSG_READY;
    String destinationAddress;

    int socketFd = -1;
    sockaddr_in destination{};
    Result tracerouteResults[MAX_RESULTS]{};
    int storedProbeResultCount = 0;
    uint32_t tracerouteResultsChangeCount = 0;
    uint32_t probeSentAtMs = 0;
    uint16_t icmpIdentifier = 0;
    uint16_t probeSequence = 0;
    uint8_t currentHopNumber = 1;
    uint8_t currentProbeNumber = 1;
    bool isAwaitingProbeReply = false;
    bool destinationReached = false;
    bool destinationUnreachable = false;
    bool OpenIcmpSocket(const IPAddress& ip);
    bool SendTracerouteProbe();
    bool ParseIcmpResponse(const uint8_t* data, size_t length, Result& probeResult) const;
    void RecordProbeResult(Result probeResult);
    void CloseSockets();
    bool SetError(const char* reason);
};
