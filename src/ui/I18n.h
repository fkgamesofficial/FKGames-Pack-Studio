#pragma once
#include <QString>
#include <QSettings>
#include <QHash>

namespace fkgames::ui {

inline bool isEnglish() {
    QSettings s(QStringLiteral("FKGames"), QStringLiteral("PackStudio"));
    return s.value(QStringLiteral("language")).toString() == QStringLiteral("en");
}

inline QString tr2(const char* tr, const char* en) {
    return isEnglish() ? QString::fromUtf8(en) : QString::fromUtf8(tr);
}

// Common UI strings. Call at display time so language is current.
inline QString tSelect() { return tr2("Seç...", "Browse..."); }
inline QString tCancel() { return tr2("İptal", "Cancel"); }
inline QString tReady() { return tr2("Hazır", "Ready"); }
inline QString tYes() { return tr2("Evet", "Yes"); }
inline QString tNo() { return tr2("Hayır", "No"); }
inline QString tOverwrite() { return tr2("Üzerine yaz", "Overwrite"); }
inline QString tContinue() { return tr2("Devam etmek istiyor musunuz?", "Do you want to continue?"); }
inline QString tProjectName() { return tr2("Proje Adı", "Project name"); }

} // namespace fkgames::ui
