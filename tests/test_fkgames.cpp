#include "format/fkgames/FkGamesReader.h"
#include "compare/PackComparer.h"
#include "engine/BatchProcessor.h"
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
    const auto selected = dir / "sel";
    auto one = fmt.extractIndices(out, selected, {1});
    CHECK(one.ok(), "selected extract");
    CHECK(fs::exists(selected / "dragon_soul_refine_settingsMİTS.py"), "selected file");
    CHECK(!fs::exists(selected / "atlasinfo.txt"), "unselected absent");
    auto badIdx = fmt.extractIndices(out, dir / "badsel", {9});
    CHECK(!badIdx.ok(), "bad index rejected");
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
    auto b = FkGamesWriter{}.writeFiles({{"onlyb.txt", {9}}}, dir / "b.fkgames");
    CHECK(b.ok(), "write b");
    PackComparer cmp;
    auto diff = cmp.compare(out, dir / "b.fkgames");
    CHECK(diff.ok(), "compare fkgames");
    int added = 0, removed = 0;
    for (const auto& e : diff.value()) {
        if (e.kind == DiffKind::Added) ++added;
        if (e.kind == DiffKind::Removed) ++removed;
    }
    CHECK(added >= 1 && removed >= 1, "added and removed");
    BatchProcessor batch;
    auto many = batch.extractMany({out, dir / "b.fkgames"}, dir / "batch", nullptr);
    CHECK(many.ok() && many.value().size() == 2, "batch fkgames");
    CHECK(many.value()[0].success && many.value()[1].success, "batch both ok");
    std::cout << "=== FKGAMES: Failed=" << failed << " ===\n";
    return failed == 0 ? 0 : 1;
}
