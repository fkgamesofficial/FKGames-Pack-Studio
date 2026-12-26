#include "ui/widgets/SplashScreen.h"
#include "ui/I18n.h"

#include <QApplication>
#include <QIcon>
#include <QLabel>
#include <QProgressBar>
#include <QScreen>
#include <QVBoxLayout>

namespace fkgames::ui {

SplashScreen::SplashScreen(QWidget* parent) : QWidget(parent) {
    setWindowFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
    setAttribute(Qt::WA_TranslucentBackground, false);
    setFixedSize(520, 340);
    setStyleSheet(QStringLiteral(
        "background-color:#0b1018; color:#e8eef6;"));

    auto* lay = new QVBoxLayout(this);
    lay->setContentsMargins(36, 28, 36, 28);
    lay->setSpacing(10);

    auto* logo = new QLabel(this);
    logo->setPixmap(QIcon(QStringLiteral(":/brand/logo-256.png")).pixmap(128, 128));
    logo->setAlignment(Qt::AlignCenter);
    lay->addWidget(logo);

    auto* title = new QLabel(QStringLiteral("FKGames Pack Studio"), this);
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet(QStringLiteral("font-size:22px; font-weight:600; color:#f2f6fb;"));
    lay->addWidget(title);

    status_ = new QLabel(tr2("FKGames Pack Studio başlatılıyor...", "FKGames Pack Studio is starting..."), this);
    status_->setAlignment(Qt::AlignCenter);
    status_->setStyleSheet(QStringLiteral("color:#9eb0c6;"));
    lay->addWidget(status_);

    bar_ = new QProgressBar(this);
    bar_->setRange(0, 100);
    bar_->setValue(0);
    bar_->setTextVisible(false);
    bar_->setFixedHeight(8);
    lay->addWidget(bar_);

    if (auto* screen = QApplication::primaryScreen()) {
        const auto geo = screen->availableGeometry();
        move(geo.center() - rect().center());
    }
}

void SplashScreen::setStage(int percent, const QString& text) {
    if (percent < bar_->value()) percent = bar_->value();
    bar_->setValue(percent);
    status_->setText(text);
    QApplication::processEvents();
}

} // namespace fkgames::ui
