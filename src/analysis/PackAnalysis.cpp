#include "analysis/PackAnalysis.h"

#include "format/PackFormatRegistry.h"
#include "util/Hash.h"
#include "util/Logger.h"

#include <algorithm>
#include <chrono>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace fkgames {

namespace {

std::string confidenceStr(ObservationConfidence c) {
    switch (c) {
    case ObservationConfidence::Measured: return "measured";
    case ObservationConfidence::Heuristic: return "heuristic";
    default: return "unknown";
    }
}

std::string toHex(const std::uint8_t* data, std::size_t len) {
    std::ostringstream oss;
    oss << std::hex << std::setfill('0');
    for (std::size_t i = 0; i < len; ++i) {
        if (i) oss << ' ';
        oss << std::setw(2) << static_cast<unsigned>(data[i]);
    }
    return oss.str();
}

std::string asciiPreview(const std::uint8_t* data, std::size_t len) {
    std::string s;
    s.reserve(len);
    for (std::size_t i = 0; i < len; ++i) {
        const auto c = data[i];
        s.push_back((c >= 32 && c < 127) ? static_cast<char>(c) : '.');
    }
    return s;
}

struct KnownSig {
    const char* name;
    const char* note;
    std::vector<std::uint8_t> bytes;
};

const std::vector<KnownSig>& knownSignatures() {
    static const std::vector<KnownSig> sigs = {
        {"FourCC-EPKD-hint",
         "Kamuya acik EterPack index FourCC ipucu (EPKD). Yalnizca bayt eslesmesi.",
         {'E', 'P', 'K', 'D'}},
        {"ZIP-local", "Genel ZIP imzasi.", {0x50, 0x4B, 0x03, 0x04}},
        {"PNG", "PNG imzasi.", {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A}},
        {"JPEG", "JPEG SOI.", {0xFF, 0xD8, 0xFF}},
        {"DDS", "DirectDraw Surface.", {'D', 'D', 'S', ' '}},
        {"FKGames-magic-hint", "FKGames tasarim magic taslagi.",
         {'F', 'K', 'G', 'A', 'M', 'E', 'S', 0x00}},
    };
    return sigs;
}

void scanSignatures(FileAnalysis& out, const std::vector<std::uint8_t>& window) {
    for (const auto& sig : knownSignatures()) {
        if (sig.bytes.empty() || window.size() < sig.bytes.size()) continue;
        for (std::size_t i = 0; i + sig.bytes.size() <= window.size(); ++i) {
            if (std::memcmp(window.data() + i, sig.bytes.data(), sig.bytes.size()) == 0) {
                SignatureHit hit;
                hit.name = sig.name;
                hit.offset = i;
                hit.matchedHex = toHex(sig.bytes.data(), sig.bytes.size());
                hit.confidence = ObservationConfidence::Heuristic;
                hit.note = sig.note;
                out.signatures.push_back(std::move(hit));
                break;
            }
        }
    }
}

void addStructuralHints(FileAnalysis& out) {
    if (!out.exists || out.sizeBytes == 0) {
        out.structuralHints.push_back(
            {"Dosya bos veya yok; yapisal cikarim yapilamaz.",
             ObservationConfidence::Measured, "Boyut olcumu."});
        return;
    }
    if (out.sizeBytes < 4) {
        out.structuralHints.push_back(
            {"Dosya 4 bayttan kucuk.", ObservationConfidence::Measured, ""});
        return;
    }
    if (!out.headerBytes.empty()) {
        std::size_t zeros = 0;
        for (auto b : out.headerBytes)
            if (b == 0) ++zeros;
        if (zeros * 2 > out.headerBytes.size()) {
            out.structuralHints.push_back(
                {"Baslik penceresinde sifir bayt orani yuksek.",
                 ObservationConfidence::Heuristic, "Anlam atanmadi."});
        }
    }
    const auto ext = out.path.extension().string();
    if (ext == ".eix" || ext == ".EIX" || ext == ".epk" || ext == ".EPK") {
        out.warnings.push_back(
            "Uzanti .eix/.epk; bu tek basina Metin2 EterPack dogrulamasi degildir.");
        out.structuralHints.push_back(
            {"Uzanti EterPack adlandirmasina benziyor; icerik henuz dogrulanmadi.",
             ObservationConfidence::Heuristic, ""});
    }
}

std::string isoNow() {
    using clock = std::chrono::system_clock;
    const auto t = clock::to_time_t(clock::now());
    std::tm tm{};
#ifdef _WIN32
    gmtime_s(&tm, &t);
#else
    gmtime_r(&t, &tm);
#endif
    std::ostringstream oss;
    oss << std::put_time(&tm, "%Y-%m-%dT%H:%M:%SZ");
    return oss.str();
}

std::string jsonEscape(const std::string& s) {
    std::string o;
    o.reserve(s.size() + 8);
    for (unsigned char c : s) {
        switch (c) {
        case '"': o += "\\\""; break;
        case '\\': o += "\\\\"; break;
        case '\b': o += "\\b"; break;
        case '\f': o += "\\f"; break;
        case '\n': o += "\\n"; break;
        case '\r': o += "\\r"; break;
        case '\t': o += "\\t"; break;
        default:
            if (c < 0x20) {
                std::ostringstream hx;
                hx << "\\u" << std::hex << std::setw(4) << std::setfill('0')
                   << static_cast<int>(c);
                o += hx.str();
            } else {
                o.push_back(static_cast<char>(c));
            }
        }
    }
    return o;
}

void writeFileTxt(std::ostream& out, const FileAnalysis& f, const char* tag) {
    out << "[" << tag << "]\n";
    out << "path=" << f.path.string() << "\n";
    out << "exists=" << (f.exists ? "true" : "false") << "\n";
    out << "readable=" << (f.readable ? "true" : "false") << "\n";
    out << "size_bytes=" << f.sizeBytes << "\n";
    out << "sha256=" << f.sha256Hex << "\n";
    out << "header_hex=" << f.headerHex << "\n";
    out << "header_ascii=" << f.headerAsciiPreview << "\n";
    out << "signatures:\n";
    for (const auto& s : f.signatures) {
        out << "  - name=" << s.name << " offset=" << s.offset
            << " confidence=" << confidenceStr(s.confidence)
            << " note=" << s.note << "\n";
    }
    out << "observations:\n";
    for (const auto& o : f.observations) {
        out << "  - " << o.label << "=" << o.value
            << " confidence=" << confidenceStr(o.confidence);
        if (!o.note.empty()) out << " note=" << o.note;
        out << "\n";
    }
    out << "structural_hints:\n";
    for (const auto& h : f.structuralHints) {
        out << "  - " << h.description
            << " confidence=" << confidenceStr(h.confidence);
        if (!h.note.empty()) out << " note=" << h.note;
        out << "\n";
    }
    out << "warnings:\n";
    for (const auto& w : f.warnings) out << "  - " << w << "\n";
    out << "\n";
}

void writeFileJson(std::ostream& out, const FileAnalysis& f, int indent) {
    const std::string pad(indent, ' ');
    const std::string pad2(indent + 2, ' ');
    out << pad << "{\n";
    out << pad2 << "\"path\": \"" << jsonEscape(f.path.string()) << "\",\n";
    out << pad2 << "\"exists\": " << (f.exists ? "true" : "false") << ",\n";
    out << pad2 << "\"readable\": " << (f.readable ? "true" : "false") << ",\n";
    out << pad2 << "\"size_bytes\": " << f.sizeBytes << ",\n";
    out << pad2 << "\"sha256\": \"" << jsonEscape(f.sha256Hex) << "\",\n";
    out << pad2 << "\"header_hex\": \"" << jsonEscape(f.headerHex) << "\",\n";
    out << pad2 << "\"header_ascii\": \"" << jsonEscape(f.headerAsciiPreview) << "\",\n";
    out << pad2 << "\"signatures\": [\n";
    for (std::size_t i = 0; i < f.signatures.size(); ++i) {
        const auto& s = f.signatures[i];
        out << pad2 << "  {\"name\": \"" << jsonEscape(s.name)
            << "\", \"offset\": " << s.offset << ", \"confidence\": \""
            << confidenceStr(s.confidence) << "\", \"note\": \""
            << jsonEscape(s.note) << "\"}";
        out << (i + 1 < f.signatures.size() ? ",\n" : "\n");
    }
    out << pad2 << "],\n";
    out << pad2 << "\"observations\": [\n";
    for (std::size_t i = 0; i < f.observations.size(); ++i) {
        const auto& o = f.observations[i];
        out << pad2 << "  {\"label\": \"" << jsonEscape(o.label)
            << "\", \"value\": \"" << jsonEscape(o.value)
            << "\", \"confidence\": \"" << confidenceStr(o.confidence)
            << "\", \"note\": \"" << jsonEscape(o.note) << "\"}";
        out << (i + 1 < f.observations.size() ? ",\n" : "\n");
    }
    out << pad2 << "],\n";
    out << pad2 << "\"warnings\": [\n";
    for (std::size_t i = 0; i < f.warnings.size(); ++i) {
        out << pad2 << "  \"" << jsonEscape(f.warnings[i]) << "\"";
        out << (i + 1 < f.warnings.size() ? ",\n" : "\n");
    }
    out << pad2 << "],\n";
    out << pad2 << "\"disclaimer\": \"Heuristic findings are not verified format proof.\"\n";
    out << pad << "}";
}

} // namespace

