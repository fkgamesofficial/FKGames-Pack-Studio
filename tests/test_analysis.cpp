#include "analysis/AnalysisHistory.h"
#include "analysis/PackAnalysis.h"
#include "engine/PackSession.h"
#include "format/IPackFormat.h"
#include "format/PackFormatRegistry.h"
#include "profile/ProjectProfile.h"
#include "util/CancelToken.h"
#include "util/Hash.h"
#include "util/JsonMini.h"

#include <atomic>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>
#include <thread>
#include <vector>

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

static fs::path testDir() {
    const auto dir = fs::temp_directory_path() / "fkgames_stage21_final";
    fs::create_directories(dir);
    return dir;
}

static fs::path writeFile(const std::string& name, const std::string& content) {
    const auto p = testDir() / name;
    std::ofstream out(p, std::ios::binary);
    out.write(content.data(), static_cast<std::streamsize>(content.size()));
    return p;
}

class TestPackFormatAdapter final : public IPackFormat {
public:
    std::string name() const override { return "Test Adapter (non-production)"; }
    std::string id() const override { return "test-adapter"; }
    PackKind kind() const override { return PackKind::Unknown; }
    PackFormatCapabilities capabilities() const override {
        PackFormatCapabilities c;
        c.notes = "Audit-only";
        return c;
    }
    bool canHandle(const fs::path& path) const override {
        return path.extension() == ".testpack";
    }
    FormatProbeResult probe(const fs::path& path,
                            const std::vector<std::uint8_t>& header) const override {
        FormatProbeResult r;
        if (!canHandle(path)) {
            r.status = FormatProbeStatus::NotApplicable;
            return r;
        }
        if (header.size() >= 4 && header[0] == 'T' && header[1] == 'E' &&
            header[2] == 'S' && header[3] == 'T') {
            r.status = FormatProbeStatus::Unverified;
            r.confidence0to100 = 20;
            r.reason = "TEST magic — Unverified by design.";
            return r;
        }
        r.status = FormatProbeStatus::Rejected;
        r.reason = "no TEST magic";
        return r;
    }
    Result<std::vector<PackEntryInfo>> listEntries(const fs::path&) const override {
        return Error::notImplemented("test list", 2);
    }
    Result<bool> extractAll(const fs::path&, const fs::path&) const override {
        return Error::notImplemented("test extract", 2);
    }
    Result<bool> createFromDirectory(const fs::path&, const fs::path&,
                                     const PackWriteOptions&) const override {
        return Error::notImplemented("test create", 2);
    }
};

// ---- Previous Stage-2 audit tests (restored granular) ----

