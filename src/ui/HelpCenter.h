#pragma once

#include <QDialog>

class QListWidget;
class QTextBrowser;

namespace fkgames {

class HelpCenter : public QDialog {
    Q_OBJECT
public:
    enum Section {
        Welcome = 0,
        Unpack,
        Extract,
        Create,
        Edit,
        Security,
        Settings
    };

    // Old names kept so existing call sites compile.
    static constexpr Section Guide = Welcome;
    static constexpr Section Formats = Unpack;
    static constexpr Section Troubleshoot = Settings;
    static constexpr Section BugReport = Settings;
    static constexpr Section Updates = Settings;
    static constexpr Section About = Welcome;

    explicit HelpCenter(Section section = Welcome, QWidget* parent = nullptr);

private:
    void showSection(int index);
    QString titleFor(int index) const;
    QString bodyFor(int index) const;

    QListWidget* list_ = nullptr;
    QTextBrowser* body_ = nullptr;
};

} // namespace fkgames
