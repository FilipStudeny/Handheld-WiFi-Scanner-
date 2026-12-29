#pragma once

#include <array>
#include <stddef.h>

// Fixed size history that overwrites the oldest entry
template <typename T, size_t Capacity>
class RollingHistory {
    static_assert(Capacity > 0, "History capacity must be positive");

public:
    bool Append(const T& entry) {
        const bool isHistoryFull = entryCount == Capacity;
        entries[nextWriteIndex] = entry;
        nextWriteIndex = (nextWriteIndex + 1) % Capacity;
        if (!isHistoryFull) {
            ++entryCount;
        }
        return isHistoryFull;
    }

    void Clear() {
        entries.fill(T{});
        nextWriteIndex = 0;
        entryCount = 0;
    }

    size_t Count() const { return entryCount; }

    // Read entries from oldest to newest
    const T& At(size_t historyIndex) const { return entries[(nextWriteIndex + Capacity - entryCount + historyIndex) % Capacity]; }

    const T& Newest(size_t historyIndex) const { return At(entryCount - 1 - historyIndex); }

private:
    std::array<T, Capacity> entries{};
    size_t nextWriteIndex = 0;
    size_t entryCount = 0;
};
