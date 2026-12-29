#include "security/license/LicenseGate.h"
#include "format/eter/EixEpkReader.h"
#include "format/eter/EixEpkWriter.h"

#include "format/eter/EpkDataReader.h"
#include "util/Logger.h"
#include "util/NameEncoding.h"

#include <cctype>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <unordered_set>
#ifdef _WIN32
#include <windows.h>
#endif

namespace fkgames {

namespace {

fs::path sibling(const fs::path& path, const char* ext) {
    return path.parent_path() / (path.stem().string() + ext);
}

bool hasMcoz(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    char mag[4]{};
    in.read(mag, 4);
    return in.gcount() == 4 && mag[0] == 'M' && mag[1] == 'C' &&
           mag[2] == 'O' && mag[3] == 'Z';
}

Result<std::pair<fs::path, fs::path>> resolvePair(const fs::path& path) {
    const auto ext = path.extension().string();
    fs::path eix;
    fs::path epk;
    const auto lower = [&](std::string s) {
        for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return s;
    };
    const auto lext = lower(ext);
    if (lext == ".eix") {
        eix = path;
        epk = sibling(path, ".epk");
    } else if (lext == ".epk") {
        epk = path;
        eix = sibling(path, ".eix");
    } else {
        // Uzantı zorunlu değil. Önce klasik kardeş çifti, sonra MCOZ imzası.
        const auto stemEix = path.parent_path() / (path.stem().string() + ".eix");
        const auto stemEpk = path.parent_path() / (path.stem().string() + ".epk");
        if (fs::exists(stemEix) && fs::exists(stemEpk)) {
            eix = stemEix;
            epk = stemEpk;
        } else if (fs::exists(path) && hasMcoz(path)) {
            const auto parent = path.parent_path().empty() ? fs::path(".") : path.parent_path();
            fs::path other;
            std::uintmax_t otherSize = 0;
            for (const auto& ent : fs::directory_iterator(parent)) {
                if (!ent.is_regular_file()) continue;
                if (ent.path() == path) continue;
                if (ent.path().stem() != path.stem()) continue;
                if (!hasMcoz(ent.path())) continue;
                const auto sz = ent.file_size();
                if (other.empty() || sz > otherSize) {
                    other = ent.path();
                    otherSize = sz;
                }
            }
            if (other.empty()) {
                return Error{ErrorCode::IoError,
                             "MCOZ bulundu ama eş veri dosyası yok: " + path.string()};
            }
            const auto selfSize = fs::file_size(path);
            if (selfSize <= otherSize) {
                eix = path;
                epk = other;
            } else {
                eix = other;
                epk = path;
            }
        } else {
            return Error{ErrorCode::InvalidArgument,
                         "Type 2 çifti doğrulanamadı. .eix/.epk veya MCOZ imzalı eş dosya gerekli."};
        }
    }
    if (!fs::exists(eix)) {
        return Error{ErrorCode::IoError, "EIX bulunamadı: " + eix.string()};
    }
    if (!fs::exists(epk)) {
        return Error{ErrorCode::IoError, "EPK bulunamadı: " + epk.string()};
    }
    return std::make_pair(eix, epk);
}

std::string displayName(const std::string& name) {
    std::string out;
    out.reserve(name.size());
    for (unsigned char c : name) {
        if (c >= 32 && c < 127) {
            out.push_back(static_cast<char>(c));
        } else {
            char buf[8];
            std::snprintf(buf, sizeof(buf), "\\x%02X", c);
            out += buf;
        }
    }
    return out;
}


#include <fstream>
#include <iomanip>

namespace {

std::string diagHexBytes(const std::string& s) {
    std::ostringstream oss;
    oss << std::hex << std::uppercase << std::setfill('0');
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (i) oss << ' ';
        oss << std::setw(2) << static_cast<unsigned>(static_cast<unsigned char>(s[i]));
    }
    return oss.str();
}

bool diagNameInteresting(const std::string& s) {
    if (s.find("_DD") != std::string::npos) return true;
    if (s.find("settingsM") != std::string::npos) return true;
    if (s.find("uidragonsoul") != std::string::npos) return true;
    for (unsigned char c : s) if (c >= 0x80) return true;
    return false;
}

void diagExtract(const std::string&) {
    // Teşhis logları varsayılan kapalı. Gerçek hatalar Logger::error ile kalır.
}

} // namespace

// Çıktı adı Unicode korunur. Yalnızca Windows'ta yasak karakterler değişir.
// 0xDD (İ) _DD yapılmaz. Paket içindeki ham baytlara dokunulmaz.
std::string sanitizeOutputName(const std::string& name) {
    const std::string utf8 = decodePackNameToUtf8(name);
    if (diagNameInteresting(name) || diagNameInteresting(utf8)) {
        diagExtract("[EXTRACT-DIAG] sanitize in-hex=" + diagHexBytes(name) +
                    " decode-hex=" + diagHexBytes(utf8));
    }
    std::string out;
    out.reserve(utf8.size());
    for (std::size_t i = 0; i < utf8.size();) {
        const unsigned char c = static_cast<unsigned char>(utf8[i]);
        if (c < 0x80) {
            const bool illegal = c < 32 || c == '<' || c == '>' || c == ':' ||
                                 c == '"' || c == '/' || c == '\\' || c == '|' ||
                                 c == '?' || c == '*';
            out.push_back(illegal ? '_' : static_cast<char>(c));
            ++i;
            continue;
        }
        std::size_t len = 1;
        if ((c & 0xE0) == 0xC0) len = 2;
        else if ((c & 0xF0) == 0xE0) len = 3;
        else if ((c & 0xF8) == 0xF0) len = 4;
        if (i + len > utf8.size()) break;
        out.append(utf8, i, len);
        i += len;
    }
    while (!out.empty() && (out.back() == '.' || out.back() == ' ')) {
        out.pop_back();
    }
    if (out.empty()) out = "entry";
    if (diagNameInteresting(name) || diagNameInteresting(out)) {
        diagExtract("[EXTRACT-DIAG] sanitize out=" + out +
                    " out-hex=" + diagHexBytes(out));
    }
    return out;
}

#ifdef _WIN32
std::wstring utf8ToWide(const std::string& utf8) {
    if (utf8.empty()) return {};
    const int n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
                                      utf8.data(), static_cast<int>(utf8.size()),
                                      nullptr, 0);
    if (n <= 0) return {};
    std::wstring w(static_cast<std::size_t>(n), L'\0');
    MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
                        utf8.data(), static_cast<int>(utf8.size()),
                        w.data(), n);
    return w;
}
#endif

