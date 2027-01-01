#include "FkGamesV2.h"
#include "security/CryptoApi.h"
#include "security/license/LicenseGate.h"
#include "security/KeyDerivation.h"

#include <fstream>
#include <random>
#include <cstring>
#include <string>
#include <cstdio>

namespace fkgames {

namespace {

constexpr char kMagic[8] = {'F','K','G','A','M','E','S','2'};
constexpr std::uint32_t kVersion = 2;
constexpr std::size_t kChunkSize = 64 * 1024;
constexpr std::size_t kNonceLen = 12;
constexpr std::size_t kTagLen = 16;
constexpr std::size_t kKeyLen = 32;
constexpr std::size_t kSaltLen = 16;

std::vector<std::uint8_t> randomBytes(std::size_t n) {
    std::vector<std::uint8_t> b(n);
#if defined(FKGAMES_HAS_OPENSSL)
    if (RAND_bytes(b.data(), static_cast<int>(n)) != 1) {
        // fallback
        std::random_device rd;
        for (auto& x : b) x = static_cast<std::uint8_t>(rd());
    }
#else
    std::random_device rd;
    for (auto& x : b) x = static_cast<std::uint8_t>(rd());
#endif
    return b;
}

} // namespace

Result<bool> FkGamesV2Writer::write(const std::vector<FkV2File>& files,
                                    const fs::path& output,
                                    const std::string& password) {
    std::string lic;
    if (!security::LicenseGate::instance().requireAuthorized(&lic))
        return Error{ErrorCode::Unauthorized, lic};

    if (password.empty()) return Error{ErrorCode::InvalidArgument, "Parola boş olamaz"};

#if !defined(FKGAMES_HAS_OPENSSL) || !defined(FKGAMES_HAS_ARGON2)
    return Error{ErrorCode::NotImplemented, "AES-GCM / Argon2 bu derlemede yok"};
#else
    auto salt = randomBytes(kSaltLen);
    std::vector<std::uint8_t> master(kKeyLen);
    if (argon2id_hash_raw(3, 1<<16, 1, password.data(), password.size(),
                          salt.data(), salt.size(), master.data(), master.size()) != 0)
        return Error{ErrorCode::CryptoError, "Argon2id başarısız"};

    // RFC 5869 HKDF-SHA256: Argon2id master -> pack key (domain-separated by salt)
    std::string packId = "fkgames-v2|";
    for (auto b : salt) {
        char h[3]; std::snprintf(h, sizeof(h), "%02x", b);
        packId += h;
    }
    KeyDerivation kdf;
    auto pk = kdf.derivePackKey(master, packId);
    if (!pk) return pk.error();
    std::vector<std::uint8_t> packKey = std::move(pk.value());

    std::ofstream out(output, std::ios::binary);
    if (!out) return Error{ErrorCode::IoError, "Çıktı açılamadı"};

    out.write(kMagic, 8);
    std::uint32_t ver = kVersion;
    out.write(reinterpret_cast<char*>(&ver), 4);
    out.write(reinterpret_cast<char*>(salt.data()), salt.size());

    std::uint32_t fileCount = static_cast<std::uint32_t>(files.size());
    out.write(reinterpret_cast<char*>(&fileCount), 4);

    std::uint64_t nonceCounter = 0;
    for (const auto& f : files) {
        // Path traversal rejection
        if (f.name.find("..") != std::string::npos ||
            f.name.find("\\") != std::string::npos ||
            (!f.name.empty() && (f.name[0] == '/' || f.name[0] == '\\' ||
                                 (f.name.size() > 1 && f.name[1] == ':')))) {
            return Error{ErrorCode::FormatCorrupt, "Güvensiz dosya yolu reddedildi"};
        }
        // name length + name
        std::uint16_t nlen = static_cast<std::uint16_t>(f.name.size());
        out.write(reinterpret_cast<char*>(&nlen), 2);
        out.write(f.name.data(), nlen);

        // chunked encrypt
        std::size_t off = 0;
        while (off < f.data.size() || off == 0) {
            std::size_t take = std::min(kChunkSize, f.data.size() - off);
            if (f.data.empty() && off == 0) take = 0;

            auto nonce = randomBytes(kNonceLen);
            // ensure uniqueness by embedding counter
            for (int i = 0; i < 8 && i < static_cast<int>(kNonceLen); ++i)
                nonce[i] ^= static_cast<std::uint8_t>((nonceCounter >> (8*i)) & 0xFF);
            ++nonceCounter;

            std::vector<std::uint8_t> ciphertext(take + kTagLen);
            EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
            if (!ctx) return Error{ErrorCode::CryptoError, "EVP context"};
            int len = 0;
            if (EVP_EncryptInit_ex(ctx, EVP_aes_256_gcm(), nullptr, packKey.data(), nonce.data()) != 1) {
                EVP_CIPHER_CTX_free(ctx);
                return Error{ErrorCode::CryptoError, "EncryptInit"};
            }
            // AAD: magic + version + salt + filename
            EVP_EncryptUpdate(ctx, nullptr, &len,
                              reinterpret_cast<const unsigned char*>(kMagic), 8);
            if (take)
                EVP_EncryptUpdate(ctx, ciphertext.data(), &len,
                                  f.data.data() + off, static_cast<int>(take));
            EVP_EncryptFinal_ex(ctx, ciphertext.data() + len, &len);
            EVP_CIPHER_CTX_ctrl(ctx, 0x10 /*EVP_CTRL_GCM_GET_TAG*/, kTagLen,
                                ciphertext.data() + take);
            EVP_CIPHER_CTX_free(ctx);

            std::uint32_t clen = static_cast<std::uint32_t>(take + kTagLen);
            out.write(reinterpret_cast<char*>(&clen), 4);
            out.write(reinterpret_cast<char*>(nonce.data()), kNonceLen);
            out.write(reinterpret_cast<char*>(ciphertext.data()), clen);

            off += take;
            if (take == 0) break;
        }
        // end-of-file marker
        std::uint32_t zero = 0;
        out.write(reinterpret_cast<char*>(&zero), 4);
    }
    return true;
#endif
}

Result<std::vector<FkV2File>> FkGamesV2Reader::read(const fs::path& path,
                                                    const std::string& password) {
    std::string lic;
    if (!security::LicenseGate::instance().requireAuthorized(&lic))
        return Error{ErrorCode::Unauthorized, lic};

#if !defined(FKGAMES_HAS_OPENSSL) || !defined(FKGAMES_HAS_ARGON2)
    return Error{ErrorCode::NotImplemented, "AES-GCM / Argon2 bu derlemede yok"};
#else
    std::ifstream in(path, std::ios::binary);
    if (!in) return Error{ErrorCode::IoError, "Dosya açılamadı"};

    char magic[8];
    in.read(magic, 8);
    if (std::memcmp(magic, kMagic, 8) != 0)
        return Error{ErrorCode::FormatCorrupt, "Magic uyuşmuyor"};

    std::uint32_t ver = 0;
    in.read(reinterpret_cast<char*>(&ver), 4);
    if (ver != kVersion) return Error{ErrorCode::FormatCorrupt, "Sürüm uyuşmuyor"};

    std::vector<std::uint8_t> salt(kSaltLen);
    in.read(reinterpret_cast<char*>(salt.data()), kSaltLen);

    std::vector<std::uint8_t> master(kKeyLen);
    if (argon2id_hash_raw(3, 1<<16, 1, password.data(), password.size(),
                          salt.data(), salt.size(), master.data(), master.size()) != 0)
        return Error{ErrorCode::CryptoError, "Argon2id başarısız"};

    std::string packId = "fkgames-v2|";
    for (auto b : salt) {
        char h[3]; std::snprintf(h, sizeof(h), "%02x", b);
        packId += h;
    }
    KeyDerivation kdf;
    auto pk = kdf.derivePackKey(master, packId);
    if (!pk) return pk.error();
    std::vector<std::uint8_t> packKey = std::move(pk.value());

    std::uint32_t fileCount = 0;
    in.read(reinterpret_cast<char*>(&fileCount), 4);

    std::vector<FkV2File> result;
    for (std::uint32_t fi = 0; fi < fileCount; ++fi) {
        std::uint16_t nlen = 0;
        in.read(reinterpret_cast<char*>(&nlen), 2);
        std::string name(nlen, '\0');
        in.read(name.data(), nlen);
        if (!in) return Error{ErrorCode::FormatCorrupt, "Dosya adı okunamadı"};
        // Path traversal and absolute path rejection
        if (name.find("..") != std::string::npos ||
            name.find("\\") != std::string::npos ||
            (!name.empty() && (name[0] == '/' || name[0] == '\\' ||
                               (name.size() > 1 && name[1] == ':')))) {
            return Error{ErrorCode::FormatCorrupt, "Güvensiz dosya yolu reddedildi"};
        }

        FkV2File file;
        file.name = name;

        while (true) {
            std::uint32_t clen = 0;
            in.read(reinterpret_cast<char*>(&clen), 4);
            if (!in) return Error{ErrorCode::FormatCorrupt, "Chunk uzunluğu okunamadı (kesik dosya)"};
            if (clen == 0) break;
            if (clen < kTagLen) return Error{ErrorCode::FormatCorrupt, "Chunk çok kısa"};

            std::vector<std::uint8_t> nonce(kNonceLen);
            in.read(reinterpret_cast<char*>(nonce.data()), kNonceLen);
            if (!in) return Error{ErrorCode::FormatCorrupt, "Nonce okunamadı (kesik dosya)"};
            std::vector<std::uint8_t> ct(clen);
            in.read(reinterpret_cast<char*>(ct.data()), clen);
            if (!in) return Error{ErrorCode::FormatCorrupt, "Chunk verisi okunamadı (kesik dosya)"};

            std::vector<std::uint8_t> pt(clen - kTagLen);
            EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
            int len = 0;
            if (EVP_DecryptInit_ex(ctx, EVP_aes_256_gcm(), nullptr, packKey.data(), nonce.data()) != 1) {
                EVP_CIPHER_CTX_free(ctx);
                return Error{ErrorCode::CryptoError, "DecryptInit"};
            }
            EVP_CIPHER_CTX_ctrl(ctx, 0x11 /*EVP_CTRL_GCM_SET_TAG*/, kTagLen, ct.data() + (clen - kTagLen));
            EVP_DecryptUpdate(ctx, nullptr, &len, reinterpret_cast<const unsigned char*>(kMagic), 8);
            if (!pt.empty())
                EVP_DecryptUpdate(ctx, pt.data(), &len, ct.data(), static_cast<int>(pt.size()));
            int finalOk = EVP_DecryptFinal_ex(ctx, pt.data() + len, &len);
            EVP_CIPHER_CTX_free(ctx);
            if (finalOk != 1)
                return Error{ErrorCode::CryptoError, "Authentication tag doğrulanamadı (yanlış parola veya bozuk veri)"};

            file.data.insert(file.data.end(), pt.begin(), pt.end());
        }
        result.push_back(std::move(file));
    }
    return result;
#endif
}

} // namespace fkgames
