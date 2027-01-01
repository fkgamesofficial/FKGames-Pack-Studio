#define FKGAMES_TESTING
#include "format/fkgames/v2/FkGamesV2.h"
#include "security/license/LicenseGate.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <filesystem>
#include <vector>

namespace fs = std::filesystem;
using namespace fkgames;

static int fails = 0;
#define CHECK(c, m) do { if (!(c)) { std::cerr << "FAIL: " << m << "\n"; ++fails; } else std::cout << "PASS: " << m << "\n"; } while (0)

static void activate() {
#ifndef NDEBUG
    security::LicenseGate::instance().activateLocalStub("FK-TEST-DEVKEY123");
#endif
}

int main() {
    fkgames::security::LicenseGate::instance().authorizeForTests();
    activate();
    const fs::path out = fs::temp_directory_path() / "test_v2_security.fkgames2";
    std::error_code ec; fs::remove(out, ec);

    std::vector<FkV2File> files = {
        {"hello.txt", {'h','e','l','l','o'}},
        {"empty.bin", {}},
        {"tr_İŞ.py", {0x41, 0x42, 0x43}}
    };

    FkGamesV2Writer w;
    auto wr = w.write(files, out, "correct-horse");
    if (!wr) std::cerr << "write error: " << wr.error().message << "\n";
    CHECK(wr, "write ok");

    FkGamesV2Reader r;
    auto rd = r.read(out, "correct-horse");
    CHECK(rd && rd.value().size() == 3, "read 3 files");
    if (rd) {
        CHECK(rd.value()[0].name == "hello.txt" && rd.value()[0].data.size() == 5, "hello content");
        CHECK(rd.value()[1].name == "empty.bin" && rd.value()[1].data.empty(), "empty file");
        CHECK(rd.value()[2].name == "tr_İŞ.py", "unicode name");
    }

    auto bad = r.read(out, "wrong");
    CHECK(!bad, "wrong password rejected");

    // Real GCM tag corruption. Tag is the last 16 bytes of the first chunk ciphertext.
    // Corrupt a byte inside the tag region (not a random trailing byte).
    {
        std::ifstream in(out, std::ios::binary);
        std::vector<char> buf((std::istreambuf_iterator<char>(in)), {});
        if (buf.size() > 64) {
            // First file "hello.txt" is small. Tag ends just before the 4-byte end marker.
            std::size_t tagEnd = buf.size() - 4;
            std::size_t tagStart = tagEnd - 16;
            if (tagStart < buf.size()) buf[tagStart + 7] ^= 0xFF;
            std::ofstream o(out, std::ios::binary | std::ios::trunc);
            o.write(buf.data(), static_cast<std::streamsize>(buf.size()));
        }
        security::LicenseGate::instance().authorizeForTests();
        auto tampered = r.read(out, "correct-horse");
        CHECK(!tampered, "real GCM tag corruption rejected");
    }

    // Unauthorized: clear and ensure no write
    security::LicenseGate::instance().clear();
    const fs::path unauth = fs::temp_directory_path() / "v2_unauth_should_not_exist.fkgames2";
    fs::remove(unauth, ec);
    auto uw = w.write(files, unauth, "pw");
    CHECK(!uw && uw.error().code == ErrorCode::Unauthorized, "unauthorized write");
    CHECK(!fs::exists(unauth), "no file on unauthorized write");


    // Large file (2 MiB)
    {
        security::LicenseGate::instance().authorizeForTests();
        std::vector<std::uint8_t> big(2 * 1024 * 1024, 0xAB);
        std::vector<FkV2File> bigFiles{{"big.bin", big}};
        const fs::path bigOut = fs::temp_directory_path() / "v2_big.fkgames2";
        auto bw = w.write(bigFiles, bigOut, "bigpw");
        CHECK(bw, "large write ok");
        security::LicenseGate::instance().authorizeForTests();
        auto br = r.read(bigOut, "bigpw");
        CHECK(br && br.value().size() == 1 && br.value()[0].data.size() == big.size(), "large read size");
        if (br) CHECK(br.value()[0].data == big, "large content match");
        fs::remove(bigOut, ec);
    }

    // Header tamper
    {
        security::LicenseGate::instance().authorizeForTests();
        const fs::path ht = fs::temp_directory_path() / "v2_hdr.fkgames2";
        auto hw = w.write(files, ht, "pw");
        CHECK(hw, "header test write");
        std::fstream f(ht, std::ios::in | std::ios::out | std::ios::binary);
        if (f) { f.seekp(0); f.put('X'); }
        f.close();
        security::LicenseGate::instance().authorizeForTests();
        auto hr = r.read(ht, "pw");
        CHECK(!hr, "header tamper rejected");
        fs::remove(ht, ec);
    }



    // Truncated file must be rejected
    {
        security::LicenseGate::instance().authorizeForTests();
        const fs::path ct = fs::temp_directory_path() / "v2_trunc.fkgames2";
        auto cw = w.write(files, ct, "pw");
        CHECK(cw, "trunc write");
        std::ifstream in(ct, std::ios::binary);
        std::vector<char> buf((std::istreambuf_iterator<char>(in)), {});
        if (buf.size() > 50) {
            buf.resize(buf.size() / 3);
            std::ofstream o(ct, std::ios::binary | std::ios::trunc);
            o.write(buf.data(), static_cast<std::streamsize>(buf.size()));
        }
        auto cr = r.read(ct, "pw");
        CHECK(!cr, "truncated file rejected");
        fs::remove(ct, ec);
    }


    // Chunk boundary: just below, at, and just above 64 KiB
    {
        security::LicenseGate::instance().authorizeForTests();
        const std::size_t k = 64 * 1024;
        for (auto sz : {k - 1, k, k + 1}) {
            std::vector<std::uint8_t> d(sz, static_cast<std::uint8_t>(sz & 0xFF));
            const fs::path bp = fs::temp_directory_path() / ("v2_bound_" + std::to_string(sz) + ".fkgames2");
            auto bw = w.write({{"b.bin", d}}, bp, "pw");
            CHECK(bw, "boundary write " + std::to_string(sz));
            auto br = r.read(bp, "pw");
            CHECK(br && br.value().size() == 1 && br.value()[0].data.size() == sz, "boundary size " + std::to_string(sz));
            if (br) CHECK(br.value()[0].data == d, "boundary content " + std::to_string(sz));
            fs::remove(bp, ec);
        }
    }


    // Path traversal name rejected
    {
        security::LicenseGate::instance().authorizeForTests();
        const fs::path pt = fs::temp_directory_path() / "v2_trav.fkgames2";
        auto pw = w.write({{"../evil.txt", {1,2,3}}}, pt, "pw");
        CHECK(!pw, "path traversal name rejected on write");
        fs::remove(pt, ec);
    }


    // AAD scope: currently only magic bytes are authenticated.
    // Tampering magic must fail GCM verification.
    {
        security::LicenseGate::instance().authorizeForTests();
        const fs::path at = fs::temp_directory_path() / "v2_aad.fkgames2";
        auto aw = w.write({{"a.txt", {9,9,9}}}, at, "pw");
        CHECK(aw, "aad test write");
        std::ifstream in(at, std::ios::binary);
        std::vector<char> buf((std::istreambuf_iterator<char>(in)), {});
        if (buf.size() > 8) {
            buf[0] ^= 0xFF; // corrupt magic
            std::ofstream o(at, std::ios::binary | std::ios::trunc);
            o.write(buf.data(), static_cast<std::streamsize>(buf.size()));
        }
        auto ar = r.read(at, "pw");
        CHECK(!ar, "magic/AAD tamper rejected");
        fs::remove(at, ec);
    }


    // Nonce uniqueness within a multi-chunk file (counter + random)
    {
        security::LicenseGate::instance().authorizeForTests();
        std::vector<std::uint8_t> big(200 * 1024, 0x5A); // > 3 chunks
        const fs::path nt = fs::temp_directory_path() / "v2_nonce.fkgames2";
        auto nw = w.write({{"big.bin", big}}, nt, "pw");
        CHECK(nw, "nonce test write");
        // Read back and confirm success (nonce uniqueness is internal)
        auto nr = r.read(nt, "pw");
        CHECK(nr && nr.value().size() == 1 && nr.value()[0].data.size() == big.size(), "nonce multi-chunk roundtrip");
        fs::remove(nt, ec);
    }

    std::cout << "\n=== V2 SECURITY: Failed=" << fails << " ===\n";
    return fails ? 1 : 0;
}