Result<fs::path> safeOutputPath(const fs::path& outputDir, const std::string& name) {
    const std::string safe = sanitizeOutputName(name);
    if (safe.find("..") != std::string::npos) {
        return Error{ErrorCode::InvalidArgument, "Güvensiz çıktı adı: " + displayName(name)};
    }
    try {
#ifdef _WIN32
        const std::wstring wide = utf8ToWide(safe);
        if (wide.empty()) {
            return Error{ErrorCode::IoError, "Dosya adı Unicode'a çevrilemedi: " + displayName(name)};
        }
        const fs::path namePath(wide);
#else
        const fs::path namePath(safe);
#endif
        const fs::path joined = (outputDir / namePath).lexically_normal();
        const fs::path root = outputDir.lexically_normal();
        const auto j = joined.generic_string();
        const auto r = root.generic_string();
        if (j.compare(0, r.size(), r) != 0) {
            return Error{ErrorCode::InvalidArgument,
                         "Çıktı dizini dışına çıkış: " + displayName(name)};
        }
        return joined;
    } catch (const std::exception& ex) {
        return Error{ErrorCode::IoError,
                     "Çıktı yolu oluşturulamadı: " + displayName(name) + " (" + ex.what() + ")"};
    }
}

} // namespace

PackFormatCapabilities EixEpkFormat::capabilities() const {
    PackFormatCapabilities c;
    c.canListEntries = true;
    c.canExtract = true;
    c.canCreate = true;
    c.canVerifySignature = true;
    c.notes = "Doğrulanmış type 2: XTEA + LZO. Diğer type'lar uygulanmadı.";
    return c;
}

