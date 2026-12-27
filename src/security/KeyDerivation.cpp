#include "security/KeyDerivation.h"

#include "security/CryptoApi.h"

#include <cstring>

namespace fkgames {
namespace {
constexpr std::uint32_t kArgonTime = 3;
constexpr std::uint32_t kArgonMemoryKiB = 65536;
constexpr std::uint32_t kArgonParallel = 1;
constexpr std::size_t kKeyLen = 32;

#if defined(FKGAMES_HAS_OPENSSL)
bool hmacSha256(const std::uint8_t* key, std::size_t keyLen,
                const std::uint8_t* data, std::size_t dataLen,
                std::uint8_t out[32]) {
    unsigned int len = 0;
    unsigned char* md = HMAC(EVP_sha256(), key, static_cast<int>(keyLen),
                             data, dataLen, out, &len);
    return md != nullptr && len == 32;
}
#endif
}

Result<std::vector<std::uint8_t>> KeyDerivation::deriveMasterFromPassword(
    const std::string& password, const std::vector<std::uint8_t>& salt) const {
#if !defined(FKGAMES_HAS_ARGON2)
    (void)password; (void)salt;
    return Error::notImplemented("KeyDerivation Argon2id (libargon2 yok)", 6);
#else
    if (password.empty())
        return Error{ErrorCode::InvalidArgument, "Parola boş olamaz."};
    if (salt.size() < 16)
        return Error{ErrorCode::InvalidArgument, "Argon2id tuzu en az 16 bayt olmalı."};
    std::vector<std::uint8_t> key(kKeyLen);
    const int rc = argon2id_hash_raw(
        kArgonTime, kArgonMemoryKiB, kArgonParallel,
        password.data(), password.size(),
        salt.data(), salt.size(),
        key.data(), key.size());
    if (rc != 0)
        return Error{ErrorCode::CryptoError, "Argon2id anahtar türetme başarısız."};
    return key;
#endif
}

Result<std::vector<std::uint8_t>> KeyDerivation::derivePackKey(
    const std::vector<std::uint8_t>& masterKey, const std::string& packId) const {
#if !defined(FKGAMES_HAS_OPENSSL)
    (void)masterKey; (void)packId;
    return Error::notImplemented("KeyDerivation HKDF (OpenSSL yok)", 6);
#else
    if (masterKey.size() < 16)
        return Error{ErrorCode::InvalidArgument, "Master key çok kısa."};
    if (packId.empty())
        return Error{ErrorCode::InvalidArgument, "Pack kimliği boş olamaz."};

    // HKDF-SHA256: extract with salt "fkgames-pack", expand with pack id.
    const char* salt = "fkgames-pack-v1";
    std::uint8_t prk[32] = {};
    if (!hmacSha256(reinterpret_cast<const std::uint8_t*>(salt), std::strlen(salt),
                    masterKey.data(), masterKey.size(), prk))
        return Error{ErrorCode::CryptoError, "HKDF extract başarısız."};

    std::vector<std::uint8_t> info;
    info.insert(info.end(), packId.begin(), packId.end());
    info.push_back(0x01);
    std::uint8_t okm[32] = {};
    if (!hmacSha256(prk, 32, info.data(), info.size(), okm))
        return Error{ErrorCode::CryptoError, "HKDF expand başarısız."};
    return std::vector<std::uint8_t>(okm, okm + 32);
#endif
}

} // namespace fkgames
