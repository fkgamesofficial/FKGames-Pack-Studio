#include "ui/pages/SecurityPage.h"

#include "ui/widgets/StatusBanner.h"

#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

namespace fkgames::ui {

SecurityPage::SecurityPage(QWidget* parent) : QWidget(parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 20);
    auto* title = new QLabel(QStringLiteral("Şifreleme ve Güvenlik"), this);
    title->setObjectName(QStringLiteral("PageTitle"));
    auto* sub = new QLabel(
        QStringLiteral("Paketlerin şifreleme ve koruma işlemlerini gerçekleştirin. Bu sürümde uygulanmadı."),
        this);
    sub->setObjectName(QStringLiteral("PageSubtitle"));
    sub->setWordWrap(true);
    root->addWidget(title);
    root->addWidget(sub);

    auto* pass = new QLineEdit(this);
    pass->setEchoMode(QLineEdit::Password);
    pass->setPlaceholderText(QStringLiteral("Ana parola (Aşama 6)"));
    pass->setEnabled(false);
    root->addWidget(pass);
    auto* unlock = new QPushButton(QStringLiteral("Deposu aç"), this);
    unlock->setEnabled(false);
    unlock->setToolTip(QStringLiteral("AES-256-GCM uygulanmadı. Buton kapalı."));
    root->addWidget(unlock, 0, Qt::AlignLeft);
    root->addStretch();
}

} // namespace fkgames::ui
