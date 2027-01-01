#include "FkGamesV3.h"
#include "security/CryptoApi.h"
#include "security/license/LicenseGate.h"
#include "security/KeyDerivation.h"
#include <fstream>
#include <cstring>
#include <string>

namespace fkgames {
namespace {
constexpr char kMagic[8] = {'F','K','G','A','M','E','S','3'};
constexpr std::uint32_t kVersion = 3;
constexpr std::size_t kChunkSize = 64 * 1024;
constexpr std::size_t kNonceLen = 12;
constexpr std::size_t kTagLen = 16;
constexpr std::size_t kKeyLen = 32;
constexpr std::size_t kSaltLen = 16;

Result<std::vector<std::uint8_t>> secureRandom(std::size_t n) {
#if defined(FKGAMES_HAS_OPENSSL)
    std::vector<std::uint8_t> b(n);
    if (RAND_bytes(b.data(), static_cast<int>(n)) != 1)
        return Error{ErrorCode::CryptoError, "RAND_bytes başarısız"};
    return b;
#else
    return Error{ErrorCode::NotImplemented, "OpenSSL yok"};
#endif
}

bool unsafeName(const std::string& n) {
    if (n.find("..") != std::string::npos) return true;
    if (n.find('\\') != std::string::npos) return true;
    if (!n.empty() && (n[0] == '/' || (n.size() > 1 && n[1] == ':'))) return true;
    return false;
}
} // namespace

Result<bool> FkGamesV3Writer::write(const std::vector<FkV3File>& files,
                                    const std::filesystem::path& output,
                                    const std::string& password) {
    if (!security::LicenseGate::instance().isAuthorized())
        return Error{ErrorCode::Unauthorized, "Lisans yok"};
#if !defined(FKGAMES_HAS_OPENSSL) || !defined(FKGAMES_HAS_ARGON2)
    return Error{ErrorCode::NotImplemented, "AES-GCM / Argon2 yok"};
#else
    auto saltR = secureRandom(kSaltLen);
    if (!saltR) return saltR.error();
    auto salt = std::move(saltR.value());

    std::vector<std::uint8_t> master(kKeyLen);
    if (argon2id_hash_raw(3, 1<<16, 1, password.data(), password.size(),
                          salt.data(), salt.size(), master.data(), master.size()) != 0)
        return Error{ErrorCode::CryptoError, "Argon2id başarısız"};

    std::string packId = "fkgames-v3|";
    for (auto b : salt) {
        char h[3]; std::snprintf(h, sizeof(h), "%02x", b);
        packId += h;
    }
    KeyDerivation kdf;
    auto pk = kdf.derivePackKey(master, packId);
    if (!pk) return pk.error();
    auto packKey = std::move(pk.value());

    std::ofstream out(output, std::ios::binary);
    if (!out) return Error{ErrorCode::IoError, "Çıktı açılamadı"};

    out.write(kMagic, 8);
    std::uint32_t ver = kVersion;
    out.write(reinterpret_cast<char*>(&ver), 4);
    out.write(reinterpret_cast<char*>(salt.data()), salt.size());
    std::uint32_t fc = static_cast<std::uint32_t>(files.size());
    out.write(reinterpret_cast<char*>(&fc), 4);

    std::uint64_t nonceCounter = 0;
    for (const auto& f : files) {
        if (unsafeName(f.name))
            return Error{ErrorCode::FormatCorrupt, "Güvensiz dosya yolu"};
        std::uint16_t nlen = static_cast<std::uint16_t>(f.name.size());
        out.write(reinterpret_cast<char*>(&nlen), 2);
        out.write(f.name.data(), nlen);

        std::size_t off = 0;
        std::uint32_t chunkIdx = 0;
        while (off < f.data.size() || off == 0) {
            std::size_t take = std::min(kChunkSize, f.data.size() - off);
            if (f.data.empty() && off == 0) take = 0;

            auto nonceR = secureRandom(kNonceLen);
            if (!nonceR) return nonceR.error();
            auto nonce = std::move(nonceR.value());
            for (int i = 0; i < 8 && i < static_cast<int>(kNonceLen); ++i)
                nonce[i] ^= static_cast<std::uint8_t>((nonceCounter >> (8*i)) & 0xFF);
            ++nonceCounter;

            // Canonical AAD: magic | version | salt | filename | chunkIndex | chunkLen
            std::vector<std::uint8_t> aad;
            aad.insert(aad.end(), kMagic, kMagic + 8);
            aad.insert(aad.end(), reinterpret_cast<const std::uint8_t*>(&ver),
                       reinterpret_cast<const std::uint8_t*>(&ver) + 4);
            aad.insert(aad.end(), salt.begin(), salt.end());
            aad.insert(aad.end(), f.name.begin(), f.name.end());
            aad.insert(aad.end(), reinterpret_cast<const std::uint8_t*>(&chunkIdx),
                       reinterpret_cast<const std::uint8_t*>(&chunkIdx) + 4);
            std::uint32_t clen32 = static_cast<std::uint32_t>(take);
            aad.insert(aad.end(), reinterpret_cast<const std::uint8_t*>(&clen32),
                       reinterpret_cast<const std::uint8_t*>(&clen32) + 4);

            std::vector<std::uint8_t> ciphertext(take + kTagLen);
            EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
            if (!ctx) return Error{ErrorCode::CryptoError, "EVP context"};
            int len = 0;
            if (EVP_EncryptInit_ex(ctx, EVP_aes_256_gcm(), nullptr, packKey.data(), nonce.data()) != 1) {
                EVP_CIPHER_CTX_free(ctx);
                return Error{ErrorCode::CryptoError, "EncryptInit"};
            }
            EVP_EncryptUpdate(ctx, nullptr, &len, aad.data(), static_cast<int>(aad.size()));
            if (take)
                EVP_EncryptUpdate(ctx, ciphertext.data(), &len,
                                  f.data.data() + off, static_cast<int>(take));
            EVP_EncryptFinal_ex(ctx, ciphertext.data() + len, &len);
            EVP_CIPHER_CTX_ctrl(ctx, 0x10, kTagLen, ciphertext.data() + take);
            EVP_CIPHER_CTX_free(ctx);

            std::uint32_t clen = static_cast<std::uint32_t>(take + kTagLen);
            out.write(reinterpret_cast<char*>(&clen), 4);
            out.write(reinterpret_cast<char*>(nonce.data()), kNonceLen);
            out.write(reinterpret_cast<char*>(ciphertext.data()), clen);

            off += take;
            ++chunkIdx;
            if (take == 0) break;
        }
        std::uint32_t zero = 0;
        out.write(reinterpret_cast<char*>(&zero), 4);
    }
    return true;
#endif
}

Result<std::vector<FkV3File>> FkGamesV3Reader::read(const std::filesystem::path& input,
                                                    const std::string& password) {
    if (!security::LicenseGate::instance().isAuthorized())
        return Error{ErrorCode::Unauthorized, "Lisans yok"};
#if !defined(FKGAMES_HAS_OPENSSL) || !defined(FKGAMES_HAS_ARGON2)
    return Error{ErrorCode::NotImplemented, "AES-GCM / Argon2 yok"};
#else
    std::ifstream in(input, std::ios::binary);
    if (!in) return Error{ErrorCode::IoError, "Açılamadı"};

    char magic[8] = {};
    in.read(magic, 8);
    if (!in || std::memcmp(magic, kMagic, 8) != 0)
        return Error{ErrorCode::FormatCorrupt, "Magic hatalı"};

    std::uint32_t ver = 0;
    in.read(reinterpret_cast<char*>(&ver), 4);
    if (!in || ver != kVersion)
        return Error{ErrorCode::FormatCorrupt, "Sürüm hatalı"};

    std::vector<std::uint8_t> salt(kSaltLen);
    in.read(reinterpret_cast<char*>(salt.data()), salt.size());
    if (!in) return Error{ErrorCode::FormatCorrupt, "Salt okunamadı"};

    std::vector<std::uint8_t> master(kKeyLen);
    if (argon2id_hash_raw(3, 1<<16, 1, password.data(), password.size(),
                          salt.data(), salt.size(), master.data(), master.size()) != 0)
        return Error{ErrorCode::CryptoError, "Argon2id başarısız"};

    std::string packId = "fkgames-v3|";
    for (auto b : salt) {
        char h[3]; std::snprintf(h, sizeof(h), "%02x", b);
        packId += h;
    }
    KeyDerivation kdf;
    auto pk = kdf.derivePackKey(master, packId);
    if (!pk) return pk.error();
    auto packKey = std::move(pk.value());

    std::uint32_t fileCount = 0;
    in.read(reinterpret_cast<char*>(&fileCount), 4);
    if (!in) return Error{ErrorCode::FormatCorrupt, "Dosya sayısı okunamadı"};

    std::vector<FkV3File> result;
    for (std::uint32_t fi = 0; fi < fileCount; ++fi) {
        std::uint16_t nlen = 0;
        in.read(reinterpret_cast<char*>(&nlen), 2);
        if (!in) return Error{ErrorCode::FormatCorrupt, "Ad uzunluğu okunamadı"};
        std::string name(nlen, '\0');
        in.read(name.data(), nlen);
        if (!in) return Error{ErrorCode::FormatCorrupt, "Ad okunamadı"};
        if (unsafeName(name))
            return Error{ErrorCode::FormatCorrupt, "Güvensiz dosya yolu"};

        FkV3File file;
        file.name = name;
        std::uint32_t chunkIdx = 0;
        while (true) {
            std::uint32_t clen = 0;
            in.read(reinterpret_cast<char*>(&clen), 4);
            if (!in) return Error{ErrorCode::FormatCorrupt, "Chunk uzunluğu okunamadı"};
            if (clen == 0) break;
            if (clen < kTagLen) return Error{ErrorCode::FormatCorrupt, "Chunk çok kısa"};

            std::vector<std::uint8_t> nonce(kNonceLen);
            in.read(reinterpret_cast<char*>(nonce.data()), kNonceLen);
            if (!in) return Error{ErrorCode::FormatCorrupt, "Nonce okunamadı"};
            std::vector<std::uint8_t> ct(clen);
            in.read(reinterpret_cast<char*>(ct.data()), clen);
            if (!in) return Error{ErrorCode::FormatCorrupt, "Chunk verisi okunamadı"};

            // Rebuild AAD
            std::vector<std::uint8_t> aad;
            aad.insert(aad.end(), kMagic, kMagic + 8);
            aad.insert(aad.end(), reinterpret_cast<const std::uint8_t*>(&ver),
                       reinterpret_cast<const std::uint8_t*>(&ver) + 4);
            aad.insert(aad.end(), salt.begin(), salt.end());
            aad.insert(aad.end(), name.begin(), name.end());
            aad.insert(aad.end(), reinterpret_cast<const std::uint8_t*>(&chunkIdx),
                       reinterpret_cast<const std::uint8_t*>(&chunkIdx) + 4);
            std::uint32_t clen32 = clen - kTagLen;
            aad.insert(aad.end(), reinterpret_cast<const std::uint8_t*>(&clen32),
                       reinterpret_cast<const std::uint8_t*>(&clen32) + 4);

            std::vector<std::uint8_t> pt(clen - kTagLen);
            EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
            if (!ctx) return Error{ErrorCode::CryptoError, "EVP context"};
            int len = 0;
            if (EVP_DecryptInit_ex(ctx, EVP_aes_256_gcm(), nullptr, packKey.data(), nonce.data()) != 1) {
                EVP_CIPHER_CTX_free(ctx);
                return Error{ErrorCode::CryptoError, "DecryptInit"};
            }
            EVP_CIPHER_CTX_ctrl(ctx, 0x11, kTagLen, ct.data() + (clen - kTagLen));
            EVP_DecryptUpdate(ctx, nullptr, &len, aad.data(), static_cast<int>(aad.size()));
            if (!pt.empty())
                EVP_DecryptUpdate(ctx, pt.data(), &len, ct.data(), static_cast<int>(pt.size()));
            int finalOk = EVP_DecryptFinal_ex(ctx, pt.data() + len, &len);
            EVP_CIPHER_CTX_free(ctx);
            if (finalOk != 1)
                return Error{ErrorCode::CryptoError, "GCM doğrulama başarısız"};

            file.data.insert(file.data.end(), pt.begin(), pt.end());
            ++chunkIdx;
        }
        result.push_back(std::move(file));
    }
    return result;
#endif
}
} // namespace fkgames
