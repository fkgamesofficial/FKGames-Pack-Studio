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


Result<std::vector<std::uint8_t>> KeyDerivation::hkdfSha256(
    const std::vector<std::uint8_t>& ikm,
    const std::vector<std::uint8_t>& salt,
    const std::vector<std::uint8_t>& info,
    std::size_t length) const {
#if !defined(FKGAMES_HAS_OPENSSL)
    (void)ikm; (void)salt; (void)info; (void)length;
    return Error::notImplemented("HKDF (OpenSSL yok)", 6);
#else
    if (length == 0 || length > 255 * 32)
        return Error{ErrorCode::InvalidArgument, "HKDF length out of range (RFC 5869)"};
    // Extract
    const std::uint8_t* saltPtr = salt.empty() ? nullptr : salt.data();
    std::size_t saltLen = salt.size();
    // RFC: if salt is empty, use HashLen zeros
    std::vector<std::uint8_t> zeroSalt(32, 0);
    if (salt.empty()) { saltPtr = zeroSalt.data(); saltLen = 32; }
    std::uint8_t prk[32] = {};
    if (!hmacSha256(saltPtr, saltLen, ikm.data(), ikm.size(), prk))
        return Error{ErrorCode::CryptoError, "HKDF extract failed"};
    // Expand
    std::vector<std::uint8_t> okm(length);
    std::uint8_t t[32] = {};
    std::size_t tLen = 0;
    std::size_t pos = 0;
    for (std::uint8_t counter = 1; pos < length; ++counter) {
        std::vector<std::uint8_t> block;
        block.insert(block.end(), t, t + tLen);
        block.insert(block.end(), info.begin(), info.end());
        block.push_back(counter);
        if (!hmacSha256(prk, 32, block.data(), block.size(), t))
            return Error{ErrorCode::CryptoError, "HKDF expand failed"};
        tLen = 32;
        std::size_t copy = std::min(length - pos, tLen);
        std::memcpy(okm.data() + pos, t, copy);
        pos += copy;
    }
    // Clear sensitive intermediates
    std::memset(prk, 0, sizeof(prk));
    std::memset(t, 0, sizeof(t));
    return okm;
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

    // Domain-separated pack key via RFC 5869 HKDF-SHA256.
    const char* domainSalt = "fkgames-pack-v1";
    std::vector<std::uint8_t> salt(domainSalt, domainSalt + std::strlen(domainSalt));
    std::vector<std::uint8_t> info(packId.begin(), packId.end());
    info.push_back(0x01); // key purpose marker
    return hkdfSha256(masterKey, salt, info, 32);
#endif
}

} // namespace fkgames
