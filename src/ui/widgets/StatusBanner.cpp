#include "ui/widgets/StatusBanner.h"

#include <QHBoxLayout>
#include <QLabel>

namespace fkgames::ui {

StatusBanner::StatusBanner(QWidget* parent) : QFrame(parent) {
    setObjectName(QStringLiteral("BannerFrame"));
    auto* lay = new QHBoxLayout(this);
    label_ = new QLabel(this);
    label_->setObjectName(QStringLiteral("BannerText"));
    label_->setWordWrap(true);
    lay->addWidget(label_);
    setText(QStringLiteral(
        "Type 2 EIX/EPK desteği aktif. "
        ".fkgames ve şifreleme henüz uygulanmadı."));
}

void StatusBanner::setText(const QString& text) {
    label_->setText(text);
}

} // namespace fkgames::ui