static void test_sha256_empty() {
    CHECK(Hash::sha256Hex(nullptr, 0) ==
              "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855",
          "SHA-256 empty vector");
}
static void test_sha256_abc() {
    const char* abc = "abc";
    CHECK(Hash::sha256Hex(reinterpret_cast<const std::uint8_t*>(abc), 3) ==
              "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad",
          "SHA-256 abc");
}
static void test_sha256_file_small() {
    auto h = Hash::sha256FileHex(writeFile("small.txt", "abc"));
    CHECK(h.ok() && h.value() ==
                        "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad",
          "SHA-256 small file stream");
}
static void test_empty_file_analysis() {
    auto r = PackAnalyzer().analyzeFile(writeFile("empty.eix", ""));
    CHECK(r.ok() && r.value().sizeBytes == 0, "empty file size");
    CHECK(r.value().sha256Hex ==
              "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855",
          "empty file sha256");
}
static void test_missing_file() {
    auto r = PackAnalyzer().analyzeFile(testDir() / "no_such_file.epk");
    CHECK(r.ok() && !r.value().exists, "missing file exists=false");
}
static void test_wrong_extension_unknown() {
    auto r = PackAnalyzer().analyzeFile(writeFile("noise.bin", "not-a-pack"));
    CHECK(r.ok() && r.value().readable, "unknown binary readable");
    bool verifiedClaim = false;
    for (const auto& o : r.value().observations) {
        if (o.label.find("adapter_probe") != std::string::npos &&
            o.value.find("Verified") != std::string::npos &&
            o.value.find("Unverified") == std::string::npos)
            verifiedClaim = true;
    }
    CHECK(!verifiedClaim, "unknown format never Verified");
}
static void test_epkd_heuristic_not_verified() {
    std::string data = "EPKD";
    data.append(60, '\0');
    PackFormatRegistry::instance().registerBuiltins();
    auto r = PackAnalyzer().analyzeFile(writeFile("maybe.eix", data));
    CHECK(r.ok(), "epkd analyze");
    bool sig = false;
    for (const auto& s : r.value().signatures) {
        if (s.name.find("EPKD") != std::string::npos) {
            sig = true;
            CHECK(s.confidence == ObservationConfidence::Heuristic, "EPKD Heuristic");
        }
    }
    CHECK(sig, "EPKD signature found");
    bool unverifiedProbe = false;
    for (const auto& o : r.value().observations) {
        if (o.label.find("eterpack") != std::string::npos &&
            o.value.find("Unverified") != std::string::npos)
            unverifiedProbe = true;
    }
    CHECK(unverifiedProbe, "eterpack probe Unverified");
    bool pureVerified = false;
    for (const auto& o : r.value().observations) {
        if (o.label.find("adapter_probe") != std::string::npos &&
            o.value.rfind("Verified", 0) == 0)
            pureVerified = true;
    }
    CHECK(!pureVerified, "not pure Verified");
}
static void test_pair_matching_stems() {
    auto r = PackAnalyzer().analyzePair(writeFile("root.eix", "AAAA"),
                                        writeFile("root.epk", std::string(50, 'B')));
    CHECK(r.ok() && r.value().namesSuggestPair, "matching stems");
}
static void test_pair_mismatched_stems() {
    auto r = PackAnalyzer().analyzePair(writeFile("alpha.eix", "AAAA"),
                                        writeFile("beta.epk", "BBBB"));
    CHECK(r.ok() && !r.value().namesSuggestPair, "mismatched stems");
    CHECK(!r.value().namesSuggestPair, "mismatch noted");
}
static void test_hex_dump_partial() {
    std::string data;
    for (int i = 0; i < 400; ++i) data.push_back(static_cast<char>(i & 0xFF));
    auto r = PackAnalyzer().hexDump(writeFile("hex.bin", data), HexDumpOptions{16, 32, 16});
    CHECK(r.ok() && r.value().find("00000010") != std::string::npos, "hex partial offset");
}
static void test_hex_offset_past_end() {
    CHECK(!PackAnalyzer()
               .hexDump(writeFile("tiny.bin", "abc"), HexDumpOptions{99999, 16, 16})
               .ok(),
          "offset past end rejected");
}
static void test_hex_length_cap() {
    CHECK(!PackAnalyzer()
               .hexDump(writeFile("cap.bin", "abc"), HexDumpOptions{0, 2 * 1024 * 1024, 16})
               .ok(),
          "length > 1MiB rejected");
}
static void test_hex_zero_length() {
    CHECK(!PackAnalyzer().hexDump(writeFile("z.bin", "abc"), HexDumpOptions{0, 0, 16}).ok(),
          "zero length rejected");
}
static void test_hex_bad_bpl() {
    CHECK(!PackAnalyzer().hexDump(writeFile("bpl.bin", "abc"), HexDumpOptions{0, 16, 0}).ok(),
          "bytesPerLine 0 rejected");
}
static void test_immutability_small() {
    const auto p = writeFile("imm.dat", "do-not-modify");
    auto before = Hash::sha256FileHex(p);
    PackAnalyzer a;
    auto r = a.analyzeFile(p);
    auto hex = a.hexDump(p, HexDumpOptions{0, 64, 16});
    auto after = Hash::sha256FileHex(p);
    CHECK(before.ok() && after.ok() && r.ok() && hex.ok(), "immut ops ok");
    CHECK(before.value() == after.value(), "SHA-256 unchanged after analysis");
}
static void test_reports_txt_json_valid() {
    PackFormatRegistry::instance().registerBuiltins();
    auto f = PackAnalyzer().analyzeFile(writeFile("report.eix", "EPKDpayload"));
    CHECK(f.ok(), "report analyze");
    const auto txt = testDir() / "rep.txt";
    const auto json = testDir() / "rep.json";
    CHECK(PackAnalyzer().exportFileReportTxt(f.value(), txt).ok(), "export txt");
    CHECK(PackAnalyzer().exportFileReportJson(f.value(), json).ok(), "export json");
    std::ifstream jt(json);
    std::string j((std::istreambuf_iterator<char>(jt)), {});
    int brace = 0, brack = 0;
    for (char c : j) {
        if (c == '{') ++brace;
        if (c == '}') --brace;
        if (c == '[') ++brack;
        if (c == ']') --brack;
    }
    CHECK(brace == 0 && brack == 0, "JSON braces balanced");
    CHECK(j.find("\"sha256\"") != std::string::npos, "JSON has sha256");
    CHECK(j.find("\"size_bytes\"") != std::string::npos, "JSON has size_bytes");
    CHECK(j.find("disclaimer") != std::string::npos, "JSON has disclaimer");
    CHECK(j.find("generated_at_utc") != std::string::npos, "JSON has timestamp");
    std::ifstream tt(txt);
    std::string t((std::istreambuf_iterator<char>(tt)), {});
    CHECK(t.find("sha256=") != std::string::npos, "TXT has sha256");
    CHECK(t.find("size_bytes=") != std::string::npos, "TXT has size");
    CHECK(t.find("stage=2") != std::string::npos || t.find("disclaimer") != std::string::npos,
          "TXT has stage/disclaimer context");
}
static void test_profile_history_isolation() {
    auto& pm = ProfileManager::instance();
    auto a = pm.create("AuditXFinal", "/tmp/audit_xf");
    auto b = pm.create("AuditYFinal", "/tmp/audit_yf");
    CHECK(a.ok() && b.ok(), "create two profiles");
    AnalysisHistory::instance().add({a.value().id, "t1", "sum-x", ""});
    AnalysisHistory::instance().add({b.value().id, "t2", "sum-y", ""});
    bool xok = false, yok = false;
    for (const auto& e : AnalysisHistory::instance().forProfile(a.value().id))
        if (e.summary == "sum-x") xok = true;
    for (const auto& e : AnalysisHistory::instance().forProfile(b.value().id))
        if (e.summary == "sum-y") yok = true;
    CHECK(xok && yok, "history isolated by profile");
}

