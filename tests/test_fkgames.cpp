#include "format/fkgames/FkGamesReader.h"
#include "format/fkgames/FkGamesWriter.h"
#include "util/FileIo.h"
#include "util/Hash.h"
#include <fstream>
#include <filesystem>
#include <iostream>
namespace fs = std::filesystem;
using namespace fkgames;
static int failed = 0;
#define CHECK(c, m) do { if (!(c)) { std::cerr << "FAIL: " << m << "\n"; ++failed; } else std::cout << "PASS: " << m << "\n"; } while (0)
int main() {
    const auto dir = fs::temp_directory_path() / "fkgames_fmt";
    fs::remove_all(dir);
    fs::create_directories(dir);
    const auto out = dir / "pack.fkgames";
    std::vector<FkFile> files;
    files.push_back({"atlasinfo.txt", {1, 2, 3, 4}});
    files.push_back({"dragon_soul_refine_settingsMİTS.py", {'I', 'S', 'T'}});
    auto w = FkGamesWriter{}.writeFiles(files, out);
    CHECK(w.ok(), "write fkgames");
    FkGamesFormat fmt;
    auto list = fmt.listEntries(out);
    CHECK(list.ok() && list.value().size() == 2, "list 2");
    const auto extracted = dir / "out";
    auto ex = fmt.extractAll(out, extracted);
    CHECK(ex.ok(), "extract");
    CHECK(fs::exists(extracted / "dragon_soul_refine_settingsMİTS.py"), "unicode name kept");
    auto bad = FileIo::readAll(out);
    if (bad) {
        bad.value().back() ^= 0xFF;
        const auto tampered = dir / "bad.fkgames";
        std::ofstream f(tampered, std::ios::binary);
        f.write(reinterpret_cast<const char*>(bad.value().data()), bad.value().size());
        f.close();
        auto ex2 = fmt.extractAll(tampered, dir / "badout");
        CHECK(!ex2.ok(), "tamper detected");
    }
    std::cout << "=== FKGAMES: Failed=" << failed << " ===\n";
    return failed == 0 ? 0 : 1;
}
