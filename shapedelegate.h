#ifndef SHAPEDELEGATE_H
#define SHAPEDELEGATE_H

#include <QStyledItemDelegate>

// Делегат - это "художник" ячейки таблицы. Обычно ячейка просто пишет текст,
// а наш делегат вместо числа рисует 1, 2 или 3 фигурки.
class ShapeDelegate : public QStyledItemDelegate
{
public:
    explicit ShapeDelegate(QObject *parent = nullptr);

    void paint(QPainter *painter, const QStyleOptionViewItem &option,
               const QModelIndex &index) const override;
    QSize sizeHint(const QStyleOptionViewItem &option,
                   const QModelIndex &index) const override;
};

#endif // SHAPEDELEGATE_H
