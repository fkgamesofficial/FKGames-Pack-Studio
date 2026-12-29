#include "security/license/LicenseGate.h"
#include "security/KeyDerivation.h"
#include "argon2.h"
#include "format/eter/EixEpkReader.h"
#include "format/eter/EixEpkWriter.h"
#include "format/mdp/MdpMdxFormat.h"
#include "format/fkgames/v2/FkGamesV2.h"
#include "format/fkgames/FkGamesReader.h"

#include <filesystem>
#include <iostream>
#include <vector>
#include <cstdio>

namespace fs = std::filesystem;
using namespace fkgames;

static int gFails = 0;
#define CHECK(cond, msg) do { \
    if (!(cond)) { std::cerr << "FAIL: " << msg << "\n"; ++gFails; } \
    else { std::cout << "PASS: " << msg << "\n"; } \
} while(0)

static std::vector<std::uint8_t> hex(const char* s) {
    std::vector<std::uint8_t> o;
    for (std::size_t i = 0; s[i] && s[i+1]; i += 2) {
        unsigned v = 0;
        std::sscanf(s + i, "%2x", &v);
        o.push_back(static_cast<std::uint8_t>(v));
    }
    return o;
}

static void testUnauthorized() {
    security::LicenseGate::instance().clear();

    EixEpkReader r;
    auto open = r.open("a.eix", "a.epk");
    CHECK(!open && open.error().code == ErrorCode::Unauthorized, "EixEpkReader::open unauthorized");
    auto list = r.listEntries(nullptr);
    CHECK(!list && list.error().code == ErrorCode::Unauthorized, "EixEpkReader::listEntries unauthorized");
    auto ext = r.extractEntry(0, nullptr);
    CHECK(!ext && ext.error().code == ErrorCode::Unauthorized, "EixEpkReader::extractEntry unauthorized");
    auto all = r.extractAll("/tmp/eix_gate_out");
    CHECK(!all && all.error().code == ErrorCode::Unauthorized, "EixEpkReader::extractAll unauthorized");
    CHECK(!fs::exists("/tmp/eix_gate_out"), "no extract dir on unauthorized");

    EixEpkWriter w;
    std::vector<EterPackFile> files;
    auto wf = w.writeFiles(files, "/tmp/out.eix", "/tmp/out.epk", {}, nullptr);
    CHECK(!wf && wf.error().code == ErrorCode::Unauthorized, "EixEpkWriter::writeFiles unauthorized");
    CHECK(!fs::exists("/tmp/out.eix"), "no eix created unauthorized");

    MdpMdxFormat mdp;
    auto ml = mdp.listEntries("data00.mdp");
    CHECK(!ml && ml.error().code == ErrorCode::Unauthorized, "MdpMdxFormat::listEntries unauthorized");
    auto me = mdp.extractAll("data00.mdp", "/tmp/mdp_gate_out");
    CHECK(!me && me.error().code == ErrorCode::Unauthorized, "MdpMdxFormat::extractAll unauthorized");
    CHECK(!fs::exists("/tmp/mdp_gate_out"), "no mdp dir created");


    FkGamesReader fr;
    auto fo = fr.open("nonexistent.fkgames");
    CHECK(!fo && fo.error().code == ErrorCode::Unauthorized, "FkGamesReader::open unauthorized");
    CHECK(!fs::exists("nonexistent.fkgames"), "no file created by unauthorized open");

    FkGamesV2Writer v2w;
    auto v2wr = v2w.write({}, "/tmp/v2_unauth.fkgames", "pw");
    CHECK(!v2wr && v2wr.error().code == ErrorCode::Unauthorized, "FkGamesV2Writer unauthorized");
    CHECK(!fs::exists("/tmp/v2_unauth.fkgames"), "no v2 file unauthorized");

    FkGamesV2Reader v2r;
    auto v2rd = v2r.read("/tmp/v2_unauth.fkgames", "pw");
    CHECK(!v2rd && v2rd.error().code == ErrorCode::Unauthorized, "FkGamesV2Reader unauthorized");
}

