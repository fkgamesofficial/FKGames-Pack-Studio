#pragma once

#include <QDialog>

namespace fkgames {

class HelpCenter : public QDialog {
    Q_OBJECT
public:
    enum Section {
        Guide = 0,
        Formats,
        Security,
        Troubleshoot,
        BugReport,
        Updates,
        About
    };

    explicit HelpCenter(Section section, QWidget* parent = nullptr);

private:
    void build(Section section);
    QString sectionTitle(Section section) const;
    QString sectionBody(Section section) const;
};

} // namespace fkgames