bool EixEpkFormat::canHandle(const fs::path& path) const {
    const auto ext = path.extension().string();
    std::string lext = ext;
    for (auto& c : lext) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    if (lext == ".eix" || lext == ".epk") return true;
    return fs::exists(path) && hasMcoz(path);
}

FormatProbeResult EixEpkFormat::probe(
    const fs::path& path, const std::vector<std::uint8_t>& headerWindow) const {
    FormatProbeResult r;
    const auto ext = path.extension().string();
    const bool extOk =
        (ext == ".eix" || ext == ".epk" || ext == ".EIX" || ext == ".EPK");
    const bool mcoz = headerWindow.size() >= 4 && headerWindow[0] == 'M' &&
                      headerWindow[1] == 'C' && headerWindow[2] == 'O' &&
                      headerWindow[3] == 'Z';
    if (mcoz && extOk) {
        r.status = FormatProbeStatus::Verified;
        r.confidence0to100 = 90;
        r.reason = "MCOZ dış imza. Type 2 okuyucu doğrulandı.";
        return r;
    }
    if (extOk) {
        r.status = FormatProbeStatus::Unverified;
        r.confidence0to100 = 10;
        r.reason = "Yalnızca .eix/.epk uzantısı. MCOZ imzası yok.";
        return r;
    }
    r.status = FormatProbeStatus::NotApplicable;
    r.reason = "EterPack adayı değil.";
    return r;
}

Result<std::vector<PackEntryInfo>> EixEpkFormat::listEntries(const fs::path& path) const {
    std::string licErr;
    if (!security::LicenseGate::instance().requireAuthorized(&licErr))
        return Error{ErrorCode::Unauthorized, licErr};

    auto pair = resolvePair(path);
    if (!pair) return pair.error();
    EixEpkReader reader;
    auto opened = reader.open(pair.value().first, pair.value().second);
    if (!opened) return opened.error();
    return reader.listEntries();
}

Result<bool> EixEpkFormat::extractAll(const fs::path& path,
                                      const fs::path& outputDir) const {
    std::string licErr;
    if (!security::LicenseGate::instance().requireAuthorized(&licErr))
        return Error{ErrorCode::Unauthorized, licErr};

    auto pair = resolvePair(path);
    if (!pair) return pair.error();
    EixEpkReader reader;
    auto opened = reader.open(pair.value().first, pair.value().second);
    if (!opened) return opened.error();
    return reader.extractAll(outputDir);
}

Result<bool> EixEpkFormat::createFromDirectory(
    const fs::path& sourceDir, const fs::path& outputPath,
    const PackWriteOptions& options) const {
    std::string licErr;
    if (!security::LicenseGate::instance().requireAuthorized(&licErr))
        return Error{ErrorCode::Unauthorized, licErr};

    fs::path eix = outputPath;
    fs::path epk = outputPath;
    epk.replace_extension(".epk");
    if (eix.extension() != ".eix") eix.replace_extension(".eix");
    EixEpkWriter writer;
    return writer.write(sourceDir, eix, epk, options);
}

Result<std::vector<std::uint8_t>> EixEpkFormat::extractEntry(
    const fs::path& path, std::uint32_t id, const CancelToken* cancel) const {
    std::string licErr;
    if (!security::LicenseGate::instance().requireAuthorized(&licErr))
        return Error{ErrorCode::Unauthorized, licErr};

    auto pair = resolvePair(path);
    if (!pair) return pair.error();
    EixEpkReader reader;
    auto opened = reader.open(pair.value().first, pair.value().second);
    if (!opened) return opened.error();
    return reader.extractEntry(id, cancel);
}

