#include "database.h"

#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QStringList>
#include <QList>
#include <QDebug>
#include <utility>

bool Database::open(const QString &fileName)
{
    // Подключаем драйвер SQLite и указываем файл базы данных.
    QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE");
    db.setDatabaseName(fileName);
    if (!db.open()) {
        qDebug() << "Не удалось открыть БД:" << db.lastError().text();
        return false;
    }

    QSqlQuery query;   // запрос использует подключение, созданное выше

    // Таблица фигур
    bool ok = query.exec(
        "CREATE TABLE IF NOT EXISTS shapes ("
        " id INTEGER PRIMARY KEY AUTOINCREMENT,"   // номер фигуры, выдаётся автоматически
        " type TEXT NOT NULL,"                     // тип: Эллипс / Прямоугольник / Многоугольник
        " width INTEGER,"
        " height INTEGER,"
        " links TEXT DEFAULT '',"                  // например "2, 5"
        " total INTEGER DEFAULT 0)");              // количество фигур такого же типа

    // Таблица связей: одна строка = одна линия между фигурами a и b
    ok = ok && query.exec(
        "CREATE TABLE IF NOT EXISTS links ("
        " id INTEGER PRIMARY KEY AUTOINCREMENT,"
        " a INTEGER NOT NULL,"
        " b INTEGER NOT NULL)");

    if (!ok)
        qDebug() << "Ошибка создания таблиц:" << query.lastError().text();
    return ok;
}

int Database::addShape(const QString &type, int width, int height)
{
    QSqlQuery query;
    query.prepare("INSERT INTO shapes (type, width, height) VALUES (?, ?, ?)");
    query.addBindValue(type);      // первый знак ?
    query.addBindValue(width);     // второй знак ?
    query.addBindValue(height);    // третий знак ?
    if (!query.exec()) {
        qDebug() << "Ошибка добавления:" << query.lastError().text();
        return -1;
    }
    int id = query.lastInsertId().toInt();   // какой id выдала база
    updateDerivedColumns();
    return id;
}

void Database::deleteShape(int id)
{
    QSqlQuery query;

    // 1) сначала удаляем все связи, в которых участвует эта фигура
    query.prepare("DELETE FROM links WHERE a = ? OR b = ?");
    query.addBindValue(id);
    query.addBindValue(id);
    query.exec();

    // 2) потом саму фигуру
    query.prepare("DELETE FROM shapes WHERE id = ?");
    query.addBindValue(id);
    query.exec();

    updateDerivedColumns();
}

bool Database::addLink(int a, int b)
{
    if (a == b)
        return false;              // саму с собой фигуру не связываем
    if (a > b)
        std::swap(a, b);           // связь 3-5 и 5-3 - одно и то же, храним как 3-5

    QSqlQuery query;
    query.prepare("SELECT COUNT(*) FROM links WHERE a = ? AND b = ?");
    query.addBindValue(a);
    query.addBindValue(b);
    query.exec();
    query.next();
    if (query.value(0).toInt() > 0)
        return false;              // такая связь уже есть

    query.finish();
    query.prepare("INSERT INTO links (a, b) VALUES (?, ?)");
    query.addBindValue(a);
    query.addBindValue(b);
    if (!query.exec())
        return false;

    updateDerivedColumns();
    return true;
}

void Database::updateDerivedColumns()
{
    QSqlQuery query;

    // Столбец total: для каждой фигуры считаем, сколько всего фигур её типа
    query.exec("UPDATE shapes SET total = "
               "(SELECT COUNT(*) FROM shapes AS s WHERE s.type = shapes.type)");

    // Столбец links: для каждой фигуры собираем номера связанных фигур в строку "2, 5"
    QList<int> ids;
    query.exec("SELECT id FROM shapes");
    while (query.next())
        ids.append(query.value(0).toInt());

    for (int id : ids) {
        QSqlQuery linkQuery;
        linkQuery.prepare("SELECT b FROM links WHERE a = ? "
                          "UNION SELECT a FROM links WHERE b = ? ORDER BY 1");
        linkQuery.addBindValue(id);
        linkQuery.addBindValue(id);
        linkQuery.exec();

        QStringList neighbours;
        while (linkQuery.next())
            neighbours << linkQuery.value(0).toString();

        QSqlQuery update;
        update.prepare("UPDATE shapes SET links = ? WHERE id = ?");
        update.addBindValue(neighbours.join(", "));
        update.addBindValue(id);
        update.exec();
    }
}
