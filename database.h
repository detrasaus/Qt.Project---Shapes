#ifndef DATABASE_H
#define DATABASE_H

#include <QString>

// Названия типов фигур. Они записываются в базу данных и используются везде в программе,
// поэтому вынесены в одно место: поменяете здесь - поменяется везде.
static const QString TYPE_ELLIPSE = QStringLiteral("Эллипс");
static const QString TYPE_RECT    = QStringLiteral("Прямоугольник");
static const QString TYPE_POLYGON = QStringLiteral("Многоугольник");

// Номера столбцов таблицы shapes (в том же порядке, как в CREATE TABLE в database.cpp)
enum Column {
    COL_ID = 0,   // идентификатор фигуры
    COL_TYPE,     // тип фигуры
    COL_WIDTH,    // ширина
    COL_HEIGHT,   // высота
    COL_LINKS,    // номера фигур, с которыми связана данная
    COL_TOTAL     // сколько всего фигур такого типа
};

// Небольшой класс-обёртка: вся работа с SQL собрана здесь,
// чтобы в окне программы не было запросов.
class Database
{
public:
    bool open(const QString &fileName);                              // открыть (или создать) файл БД
    int  addShape(const QString &type, int width, int height);       // добавить фигуру, вернуть её id
    void deleteShape(int id);                                        // удалить фигуру и все её связи
    bool addLink(int a, int b);                                      // добавить связь a-b

private:
    void updateDerivedColumns();   // пересчитать столбцы "links" и "total"
};

#endif // DATABASE_H