EixEpkReader::EixEpkReader(eter::EterKeys keys) : keys_(keys) {}

Result<bool> EixEpkReader::open(const fs::path& eixPath, const fs::path& epkPath) {
    std::string licErr;
    if (!security::LicenseGate::instance().requireAuthorized(&licErr))
        return Error{ErrorCode::Unauthorized, licErr};
    if (!fs::exists(eixPath)) {
        return Error{ErrorCode::IoError, "EIX bulunamadı: " + eixPath.string()};
    }
    if (!fs::exists(epkPath)) {
        return Error{ErrorCode::IoError, "EPK bulunamadı: " + epkPath.string()};
    }
    eter::EixIndexParser parser(keys_);
    auto index = parser.parse(eixPath);
    if (!index) return index.error();
    index_ = std::move(index.value());
    eixPath_ = eixPath;
    epkPath_ = epkPath;
    open_ = true;
    Logger::info("EIX açıldı: " + std::to_string(index_.records.size()) + " kayıt");
    return true;
}

Result<std::vector<PackEntryInfo>> EixEpkReader::listEntries(
    const CancelToken* cancel) const {
    std::string licErr;
    if (!security::LicenseGate::instance().requireAuthorized(&licErr))
        return Error{ErrorCode::Unauthorized, licErr};
    if (!open_) return Error{ErrorCode::InvalidArgument, "Okuyucu açık değil."};
    std::vector<PackEntryInfo> out;
    out.reserve(index_.records.size());
    for (const auto& rec : index_.records) {
        if (cancel && cancel->isCancelled()) {
            return Error{ErrorCode::Cancelled, "Listeleme iptal edildi."};
        }
        PackEntryInfo info;
        info.virtualPath = rec.name;
        info.rawSize = 0;
        info.storedSize = rec.encryptedSize;
        info.flags = rec.type;
        out.push_back(std::move(info));
    }
    return out;
}

Result<std::vector<std::uint8_t>> EixEpkReader::extractEntry(
    std::uint32_t id, const CancelToken* cancel) const {
    std::string licErr;
    if (!security::LicenseGate::instance().requireAuthorized(&licErr))
        return Error{ErrorCode::Unauthorized, licErr};
    if (!open_) return Error{ErrorCode::InvalidArgument, "Okuyucu açık değil."};
    const eter::EixRecord* found = nullptr;
    for (const auto& rec : index_.records) {
        if (rec.id == id) {
            found = &rec;
            break;
        }
    }
    if (found == nullptr) {
        return Error{ErrorCode::InvalidArgument,
                     "Kayıt bulunamadı: " + std::to_string(id)};
    }
    eter::EpkDataReader reader(keys_);
    return reader.readEntry(epkPath_, *found, cancel);
}

