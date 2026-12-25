#pragma once

#include "core/Result.h"

#include <string>
#include <vector>

namespace fkgames {

/// One open pack workspace. Real open/save is not implemented in this stage.
struct PackSession {
    std::string id;
    std::string displayName;
    bool dirty{false};
    bool implemented{false}; ///< false until the pack engine exists
};

/**
 * Tracks open pack sessions for close / close-all UI.
 * This stage does not open real packs. The list stays empty.
 * Close actions must stay disabled and must not report fake success.
 */
class PackSessionManager {
public:
    static PackSessionManager& instance();

    const std::vector<PackSession>& sessions() const { return sessions_; }
    bool hasOpen() const { return !sessions_.empty(); }
    bool hasUnsaved() const;
    std::size_t count() const { return sessions_.size(); }

    /// Real open is not available yet.
    Result<bool> openPack(const std::string& path);

    /// Close the active session. No-op success only if a real session exists.
    Result<bool> closeCurrent();

    /// Close every session. No-op success only if real sessions exist.
    Result<bool> closeAll();

private:
    PackSessionManager() = default;
    std::vector<PackSession> sessions_;
};

} // namespace fkgames
