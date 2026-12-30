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

    std::cout << "\n=== V2 SECURITY: Failed=" << fails << " ===\n";
    return fails ? 1 : 0;
}
