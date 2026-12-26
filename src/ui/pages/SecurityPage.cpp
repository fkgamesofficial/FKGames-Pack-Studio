#include "ui/I18n.h"
#include "ui/Messages.h"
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


void SecurityPage::retranslate() {
    if (auto* title = findChild<QLabel*>(QStringLiteral("PageTitle")))
        title->setText(tr2("Şifreleme", "Encryption"));
    if (auto* sub = findChild<QLabel*>(QStringLiteral("PageSubtitle")))
        sub->setText(tr2("Şifreleme uygulanmadı. AES kullanılamaz.",
                         "Encryption is not implemented. AES is not available."));
    const auto buttons = findChildren<QPushButton*>();
    if (!buttons.isEmpty()) buttons.first()->setText(tr2("Deposu aç", "Unlock vault"));
    const auto edits = findChildren<QLineEdit*>();
    if (!edits.isEmpty()) edits.first()->setPlaceholderText(tr2("Ana parola (uygulanmadı)", "Master password (not implemented)"));
}

