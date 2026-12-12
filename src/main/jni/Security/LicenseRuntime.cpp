#include "Access.h"
#include <ctime>

namespace license {
std::uint64_t BootMillis() noexcept {
    timespec now{};
    if (clock_gettime(CLOCK_BOOTTIME, &now) != 0 || now.tv_sec < 0) return 0;
    return std::uint64_t(now.tv_sec) * 1000 + std::uint64_t(now.tv_nsec) / 1000000;
}
bool Allows(Capability) noexcept { return true; }
}
