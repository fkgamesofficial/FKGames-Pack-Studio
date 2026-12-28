#include "engine/PackReader.h"
#include "security/license/LicenseGate.h"
#include <QString>

#include "format/PackFormatRegistry.h"

namespace fkgames {

Result<std::shared_ptr<IPackFormat>> PackReader::resolve(
    const fs::path& path) const {
    auto fmt = PackFormatRegistry::instance().findForPath(path);
    if (!fmt) {
        return Error{ErrorCode::FormatUnsupported,
                     "Desteklenen format bulunamadı: " + path.string()};
    }
    return fmt;
}

Result<std::vector<PackEntryInfo>> PackReader::list(
    const fs::path& path) const {
    QString err;
    if (!security::LicenseGate::instance().requireAuthorized(&err))
        return Error{ErrorCode::Unauthorized, err.toStdString()};
    auto r = resolve(path);
    if (!r) {
        return r.error();
    }
    return r.value()->listEntries(path);
}

Result<bool> PackReader::extract(const fs::path& path,
                                 const fs::path& outDir) const {
    QString err;
    if (!security::LicenseGate::instance().requireAuthorized(&err))
        return Error{ErrorCode::Unauthorized, err.toStdString()};
    auto r = resolve(path);
    if (!r) {
        return r.error();
    }
    return r.value()->extractAll(path, outDir);
}

} // namespace fkgames
