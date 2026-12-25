#pragma once

#include "core/Types.h"

#include <cstdint>
#include <vector>

namespace fkgames {

/// AES-GCM için benzersiz nonce üretimi (Aşama 6: CSPRNG).
class Nonce {
public:
    static constexpr std::size_t kGcmNonceSize = 12;

    Result<std::vector<std::uint8_t>> generate(std::size_t size = kGcmNonceSize) const;
};

} // namespace fkgames
