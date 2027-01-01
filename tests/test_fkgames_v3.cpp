#include "format/fkgames/v3/FkGamesV3.h"
#include "security/license/LicenseGate.h"
#include <iostream>
#include <filesystem>
#include <fstream>
namespace fs = std::filesystem;
static int fails = 0;
#define CHECK(c, m) do { if (!(c)) { std::cerr << "FAIL: " << m << "\n"; ++fails; } else std::cout << "PASS: " << m << "\n"; } while (0)

int main() {
    fkgames::security::LicenseGate::instance().authorizeForTests();
    fkgames::FkGamesV3Writer w;
    fkgames::FkGamesV3Reader r;
    std::error_code ec;

    const fs::path out = fs::temp_directory_path() / "v3_basic.fkgames3";
    auto wr = w.write({{"hello.txt", {1,2,3,4,5}}, {"empty.bin", {}}}, out, "pw");
    CHECK(wr, "v3 write");
    auto rd = r.read(out, "pw");
    CHECK(rd && rd.value().size() == 2, "v3 read 2 files");
    if (rd) CHECK(rd.value()[0].data.size() == 5, "v3 content");
    auto bad = r.read(out, "wrong");
    CHECK(!bad, "v3 wrong password");

    // Path traversal rejected
    auto pt = w.write({{"../evil.txt", {1}}}, out, "pw");
    CHECK(!pt, "v3 path traversal rejected");

    fs::remove(out, ec);

    // Metadata tamper: corrupt magic and confirm rejection
    {
        fkgames::security::LicenseGate::instance().authorizeForTests();
        const fs::path tp = fs::temp_directory_path() / "v3_tamper.fkgames3";
        auto tw = w.write({{"a.txt", {7,7,7}}}, tp, "pw");
        CHECK(tw, "tamper test write");
        std::ifstream in(tp, std::ios::binary);
        std::vector<char> buf((std::istreambuf_iterator<char>(in)), {});
        if (buf.size() > 4) {
            buf[0] ^= 0xFF; // corrupt magic
            std::ofstream o(tp, std::ios::binary | std::ios::trunc);
            o.write(buf.data(), static_cast<std::streamsize>(buf.size()));
        }
        auto tr = r.read(tp, "pw");
        CHECK(!tr, "magic tamper rejected");
        fs::remove(tp, ec);
    }

    std::cout << "\n=== V3: Failed=" << fails << " ===\n";
    return fails ? 1 : 0;
}
