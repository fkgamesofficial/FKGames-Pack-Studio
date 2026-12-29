#define FKGAMES_TESTING
#include "security/license/LicenseGate.h"
#include "compare/PackComparer.h"
#include "format/eter/EixEpkReader.h"
#include "engine/BatchProcessor.h"
#include "format/eter/EixEpkWriter.h"
#include "util/FileIo.h"
#include "util/Hash.h"
#include "util/NameEncoding.h"

#include <filesystem>
#include <vector>
#include <iostream>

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

int main() {
    fkgames::security::LicenseGate::instance().authorizeForTests();
    const auto root = fs::temp_directory_path() / "fkgames_compare_batch";
    fs::remove_all(root);
    const auto srcA = root / "a";
    const auto srcB = root / "b";
    fs::create_directories(srcA);
    fs::create_directories(srcB);
    FileIo::writeAll(srcA / "same.txt", {'S', 'S', 'S', 'S'});
    FileIo::writeAll(srcA / "old.txt", {'O', 'O', 'O', 'O'});
    FileIo::writeAll(srcA / "chg.txt", {'1', '1', '1', '1'});
    FileIo::writeAll(srcB / "same.txt", {'S', 'S', 'S', 'S'});
    FileIo::writeAll(srcB / "new.txt", {'N', 'N', 'N', 'N'});
    FileIo::writeAll(srcB / "chg.txt", {'2', '2', '2', '2'});

    EixEpkWriter writer;
    CHECK(writer.write(srcA, root / "a.eix", root / "a.epk", {}).ok(), "write a");
    CHECK(writer.write(srcB, root / "b.eix", root / "b.epk", {}).ok(), "write b");
    const auto before = Hash::sha256FileHex(root / "a.eix");

    PackComparer comparer;
    auto diff = comparer.compare(root / "a.eix", root / "b.eix");
    CHECK(diff.ok(), "compare");
    if (diff) {
        int added = 0, removed = 0, modified = 0;
        for (const auto& e : diff.value()) {
            if (e.kind == DiffKind::Added) ++added;
            if (e.kind == DiffKind::Removed) ++removed;
            if (e.kind == DiffKind::Modified) ++modified;
        }
        CHECK(added == 1 && removed == 1 && modified == 1, "diff counts");
    }
    const auto after = Hash::sha256FileHex(root / "a.eix");
    CHECK(before.ok() && after.ok() && before.value() == after.value(), "source unchanged");

    BatchProcessor batch;
    auto extracted = batch.extractMany({root / "a.eix"}, root / "out", nullptr);
    CHECK(extracted.ok() && extracted.value().size() == 1 && extracted.value()[0].success,
          "batch extract");
    CHECK(fs::exists(root / "out" / "a" / "same.txt"), "batch file");


    // --- Encoding-insensitive name matching ---
    // Latin-1 / Windows-1254 byte (0xDD = İ) vs its UTF-8 equivalent must match.
    // Case-sensitive: different case is a different file.
    // Unique content hash fallback: mangled name with same unique content is unchanged.
    {
        const auto encRoot = root / "enc";
        fs::create_directories(encRoot);
        const std::string latinName = std::string("dosya") + static_cast<char>(0xDD) + ".py";
        const std::string utf8Name = "dosya\xC3\x9D.py"; // U+00DD
        const std::vector<std::uint8_t> specialContent = {'S', 'P', 'E', 'C', 'I', 'A', 'L'};
        const std::vector<std::uint8_t> atlasContent = {'A', 'T', 'L', 'A', 'S'};
        const std::vector<std::uint8_t> atlasTestContent = {'T', 'E', 'S', 'T'};
        const std::vector<std::uint8_t> otherContent = {'O', 'T', 'H', 'E', 'R'};

        std::vector<EterPackFile> filesA;
        filesA.push_back({1, latinName, specialContent});
        filesA.push_back({2, "atlasinfo.txt", atlasContent});
        filesA.push_back({3, "other.py", otherContent});

        std::vector<EterPackFile> filesB;
        filesB.push_back({1, utf8Name, specialContent});          // same content, UTF-8 name
        filesB.push_back({3, "other.py", otherContent});
        filesB.push_back({4, "atlasinfo_test.txt", atlasTestContent}); // added

        CHECK(writer.writeFiles(filesA, encRoot / "a.eix", encRoot / "a.epk", {}).ok(),
              "enc write a");
        CHECK(writer.writeFiles(filesB, encRoot / "b.eix", encRoot / "b.epk", {}).ok(),
              "enc write b");

        auto encDiff = comparer.compare(encRoot / "a.eix", encRoot / "b.eix");
        CHECK(encDiff.ok(), "enc compare");
        if (encDiff) {
            int added = 0, removed = 0, modified = 0;
            bool sawTest = false, sawAtlas = false, sawSpecial = false;
            for (const auto& e : encDiff.value()) {
                if (e.kind == DiffKind::Added) {
                    ++added;
                    if (e.path == "atlasinfo_test.txt") sawTest = true;
                } else if (e.kind == DiffKind::Removed) {
                    ++removed;
                    if (e.path == "atlasinfo.txt") sawAtlas = true;
                } else if (e.kind == DiffKind::Modified) {
                    ++modified;
                    if (e.path.find("dosya") != std::string::npos) sawSpecial = true;
                }
            }
            CHECK(added == 1 && removed == 1 && modified == 0, "enc counts 1/1/0");
            CHECK(sawTest && sawAtlas && !sawSpecial, "enc correct files");
        }
    }

    // Case sensitivity must be preserved
    {
        const auto caseRoot = root / "case";
        fs::create_directories(caseRoot);
        std::vector<EterPackFile> ca = {{1, "File.TXT", {'A'}}};
        std::vector<EterPackFile> cb = {{1, "file.txt", {'A'}}};
        CHECK(writer.writeFiles(ca, caseRoot / "a.eix", caseRoot / "a.epk", {}).ok(), "case a");
        CHECK(writer.writeFiles(cb, caseRoot / "b.eix", caseRoot / "b.epk", {}).ok(), "case b");
        auto cd = comparer.compare(caseRoot / "a.eix", caseRoot / "b.eix");
        CHECK(cd.ok(), "case compare");
        if (cd) {
            int added = 0, removed = 0;
            for (const auto& e : cd.value()) {
                if (e.kind == DiffKind::Added) ++added;
                if (e.kind == DiffKind::Removed) ++removed;
            }
            CHECK(added == 1 && removed == 1, "case sensitive");
        }
    }

    // Unique content hash fallback: U+FFFD-style mangled name, same ASCII skeleton
    {
        const auto hashRoot = root / "hashfb";
        fs::create_directories(hashRoot);
        const std::vector<std::uint8_t> unique = {'U', 'N', 'I', 'Q', 'U', 'E'};
        const std::string original = std::string("dosya") + static_cast<char>(0xDD) + ".py";
        const std::string mangled = "dosyaï¿½.py"; // U+FFFD replacement
        std::vector<EterPackFile> ha = {{1, original, unique}, {2, "keep.txt", {'K'}}};
        std::vector<EterPackFile> hb = {{1, mangled, unique}, {2, "keep.txt", {'K'}}};
        CHECK(writer.writeFiles(ha, hashRoot / "a.eix", hashRoot / "a.epk", {}).ok(), "hash a");
        CHECK(writer.writeFiles(hb, hashRoot / "b.eix", hashRoot / "b.epk", {}).ok(), "hash b");
        auto hd = comparer.compare(hashRoot / "a.eix", hashRoot / "b.eix");
        CHECK(hd.ok(), "hash compare");
        if (hd) {
            int added = 0, removed = 0, modified = 0;
            for (const auto& e : hd.value()) {
                if (e.kind == DiffKind::Added) ++added;
                if (e.kind == DiffKind::Removed) ++removed;
                if (e.kind == DiffKind::Modified) ++modified;
            }
            CHECK(added == 0 && removed == 0 && modified == 0, "unique hash matched");
        }
    }

    // Completely different names with same content must NOT match
    {
        const auto diffRoot = root / "diffname";
        fs::create_directories(diffRoot);
        const std::vector<std::uint8_t> unique = {'X', 'X', 'X'};
        std::vector<EterPackFile> da = {{1, "orijinal.py", unique}};
        std::vector<EterPackFile> db = {{1, "baska.py", unique}};
        CHECK(writer.writeFiles(da, diffRoot / "a.eix", diffRoot / "a.epk", {}).ok(), "diffname a");
        CHECK(writer.writeFiles(db, diffRoot / "b.eix", diffRoot / "b.epk", {}).ok(), "diffname b");
        auto dd = comparer.compare(diffRoot / "a.eix", diffRoot / "b.eix");
        CHECK(dd.ok(), "diffname compare");
        if (dd) {
            int added = 0, removed = 0;
            for (const auto& e : dd.value()) {
                if (e.kind == DiffKind::Added) ++added;
                if (e.kind == DiffKind::Removed) ++removed;
            }
            CHECK(added == 1 && removed == 1, "different names not matched");
        }
    }

    // Duplicate content must NOT be auto-matched by hash
    {
        const auto dupRoot = root / "dup";
        fs::create_directories(dupRoot);
        const std::vector<std::uint8_t> same = {'S', 'A', 'M', 'E'};
        std::vector<EterPackFile> da = {{1, "a1.txt", same}, {2, "a2.txt", same}};
        std::vector<EterPackFile> db = {{1, "b1.txt", same}, {2, "b2.txt", same}};
        CHECK(writer.writeFiles(da, dupRoot / "a.eix", dupRoot / "a.epk", {}).ok(), "dup a");
        CHECK(writer.writeFiles(db, dupRoot / "b.eix", dupRoot / "b.epk", {}).ok(), "dup b");
        auto dd = comparer.compare(dupRoot / "a.eix", dupRoot / "b.eix");
        CHECK(dd.ok(), "dup compare");
        if (dd) {
            int added = 0, removed = 0;
            for (const auto& e : dd.value()) {
                if (e.kind == DiffKind::Added) ++added;
                if (e.kind == DiffKind::Removed) ++removed;
            }
            CHECK(added == 2 && removed == 2, "dup not auto-matched");
        }
    }


    // --- CP1254 Turkish character decoding ---
    // Ham baytlar değişmez. Geçerli UTF-8 olduğu gibi kalır.
    // Geçersiz UTF-8 CP1254 olarak çözülür; yanlış karakter üretilmez.
    {
        struct Case { unsigned char b; const char* utf8; const char* label; };
        const Case cases[] = {
            {0xDD, "\xC4\xB0", "İ"},
            {0xFD, "\xC4\xB1", "ı"},
            {0xDE, "\xC5\x9E", "Ş"},
            {0xFE, "\xC5\x9F", "ş"},
            {0xD0, "\xC4\x9E", "Ğ"},
            {0xF0, "\xC4\x9F", "ğ"},
            {0xDC, "\xC3\x9C", "Ü"},
            {0xFC, "\xC3\xBC", "ü"},
            {0xD6, "\xC3\x96", "Ö"},
            {0xF6, "\xC3\xB6", "ö"},
            {0xC7, "\xC3\x87", "Ç"},
            {0xE7, "\xC3\xA7", "ç"},
        };
        for (const auto& c : cases) {
            const std::string raw(1, static_cast<char>(c.b));
            const std::string before = raw;
            const auto decoded = decodePackNameToUtf8(raw);
            CHECK(raw == before, std::string("raw unchanged ") + c.label);
            CHECK(decoded == c.utf8, std::string("cp1254 ") + c.label);
            CHECK(isValidUtf8(decoded), std::string("decoded utf8 ") + c.label);
        }
        // Valid UTF-8 Turkish must not be re-decoded as CP1254
        const std::string utf8I = "\xC4\xB0"; // İ
        CHECK(decodePackNameToUtf8(utf8I) == utf8I, "utf8 İ preserved");
        const std::string ascii = "atlasinfo.txt";
        CHECK(decodePackNameToUtf8(ascii) == ascii, "ascii preserved");
        // Mixed CP1254 name like the real pack files
        const std::string mixed = std::string("dragon_soul_refine_settingsM") +
                                  static_cast<char>(0xDD) + "TS.py";
        const auto mixedOut = decodePackNameToUtf8(mixed);
        CHECK(mixedOut.find("\xC4\xB0") != std::string::npos, "mixed contains İ");
        CHECK(mixedOut.find("\xEF\xBF\xBD") == std::string::npos, "no replacement char");
    }


    // --- Fixture: gerçek root.eix özel karakter adları ---
    // 0xDD = İ (C4 B0), 0xDE = Ş (C5 9E). Ham bayt değişmez.
    {
        const auto eix = fs::path("tests/fixtures/eter/root.eix");
        const auto epk = fs::path("tests/fixtures/eter/root.epk");
        if (fs::exists(eix) && fs::exists(epk)) {
            EixEpkReader reader;
            auto opened = reader.open(eix, epk);
            CHECK(opened.ok(), "fixture open");
            if (opened) {
                bool saw5 = false, saw60 = false;
                for (const auto& rec : reader.index().records) {
                    if (rec.id == 5) {
                        saw5 = true;
                        CHECK(rec.name.find('\xDD') != std::string::npos, "id5 has 0xDD");
                        const auto dec = decodePackNameToUtf8(rec.name);
                        CHECK(dec.find("\xC4\xB0") != std::string::npos, "id5 0xDD -> İ");
                        CHECK(dec.find("\xEF\xBF\xBD") == std::string::npos, "id5 no U+FFFD");
                        CHECK(dec.find("dragon_soul_refine_settingsM") == 0, "id5 prefix");
                    }
                    if (rec.id == 60) {
                        saw60 = true;
                        CHECK(rec.name.find('\xDD') != std::string::npos, "id60 has 0xDD");
                        const auto dec = decodePackNameToUtf8(rec.name);
                        CHECK(dec.find("\xC4\xB0") != std::string::npos, "id60 0xDD -> İ");
                        CHECK(dec.find("\xEF\xBF\xBD") == std::string::npos, "id60 no U+FFFD");
                    }
                }
                CHECK(saw5 && saw60, "fixture ids 5 and 60 present");
            }
        } else {
            std::cout << "SKIP: fixture root.eix/root.epk not in cwd\n";
        }
        // Explicit byte checks
        CHECK(decodePackNameToUtf8(std::string(1, '\xDD')) == "\xC4\xB0", "0xDD is İ");
        CHECK(decodePackNameToUtf8(std::string(1, '\xDE')) == "\xC5\x9E", "0xDE is Ş");
    }


    // --- Worker/UI aktarım sözleşmesi (Qt'siz) ---
    // Görüntü bir kez üretilir. Yeniden adlandırılmadıysa yazılan bayt ham bayttır.
    {
        struct Transfer {
            std::string raw;
            std::string display;
            bool renamed{false};
        };
        auto make = [](const std::string& raw) {
            Transfer t;
            t.raw = raw;
            t.display = decodePackNameToUtf8(raw);
            return t;
        };
        auto bytesToWrite = [](const Transfer& t, const std::string& currentDisplay) {
            if (!t.renamed && !t.raw.empty()) return t.raw;
            return currentDisplay;
        };
        const std::string n5 = std::string("dragon_soul_refine_settingsM") +
                               static_cast<char>(0xDD) + "TS.py";
        const std::string n60 = std::string("uidragonsoul--M") +
                                static_cast<char>(0xDD) + "TS" +
                                static_cast<char>(0xDD) + ".py";
        auto a = make(n5);
        auto b = make(n60);
        CHECK(a.display.find("\xC4\xB0") != std::string::npos, "transfer id5 shows İ");
        CHECK(b.display.find("\xC4\xB0") != std::string::npos, "transfer id60 shows İ");
        CHECK(a.display.find("\xEF\xBF\xBD") == std::string::npos, "transfer id5 no FFFD");
        CHECK(bytesToWrite(a, a.display) == n5, "unrenamed writes raw id5");
        CHECK(bytesToWrite(b, b.display) == n60, "unrenamed writes raw id60");
        a.renamed = true;
        const std::string neu = "yeni_ad.py";
        CHECK(bytesToWrite(a, neu) == neu, "renamed writes new name");
        // ham girdi değişmedi
        CHECK(n5[28] == static_cast<char>(0xDD), "raw 0xDD intact");
    }

    std::cout << "\n=== COMPARE/BATCH: Passed=" << g_passed << " Failed=" << g_failed
              << " ===\n";
    return g_failed == 0 ? 0 : 1;
}
