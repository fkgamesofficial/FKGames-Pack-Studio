#include "core/Paths.h"

#include <cstdlib>

namespace fkgames {

namespace {

fs::path homeOrTemp() {
#ifdef _WIN32
    if (const char* ad = std::getenv("LOCALAPPDATA")) {
        return fs::path(ad) / "FKGamesPackStudio";
    }
    if (const char* ud = std::getenv("USERPROFILE")) {
        return fs::path(ud) / "AppData" / "Local" / "FKGamesPackStudio";
    }
#else
    if (const char* xdg = std::getenv("XDG_DATA_HOME")) {
        return fs::path(xdg) / "FKGamesPackStudio";
    }
    if (const char* home = std::getenv("HOME")) {
        return fs::path(home) / ".local" / "share" / "FKGamesPackStudio";
    }
#endif
    return fs::temp_directory_path() / "FKGamesPackStudio";
}

} // namespace

fs::path Paths::appDataRoot() {
    return homeOrTemp();
}

fs::path Paths::logsDir() {
    return appDataRoot() / "logs";
}

fs::path Paths::workspaceRoot() {
    return appDataRoot() / "workspace";
}

fs::path Paths::configFile() {
    return appDataRoot() / "config.json";
}

fs::path& Paths::workingDirectoryStorage() {
    static fs::path dir;
    return dir;
}

void Paths::setWorkingDirectory(const fs::path& dir) {
    workingDirectoryStorage() = dir;
}

fs::path Paths::workingDirectory() {
    return workingDirectoryStorage();
}

} // namespace fkgames
