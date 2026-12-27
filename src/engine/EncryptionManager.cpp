#include "engine/EncryptionManager.h"

#include "security/CryptoApi.h"

namespace fkgames {
namespace {
constexpr int kGcmTagLen = 16;
constexpr int kKeyLen = 32;
constexpr int kNonceLen = 12;
constexpr int kCtrlSetIvLen = 0x9;
constexpr int kCtrlGetTag = 0x10;
constexpr int kCtrlSetTag = 0x11;
}

Result<std::vector<std::uint8_t>> EncryptionManager::encrypt(
    const std::vector<std::uint8_t>& plaintext,
    const std::vector<std::uint8_t>& key,
    const std::vector<std::uint8_t>& nonce) const {
#if !defined(FKGAMES_HAS_OPENSSL)
    (void)plaintext; (void)key; (void)nonce;
    return Error::notImplemented("EncryptionManager::encrypt AES-256-GCM (OpenSSL yok)", 6);
#else
    if (key.size() != kKeyLen)
        return Error{ErrorCode::InvalidArgument, "AES-256-GCM anahtarı 32 bayt olmalı."};
    if (nonce.size() != kNonceLen)
        return Error{ErrorCode::InvalidArgument, "AES-GCM nonce 12 bayt olmalı."};

    EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
    if (!ctx) return Error{ErrorCode::CryptoError, "EVP context oluşturulamadı."};

    std::vector<std::uint8_t> out(plaintext.size() + kGcmTagLen);
    int len = 0;
    int total = 0;
    bool ok = EVP_EncryptInit_ex(ctx, EVP_aes_256_gcm(), nullptr, nullptr, nullptr) == 1
        && EVP_CIPHER_CTX_ctrl(ctx, kCtrlSetIvLen, kNonceLen, nullptr) == 1
        && EVP_EncryptInit_ex(ctx, nullptr, nullptr, key.data(), nonce.data()) == 1;
    if (ok && !plaintext.empty()) {
        ok = EVP_EncryptUpdate(ctx, out.data(), &len, plaintext.data(),
                               static_cast<int>(plaintext.size())) == 1;
        total = len;
    }
    if (ok) {
        ok = EVP_EncryptFinal_ex(ctx, out.data() + total, &len) == 1;
        total += len;
    }
    if (ok) {
        ok = EVP_CIPHER_CTX_ctrl(ctx, kCtrlGetTag, kGcmTagLen, out.data() + total) == 1;
        total += kGcmTagLen;
    }
    EVP_CIPHER_CTX_free(ctx);
    if (!ok) return Error{ErrorCode::CryptoError, "AES-256-GCM şifreleme başarısız."};
    out.resize(static_cast<std::size_t>(total));
    return out;
#endif
}

Result<std::vector<std::uint8_t>> EncryptionManager::decrypt(
    const std::vector<std::uint8_t>& ciphertextAndTag,
    const std::vector<std::uint8_t>& key,
    const std::vector<std::uint8_t>& nonce) const {
#if !defined(FKGAMES_HAS_OPENSSL)
    (void)ciphertextAndTag; (void)key; (void)nonce;
    return Error::notImplemented("EncryptionManager::decrypt AES-256-GCM (OpenSSL yok)", 6);
#else
    if (key.size() != kKeyLen)
        return Error{ErrorCode::InvalidArgument, "AES-256-GCM anahtarı 32 bayt olmalı."};
    if (nonce.size() != kNonceLen)
        return Error{ErrorCode::InvalidArgument, "AES-GCM nonce 12 bayt olmalı."};
    if (ciphertextAndTag.size() < kGcmTagLen)
        return Error{ErrorCode::CryptoError, "GCM verisi tag için çok kısa."};

    const std::size_t cipherLen = ciphertextAndTag.size() - kGcmTagLen;
    EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
    if (!ctx) return Error{ErrorCode::CryptoError, "EVP context oluşturulamadı."};

    std::vector<std::uint8_t> out(cipherLen);
    int len = 0;
    int total = 0;
    bool ok = EVP_DecryptInit_ex(ctx, EVP_aes_256_gcm(), nullptr, nullptr, nullptr) == 1
        && EVP_CIPHER_CTX_ctrl(ctx, kCtrlSetIvLen, kNonceLen, nullptr) == 1
        && EVP_DecryptInit_ex(ctx, nullptr, nullptr, key.data(), nonce.data()) == 1;
    if (ok && cipherLen > 0) {
        ok = EVP_DecryptUpdate(ctx, out.data(), &len, ciphertextAndTag.data(),
                               static_cast<int>(cipherLen)) == 1;
        total = len;
    }
    if (ok) {
        ok = EVP_CIPHER_CTX_ctrl(ctx, kCtrlSetTag, kGcmTagLen,
            const_cast<std::uint8_t*>(ciphertextAndTag.data() + cipherLen)) == 1;
    }
    if (ok) {
        ok = EVP_DecryptFinal_ex(ctx, out.data() + total, &len) == 1;
        total += len;
    }
    EVP_CIPHER_CTX_free(ctx);
    if (!ok) return Error{ErrorCode::CryptoError, "AES-256-GCM doğrulama başarısız. Anahtar, nonce veya veri bozuk."};
    out.resize(static_cast<std::size_t>(total));
    return out;
#endif
}

} // namespace fkgames
