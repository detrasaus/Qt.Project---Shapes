#include "shapedelegate.h"
#include "database.h"

#include <QApplication>
#include <QPainter>
#include <QPolygon>
#include <QStyle>

ShapeDelegate::ShapeDelegate(QObject *parent)
    : QStyledItemDelegate(parent)
{
}

void ShapeDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option,
                          const QModelIndex &index) const
{
    // 1) Рисуем фон ячейки (в том числе синюю подсветку выбранной строки), но без текста.
    QStyleOptionViewItem opt = option;
    initStyleOption(&opt, index);
    opt.text.clear();
    QStyle *style = opt.widget ? opt.widget->style() : QApplication::style();
    style->drawControl(QStyle::CE_ItemViewItem, &opt, painter, opt.widget);

    // 2) Узнаём данные: число фигур этого типа (из самой ячейки) и тип (из соседней ячейки той же строки)
    int total = index.data().toInt();
    QString type = index.model()->index(index.row(), COL_TYPE).data().toString();

    // 3) Правило из задания: 1-3 -> одна фигурка, 4-10 -> две, больше 10 -> три
    int count = 0;
    if (total >= 1 && total <= 3)
        count = 1;
    else if (total >= 4 && total <= 10)
        count = 2;
    else if (total > 10)
        count = 3;

    // 4) Рисуем фигурки слева направо
    const int size = 20;   // размер одной фигурки в пикселях
    const int gap = 6;     // расстояние между фигурками
    int x = option.rect.left() + 6;
    int y = option.rect.center().y() - size / 2;

    painter->save();                                  // запоминаем настройки кисти
    painter->setRenderHint(QPainter::Antialiasing);   // сглаживание линий
    painter->setPen(Qt::black);
    painter->setBrush(QColor(173, 216, 230));

    for (int i = 0; i < count; ++i) {
        QRect r(x + i * (size + gap), y, size, size);

        if (type == TYPE_ELLIPSE) {
            painter->drawEllipse(r);
        } else if (type == TYPE_RECT) {
            painter->drawRect(r);
        } else {
            QPolygon hexagon;   // шестиугольник
            hexagon << QPoint(r.left() + size / 4,     r.top())
                    << QPoint(r.left() + size * 3 / 4, r.top())
                    << QPoint(r.right(),               r.center().y())
                    << QPoint(r.left() + size * 3 / 4, r.bottom())
                    << QPoint(r.left() + size / 4,     r.bottom())
                    << QPoint(r.left(),                r.center().y());
            painter->drawPolygon(hexagon);
        }
    }

    // Само число рядом в скобках (для проверки; строку можно удалить)
    QRect textRect(x + count * (size + gap) + 4, option.rect.top(), 50, option.rect.height());
    painter->drawText(textRect, Qt::AlignVCenter, QString("(%1)").arg(total));

    painter->restore();   // возвращаем настройки кисти
}

QSize ShapeDelegate::sizeHint(const QStyleOptionViewItem &, const QModelIndex &) const
{
    return QSize(130, 30);   // желаемый размер ячейки
}
