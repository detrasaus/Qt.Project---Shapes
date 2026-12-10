#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QMap>
#include <QList>
#include "database.h"

class QGraphicsScene;
class QGraphicsView;
class QGraphicsItem;
class QGraphicsLineItem;
class QSqlTableModel;
class QTableView;
class QComboBox;
class QSpinBox;
class QLineEdit;

// Одна связь на сцене: между фигурами с номерами a и b рисуется линия line
struct Link
{
    int a;
    int b;
    QGraphicsLineItem *line;
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:                 // слоты - функции, которые вызываются при нажатии кнопок
    void onAddShape();         // кнопка "Добавить фигуру"
    void onAddLink();          // кнопка "Связать выбранные"
    void onDeleteShape();      // кнопка "Удалить выбранную фигуру"
    void onApplyFilter();      // кнопка "Применить" фильтр
    void onResetFilter();      // кнопка "Сбросить" фильтр
    void updateLines();        // перерисовать линии связей (при перемещении фигур)

private:
    void buildUi();                                                   // создаёт все кнопки и окна
    void loadFromDatabase();                                          // при запуске: достать фигуры из БД на сцену
    void createShapeItem(int id, const QString &type, int w, int h);  // нарисовать фигуру на сцене
    void createLinkItem(int a, int b);                                // нарисовать линию на сцене
    void removeShapeFromScene(int id);                                // убрать фигуру и её линии со сцены

    Database db;                                // работа с базой данных

    QGraphicsScene *scene;                      // сцена (холст)
    QGraphicsView *view;                        // виджет, который показывает сцену
    QSqlTableModel *model;                      // модель: связывает таблицу БД и QTableView
    QTableView *table;                          // таблица на экране

    QComboBox *typeCombo;                       // выбор типа новой фигуры
    QSpinBox *widthSpin;                        // ширина новой фигуры
    QSpinBox *heightSpin;                       // высота новой фигуры

    QLineEdit *idFilterEdit;                    // фильтр: номера фигур
    QComboBox *typeFilterCombo;                 // фильтр: тип
    QSpinBox *countFilterSpin;                  // фильтр: количество

    QMap<int, QGraphicsItem*> shapeItems;       // номер фигуры -> её рисунок на сцене
    QList<Link> links;                          // все линии на сцене
};

#endif // MAINWINDOW_H
