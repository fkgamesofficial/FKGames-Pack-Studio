#include "ui/pages/LogPage.h"

#include "util/Logger.h"

#include <QFileDialog>
#include <QFile>
#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

namespace fkgames::ui {

LogPage::LogPage(QWidget* parent) : QWidget(parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 20);
    auto* title = new QLabel(QStringLiteral("İşlem Kayıtları"), this);
    title->setObjectName(QStringLiteral("PageTitle"));
    root->addWidget(title);
    auto* sub = new QLabel(QStringLiteral("Gerçekleştirilen işlemleri, uyarıları ve hata kayıtlarını görüntüleyin."), this);
    sub->setObjectName(QStringLiteral("PageSubtitle"));
    sub->setWordWrap(true);
    root->addWidget(sub);

    text_ = new QPlainTextEdit(this);
    text_->setReadOnly(true);
    root->addWidget(text_, 1);

    auto* row = new QHBoxLayout();
    auto* clear = new QPushButton(QStringLiteral("Temizle"), this);
    clear->setObjectName(QStringLiteral("SecondaryButton"));
    auto* exp = new QPushButton(QStringLiteral("Dışa aktar"), this);
    exp->setObjectName(QStringLiteral("SecondaryButton"));
    row->addWidget(clear);
    row->addWidget(exp);
    row->addStretch();
    root->addLayout(row);
    connect(clear, &QPushButton::clicked, this, [this]() {
        Logger::clearHistory();
        text_->clear();
    });
    connect(exp, &QPushButton::clicked, this, [this]() {
        const auto path = QFileDialog::getSaveFileName(
            this, QStringLiteral("Kayıtları kaydet"), QString(),
            QStringLiteral("Metin (*.txt)"));
        if (path.isEmpty()) return;
        QFile out(path);
        if (!out.open(QIODevice::WriteOnly | QIODevice::Truncate)) return;
        out.write(text_->toPlainText().toUtf8());
    });

    Logger::addSink([this](const LogEntry& e) {
        const char* lvl = "INFO";
        switch (e.level) {
        case LogLevel::Debug:
            lvl = "DEBUG";
            break;
        case LogLevel::Warning:
            lvl = "UYARI";
            break;
        case LogLevel::Error:
            lvl = "HATA";
            break;
        default:
            break;
        }
        appendLine(QStringLiteral("[%1] %2 %3")
                       .arg(QString::fromStdString(e.timestamp),
                            QString::fromUtf8(lvl),
                            QString::fromStdString(e.message)));
    });

    reloadFromLogger();
}

void LogPage::appendLine(const QString& line) {
    text_->appendPlainText(line);
}

void LogPage::reloadFromLogger() {
    text_->clear();
    for (const auto& e : Logger::snapshot()) {
        appendLine(QStringLiteral("[%1] %2")
                       .arg(QString::fromStdString(e.timestamp),
                            QString::fromStdString(e.message)));
    }
}

} // namespace fkgames::ui
