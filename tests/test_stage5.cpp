#define FKGAMES_TESTING
#include "security/license/LicenseGate.h"
#include "format/eter/EixEpkReader.h"
#include "format/eter/EixEpkWriter.h"
#include "format/eter/EterKeys.h"
#include "format/eter/Lzo1x.h"
#include "format/eter/McozObject.h"
#include "util/CancelToken.h"
#include "util/FileIo.h"
#include "util/Hash.h"

#include <filesystem>
#include <fstream>
#include <string>
#include <iostream>

namespace fs = std::filesystem;
using namespace fkgames;
using namespace fkgames::eter;

static int g_failed = 0;
static int g_passed = 0;

#define CHECK(cond, msg)                                                       \
    do {                                                                       \
        if (!(cond)) {                                                         \
            std::cerr << "FAIL: " << msg << "\n";                              \
            ++g_failed;                                                        \
        } else {                                                               \
            std::cout << "PASS: " << msg << "\n";                              \
            ++g_passed;                                                        \
        }                                                                      \
    } while (0)

static fs::path tempRoot() {
    auto p = fs::temp_directory_path() / "fkgames_stage5";
    fs::create_directories(p);
    return p;
}

static void test_lzo() {
    for (std::size_t n : {1u, 3u, 4u, 17u, 238u, 239u, 1000u, 4096u}) {
        std::vector<std::uint8_t> in(n);
        for (std::size_t i = 0; i < n; ++i) in[i] = static_cast<std::uint8_t>(i * 13 + 7);
        auto c = lzo1xCompress(in.data(), in.size());
        CHECK(c.ok(), "lzo compress " + std::to_string(n));
        if (!c) continue;
        auto d = lzo1xDecompress(c.value().data(), c.value().size(), in.size());
        CHECK(d.ok() && d.value() == in, "lzo roundtrip " + std::to_string(n));
    }
    CHECK(!lzo1xCompress(nullptr, 0), "lzo empty rejected");
}

static void test_mcoz() {
    std::vector<std::uint8_t> in{1, 2, 3, 4, 5, 6, 7, 8, 9};
    auto enc = encodeMcoz(in.data(), in.size(), verifiedType2Keys().dataKey);
    CHECK(enc.ok(), "mcoz encode");
    if (!enc) return;
    CHECK(enc.value().size() >= 16, "mcoz header");
    CHECK(enc.value()[0] == 'M' && enc.value()[4 + 0] >= 0, "mcoz magic");
    auto dec = decodeMcoz(enc.value().data(), enc.value().size(), verifiedType2Keys().dataKey);
    CHECK(dec.ok() && dec.value() == in, "mcoz roundtrip");
    CHECK(!encodeMcoz(in.data(), 0, verifiedType2Keys().dataKey), "mcoz empty rejected");
}

static void test_create_and_edit() {
    const auto root = tempRoot();
    const auto src = root / "src";
    fs::remove_all(src);
    fs::create_directories(src);
    FileIo::writeAll(src / "a.txt", {'A', 'A', 'A', 'A'});
    FileIo::writeAll(src / "b.txt", {'B', 'B', 'B', 'B', 'B'});
    FileIo::writeAll(src / "c.txt", std::vector<std::uint8_t>(300, 'C'));
    const auto eix = root / "out.eix";
    const auto epk = root / "out.epk";
    fs::remove(eix);
    fs::remove(epk);
    EixEpkWriter writer;
    auto w = writer.write(src, eix, epk, {});
    CHECK(w.ok(), "create pack");
    if (!w) {
        std::cerr << w.error().message << "\n";
        return;
    }
    EixEpkReader reader;
    auto opened = reader.open(eix, epk);
    CHECK(opened.ok(), "read created");
    if (!opened) return;
    CHECK(reader.index().records.size() == 3, "3 records");
    bool aligned = true;
    for (const auto& rec : reader.index().records) {
        if (rec.epkOffset % 256 != 0 || rec.type != 2 || rec.unknownB4 != 0) aligned = false;
    }
    CHECK(aligned, "offset aligned type2 unknown zero");
    auto a = reader.extractEntry(0);
    CHECK(a.ok() && a.value().size() == 4 && a.value()[0] == 'A', "file a");

    const auto eix2 = root / "edit.eix";
    const auto epk2 = root / "edit.epk";
    std::vector<EterPackEdit> edits{
        {EterPackEdit::Action::Replace, "b.txt", {'Z', 'Z', 'Z', 'Z'}},
        {EterPackEdit::Action::Remove, "c.txt", {}},
        {EterPackEdit::Action::Add, "d.txt", {'D', 'D', 'D', 'D'}}
    };
    auto before = Hash::sha256FileHex(eix);
    auto r = writer.repack(eix, epk, edits, eix2, epk2, {}, nullptr);
    CHECK(r.ok(), "repack");
    auto after = Hash::sha256FileHex(eix);
    CHECK(before.ok() && after.ok() && before.value() == after.value(), "source eix unchanged");
    EixEpkReader reader2;
    CHECK(reader2.open(eix2, epk2).ok(), "read edited");
    CHECK(reader2.index().records.size() == 3, "edited count");
    bool sawD = false;
    bool noC = true;
    for (const auto& rec : reader2.index().records) {
        if (rec.name == "c.txt") noC = false;
        if (rec.name == "d.txt") sawD = true;
    }
    CHECK(noC && sawD, "remove and add");
    auto refuse = writer.repack(eix, epk, {}, eix, epk, {}, nullptr);
    CHECK(!refuse.ok(), "refuse source overwrite");
}