Result<FileAnalysis> PackAnalyzer::analyzeFile(
    const fs::path& path, std::size_t headerBytes, CancelToken* cancel,
    std::function<void(const std::string& stage, int percent)> progress) const {
    FileAnalysis out;
    out.path = path;

    if (cancel && cancel->isCancelled()) {
        return Error{ErrorCode::Cancelled, "Analiz iptal edildi"};
    }
    if (progress) progress("open", 5);

    std::error_code ec;
    if (!fs::exists(path, ec) || ec) {
        out.exists = false;
        out.warnings.push_back("Dosya bulunamadi veya erisilemedi.");
        return out;
    }
    out.exists = true;

    if (!fs::is_regular_file(path, ec)) {
        out.readable = false;
        out.warnings.push_back("Duzenli dosya degil.");
        return out;
    }

    out.sizeBytes = static_cast<std::uint64_t>(fs::file_size(path, ec));
    if (ec) out.warnings.push_back("Dosya boyutu okunamadi: " + ec.message());

    std::ifstream in(path, std::ios::binary);
    if (!in) {
        out.readable = false;
        out.warnings.push_back("Salt okunur acilis basarisiz.");
        return out;
    }
    out.readable = true;
    if (progress) progress("header", 15);

    const std::size_t toRead = static_cast<std::size_t>(std::min<std::uint64_t>(
        headerBytes, out.sizeBytes > 0 ? out.sizeBytes : headerBytes));
    out.headerBytes.resize(toRead);
    if (toRead > 0) {
        in.read(reinterpret_cast<char*>(out.headerBytes.data()),
                static_cast<std::streamsize>(toRead));
        out.headerBytes.resize(static_cast<std::size_t>(in.gcount()));
    }
    if (!out.headerBytes.empty()) {
        out.headerHex = toHex(out.headerBytes.data(), out.headerBytes.size());
        out.headerAsciiPreview =
            asciiPreview(out.headerBytes.data(), out.headerBytes.size());
    }

    if (out.sizeBytes > 0) {
        const std::size_t tailLen =
            static_cast<std::size_t>(std::min<std::uint64_t>(32, out.sizeBytes));
        std::vector<std::uint8_t> tail(tailLen);
        in.clear();
        in.seekg(static_cast<std::streamoff>(out.sizeBytes - tailLen), std::ios::beg);
        if (in) {
            in.read(reinterpret_cast<char*>(tail.data()),
                    static_cast<std::streamsize>(tailLen));
            const auto got = static_cast<std::size_t>(in.gcount());
            ByteObservation obs;
            obs.label = "tail_hex";
            obs.value = toHex(tail.data(), got);
            obs.confidence = ObservationConfidence::Measured;
            obs.note = "Dosyanin son baytlari (salt okuma).";
            out.observations.push_back(std::move(obs));
        }
    }

    if (cancel && cancel->isCancelled()) {
        return Error{ErrorCode::Cancelled, "Analiz iptal edildi"};
    }
    if (progress) progress("sha256", 25);

    auto hashR2 = Hash::sha256FileHex(
        path, cancel,
        [&](std::uint64_t read, std::uint64_t total) {
            if (!progress) return;
            int pct = 25;
            if (total > 0) {
                pct = 25 + static_cast<int>((read * 60) / total);
                if (pct > 90) pct = 90;
            }
            progress("sha256", pct);
        });

    if (cancel && cancel->isCancelled()) {
        return Error{ErrorCode::Cancelled, "Analiz iptal edildi"};
    }
    if (hashR2) {
        out.sha256Hex = hashR2.value();
        ByteObservation obs;
        obs.label = "sha256";
        obs.value = out.sha256Hex;
        obs.confidence = ObservationConfidence::Measured;
        obs.note = "Akisli SHA-256; dosya degistirilmez.";
        out.observations.push_back(std::move(obs));
    } else {
        if (hashR2.error().code == ErrorCode::Cancelled) return hashR2.error();
        out.warnings.push_back("SHA-256 hesaplanamadi: " + hashR2.error().message);
    }

    if (progress) progress("signatures", 92);

    std::vector<std::uint8_t> scanWindow = out.headerBytes;
    if (out.sizeBytes > out.headerBytes.size()) {
        const std::size_t want = static_cast<std::size_t>(
            std::min<std::uint64_t>(4096, out.sizeBytes));
        if (want > out.headerBytes.size()) {
            const std::size_t extra = want - out.headerBytes.size();
            std::ifstream in2(path, std::ios::binary);
            if (in2) {
                in2.seekg(static_cast<std::streamoff>(out.headerBytes.size()));
                std::vector<std::uint8_t> more(extra);
                in2.read(reinterpret_cast<char*>(more.data()),
                         static_cast<std::streamsize>(extra));
                more.resize(static_cast<std::size_t>(in2.gcount()));
                scanWindow.insert(scanWindow.end(), more.begin(), more.end());
            }
        }
    }
    scanSignatures(out, scanWindow);
    addStructuralHints(out);

    auto& reg = PackFormatRegistry::instance();
    if (reg.all().empty()) reg.registerBuiltins();
    for (const auto& fmt : reg.all()) {
        const auto pr = fmt->probe(out.path, out.headerBytes);
        if (pr.status == FormatProbeStatus::NotApplicable) continue;
        ByteObservation obs;
        obs.label = "adapter_probe:" + fmt->id();
        std::string st = "Unverified";
        if (pr.status == FormatProbeStatus::Rejected) st = "Rejected";
        if (pr.status == FormatProbeStatus::Verified) st = "Verified";
        obs.value = st + " confidence=" + std::to_string(pr.confidence0to100);
        obs.confidence = ObservationConfidence::Heuristic;
        obs.note = pr.reason;
        out.observations.push_back(std::move(obs));
        if (pr.status == FormatProbeStatus::Unverified) {
            out.warnings.push_back(
                "Adapter '" + fmt->id() + "' result is Unverified: " + pr.reason);
        }
    }

    ByteObservation sizeObs;
    sizeObs.label = "size_bytes";
    sizeObs.value = std::to_string(out.sizeBytes);
    sizeObs.confidence = ObservationConfidence::Measured;
    out.observations.push_back(std::move(sizeObs));

    if (progress) progress("done", 100);
    Logger::info("Analiz tamamlandi (salt okunur): " + path.string());
    return out;
}