static void testRfc5869() {
    KeyDerivation kdf;
    auto ikm = hex("0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b");
    auto salt = hex("000102030405060708090a0b0c");
    auto info = hex("f0f1f2f3f4f5f6f7f8f9");
    auto expect = hex("3cb25f25faacd57a90434f64d0362f2a2d2d0a90cf1a5a4c5db02d56ecc4c5bf34007208d5b887185865");
    auto got = kdf.hkdfSha256(ikm, salt, info, 42);
    CHECK(got && got.value() == expect, "RFC 5869 A.1 SHA-256 basic");

    ikm = hex("000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f202122232425262728292a2b2c2d2e2f303132333435363738393a3b3c3d3e3f404142434445464748494a4b4c4d4e4f");
    salt = hex("606162636465666768696a6b6c6d6e6f707172737475767778797a7b7c7d7e7f808182838485868788898a8b8c8d8e8f909192939495969798999a9b9c9d9e9fa0a1a2a3a4a5a6a7a8a9aaabacadaeaf");
    info = hex("b0b1b2b3b4b5b6b7b8b9babbbcbdbebfc0c1c2c3c4c5c6c7c8c9cacbcccdcecfd0d1d2d3d4d5d6d7d8d9dadbdcdddedfe0e1e2e3e4e5e6e7e8e9eaebecedeeeff0f1f2f3f4f5f6f7f8f9fafbfcfdfeff");
    expect = hex("b11e398dc80327a1c8e7f78c596a49344f012eda2d4efad8a050cc4c19afa97c59045a99cac7827271cb41c65e590e09da3275600c2f09b8367793a9aca3db71cc30c58179ec3e87c14c01d5c1f3434f1d87");
    got = kdf.hkdfSha256(ikm, salt, info, 82);
    CHECK(got && got.value() == expect, "RFC 5869 A.2 SHA-256 longer");

    ikm = hex("0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b");
    expect = hex("8da4e775a563c18f715f802a063c5a31b8a11f5c5ee1879ec3454e5f3c738d2d9d201395faa4b61a96c8");
    got = kdf.hkdfSha256(ikm, {}, {}, 42);
    CHECK(got && got.value() == expect, "RFC 5869 A.3 empty salt/info");

    auto zero = kdf.hkdfSha256(ikm, salt, info, 0);
    CHECK(!zero && zero.error().code == ErrorCode::InvalidArgument, "length 0 rejected");
    auto tooBig = kdf.hkdfSha256(ikm, salt, info, 255 * 32 + 1);
    CHECK(!tooBig && tooBig.error().code == ErrorCode::InvalidArgument, "length > 255*32 rejected");

    std::vector<std::uint8_t> master(32, 0x11);
    auto k1 = kdf.derivePackKey(master, "packA");
    auto k2 = kdf.derivePackKey(master, "packB");
    CHECK(k1 && k2 && k1.value() != k2.value(), "different packId different key");
    auto k1b = kdf.derivePackKey(master, "packA");
    CHECK(k1 && k1b && k1.value() == k1b.value(), "same input same key");
}

static void testArgon2Kat() {
    // Official Argon2id test vector: password=password, salt=somesalt, t=2, m=65536, p=1, len=32
    const char* pwd = "password";
    const char* salt = "somesalt";
    const char* expected = "09316115d5cf24ed5a15a31a3ba326e5cf32edc24702987c02b6566f61913cf7";
    std::uint8_t hash[32];
    int rc = argon2id_hash_raw(2, 65536, 1, pwd, 8, salt, 8, hash, 32);
    CHECK(rc == 0, "argon2id_hash_raw success");
    bool match = true;
    for (int i = 0; i < 32 && match; ++i) {
        unsigned v = 0;
        std::sscanf(expected + i*2, "%2x", &v);
        if (hash[i] != static_cast<std::uint8_t>(v)) match = false;
    }
    CHECK(match, "Argon2id official KAT (password/somesalt)");
}

int main() {
    testUnauthorized();
    testRfc5869();
    testArgon2Kat();
    std::cout << "\n=== LICENSE/HKDF: Failed=" << gFails << " ===\n";
    return gFails == 0 ? 0 : 1;
}
