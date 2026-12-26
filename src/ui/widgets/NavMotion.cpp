#include "ui/widgets/NavMotion.h"
#include "ui/Theme.h"

#include <cmath>
#include <QEvent>
#include <QLinearGradient>
#include <QMouseEvent>
#include <QPainter>
#include <QTimer>

namespace fkgames::ui {

namespace {

QColor themeAccent() {
    const auto* theme = findTheme(currentThemeId());
    return QColor(theme->accent);
}

int themeSpeed() {
    const auto id = currentThemeId();
    if (id == QLatin1String("velocity")) return 28;
    if (id == QLatin1String("quantum")) return 36;
    if (id == QLatin1String("phantom")) return 48;
    if (id == QLatin1String("nova")) return 42;
    if (id == QLatin1String("emerald")) return 52;
    return 60; // obsidian
}

} // namespace

NavMotionDelegate::NavMotionDelegate(QObject* parent)
    : QStyledItemDelegate(parent) {}

void NavMotionDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option,
                              const QModelIndex& index) const {
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    const bool selected = option.state & QStyle::State_Selected;
    const bool hovered = index.row() == hoverRow_ && !selected;
    QRect rect = option.rect.adjusted(8, 2, -8, -2);
    const QColor accent = themeAccent();

    if (selected) {
        painter->setPen(Qt::NoPen);
        painter->setBrush(accent);
        painter->drawRoundedRect(rect, 6, 6);
    } else if (hovered) {
        QColor fill = accent;
        fill.setAlpha(55 + int(40 * (0.5 + 0.5 * std::sin(phase_ * 6.28318))));
        painter->setPen(QPen(accent, 1.4));
        painter->setBrush(fill);
        painter->drawRoundedRect(rect, 6, 6);

        const qreal sweep = 0.15 + 0.7 * (0.5 + 0.5 * std::sin(phase_ * 6.28318));
        QLinearGradient glow(rect.left(), rect.center().y(), rect.right(), rect.center().y());
        QColor soft = accent;
        soft.setAlpha(0);
        QColor hot = accent;
        hot.setAlpha(140);
        glow.setColorAt(std::max(0.0, sweep - 0.18), soft);
        glow.setColorAt(sweep, hot);
        glow.setColorAt(std::min(1.0, sweep + 0.18), soft);
        painter->setPen(Qt::NoPen);
        painter->setBrush(glow);
        painter->drawRoundedRect(rect, 6, 6);
    }

    QStyleOptionViewItem textOpt = option;
    textOpt.rect = rect.adjusted(10, 0, -8, 0);
    textOpt.state &= ~QStyle::State_Selected;
    painter->setPen(selected ? QColor(findTheme(currentThemeId())->selectedText) : QColor(findTheme(currentThemeId())->text));
    QStyledItemDelegate::paint(painter, textOpt, index);
    painter->restore();
}

NavMotion::NavMotion(QListWidget* list, QObject* parent)
    : QObject(parent), list_(list) {
    delegate_ = new NavMotionDelegate(this);
    list_->setItemDelegate(delegate_);
    list_->setMouseTracking(true);
    list_->viewport()->setMouseTracking(true);
    list_->viewport()->installEventFilter(this);
    list_->installEventFilter(this);

    timer_ = new QTimer(this);
    timer_->setInterval(themeSpeed());
    connect(timer_, &QTimer::timeout, this, [this]() {
        phase_ += 0.04;
        if (phase_ > 1.0) phase_ -= 1.0;
        timer_->setInterval(themeSpeed());
        if (delegate_) {
            delegate_->setPhase(phase_);
            delegate_->setHoverRow(hoverRow_);
        }
        if (list_ && hoverRow_ >= 0)
            list_->viewport()->update();
    });
}

bool NavMotion::eventFilter(QObject* watched, QEvent* event) {
    if (!list_) return QObject::eventFilter(watched, event);
    if (event->type() == QEvent::MouseMove) {
        auto* mouse = static_cast<QMouseEvent*>(event);
        const QPoint pos = watched == list_->viewport() ? mouse->pos() : list_->viewport()->mapFrom(list_, mouse->pos());
        const int row = list_->indexAt(pos).row();
        if (row != hoverRow_) {
            hoverRow_ = row;
            delegate_->setHoverRow(hoverRow_);
            if (hoverRow_ >= 0 && !timer_->isActive()) timer_->start();
            if (hoverRow_ < 0) timer_->stop();
            list_->viewport()->update();
        }
    } else if (event->type() == QEvent::Leave) {
        hoverRow_ = -1;
        delegate_->setHoverRow(-1);
        timer_->stop();
        list_->viewport()->update();
    }
    return QObject::eventFilter(watched, event);
}

} // namespace fkgames::ui