Result<PairAnalysis> PackAnalyzer::analyzePair(
    const fs::path& eixPath, const fs::path& epkPath, CancelToken* cancel,
    std::function<void(const std::string& stage, int percent)> progress) const {
    PairAnalysis pair;
    auto a = analyzeFile(eixPath, kDefaultHeaderBytes, cancel, progress);
    if (!a) return a.error();
    auto b = analyzeFile(epkPath, kDefaultHeaderBytes, cancel, progress);
    if (!b) return b.error();
    pair.eix = std::move(a.value());
    pair.epk = std::move(b.value());

    const auto stemA = eixPath.stem().string();
    const auto stemB = epkPath.stem().string();
    pair.namesSuggestPair = (!stemA.empty() && stemA == stemB);
    if (pair.namesSuggestPair) {
        pair.pairNote =
            "Dosya adlari ayni stem'e sahip (.eix/.epk). Icerik eslesmesi kaniti degildir.";
    } else {
        pair.pairNote = "Stem adlari farkli; klasik EIX/EPK isimlendirmesine uymuyor.";
        pair.warnings.push_back("Eslesmeyen dosya adlari (stem).");
    }
    if (pair.eix.exists && pair.epk.exists && pair.eix.sizeBytes > 0) {
        ByteObservation rel;
        rel.label = "size_ratio_epk_over_eix";
        const double r = static_cast<double>(pair.epk.sizeBytes) /
                         static_cast<double>(pair.eix.sizeBytes);
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(4) << r;
        rel.value = oss.str();
        rel.confidence = ObservationConfidence::Measured;
        rel.note = "Boyut orani olcumu. Indeks/veri iliskisi varsayilmaz.";
        pair.eix.observations.push_back(std::move(rel));
    }
    return pair;
}

