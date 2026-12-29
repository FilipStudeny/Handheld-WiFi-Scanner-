#pragma once

#include <IPAddress.h>
#include <fcntl.h>
#include <lwip/sockets.h>

// Common socket lifecycle helpers
namespace SocketUtils {
    inline void Close(int& descriptor) {
        if (descriptor >= 0) {
            lwip_close(descriptor);
            descriptor = -1;
        }
    }

    inline bool SetNonBlocking(int descriptor) { return lwip_fcntl(descriptor, F_SETFL, O_NONBLOCK) >= 0; }
}
