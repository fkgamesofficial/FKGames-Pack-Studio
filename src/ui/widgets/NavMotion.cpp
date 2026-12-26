#include "ui/widgets/NavMotion.h"
#include "ui/Theme.h"

#include <QEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QTimer>

namespace fkgames::ui {

NavMotionDelegate::NavMotionDelegate(QObject* parent)
    : QStyledItemDelegate(parent) {}

void NavMotionDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option,
                              const QModelIndex& index) const {
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    const auto* theme = findTheme(currentThemeId());
    const bool selected = option.state & QStyle::State_Selected;
    const bool hovered = index.row() == hoverRow_ && !selected;
    const QRect row = option.rect.adjusted(10, 3, -10, -3);
    const QColor accent(theme->accent);
    const QColor text(theme->text);
    const QColor muted(theme->muted);
    const QColor selectedText(theme->selectedText);

    if (selected) {
        painter->setPen(Qt::NoPen);
        painter->setBrush(accent);
        painter->drawRoundedRect(row, 8, 8);
    } else if (hovered) {
        QColor wash = accent;
        wash.setAlpha(36);
        painter->setPen(QPen(accent, 1));
        painter->setBrush(wash);
        painter->drawRoundedRect(row, 8, 8);
    }

    const QIcon icon = qvariant_cast<QIcon>(index.data(Qt::DecorationRole));
    const QRect iconRect(row.left() + 12, row.center().y() - 8, 16, 16);
    if (!icon.isNull()) {
        const QIcon::Mode mode = selected ? QIcon::Selected : QIcon::Normal;
        icon.paint(painter, iconRect, Qt::AlignCenter, mode, QIcon::On);
    }

    painter->setPen(selected ? selectedText : (hovered ? text : muted));
    QFont font = option.font;
    font.setWeight(selected ? QFont::DemiBold : QFont::Normal);
    painter->setFont(font);
    const QRect textRect = row.adjusted(36, 0, -10, 0);
    painter->drawText(textRect, Qt::AlignVCenter | Qt::AlignLeft, index.data(Qt::DisplayRole).toString());
    painter->restore();
}

QSize NavMotionDelegate::sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const {
    Q_UNUSED(index);
    return QSize(option.rect.width(), 38);
}

NavMotion::NavMotion(QListWidget* list, QObject* parent)
    : QObject(parent), list_(list) {
    delegate_ = new NavMotionDelegate(this);
    list_->setItemDelegate(delegate_);
    list_->setMouseTracking(true);
    list_->viewport()->setMouseTracking(true);
    list_->viewport()->installEventFilter(this);
    list_->installEventFilter(this);
    list_->setUniformItemSizes(true);
    list_->setSpacing(2);
    timer_ = new QTimer(this);
    timer_->setInterval(40);
    connect(timer_, &QTimer::timeout, this, [this]() {
        phase_ += 0.03;
        if (phase_ > 1.0) phase_ -= 1.0;
        if (delegate_) delegate_->setPhase(phase_);
        if (list_ && hoverRow_ >= 0) list_->viewport()->update();
    });
}

bool NavMotion::eventFilter(QObject* watched, QEvent* event) {
    if (!list_) return QObject::eventFilter(watched, event);
    if (event->type() == QEvent::MouseMove) {
        auto* mouse = static_cast<QMouseEvent*>(event);
        const QPoint pos = watched == list_->viewport()
            ? mouse->pos()
            : list_->viewport()->mapFrom(list_, mouse->pos());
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
