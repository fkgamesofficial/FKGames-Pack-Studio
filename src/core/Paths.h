#pragma once

#include <filesystem>
#include <string>

namespace fkgames {

namespace fs = std::filesystem;

/// Uygulama veri dizinleri (yapılandırma, log, workspace kökü)
class Paths {
public:
    static fs::path appDataRoot();
    static fs::path logsDir();
    static fs::path workspaceRoot();
    static fs::path configFile();

    /// Kullanıcının seçtiği çalışma dizini (Ayarlar / Dashboard)
    static void setWorkingDirectory(const fs::path& dir);
    static fs::path workingDirectory();

private:
    static fs::path& workingDirectoryStorage();
};

} // namespace fkgames
