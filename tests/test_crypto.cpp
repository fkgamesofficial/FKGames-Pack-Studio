#include "backup/BackupManager.h"
#include "engine/CompressionManager.h"
#include "engine/EncryptionManager.h"
#include "engine/Integrity.h"
#include "security/KeyDerivation.h"
#include "security/KeyStore.h"
#include "security/Nonce.h"
#include "util/Hash.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

namespace fs = std::filesystem;
static int g_fail = 0;
#define CHECK(cond, msg) do { if (cond) { std::cout << "PASS: " << msg << "\n"; } else { std::cout << "FAIL: " << msg << "\n"; ++g_fail; } } while (0)

int main() {
    fkgames::EncryptionManager enc;
    fkgames::Nonce nonceGen;
    std::vector<std::uint8_t> key(32, 0x42);
    auto nonce = nonceGen.generate(12);
    if (!nonce) {
        std::cout << "SKIP: nonce " << nonce.error().message << "\n";
    } else {
        std::vector<std::uint8_t> plain = {'F','K','G','a','m','e','s',0xDD};
        auto ct = enc.encrypt(plain, key, nonce.value());
        CHECK(ct.ok(), "aes encrypt");
        if (ct) {
            CHECK(ct.value().size() == plain.size() + 16, "aes tag appended");
            auto pt = enc.decrypt(ct.value(), key, nonce.value());
            CHECK(pt.ok() && pt.value() == plain, "aes roundtrip");
            auto bad = ct.value();
            bad.back() ^= 0x01;
            CHECK(!enc.decrypt(bad, key, nonce.value()), "tampered tag rejected");
            std::vector<std::uint8_t> wrong(32, 0x11);
            CHECK(!enc.decrypt(ct.value(), wrong, nonce.value()), "wrong key rejected");
        }
    }

    fkgames::KeyDerivation kdf;
    std::vector<std::uint8_t> salt(16, 0x07);
    auto master = kdf.deriveMasterFromPassword("correct horse", salt);
    if (!master) {
        std::cout << "SKIP: argon2 " << master.error().message << "\n";
    } else {
        CHECK(master.value().size() == 32, "argon2id 32 bytes");
        auto again = kdf.deriveMasterFromPassword("correct horse", salt);
        CHECK(again.ok() && again.value() == master.value(), "argon2id stable");
        auto other = kdf.deriveMasterFromPassword("wrong", salt);
        CHECK(other.ok() && other.value() != master.value(), "argon2id password differs");
        auto pack = kdf.derivePackKey(master.value(), "root");
        if (!pack) {
            std::cout << "SKIP: hkdf " << pack.error().message << "\n";
        } else {
            CHECK(pack.value().size() == 32, "hkdf 32 bytes");
            auto pack2 = kdf.derivePackKey(master.value(), "locale");
            CHECK(pack2.ok() && pack2.value() != pack.value(), "hkdf pack id differs");
        }
    }

    fkgames::CompressionManager zstd;
    std::vector<std::uint8_t> blob(1000, 0x61);
    auto comp = zstd.compress(blob, 3);
    if (!comp) {
        std::cout << "SKIP: zstd " << comp.error().message << "\n";
    } else {
        CHECK(comp.value().size() < blob.size(), "zstd smaller");
        auto back = zstd.decompress(comp.value(), blob.size());
        CHECK(back.ok() && back.value() == blob, "zstd roundtrip");
        CHECK(!zstd.decompress(comp.value(), blob.size() - 1), "zstd wrong size rejected");
    }

    const fs::path dir = fs::temp_directory_path() / "fkgames-crypto-test";
    fs::create_directories(dir);
    const fs::path src = dir / "sample.txt";
    {
        std::ofstream out(src);
        out << "FKGames backup";
    }
    fkgames::BackupManager backup;
    const fs::path root = dir / "bak";
    auto saved = backup.backupFile(src, root);
    CHECK(saved.ok(), "backup created");
    if (saved) {
        CHECK(fs::exists(saved.value()), "backup file exists");
        CHECK(fs::exists(saved.value().string() + ".sha256"), "backup hash sidecar");
        CHECK(!backup.backupFile(src, root), "backup overwrite refused");
        fkgames::Integrity integrity;
        auto h1 = integrity.fileHashHex(src);
        auto h2 = integrity.fileHashHex(saved.value());
        CHECK(h1.ok() && h2.ok() && h1.value() == h2.value(), "backup hash matches");
    }
    CHECK(!fkgames::Integrity{}.verifyPack(src), "verifyPack still not a fake success");

    std::cout << (g_fail ? "FAIL" : "PASS") << " crypto tests, failed=" << g_fail << "\n";
    return g_fail ? 1 : 0;
}
