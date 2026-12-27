#include "backup/BackupManager.h"

#include "util/Hash.h"

#include <fstream>

namespace fkgames {

Result<fs::path> BackupManager::backupFile(const fs::path& source,
                                           const fs::path& backupRoot) const {
    std::error_code ec;
    if (source.empty() || !fs::is_regular_file(source, ec))
        return Error{ErrorCode::InvalidArgument, "Yedeklenecek dosya yok veya normal dosya değil."};
    if (backupRoot.empty())
        return Error{ErrorCode::InvalidArgument, "Yedek klasörü boş."};
    fs::create_directories(backupRoot, ec);
    if (ec) return Error{ErrorCode::IoError, "Yedek klasörü oluşturulamadı."};

    const fs::path dest = backupRoot / (source.filename().string() + ".bak");
    if (fs::exists(dest, ec))
        return Error{ErrorCode::IoError, "Yedek zaten var. Üzerine yazılmadı: " + dest.string()};

    const auto srcHash = Hash::sha256FileHex(source);
    if (!srcHash) return srcHash.error();

    {
        std::ifstream in(source, std::ios::binary);
        std::ofstream out(dest, std::ios::binary);
        if (!in || !out) return Error{ErrorCode::IoError, "Yedek kopyalanamadı."};
        out << in.rdbuf();
        if (!out) return Error{ErrorCode::IoError, "Yedek yazılamadı."};
    }
    const auto dstHash = Hash::sha256FileHex(dest);
    if (!dstHash || dstHash.value() != srcHash.value()) {
        fs::remove(dest, ec);
        return Error{ErrorCode::IoError, "Yedek SHA-256 uyuşmadı. Kopya silindi."};
    }
    std::ofstream side(dest.string() + ".sha256");
    if (side) side << dstHash.value() << "  " << dest.filename().string() << "\n";
    return dest;
}

} // namespace fkgames
