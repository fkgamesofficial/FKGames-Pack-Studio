#define FKGAMES_TESTING
#include "security/license/LicenseGate.h"
#include "format/fkgames/FkGamesReader.h"
#include "format/fkgames/FkGamesWriter.h"
#include "util/Hash.h"

#include <cstdint>
#include <cstdio>
#ifndef _WIN32
#include <unistd.h>
#endif
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

static int pass = 0, fail = 0;
static void check(bool ok, const char* name) {
    std::printf("%s: %s\n", ok ? "PASS" : "FAIL", name);
    ok ? ++pass : ++fail;
}

static void appendU16(std::vector<std::uint8_t>& o, std::uint16_t v) {
    o.push_back(static_cast<std::uint8_t>(v & 0xFF));
    o.push_back(static_cast<std::uint8_t>((v >> 8) & 0xFF));
}
static void appendU32(std::vector<std::uint8_t>& o, std::uint32_t v) {
    for (int i = 0; i < 4; ++i) o.push_back(static_cast<std::uint8_t>((v >> (8 * i)) & 0xFF));
}
static void appendU64(std::vector<std::uint8_t>& o, std::uint64_t v) {
    for (int i = 0; i < 8; ++i) o.push_back(static_cast<std::uint8_t>((v >> (8 * i)) & 0xFF));
}

// Build a single-entry .fkgames with caller-controlled name, offset and hash.
static std::vector<std::uint8_t> craft(const std::string& name, const std::vector<std::uint8_t>& data,
                                       std::uint64_t offset, bool badHash) {
    const std::string sha = badHash ? std::string(64, '0') : fkgames::Hash::sha256Hex(data);
    std::vector<std::uint8_t> index;
    appendU16(index, static_cast<std::uint16_t>(name.size()));
    index.insert(index.end(), name.begin(), name.end());
    appendU64(index, data.size());
    appendU64(index, offset);
    for (std::size_t i = 0; i < 32; ++i)
        index.push_back(static_cast<std::uint8_t>(std::stoi(sha.substr(i * 2, 2), nullptr, 16)));
    std::vector<std::uint8_t> out;
    const char magic[8] = {'F','K','G','A','M','E','S','\0'};
    out.insert(out.end(), magic, magic + 8);
    appendU16(out, 1); // major
    appendU16(out, 0); // minor
    out.push_back(0);  // compression
    out.push_back(0);  // encryption
    appendU16(out, 0);
    appendU32(out, 1);
    appendU32(out, static_cast<std::uint32_t>(index.size()));
    out.insert(out.end(), 32, 0); // payload hash placeholder
    out.insert(out.end(), index.begin(), index.end());
    out.insert(out.end(), data.begin(), data.end());
    return out;
}

