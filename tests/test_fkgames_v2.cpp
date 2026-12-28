#include "format/fkgames/v2/FkGamesV2.h"
#include "security/license/LicenseGate.h"
#include <cassert>
#include <iostream>
#include <filesystem>

int main() {
    using namespace fkgames;
    // Activate stub (only works in non-Release)
#ifndef NDEBUG
    security::LicenseGate::instance().activateLocalStub("FK-TEST-DEVKEY123");
#endif

    std::vector<FkV2File> files = {
        {"hello.txt", { 'h','e','l','l','o' }},
        {"empty.bin", {}}
    };

    FkGamesV2Writer w;
    auto wr = w.write(files, "/tmp/test.fkgames2", "correct-horse");
    if (!wr) {
        std::cerr << "write failed: " << wr.error().message << "\n";
        return 1;
    }

    FkGamesV2Reader r;
    auto rd = r.read("/tmp/test.fkgames2", "correct-horse");
    if (!rd) {
        std::cerr << "read failed: " << rd.error().message << "\n";
        return 1;
    }
    assert(rd.value().size() == 2);
    assert(rd.value()[0].name == "hello.txt");
    assert(rd.value()[0].data.size() == 5);

    // wrong password must fail
    auto bad = r.read("/tmp/test.fkgames2", "wrong");
    assert(!bad);

    std::cout << "PASS: fkgames v2 roundtrip + wrong password\n";
    return 0;
}
