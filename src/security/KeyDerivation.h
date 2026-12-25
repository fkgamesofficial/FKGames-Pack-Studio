#pragma once

#include "core/Types.h"

#include <cstdint>
#include <string>
#include <vector>

namespace fkgames {

/**
 * Parola -> master key: Argon2id (Aşama 6).
 * Master -> pack key: HKDF (pack id / salt).
 * Parola asla doğrudan AES anahtarı olmaz.
 */
class KeyDerivation {
public:
    Result<std::vector<std::uint8_t>> deriveMasterFromPassword(
        const std::string& password, const std::vector<std::uint8_t>& salt) const;

    Result<std::vector<std::uint8_t>> derivePackKey(
        const std::vector<std::uint8_t>& masterKey,
        const std::string& packId) const;
};

} // namespace fkgames