Result<std::string> PackAnalyzer::hexDump(const fs::path& path,
                                          const HexDumpOptions& options,
                                          CancelToken* cancel) const {
    if (cancel && cancel->isCancelled()) {
        return Error{ErrorCode::Cancelled, "Hex dump iptal edildi"};
    }
    if (options.length == 0)
        return Error{ErrorCode::InvalidArgument, "Hex dump uzunlugu 0."};
    if (options.length > 1024 * 1024)
        return Error{ErrorCode::InvalidArgument, "Tek seferde en fazla 1 MiB hex dokumu."};
    if (options.bytesPerLine == 0 || options.bytesPerLine > 256)
        return Error{ErrorCode::InvalidArgument, "Gecersiz bytesPerLine."};

    std::error_code ec;
    if (!fs::exists(path, ec) || !fs::is_regular_file(path, ec))
        return Error{ErrorCode::IoError, "Hex dump: dosya yok."};
    const auto fileSize = static_cast<std::uint64_t>(fs::file_size(path, ec));
    if (ec) return Error{ErrorCode::IoError, "Boyut okunamadi."};
    if (options.offset > fileSize)
        return Error{ErrorCode::InvalidArgument, "Offset dosya boyutunu asiyor."};

    const std::uint64_t available = fileSize - options.offset;
    const std::size_t toRead = static_cast<std::size_t>(
        std::min<std::uint64_t>(options.length, available));

    if (cancel && cancel->isCancelled()) {
        return Error{ErrorCode::Cancelled, "Hex dump iptal edildi"};
    }

    std::ifstream in(path, std::ios::binary);
    if (!in) return Error{ErrorCode::IoError, "Okunamadi."};
    in.seekg(static_cast<std::streamoff>(options.offset), std::ios::beg);
    std::vector<std::uint8_t> buf(toRead);
    if (toRead > 0) {
        in.read(reinterpret_cast<char*>(buf.data()),
                static_cast<std::streamsize>(toRead));
        buf.resize(static_cast<std::size_t>(in.gcount()));
    }

    if (cancel && cancel->isCancelled()) {
        return Error{ErrorCode::Cancelled, "Hex dump iptal edildi"};
    }

    const std::size_t bpl = options.bytesPerLine;
    std::ostringstream oss;
    for (std::size_t i = 0; i < buf.size(); i += bpl) {
        if (cancel && (i % (bpl * 64) == 0) && cancel->isCancelled()) {
            return Error{ErrorCode::Cancelled, "Hex dump iptal edildi"};
        }
        const std::uint64_t off = options.offset + i;
        oss << std::hex << std::setw(8) << std::setfill('0') << off << "  ";
        std::string ascii;
        for (std::size_t j = 0; j < bpl; ++j) {
            if (i + j < buf.size()) {
                const auto b = buf[i + j];
                oss << std::setw(2) << std::setfill('0') << static_cast<unsigned>(b)
                    << ' ';
                ascii.push_back((b >= 32 && b < 127) ? static_cast<char>(b) : '.');
            } else {
                oss << "   ";
            }
        }
        oss << " |" << ascii << "|\n";
    }
    return oss.str();
}

