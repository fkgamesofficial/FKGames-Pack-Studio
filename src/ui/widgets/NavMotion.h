#pragma once

#include <QColor>
#include <QListWidget>
#include <QObject>
#include <QStyledItemDelegate>

class QTimer;

namespace fkgames::ui {

class NavMotionDelegate : public QStyledItemDelegate {
public:
    explicit NavMotionDelegate(QObject* parent = nullptr);
    void setHoverRow(int row) { hoverRow_ = row; }
    void setPhase(qreal phase) { phase_ = phase; }
    void paint(QPainter* painter, const QStyleOptionViewItem& option,
               const QModelIndex& index) const override;
    QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const override;

private:
    int hoverRow_ = -1;
    qreal phase_ = 0;
};

class NavMotion : public QObject {
    Q_OBJECT
public:
    explicit NavMotion(QListWidget* list, QObject* parent = nullptr);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    QListWidget* list_ = nullptr;
    NavMotionDelegate* delegate_ = nullptr;
    QTimer* timer_ = nullptr;
    int hoverRow_ = -1;
    qreal phase_ = 0;
};

} // namespace fkgames::ui
