#include "format/profile/FormatProfile.h"
#include <cstdio>
#include <filesystem>
#include <fstream>

int main() {
    int pass = 0, fail = 0;
    auto check = [&](bool ok, const char* name) {
        printf("%s: %s\n", ok ? "PASS" : "FAIL", name);
        ok ? ++pass : ++fail;
    };

    // Use the platform's temporary directory; /tmp is not portable to Windows.
    const auto tempDir = std::filesystem::temp_directory_path();
    const auto missingPath = tempDir / "fkgames_profile_missing_test.json";
    const auto profilePath = tempDir / "fkgames_profile_test.json";
    const auto badProfilePath = tempDir / "fkgames_profile_bad_test.json";
    std::error_code ec;
    std::filesystem::remove(missingPath, ec);
    std::filesystem::remove(profilePath, ec);
    std::filesystem::remove(badProfilePath, ec);

    fkgames::profile::FormatProfile p;
    std::string err;
    check(!fkgames::profile::loadProfile(missingPath.string(), p, err),
          "missing profile rejected");

    // An unverified example may load, but must never be treated as verified.
    {
        std::ofstream out(profilePath);
        out << "{\\"id\\":\\"x\\",\\"magic\\":\\"MCOZ\\",\\"verified\\": false}";
    }
    check(fkgames::profile::loadProfile(profilePath.string(), p, err),
          "unverified loads");
    check(!p.verified, "unverified stays false");

    // A verified profile without a key source must be rejected.
    {
        std::ofstream bad(badProfilePath);
        bad << "{\\"id\\":\\"x\\",\\"magic\\":\\"MCOZ\\",\\"verified\\": true}";
    }
    check(!fkgames::profile::loadProfile(badProfilePath.string(), p, err),
          "verified without keySource rejected");

    std::filesystem::remove(profilePath, ec);
    std::filesystem::remove(badProfilePath, ec);
    printf("=== PROFILE: Passed=%d Failed=%d ===\n", pass, fail);
    return fail ? 1 : 0;
}
