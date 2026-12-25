#pragma once

#include "format/IPackFormat.h"

#include <memory>
#include <vector>

namespace fkgames {

class PackFormatRegistry {
public:
    static PackFormatRegistry& instance();

    void registerFormat(std::shared_ptr<IPackFormat> format);
    std::shared_ptr<IPackFormat> findForPath(const fs::path& path) const;
    const std::vector<std::shared_ptr<IPackFormat>>& all() const;

    /// Aşama 1: Eter + FkGames stub kayıtları
    void registerBuiltins();

private:
    PackFormatRegistry() = default;
    std::vector<std::shared_ptr<IPackFormat>> formats_;
};

} // namespace fkgames
