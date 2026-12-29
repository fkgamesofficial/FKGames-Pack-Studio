#define FKGAMES_TESTING
#include "security/license/LicenseGate.h"
#include "format/eter/EixEpkReader.h"
#include "format/eter/EixIndexParser.h"
#include "format/eter/EpkDataReader.h"
#include "format/eter/Lzo1x.h"
#include "format/eter/McozObject.h"
#include "util/CancelToken.h"
#include "util/FileIo.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <cstring>
#include <string>

namespace fs = std::filesystem;
using namespace fkgames;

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

static fs::path fixtureDir() {
#ifdef FKGAMES_FIXTURE_DIR
    return fs::path(FKGAMES_FIXTURE_DIR) / "eter";
#else
    return fs::path("tests/fixtures/eter");
#endif
}

static fs::path eixPath() { return fixtureDir() / "root.eix"; }
static fs::path epkPath() { return fixtureDir() / "root.epk"; }

static void writeBytes(const fs::path& p, const std::vector<std::uint8_t>& b) {
    fs::create_directories(p.parent_path());
    std::ofstream out(p, std::ios::binary | std::ios::trunc);
    if (!b.empty()) {
        out.write(reinterpret_cast<const char*>(b.data()),
                  static_cast<std::streamsize>(b.size()));
    }
}

static void test_valid_index() {
    CHECK(fs::exists(eixPath()), "fixture eix exists");
    CHECK(fs::exists(epkPath()), "fixture epk exists");
    eter::EixIndexParser parser;
    auto index = parser.parse(eixPath());
    CHECK(index.ok(), "valid EIX parse");
    if (!index) return;
    CHECK(index.value().version == 2, "EIX version 2");
    CHECK(index.value().records.size() == 102, "102 index records");
    CHECK(index.value().records[0].name == "atlasinfo.txt", "first name");
    CHECK(index.value().records[0].epkOffset == 0, "first offset");
    CHECK(index.value().records[0].type == 2, "first type 2");
    CHECK(index.value().records[101].name == "item_list.txt", "last name");
}

static void test_list_and_extract_all() {
    EixEpkReader reader;
    auto opened = reader.open(eixPath(), epkPath());
    CHECK(opened.ok(), "reader open");
    if (!opened) return;
    auto list = reader.listEntries();
    CHECK(list.ok() && list.value().size() == 102, "list 102 entries");
    auto one = reader.extractEntry(0);
    CHECK(one.ok() && one.value().size() == 6445, "extract atlasinfo 6445");
    if (one) {
        const auto& b = one.value();
        const bool text = b.size() >= 8 && b[0] == 'g';
        CHECK(text, "atlasinfo starts with g");
    }
    const auto out = fs::temp_directory_path() / "fkgames_eixepk_out";
    fs::remove_all(out);
    auto all = reader.extractAll(out);
    CHECK(all.ok(), "extract all 102");
    std::size_t files = 0;
    if (fs::exists(out)) {
        for (auto it = fs::recursive_directory_iterator(out);
             it != fs::recursive_directory_iterator(); ++it) {
            if (it->is_regular_file()) ++files;
        }
    }
    CHECK(files == 102, "102 files on disk");
}

static void test_format_api() {
    EixEpkFormat fmt;
    auto list = fmt.listEntries(eixPath());
    CHECK(list.ok() && list.value().size() == 102, "format listEntries");
    auto entry = fmt.extractEntry(eixPath(), 4);
    CHECK(entry.ok() && entry.value().size() == 10452, "format extractEntry constinfo");
    auto created = fmt.createFromDirectory({}, {}, {});
    CHECK(!created.ok() && created.error().code == ErrorCode::InvalidArgument,
          "create rejects empty source");
    std::vector<std::uint8_t> hdr{'M', 'C', 'O', 'Z'};
    auto probe = fmt.probe(eixPath(), hdr);
    CHECK(probe.status == FormatProbeStatus::Verified, "MCOZ probe Verified");
}

