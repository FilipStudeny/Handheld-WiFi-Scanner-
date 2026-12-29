#pragma once

#include <freertos/FreeRTOS.h>
#include <freertos/portmacro.h>

// Locks shared data during the object lifetime
class CriticalSection {
public:
    explicit CriticalSection(portMUX_TYPE& mutex) : mutex(mutex) {
        portENTER_CRITICAL(&mutex);
    }
    ~CriticalSection() { portEXIT_CRITICAL(&mutex); }

    CriticalSection(const CriticalSection&) = delete;
    CriticalSection& operator=(const CriticalSection&) = delete;

private:
    portMUX_TYPE& mutex;
};
