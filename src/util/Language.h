#pragma once

namespace fkgames {

// Qt-free language flag. UI sets it from QSettings before core logs.
inline bool& englishFlag() {
    static bool value = false;
    return value;
}

inline bool isEnglishCore() { return englishFlag(); }
inline void setEnglishCore(bool value) { englishFlag() = value; }

} // namespace fkgames