static void test_bad_mcoz() {
    auto tmp = fs::temp_directory_path() / "fkgames_bad.eix";
    auto src = FileIo::readAll(eixPath());
    CHECK(src.ok(), "read fixture for bad mcoz");
    if (!src) return;
    auto buf = src.value();
    buf[0] = 'X';
    writeBytes(tmp, buf);
    eter::EixIndexParser parser;
    auto r = parser.parse(tmp);
    CHECK(!r.ok() && r.error().code == ErrorCode::FormatCorrupt, "bad MCOZ rejected");
}

static void test_wrong_key() {
    eter::EterKeys keys = eter::verifiedType2Keys();
    keys.indexKey[0] ^= 1u;
    eter::EixIndexParser parser(keys);
    auto r = parser.parse(eixPath());
    CHECK(!r.ok() && r.error().code == ErrorCode::CryptoError, "wrong key rejected");
}

static void test_bad_lzo() {
    auto src = FileIo::readAll(eixPath());
    CHECK(src.ok(), "read fixture for bad lzo");
    if (!src) return;
    auto buf = src.value();
    for (int i = 20; i < 80 && i < static_cast<int>(buf.size()); ++i) buf[i] ^= 0xFF;
    auto r = eter::decodeMcoz(buf.data(), buf.size(), eter::verifiedType2Keys().indexKey);
    CHECK(!r.ok(), "corrupt LZO rejected");
}

static void test_bad_expected_size() {
    auto src = FileIo::readAll(eixPath());
    if (!src) return;
    auto buf = src.value();
    // +0x0C expected size -> 1
    buf[12] = 1;
    buf[13] = 0;
    buf[14] = 0;
    buf[15] = 0;
    auto r = eter::decodeMcoz(buf.data(), buf.size(), eter::verifiedType2Keys().indexKey);
    CHECK(!r.ok(), "wrong expected size rejected");
}

static void test_offset_overflow() {
    eter::EixRecord rec;
    rec.id = 0;
    rec.name = "overflow.bin";
    rec.type = 2;
    rec.epkOffset = 0xFFFFFFF0u;
    eter::EpkDataReader reader;
    auto r = reader.readEntry(epkPath(), rec);
    CHECK(!r.ok() && r.error().code == ErrorCode::FormatCorrupt, "offset overflow rejected");
}

static void test_huge_length() {
    std::vector<std::uint8_t> buf(32, 0);
    buf[0] = 'M';
    buf[1] = 'C';
    buf[2] = 'O';
    buf[3] = 'Z';
    buf[4] = 0xFF;
    buf[5] = 0xFF;
    buf[6] = 0xFF;
    buf[7] = 0x7F;
    auto r = eter::readMcozHeader(buf.data(), buf.size());
    CHECK(!r.ok(), "huge length rejected");
}

static std::vector<std::uint8_t> craftIndex(std::uint32_t id0, std::uint32_t id1,
                                            const char* name0, const char* name1) {
    std::vector<std::uint8_t> buf(12 + 192 * 2, 0);
    buf[0] = 'E'; buf[1] = 'P'; buf[2] = 'K'; buf[3] = 'D';
    buf[4] = 2;
    buf[8] = 2;
    auto put = [&](std::size_t off, std::uint32_t v) {
        std::memcpy(buf.data() + off, &v, 4);
    };
    put(12, id0);
    std::memcpy(buf.data() + 16, name0, std::strlen(name0));
    put(12 + 192, id1);
    std::memcpy(buf.data() + 12 + 192 + 4, name1, std::strlen(name1));
    return buf;
}

