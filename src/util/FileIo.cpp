#include "util/FileIo.h"

#include "util/Logger.h"

#include <fstream>

namespace fkgames {

Result<std::vector<std::uint8_t>> FileIo::readAll(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        return Error{ErrorCode::IoError, "Okunamadı: " + path.string()};
    }
    in.seekg(0, std::ios::end);
    const auto size = in.tellg();
    in.seekg(0, std::ios::beg);
    if (size < 0) {
        return Error{ErrorCode::IoError, "Boyut alınamadı: " + path.string()};
    }
    constexpr std::uint64_t kMaxReadAll = 2ull * 1024ull * 1024ull * 1024ull;
    if (static_cast<std::uint64_t>(size) > kMaxReadAll) {
        return Error{ErrorCode::FormatCorrupt, "Dosya 2 GiB sınırını aşıyor."};
    }
    std::vector<std::uint8_t> buf(static_cast<std::size_t>(size));
    if (size > 0 && !in.read(reinterpret_cast<char*>(buf.data()), size)) {
        return Error{ErrorCode::IoError, "Okuma hatası: " + path.string()};
    }
    return buf;
}

Result<bool> FileIo::writeAll(const fs::path& path,
                              const std::vector<std::uint8_t>& data) {
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out) {
        return Error{ErrorCode::IoError, "Yazılamadı: " + path.string()};
    }
    if (!data.empty()) {
        out.write(reinterpret_cast<const char*>(data.data()),
                  static_cast<std::streamsize>(data.size()));
    }
    if (!out) {
        return Error{ErrorCode::IoError, "Yazma hatası: " + path.string()};
    }
    return true;
}

Result<bool> FileIo::writeAtomic(const fs::path& finalPath,
                                 const std::vector<std::uint8_t>& data) {
    const fs::path tmp = finalPath.string() + ".tmp";
    auto wr = writeAll(tmp, data);
    if (!wr) return wr.error();
    std::error_code ec;
    fs::rename(tmp, finalPath, ec);
    if (ec) {
        fs::remove(tmp, ec);
        return Error{ErrorCode::IoError, "Atomik rename başarısız: " + finalPath.string()};
    }
    return true;
}

} // namespace fkgames
