#include "format/eter/EpkDataReader.h"

#include "format/eter/McozObject.h"
#include "util/FileIo.h"

namespace fkgames::eter {

Result<std::vector<std::uint8_t>> EpkDataReader::readEntry(
    const fs::path& epkPath, const EixRecord& record,
    const CancelToken* cancel) const {
    if (cancel && cancel->isCancelled()) {
        return Error{ErrorCode::Cancelled, "EPK okuma iptal edildi."};
    }
    if (epkPath.empty() || !fs::exists(epkPath)) {
        return Error{ErrorCode::IoError, "EPK bulunamadı: " + epkPath.string()};
    }
    if (record.type != 2) {
        return Error{ErrorCode::FormatUnsupported,
                     record.name + ": desteklenmeyen type " +
                         std::to_string(record.type) + "."};
    }
    auto file = FileIo::readAll(epkPath);
    if (!file) return file.error();
    const auto& buf = file.value();
    if (static_cast<std::uint64_t>(record.epkOffset) + 16 > buf.size()) {
        return Error{ErrorCode::FormatCorrupt,
                     record.name + ": EPK ofseti dosya sınırını aşıyor."};
    }
    const std::uint8_t* object = buf.data() + record.epkOffset;
    const std::size_t avail = buf.size() - record.epkOffset;
    auto plain = decodeMcoz(object, avail, keys_.dataKey);
    if (!plain) {
        Error e = plain.error();
        e.message = epkPath.filename().string() + " / " + record.name + ": " + e.message;
        return e;
    }
    return plain;
}

} // namespace fkgames::eter