int main() {
    fkgames::security::LicenseGate::instance().authorizeForTests();
    #ifdef _WIN32
    const fs::path root = fs::temp_directory_path() / ("fkgames_sec_" + std::to_string(std::rand()));
#else
    const fs::path root = "/tmp/fkgames_sec_" + std::to_string(::getpid());
#endif
    std::error_code ec;
    fs::remove_all(root, ec);
    fs::create_directories(root / "out");

    // 1. Valid roundtrip
    fkgames::FkGamesWriter w;
    fkgames::FkFile f;
    f.name = "hello.txt";
    f.data = {'h','e','l','l','o'};
    auto wr = w.writeFiles({f}, root / "ok.fkgames");
    check(static_cast<bool>(wr), "valid write");
    fkgames::FkGamesFormat fmt;
    auto ex = fmt.extractAll(root / "ok.fkgames", root / "out");
    check(static_cast<bool>(ex), "valid extract");
    check(fs::exists(root / "out" / "hello.txt"), "extracted file exists");

    // 2. Overflow offset
    auto ov = craft("a.txt", {'x'}, 0xFFFFFFFFFFFFFFFFULL, false);
    std::ofstream(root / "ov.fkgames", std::ios::binary).write(reinterpret_cast<const char*>(ov.data()), ov.size());
    auto ovRes = fmt.extractAll(root / "ov.fkgames", root / "out2");
    check(!ovRes, "overflow offset rejected");

    // 3. Parent path
    auto par = craft("../evil.txt", {'x'}, 56 + (2 + 11 + 8 + 8 + 32), true);
    // offset will be wrong but name check should fire first
    std::ofstream(root / "par.fkgames", std::ios::binary).write(reinterpret_cast<const char*>(par.data()), par.size());
    auto parRes = fmt.listEntries(root / "par.fkgames");
    check(!parRes, "parent path rejected");

    // 4. Absolute path
    auto abs = craft("/tmp/evil.txt", {'x'}, 56, true);
    std::ofstream(root / "abs.fkgames", std::ios::binary).write(reinterpret_cast<const char*>(abs.data()), abs.size());
    auto absRes = fmt.listEntries(root / "abs.fkgames");
    check(!absRes, "absolute path rejected");

    // 5. Bad hash on an otherwise valid pack
    auto bad = craft("b.txt", {'y'}, 56 + (2 + 5 + 8 + 8 + 32), true);
    std::ofstream(root / "bad.fkgames", std::ios::binary).write(reinterpret_cast<const char*>(bad.data()), bad.size());
    // listEntries only parses; extract checks hash. Use a correct offset so parse passes.
    // Recompute: name len 5, index = 2+5+8+8+32 = 55, data starts at 56+55=111
    auto bad2 = craft("b.txt", {'y'}, 111, true);
    std::ofstream(root / "bad2.fkgames", std::ios::binary).write(reinterpret_cast<const char*>(bad2.data()), bad2.size());
    auto badRes = fmt.extractAll(root / "bad2.fkgames", root / "out3");
    check(!badRes, "bad hash rejected");

    // 6. Drive letter
    auto drv = craft("C:evil.txt", {'z'}, 56, true);
    std::ofstream(root / "drv.fkgames", std::ios::binary).write(reinterpret_cast<const char*>(drv.data()), drv.size());
    auto drvRes = fmt.listEntries(root / "drv.fkgames");
    check(!drvRes, "drive letter rejected");

    // 7. Corrupt index: nameLen claims more bytes than remain
    std::vector<std::uint8_t> badIdx;
    const char magic[8] = {'F','K','G','A','M','E','S','\0'};
    badIdx.insert(badIdx.end(), magic, magic + 8);
    appendU16(badIdx, 1); appendU16(badIdx, 0);
    badIdx.push_back(0); badIdx.push_back(0); appendU16(badIdx, 0);
    appendU32(badIdx, 1); // count 1
    appendU32(badIdx, 4); // indexSize too small for a record
    badIdx.insert(badIdx.end(), 32, 0);
    badIdx.insert(badIdx.end(), 4, 0xFF); // garbage
    std::ofstream(root / "badidx.fkgames", std::ios::binary).write(reinterpret_cast<const char*>(badIdx.data()), badIdx.size());
    auto idxRes = fmt.listEntries(root / "badidx.fkgames");
    check(!idxRes, "corrupt index rejected");

    // 8. Direct symlink in output dir
    fs::create_directories(root / "symout");
    fs::create_symlink("/tmp/outside_target", root / "symout" / "escape.txt", ec);
    bool symCreated = fs::is_symlink(root / "symout" / "escape.txt");
    if (!symCreated) {
        std::printf("SKIP: symlink not created\n");
    } else {
        auto sym2 = craft("escape.txt", {'s'}, 116, false);
        std::ofstream(root / "sym.fkgames", std::ios::binary).write(reinterpret_cast<const char*>(sym2.data()), sym2.size());
        auto symRes = fmt.extractAll(root / "sym.fkgames", root / "symout");
        bool outsideWritten = fs::exists("/tmp/outside_target") && fs::is_regular_file("/tmp/outside_target") && fs::file_size("/tmp/outside_target") > 0;
        check(!outsideWritten, "direct symlink did not write outside");
        check(!symRes, "direct symlink rejected");
    }
    // 9. Nested parent symlink: output dir is reached through a symlinked parent
    fs::create_directories(root / "realdir");
    fs::create_symlink(root / "realdir", root / "linkdir", ec);
    bool parentSym = fs::is_symlink(root / "linkdir");
    if (!parentSym) {
        std::printf("SKIP: parent symlink not created\n");
    } else {
        auto nest = craft("nested.txt", {'n'}, 116, false);
        // name "nested.txt" is 10 chars too; offset 116 is fine for this craft helper layout
        std::ofstream(root / "nest.fkgames", std::ios::binary).write(reinterpret_cast<const char*>(nest.data()), nest.size());
        auto nestRes = fmt.extractAll(root / "nest.fkgames", root / "linkdir");
        bool outside = fs::exists("/tmp/outside_target") && fs::is_regular_file("/tmp/outside_target");
        check(!nestRes, "nested parent symlink rejected");
        check(!outside, "nested symlink did not write outside");
    }

    std::printf("=== SECURITY: Passed=%d Failed=%d ===\n", pass, fail);
    return fail ? 1 : 0;
}