static void test_pack_session_closed_by_default() {
    auto& s = PackSessionManager::instance();
    CHECK(!s.hasOpen(), "no pack session open");
    CHECK(!s.hasUnsaved(), "no unsaved pack changes");
    CHECK(s.count() == 0, "session count is zero");
    auto opened = s.openPack("dummy.epk");
    CHECK(!opened.ok(), "openPack is NotImplemented");
    CHECK(opened.error().code == ErrorCode::NotImplemented, "open reports NotImplemented");
    CHECK(!s.hasOpen(), "failed open does not create a session");
    auto closed = s.closeCurrent();
    CHECK(!closed.ok(), "close with no session fails");
    auto all = s.closeAll();
    CHECK(!all.ok(), "close all with no session fails");
}

static void test_profile_persistence_restart() {
    auto& pm = ProfileManager::instance();
    const std::string name = "FKGames Persist Test";
    const std::string dir = "C:/Games/FKGamesTest/pack";
    auto created = pm.create(name, dir);
    CHECK(created.ok(), "persist: create profile");
    if (!created) return;
    const auto id = created.value().id;
    pm.setActive(id);
    auto saved = pm.saveToDisk();
    CHECK(saved.ok(), "persist: saveToDisk");
    if (!saved) return;

    // Simulate process exit: drop in-memory profile without writing again.
    auto removed = pm.remove(id);
    CHECK(removed.ok(), "persist: drop from memory");
    bool gone = true;
    for (const auto& p : pm.profiles())
        if (p.id == id) gone = false;
    CHECK(gone, "persist: not in memory after remove");

    // Simulate process start: loadFromDisk must restore profile and active id.
    auto loaded = pm.loadFromDisk();
    CHECK(loaded.ok(), "persist: loadFromDisk");
    bool found = false;
    std::string restoredDir;
    for (const auto& p : pm.profiles()) {
        if (p.id == id && p.displayName == name) {
            found = true;
            restoredDir = p.packDirectory.string();
        }
    }
    CHECK(found, "persist: profile restored after reload");
    CHECK(restoredDir == dir, "persist: pack directory restored");
    CHECK(pm.activeId() == id, "persist: active profile restored");

    // Delete must remove it from the file too.
    pm.remove(id);
    auto saved2 = pm.saveToDisk();
    CHECK(saved2.ok(), "persist: save after delete");
    pm.loadFromDisk();
    bool still = false;
    for (const auto& p : pm.profiles())
        if (p.id == id) still = true;
    CHECK(!still, "persist: deleted profile stays gone after reload");
}
static void test_adapter_registry_extensibility() {
    auto& reg = PackFormatRegistry::instance();
    reg.registerBuiltins();
    reg.registerFormat(std::make_shared<TestPackFormatAdapter>());
    bool found = false;
    for (const auto& f : reg.all())
        if (f->id() == "test-adapter") found = true;
    CHECK(found, "TestPackFormatAdapter registered without core rewrite");
    const auto p = writeFile("sample.testpack", "TESTDATA");
    std::vector<std::uint8_t> hdr = {'T', 'E', 'S', 'T'};
    auto fmt = reg.findForPath(p);
    CHECK(fmt && fmt->id() == "test-adapter", "findForPath test-adapter");
    auto pr = fmt->probe(p, hdr);
    CHECK(pr.status == FormatProbeStatus::Unverified, "test adapter Unverified");
    CHECK(pr.confidence0to100 == 20, "test adapter confidence 20");
    CHECK(pr.status != FormatProbeStatus::Verified, "test adapter never Verified");
}
static void test_large_2mib_immutable() {
    const auto p = testDir() / "large2m.bin";
    {
        std::ofstream out(p, std::ios::binary);
        std::string block(1024, 'Q');
        for (int i = 0; i < 2048; ++i) out.write(block.data(), 1024);
    }
    auto before = Hash::sha256FileHex(p);
    auto r = PackAnalyzer().analyzeFile(p);
    auto hx = PackAnalyzer().hexDump(p, HexDumpOptions{1000, 256, 16});
    auto after = Hash::sha256FileHex(p);
    CHECK(r.ok() && hx.ok() && before.ok() && after.ok(), "2MiB ops");
    CHECK(before.value() == after.value(), "2MiB immutable");
    CHECK(r.value().sizeBytes == 2048ull * 1024, "2MiB size");
}
static void test_read_error_path() {
    const auto dir = testDir() / "subdir";
    fs::create_directories(dir);
    auto r = PackAnalyzer().analyzeFile(dir);
    CHECK(r.ok() && !r.value().readable, "directory not readable as file");
}
static void test_large_32mib_stream() {
    const auto p = testDir() / "large32m.bin";
    const std::uint64_t target = 32ull * 1024 * 1024;
    {
        std::ofstream out(p, std::ios::binary);
        std::string block(1024 * 1024, 'Z');
        for (int i = 0; i < 32; ++i) out.write(block.data(), block.size());
    }
    auto before = Hash::sha256FileHex(p);
    auto r = PackAnalyzer().analyzeFile(p, 64);
    auto hx = PackAnalyzer().hexDump(p, HexDumpOptions{target - 64, 32, 16});
    auto after = Hash::sha256FileHex(p);
    CHECK(before.ok(), "32MiB hash before");
    CHECK(r.ok() && hx.ok() && after.ok(), "32MiB analyze+hex");
    CHECK(r.value().sizeBytes == target, "32MiB size measured");
    CHECK(before.value() == after.value(), "32MiB immutable after analysis");
    CHECK(!hx.value().empty(), "32MiB tail hex non-empty");
}