Result<bool> EixEpkReader::extractAll(
    const fs::path& outputDir, const CancelToken* cancel,
    const std::function<void(std::size_t, std::size_t)>& onProgress) const {
    std::string licErr;
    if (!security::LicenseGate::instance().requireAuthorized(&licErr))
        return Error{ErrorCode::Unauthorized, licErr};
    if (!open_) return Error{ErrorCode::InvalidArgument, "Okuyucu açık değil."};
    std::error_code ec;
    fs::create_directories(outputDir, ec);
    if (ec) {
        return Error{ErrorCode::IoError, "Çıktı dizini oluşturulamadı: " + outputDir.string()};
    }
    eter::EpkDataReader reader(keys_);
    const std::size_t total = index_.records.size();
    std::size_t written = 0;
    std::vector<std::string> failures;
    std::unordered_set<std::string> used;
    for (std::size_t i = 0; i < total; ++i) {
        const auto& rec = index_.records[i];
        if (cancel && cancel->isCancelled()) {
            return Error{ErrorCode::Cancelled,
                         "Çıkarma iptal edildi. Yazılan: " + std::to_string(written) +
                             " / " + std::to_string(total) +
                             " Son kayıt: id=" + std::to_string(rec.id) +
                             " name=" + displayName(rec.name)};
        }
        std::string stage = "hazırlık";
        try {
            stage = "ad";
            if (diagNameInteresting(rec.name)) {
                diagExtract("[EXTRACT-DIAG] id=" + std::to_string(rec.id) +
                            " stage=A eix-raw-hex=" + diagHexBytes(rec.name));
            }
            auto dest = safeOutputPath(outputDir, rec.name);
            if (diagNameInteresting(rec.name) && dest) {
                diagExtract("[EXTRACT-DIAG] id=" + std::to_string(rec.id) +
                            " stage=C final-name=" + dest.value().filename().string());
            }
            if (!dest) {
                const std::string msg = "id=" + std::to_string(rec.id) +
                                        " name=" + displayName(rec.name) +
                                        " aşama=ad: " + dest.error().message;
                Logger::error("extractAll " + msg);
                failures.push_back(msg);
                continue;
            }
            fs::path path = dest.value();
            std::string key = path.generic_string();
            if (!used.insert(key).second) {
                const auto stem = path.stem().string();
                const auto ext = path.extension().string();
                path = path.parent_path() / (stem + "_id" + std::to_string(rec.id) + ext);
                used.insert(path.generic_string());
            }
            stage = "okuma";
            auto data = reader.readEntry(epkPath_, rec, cancel);
            if (!data) {
                const std::string msg = "id=" + std::to_string(rec.id) +
                                        " name=" + displayName(rec.name) +
                                        " aşama=okuma: " + data.error().message;
                Logger::error("extractAll " + msg);
                failures.push_back(msg);
                continue;
            }
            stage = "yazma";
            std::ofstream out(path, std::ios::binary | std::ios::trunc);
            if (!out) {
                const std::string msg = "id=" + std::to_string(rec.id) +
                                        " name=" + displayName(rec.name) +
                                        " aşama=yazma: dosya açılamadı";
                Logger::error("extractAll " + msg);
                failures.push_back(msg);
                continue;
            }
            if (!data.value().empty()) {
                out.write(reinterpret_cast<const char*>(data.value().data()),
                          static_cast<std::streamsize>(data.value().size()));
            }
            if (!out) {
                const std::string msg = "id=" + std::to_string(rec.id) +
                                        " name=" + displayName(rec.name) +
                                        " aşama=yazma: yazma hatası";
                Logger::error("extractAll " + msg);
                failures.push_back(msg);
                continue;
            }
            ++written;
            Logger::info("extractAll yazıldı id=" + std::to_string(rec.id) +
                         " name=" + displayName(rec.name) +
                         " size=" + std::to_string(data.value().size()));
        } catch (const std::exception& ex) {
            const std::string msg = "id=" + std::to_string(rec.id) +
                                    " name=" + displayName(rec.name) +
                                    " aşama=" + stage + ": " + ex.what();
            Logger::error("extractAll " + msg);
            failures.push_back(msg);
        }
        if (onProgress) onProgress(i + 1, total);
    }
    if (!failures.empty()) {
        std::ostringstream oss;
        oss << written << "/" << total << " kayıt çıkarıldı. Başarısız " << failures.size() << ": ";
        const std::size_t show = std::min<std::size_t>(failures.size(), 8);
        for (std::size_t i = 0; i < show; ++i) {
            if (i) oss << " | ";
            oss << failures[i];
        }
        if (failures.size() > show) oss << " | ...";
        return Error{ErrorCode::IoError, oss.str()};
    }
    return true;
}


Result<std::pair<fs::path, fs::path>> EixEpkReader::resolveVerifiedPair(const fs::path& anyPath) {
    return resolvePair(anyPath);
}

} // namespace fkgames
