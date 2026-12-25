#pragma once

#include "core/Types.h"

#include <filesystem>
#include <string>

namespace fkgames {

namespace fs = std::filesystem;

/**
 * Orijinal pack dosyalarına yazmaz.
 * Tüm düzenlemeler çalışma kopyasında yapılır.
 * Aşama 1: yalnızca API iskeleti.
 */
class Workspace {
public:
    Workspace() = default;

    /// Orijinalden salt-okunur bağlan; kopya henüz oluşturulmaz (Aşama 3).
    Result<bool> attachOriginal(const fs::path& originalPackOrPair);

    /// Çalışma kopyası kökü
    fs::path root() const { return root_; }

    bool hasOriginal() const { return !original_.empty(); }
    const fs::path& originalPath() const { return original_; }

    /// Aşama 3+: kopya oluştur / senkron
    Result<bool> ensureWorkingCopy();

private:
    fs::path original_;
    fs::path root_;
};

} // namespace fkgames