static void test_cancel_and_bad_name() {
    EterPackFile bad;
    bad.id = 1;
    bad.name = "../x";
    bad.data = {1, 2, 3, 4};
    EixEpkWriter writer;
    auto root = tempRoot();
    auto w = writer.writeFiles({bad}, root / "bad.eix", root / "bad.epk", {}, nullptr);
    CHECK(!w.ok(), "bad name rejected");
    CHECK(!fs::exists(root / "bad.eix"), "bad name wrote nothing");

    EterPackFile okf;
    okf.id = 7;
    okf.name = "ok.txt";
    okf.data = {9, 9, 9, 9};
    CancelToken token;
    token.requestCancel();
    auto c = writer.writeFiles({okf}, root / "can.eix", root / "can.epk", {}, &token);
    CHECK(!c.ok() && c.error().code == ErrorCode::Cancelled, "cancel");
    CHECK(!fs::exists(root / "can.eix"), "cancel wrote nothing");
}

static void test_large() {
    EterPackFile f;
    f.id = 1;
    f.name = "large.bin";
    f.data.assign(2 * 1024 * 1024, 0x5A);
    for (std::size_t i = 0; i < f.data.size(); i += 97) f.data[i] = static_cast<std::uint8_t>(i);
    auto root = tempRoot();
    EixEpkWriter writer;
    auto w = writer.writeFiles({f}, root / "large.eix", root / "large.epk", {}, nullptr);
    CHECK(w.ok(), "large write");
    if (!w) return;
    EixEpkReader reader;
    CHECK(reader.open(root / "large.eix", root / "large.epk").ok(), "large open");
    auto data = reader.extractEntry(1);
    CHECK(data.ok() && data.value() == f.data, "large content");
}


void test_many_and_empty() {
    auto root = tempRoot() / "many";
    fs::remove_all(root);
    fs::create_directories(root);
    fs::path src = root / "locale";
    fs::create_directories(src / "sub");
    const int n = 8035;
    for (int i = 0; i < n; ++i) {
        std::ofstream out(src / ("f" + std::to_string(i) + ".txt"));
        out << "x" << i;
        out.close();
    }
    {
        std::ofstream nested(src / "sub" / "nested.txt");
        nested << "nested";
        nested.close();
    }
    EixEpkWriter writer;
    auto w = writer.write(src, root / "locale.eix", root / "locale.epk", {});
    CHECK(w.ok(), "8035 write");
    if (!w) {
        std::cout << "  write error: " << w.error().message << "\n";
        return;
    }
    EixEpkReader reader;
    CHECK(reader.open(root / "locale.eix", root / "locale.epk").ok(), "8035 open");
    CHECK(reader.index().records.size() == static_cast<std::size_t>(n + 1), "8035 count");
    {
        std::ofstream empty(src / "empty.txt");
        empty.close();
    }
    auto bad = writer.write(src, root / "bad.eix", root / "bad.epk", {});
    CHECK(!bad.ok(), "empty rejected");
    CHECK(!bad && bad.error().message.find("empty.txt") != std::string::npos, "empty named");
    CHECK(!fs::exists(root / "bad.eix"), "no partial eix");
    CHECK(!fs::exists(root / "bad.epk"), "no partial epk");
}


void test_over_64() {
    auto root = tempRoot() / "over64";
    fs::remove_all(root);
    fs::create_directories(root / "src");
    const std::size_t n = 70u * 1024u * 1024u;
    std::vector<char> buf(n, 'A');
    {
        std::ofstream out(root / "src" / "big.bin", std::ios::binary);
        out.write(buf.data(), static_cast<std::streamsize>(buf.size()));
    }
    EixEpkWriter writer;
    auto w = writer.write(root / "src", root / "big.eix", root / "big.epk", {});
    CHECK(w.ok(), "70MiB write");
    if (!w) {
        std::cout << "  " << w.error().message << "\n";
        return;
    }
    EixEpkReader reader;
    CHECK(reader.open(root / "big.eix", root / "big.epk").ok(), "70MiB open");
    auto data = reader.extractEntry(0);
    CHECK(data.ok() && data.value().size() == n, "70MiB size");
}

int main() {
    fkgames::security::LicenseGate::instance().authorizeForTests();
    test_lzo();
    test_mcoz();
    test_create_and_edit();
    test_cancel_and_bad_name();
    test_large();
    test_many_and_empty();
    test_over_64();
    std::cout << "\n=== STAGE5: Passed=" << g_passed << " Failed=" << g_failed << " ===\n";
    return g_failed == 0 ? 0 : 1;
}
