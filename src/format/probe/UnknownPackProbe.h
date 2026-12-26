#pragma once
#include <string>
#include <cstdint>
#include <cstddef>

namespace fkgames::probe {

struct ProbeResult {
    std::string format;
    std::string status;
    std::string reason;
    std::uint64_t size{0};
};

ProbeResult probeUnknown(const std::uint8_t* data, std::size_t size);

} // namespace fkgames::probe