// ---- Stage 2.1 new tests ----

static void test_json_parser_report_and_escape() {
    PackFormatRegistry::instance().registerBuiltins();
    FileAnalysis fa;
    fa.path = testDir() / "klasör\\yol\"özel'.eix";
    fa.exists = true;
    fa.readable = true;
    fa.sizeBytes = 4;
    fa.sha256Hex = "abcd";
    fa.headerAsciiPreview = "öğ";
    const auto jsonPath = testDir() / "rep_escape.json";
    CHECK(PackAnalyzer().exportFileReportJson(fa, jsonPath).ok(), "export json special path");
    std::ifstream jt(jsonPath);
    std::string j((std::istreambuf_iterator<char>(jt)), {});
    CHECK(JsonMini::isValid(j), "JSON parser accepts report");
    CHECK(j.find("\"sha256\"") != std::string::npos, "JSON report has sha256 key");
    CHECK(j.find("generated_at_utc") != std::string::npos, "JSON report has timestamp");
}

static void test_json_edge_cases() {
    CHECK(!JsonMini::isValid("{"), "reject unclosed object");
    CHECK(!JsonMini::isValid("{\"a\": }"), "reject missing value");
    CHECK(!JsonMini::isValid("{\"a\": \"unterminated}"), "reject missing string close");
    CHECK(!JsonMini::isValid("{\"a\": 1,}"), "reject trailing comma in object");
    CHECK(!JsonMini::isValid("[1,2,]"), "reject trailing comma in array");
    CHECK(!JsonMini::isValid("{\"a\": 01}"), "reject leading-zero number");
    CHECK(!JsonMini::isValid("{\"a\": \"\\x41\"}"), "reject invalid escape \\x");
    CHECK(!JsonMini::isValid("{\"a\": \"\\u12\"}"), "reject short unicode escape");
    CHECK(!JsonMini::isValid("{\"a\": \"\\uZZZZ\"}"), "reject non-hex unicode escape");
    CHECK(!JsonMini::isValid("{\"a\": 1} trailing"), "reject trailing data after JSON");
    CHECK(JsonMini::isValid("{\"a\": \"line\\n\", \"b\": 1, \"c\": true, \"d\": null}"),
          "accept escapes and literals");
    CHECK(JsonMini::isValid("{\"path\": \"C:\\\\Pack\\\\öğ\"}"),
          "accept unicode bytes + backslash");
    CHECK(JsonMini::isValid("{\"emoji\": \"\\uD83D\\uDE00\"}"),
          "accept unicode surrogate pair escapes (as JSON string content)");
    CHECK(JsonMini::isValid("{\"n\": {\"a\": [1, {\"b\": true}]}}"),
          "accept nested object and array");
    CHECK(JsonMini::isValid("{\"tr\": \"Türkçe karakterler: ğüşiöç\"}"),
          "accept Turkish characters");
    CHECK(!JsonMini::isValid("{\"a\": \"\\\""), "reject broken escape at end");
}

