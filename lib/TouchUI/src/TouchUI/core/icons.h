#pragma once

#include <stdint.h>
#include <stddef.h>

namespace UI {
    // Available UI icons
    enum class Icon : uint8_t {
        None,
        Wifi,
        Settings,
        Tools,
        Device,
        Ping,
        Route,
        Signal,
        Globe,
        Channels,
        Back,
        Scan,
        Play,
        Stop,
        Pause,
        Clear,
        Gateway,
        Refresh,
        List,
        Bookmark,
        Eye,
        EyeOff,
        Lock,
        Disconnect,
        Up,
        Down,
        Right,
        Check,
        Edit,
        Delete,
        Target,
        Graph,
        PacketCount,
        IconCount
    };
}
