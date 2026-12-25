#pragma once

#include "core/Types.h"

#include <cstdint>
#include <vector>

namespace fkgames {

/**
 * AES-256-GCM iskeleti.
 * Anahtar: Argon2id ile paroladan türetim (Aşama 6) + pack-özel HKDF.
 * Nonce benzersiz; tag ile bütünlük.
 */
class EncryptionManager {
public:
    Result<std::vector<std::uint8_t>> encrypt(
        const std::vector<std::uint8_t>& plaintext,
        const std::vector<std::uint8_t>& key,
        const std::vector<std::uint8_t>& nonce) const;

    Result<std::vector<std::uint8_t>> decrypt(
        const std::vector<std::uint8_t>& ciphertextAndTag,
        const std::vector<std::uint8_t>& key,
        const std::vector<std::uint8_t>& nonce) const;
};

} // namespace fkgames