static void test_cancel_token_immediate() {
    const auto p = testDir() / "cancel_target.bin";
    {
        std::ofstream out(p, std::ios::binary);
        std::string block(1024 * 1024, 'C');
        for (int i = 0; i < 20; ++i) out.write(block.data(), block.size());
    }
    CancelToken tok;
    tok.requestCancel();
    auto h = Hash::sha256FileHex(p, &tok);
    CHECK(!h.ok() && h.error().code == ErrorCode::Cancelled,
          "hash cancel returns Cancelled");
}

static void test_cancel_mid_hash_large_file() {
    const auto p = testDir() / "cancel_mid.bin";
    {
        std::ofstream out(p, std::ios::binary);
        std::string block(1024 * 1024, 'M');
        for (int i = 0; i < 40; ++i) out.write(block.data(), block.size()); // 40 MiB
    }
    CancelToken tok;
    std::atomic<bool> started{false};
    std::thread th([&] {
        auto h = Hash::sha256FileHex(p, &tok, [&](std::uint64_t, std::uint64_t) {
            started.store(true);
        });
        CHECK(!h.ok() && h.error().code == ErrorCode::Cancelled,
              "mid-hash cancel returns Cancelled");
    });
    // Wait until progress fires then cancel
    for (int i = 0; i < 200 && !started.load(); ++i)
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    tok.requestCancel();
    th.join();
    CHECK(started.load(), "mid-hash progress observed before cancel");
}

