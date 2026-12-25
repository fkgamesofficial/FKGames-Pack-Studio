#include "engine/PackSession.h"

namespace fkgames {

PackSessionManager& PackSessionManager::instance() {
    static PackSessionManager m;
    return m;
}

bool PackSessionManager::hasUnsaved() const {
    for (const auto& s : sessions_) {
        if (s.dirty) return true;
    }
    return false;
}

Result<bool> PackSessionManager::openPack(const std::string&) {
    return Error{ErrorCode::NotImplemented,
                 "Paket açma motoru henüz yok. Oturum oluşturulmadı."};
}

Result<bool> PackSessionManager::closeCurrent() {
    if (sessions_.empty()) {
        return Error{ErrorCode::InvalidArgument, "Açık paket yok."};
    }
    // Real close will be wired when the pack engine exists.
    return Error{ErrorCode::NotImplemented,
                 "Paket kapatma motoru henüz yok."};
}

Result<bool> PackSessionManager::closeAll() {
    if (sessions_.empty()) {
        return Error{ErrorCode::InvalidArgument, "Açık paket yok."};
    }
    return Error{ErrorCode::NotImplemented,
                 "Paket kapatma motoru henüz yok."};
}

} // namespace fkgames
