#include "format/profile/FormatProfile.h"
#include <cstdio>
#include <fstream>
int main() {
    int pass = 0, fail = 0;
    auto check = [&](bool ok, const char* name) {
        printf("%s: %s\n", ok ? "PASS" : "FAIL", name);
        ok ? ++pass : ++fail;
    };
    fkgames::profile::FormatProfile p;
    std::string err;
    // missing file
    check(!fkgames::profile::loadProfile("/tmp/no-such-profile.json", p, err), "missing profile rejected");
    // unverified example must not be treated as solved
    std::ofstream out("/tmp/prof.json");
    out << "{\"id\":\"x\",\"magic\":\"MCOZ\",\"verified\": false}";
    out.close();
    check(fkgames::profile::loadProfile("/tmp/prof.json", p, err), "unverified loads");
    check(!p.verified, "unverified stays false");
    // verified without key source rejected
    std::ofstream bad("/tmp/prof-bad.json");
    bad << "{\"id\":\"x\",\"magic\":\"MCOZ\",\"verified\": true}";
    bad.close();
    check(!fkgames::profile::loadProfile("/tmp/prof-bad.json", p, err), "verified without keySource rejected");
    printf("=== PROFILE: Passed=%d Failed=%d ===\n", pass, fail);
    return fail ? 1 : 0;
}