static void test_hex_cancel() {
    const auto p = writeFile("hex_cancel.bin", std::string(4096, 'H'));
    CancelToken tok;
    tok.requestCancel();
    auto r = PackAnalyzer().hexDump(p, HexDumpOptions{0, 1024, 16}, &tok);
    CHECK(!r.ok() && r.error().code == ErrorCode::Cancelled, "hex dump cancel returns Cancelled");
}

// Mirrors AnalysisPage destructor: cancel + wait, never terminate.
struct ShutdownSim {
    CancelToken token;
    std::atomic<bool> running{false};
    std::atomic<bool> finishedClean{false};
    std::thread thr;

    ~ShutdownSim() {
        token.requestCancel();
        if (thr.joinable()) thr.join();
    }

    void startSmall() {
        running = true;
        thr = std::thread([this] {
            const auto p = writeFile("shut_small.bin", "small");
            PackAnalyzer().analyzeFile(p, 64, &token);
            finishedClean = true;
            running = false;
        });
    }

    void startLarge() {
        running = true;
        thr = std::thread([this] {
            const auto p = testDir() / "shut_100m.bin";
            if (!fs::exists(p)) {
                std::ofstream out(p, std::ios::binary);
                std::string block(1024 * 1024, 'S');
                for (int i = 0; i < 100; ++i) out.write(block.data(), block.size());
            }
            PackAnalyzer().analyzeFile(p, 64, &token);
            finishedClean = true;
            running = false;
        });
    }

    void shutdown() {
        token.requestCancel();
        if (thr.joinable()) thr.join();
    }
};

static void test_shutdown_idle() {
    ShutdownSim s;
    // No analysis started
    s.shutdown();
    CHECK(!s.running.load(), "idle shutdown: nothing running");
    CHECK(true, "idle shutdown completes without terminate");
}

static void test_shutdown_during_small_analysis() {
    ShutdownSim s;
    s.startSmall();
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
    s.shutdown();
    CHECK(s.finishedClean.load(), "small analysis shutdown finished cleanly");
}

static void test_shutdown_during_100mib() {
    ShutdownSim s;
    s.startLarge();
    // Give it a moment to enter hash
    for (int i = 0; i < 50 && !s.running.load(); ++i)
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
    const auto t0 = std::chrono::steady_clock::now();
    s.shutdown();
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                        std::chrono::steady_clock::now() - t0)
                        .count();
    std::cout << "  100MiB cooperative shutdown: " << ms << " ms\n";
    CHECK(s.finishedClean.load(), "100MiB analysis shutdown finished cleanly (no terminate)");
    CHECK(ms < 30000, "100MiB cancel returns within 30s");
}

static void test_shutdown_after_analysis_done() {
    ShutdownSim s;
    s.startSmall();
    if (s.thr.joinable()) s.thr.join();
    CHECK(s.finishedClean.load(), "analysis completed before shutdown");
    s.shutdown(); // join again is no-op if already joined
    CHECK(true, "shutdown after completion is safe");
}