Result<bool> PackAnalyzer::exportFileReportTxt(const FileAnalysis& report,
                                               const fs::path& outPath) const {
    std::ofstream out(outPath);
    if (!out) return Error{ErrorCode::IoError, "Rapor yazilamadi."};
    out << "FKGames Pack Studio — Pack Analysis Report (TXT)\n";
    out << "generated_at_utc=" << isoNow() << "\n";
    out << "stage=2\n";
    out << "disclaimer=Unverified heuristics are labeled; not a format proof.\n\n";
    writeFileTxt(out, report, "file");
    return true;
}

Result<bool> PackAnalyzer::exportFileReportJson(const FileAnalysis& report,
                                                const fs::path& outPath) const {
    std::ofstream out(outPath);
    if (!out) return Error{ErrorCode::IoError, "Rapor yazilamadi."};
    out << "{\n";
    out << "  \"generated_at_utc\": \"" << isoNow() << "\",\n";
    out << "  \"stage\": 2,\n";
    out << "  \"disclaimer\": \"Heuristic findings are not verified format proof.\",\n";
    out << "  \"file\": ";
    writeFileJson(out, report, 2);
    out << "\n}\n";
    return true;
}

Result<bool> PackAnalyzer::exportReportTxt(const PairAnalysis& report,
                                           const fs::path& outPath) const {
    std::ofstream out(outPath);
    if (!out) return Error{ErrorCode::IoError, "Rapor yazilamadi."};
    out << "FKGames Pack Studio — Pair Analysis Report (TXT)\n";
    out << "generated_at_utc=" << isoNow() << "\n";
    out << "stage=2\n";
    out << "names_suggest_pair=" << (report.namesSuggestPair ? "true" : "false") << "\n";
    out << "pair_note=" << report.pairNote << "\n";
    out << "disclaimer=Naming similarity is not content verification.\n\n";
    writeFileTxt(out, report.eix, "eix_or_first");
    writeFileTxt(out, report.epk, "epk_or_second");
    out << "pair_warnings:\n";
    for (const auto& w : report.warnings) out << "  - " << w << "\n";
    return true;
}

Result<bool> PackAnalyzer::exportReportJson(const PairAnalysis& report,
                                            const fs::path& outPath) const {
    std::ofstream out(outPath);
    if (!out) return Error{ErrorCode::IoError, "Rapor yazilamadi."};
    out << "{\n";
    out << "  \"generated_at_utc\": \"" << isoNow() << "\",\n";
    out << "  \"stage\": 2,\n";
    out << "  \"names_suggest_pair\": " << (report.namesSuggestPair ? "true" : "false")
        << ",\n";
    out << "  \"pair_note\": \"" << jsonEscape(report.pairNote) << "\",\n";
    out << "  \"disclaimer\": \"Naming similarity is not content verification.\",\n";
    out << "  \"first\": ";
    writeFileJson(out, report.eix, 2);
    out << ",\n  \"second\": ";
    writeFileJson(out, report.epk, 2);
    out << "\n}\n";
    return true;
}

} // namespace fkgames