static void test_duplicate_id() {
    eter::EixIndexParser parser;
    auto bad = parser.parseDecoded(craftIndex(1, 1, "a.txt", "b.txt"), "dup");
    CHECK(!bad.ok() && bad.error().code == ErrorCode::FormatCorrupt, "duplicate id rejected");
    auto badName = parser.parseDecoded(craftIndex(1, 2, "../x.txt", "b.txt"), "trav");
    CHECK(!badName.ok() && badName.error().code == ErrorCode::InvalidArgument,
          "unsafe name rejected");
    auto noEpkd = parser.parseDecoded(std::vector<std::uint8_t>{'N', 'O', 'P', 'E'}, "badepkd");
    CHECK(!noEpkd.ok() && noEpkd.error().code == ErrorCode::FormatCorrupt, "bad EPKD rejected");
}

static bool safeOutputPathForTest(const fs::path& outputDir, const std::string& name) {
    if (name.empty() || name.find("..") != std::string::npos) return false;
    const fs::path joined = (outputDir / name).lexically_normal();
    const fs::path root = outputDir.lexically_normal();
    const auto j = joined.generic_string();
    const auto r = root.generic_string();
    return j.compare(0, r.size(), r) == 0;
}

static void test_path_traversal_name() {
    CHECK(!safeOutputPathForTest(fs::temp_directory_path() / "out", "../escape.txt"),
          "path traversal rejected");
}

static void test_unsupported_type() {
    eter::EixRecord rec;
    rec.id = 7;
    rec.name = "typed.bin";
    rec.type = 6;
    rec.epkOffset = 0;
    eter::EpkDataReader reader;
    auto r = reader.readEntry(epkPath(), rec);
    CHECK(!r.ok() && r.error().code == ErrorCode::FormatUnsupported, "type 6 unsupported");
}

static void test_cancel() {
    CancelToken token;
    token.requestCancel();
    eter::EixIndexParser parser;
    auto r = parser.parse(eixPath(), &token);
    CHECK(!r.ok() && r.error().code == ErrorCode::Cancelled, "cancel before parse");
    EixEpkReader reader;
    auto opened = reader.open(eixPath(), epkPath());
    CHECK(opened.ok(), "open before cancel extract");
    if (!opened) return;
    CancelToken mid;
    mid.requestCancel();
    auto all = reader.extractAll(fs::temp_directory_path() / "fkgames_cancel_out", &mid);
    CHECK(!all.ok() && all.error().code == ErrorCode::Cancelled, "cancel during extract");
}

static void test_missing_files() {
    EixEpkReader reader;
    auto r = reader.open(fixtureDir() / "no.eix", epkPath());
    CHECK(!r.ok() && r.error().code == ErrorCode::IoError, "missing EIX");
    auto r2 = reader.open(eixPath(), fixtureDir() / "no.epk");
    CHECK(!r2.ok() && r2.error().code == ErrorCode::IoError, "missing EPK");
}

static void test_sources_unchanged() {
    auto a = FileIo::readAll(eixPath());
    auto b = FileIo::readAll(epkPath());
    CHECK(a.ok() && a.value().size() == 3428, "eix size unchanged");
    CHECK(b.ok() && b.value().size() == 590336, "epk size unchanged");
}

int main() {
    fkgames::security::LicenseGate::instance().authorizeForTests();
    if (!fs::exists(eixPath()) || !fs::exists(epkPath())) {
        std::cerr << "Fixtures missing at " << fixtureDir() << "\n";
        return 2;
    }
    test_valid_index();
    test_list_and_extract_all();
    test_format_api();
    test_bad_mcoz();
    test_wrong_key();
    test_bad_lzo();
    test_bad_expected_size();
    test_offset_overflow();
    test_huge_length();
    test_duplicate_id();
    test_path_traversal_name();
    test_unsupported_type();
    test_cancel();
    test_missing_files();
    test_sources_unchanged();
    std::cout << "\n=== EIX/EPK RESULT: Passed=" << g_passed
              << " Failed=" << g_failed << " ===\n";
    return g_failed == 0 ? 0 : 1;
}