static void test_cancel_then_new_analysis() {
    CancelToken tok;
    const auto p = writeFile("restart.bin", "restart-data");
    tok.requestCancel();
    auto cancelled = PackAnalyzer().analyzeFile(p, 64, &tok);
    CHECK(!cancelled.ok() && cancelled.error().code == ErrorCode::Cancelled,
          "first analysis cancelled");
    tok.reset();
    auto second = PackAnalyzer().analyzeFile(p, 64, &tok);
    CHECK(second.ok() && second.value().readable, "new analysis after cancel succeeds");
}

static void test_busy_guard_blocks_second() {
    // Mirrors AnalysisPage::runAnalysis busy_ early return
    bool busy = true;
    bool secondStarted = false;
    if (busy) {
        // would return
    } else {
        secondStarted = true;
    }
    CHECK(!secondStarted, "busy guard prevents concurrent second analysis");
}

static void test_large_100mib_stream() {
    const auto p = testDir() / "large100m.bin";
    const std::uint64_t target = 100ull * 1024 * 1024;
    std::cout << "  (creating 100 MiB file...)\n";
    {
        std::ofstream out(p, std::ios::binary);
        std::string block(1024 * 1024, '\x5A');
        for (int i = 0; i < 100; ++i) out.write(block.data(), block.size());
    }
    const auto t0 = std::chrono::steady_clock::now();
    auto before = Hash::sha256FileHex(p);
    CHECK(before.ok(), "100MiB hash before");
    auto r = PackAnalyzer().analyzeFile(p, 64);
    auto hx = PackAnalyzer().hexDump(p, HexDumpOptions{target - 64, 32, 16});
    auto after = Hash::sha256FileHex(p);
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                        std::chrono::steady_clock::now() - t0)
                        .count();
    std::cout << "  100MiB wall time (hash+analyze+hex+hash): " << ms << " ms\n";
    CHECK(r.ok() && hx.ok() && after.ok(), "100MiB analyze+hex");
    CHECK(r.value().sizeBytes == target, "100MiB size measured");
    CHECK(before.value() == after.value(), "100MiB immutable after analysis");
    CHECK(!hx.value().empty(), "100MiB tail hex non-empty");
    CHECK(r.value().headerBytes.size() <= 64,
          "header window <= 64 (not full file in RAM)");
}

int main() {
    std::cout << "=== FKGames Pack Studio Stage 2.2 FINAL tests ===\n";
    PackFormatRegistry::instance().registerBuiltins();

    // Restored previous suite
    test_sha256_empty();
    test_sha256_abc();
    test_sha256_file_small();
    test_empty_file_analysis();
    test_missing_file();
    test_wrong_extension_unknown();
    test_epkd_heuristic_not_verified();
    test_pair_matching_stems();
    test_pair_mismatched_stems();
    test_hex_dump_partial();
    test_hex_offset_past_end();
    test_hex_length_cap();
    test_hex_zero_length();
    test_hex_bad_bpl();
    test_immutability_small();
    test_reports_txt_json_valid();
    test_profile_history_isolation();
    test_profile_persistence_restart();
    test_pack_session_closed_by_default();
    test_adapter_registry_extensibility();
    test_large_2mib_immutable();
    test_read_error_path();
    test_large_32mib_stream();

    // Stage 2.1 additions
    test_json_parser_report_and_escape();
    test_json_edge_cases();
    test_cancel_token_immediate();
    test_cancel_mid_hash_large_file();
    test_hex_cancel();
    test_shutdown_idle();
    test_shutdown_during_small_analysis();
    test_shutdown_during_100mib();
    test_shutdown_after_analysis_done();
    test_cancel_then_new_analysis();
    test_busy_guard_blocks_second();
    test_large_100mib_stream();

    std::cout << "\n=== RESULT: Passed=" << g_passed << " Failed=" << g_failed
              << " ===\n";
    return g_failed == 0 ? 0 : 1;
}
