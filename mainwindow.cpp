#include "mainwindow.h"
#include "shapedelegate.h"

#include <QCoreApplication>
#include <QFormLayout>
#include <QGraphicsEllipseItem>
#include <QGraphicsLineItem>
#include <QGraphicsPolygonItem>
#include <QGraphicsRectItem>
#include <QGraphicsScene>
#include <QGraphicsSimpleTextItem>
#include <QGraphicsView>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QRandomGenerator>
#include <QComboBox>
#include <QSpinBox>
#include <QSqlQuery>
#include <QSqlTableModel>
#include <QTableView>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("Фигуры и связи");
    resize(1150, 700);

    // Файл БД лежит рядом с .exe программы
    QString dbPath = QCoreApplication::applicationDirPath() + "/shapes.db";
    if (!db.open(dbPath))
        QMessageBox::critical(this, "Ошибка", "Не удалось открыть базу данных");

    buildUi();
    loadFromDatabase();
}

// ---------------------------------------------------------------------------
// Создание интерфейса
// ---------------------------------------------------------------------------
void MainWindow::buildUi()
{
    // ===== Слева: сцена =====
    scene = new QGraphicsScene(this);
    scene->setSceneRect(0, 0, 700, 600);
    view = new QGraphicsView(scene);
    view->setRenderHint(QPainter::Antialiasing);
    // Когда на сцене что-то изменилось (например, фигуру передвинули) - пересчитать линии
    connect(scene, &QGraphicsScene::changed, this, &MainWindow::updateLines);

    // ===== Справа, блок 1: новая фигура =====
    typeCombo = new QComboBox;
    typeCombo->addItems({TYPE_ELLIPSE, TYPE_RECT, TYPE_POLYGON});
    widthSpin = new QSpinBox;
    widthSpin->setRange(20, 300);
    widthSpin->setValue(100);
    heightSpin = new QSpinBox;
    heightSpin->setRange(20, 300);
    heightSpin->setValue(60);
    auto *addButton = new QPushButton("Добавить фигуру");
    connect(addButton, &QPushButton::clicked, this, &MainWindow::onAddShape);

    auto *addBox = new QGroupBox("Новая фигура");
    auto *addForm = new QFormLayout(addBox);
    addForm->addRow("Тип:", typeCombo);
    addForm->addRow("Ширина:", widthSpin);
    addForm->addRow("Высота:", heightSpin);
    addForm->addRow(addButton);

    // ===== Блок 2: связи =====
    auto *linkButton = new QPushButton("Связать две выбранные фигуры");
    connect(linkButton, &QPushButton::clicked, this, &MainWindow::onAddLink);
    auto *linkHint = new QLabel("Выделите две фигуры на сцене\n(зажмите Ctrl и щёлкайте мышью)");
    auto *linkBox = new QGroupBox("Связи");
    auto *linkLayout = new QVBoxLayout(linkBox);
    linkLayout->addWidget(linkHint);
    linkLayout->addWidget(linkButton);

    // ===== Блок 3: фильтр =====
    idFilterEdit = new QLineEdit;
    idFilterEdit->setPlaceholderText("например: 1, 3, 5");
    typeFilterCombo = new QComboBox;
    typeFilterCombo->addItems({"Все", TYPE_ELLIPSE, TYPE_RECT, TYPE_POLYGON});
    countFilterSpin = new QSpinBox;
    countFilterSpin->setRange(0, 1000);
    countFilterSpin->setSpecialValueText("любое");   // вместо 0 покажет слово "любое"
    auto *applyButton = new QPushButton("Применить");
    auto *resetButton = new QPushButton("Сбросить");
    connect(applyButton, &QPushButton::clicked, this, &MainWindow::onApplyFilter);
    connect(resetButton, &QPushButton::clicked, this, &MainWindow::onResetFilter);

    auto *filterBox = new QGroupBox("Фильтр таблицы");
    auto *filterForm = new QFormLayout(filterBox);
    filterForm->addRow("Номера фигур:", idFilterEdit);
    filterForm->addRow("Тип:", typeFilterCombo);
    filterForm->addRow("Количество не менее:", countFilterSpin);
    auto *filterButtons = new QHBoxLayout;
    filterButtons->addWidget(applyButton);
    filterButtons->addWidget(resetButton);
    filterForm->addRow(filterButtons);

    // ===== Таблица + модель =====
    model = new QSqlTableModel(this);          // модель берёт данные из БД
    model->setTable("shapes");                 // ... из таблицы shapes
    model->setHeaderData(COL_ID,     Qt::Horizontal, "№");
    model->setHeaderData(COL_TYPE,   Qt::Horizontal, "Тип");
    model->setHeaderData(COL_WIDTH,  Qt::Horizontal, "Ширина");
    model->setHeaderData(COL_HEIGHT, Qt::Horizontal, "Высота");
    model->setHeaderData(COL_LINKS,  Qt::Horizontal, "Связана с №");
    model->setHeaderData(COL_TOTAL,  Qt::Horizontal, "Фигур такого типа");
    model->select();                           // загрузить данные

    table = new QTableView;
    table->setModel(model);                    // показать модель в таблице
    table->setSelectionBehavior(QAbstractItemView::SelectRows);      // выделяется вся строка
    table->setSelectionMode(QAbstractItemView::SingleSelection);     // только одна строка
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);       // руками в таблице не правим
    table->verticalHeader()->setDefaultSectionSize(30);
    table->horizontalHeader()->setStretchLastSection(true);
    table->setColumnWidth(COL_TYPE, 110);
    table->setColumnWidth(COL_LINKS, 90);
    // Подключаем делегат к столбцу "количество" - он нарисует фигурки вместо числа
    table->setItemDelegateForColumn(COL_TOTAL, new ShapeDelegate(table));

    auto *deleteButton = new QPushButton("Удалить выбранную фигуру");
    connect(deleteButton, &QPushButton::clicked, this, &MainWindow::onDeleteShape);

    // ===== Раскладка всего окна =====
    auto *rightLayout = new QVBoxLayout;
    rightLayout->addWidget(addBox);
    rightLayout->addWidget(linkBox);
    rightLayout->addWidget(filterBox);
    rightLayout->addWidget(table, 1);          // 1 = таблица забирает всё свободное место
    rightLayout->addWidget(deleteButton);

    auto *mainLayout = new QHBoxLayout;
    mainLayout->addWidget(view, 3);            // сцена слева (шире)
    mainLayout->addLayout(rightLayout, 2);     // панель справа

    auto *central = new QWidget;
    central->setLayout(mainLayout);
    setCentralWidget(central);
}

// ---------------------------------------------------------------------------
// При запуске программы восстанавливаем сцену из базы данных
// ---------------------------------------------------------------------------
void MainWindow::loadFromDatabase()
{
    QSqlQuery shapesQuery("SELECT id, type, width, height FROM shapes");
    while (shapesQuery.next()) {
        createShapeItem(shapesQuery.value(0).toInt(),
                        shapesQuery.value(1).toString(),
                        shapesQuery.value(2).toInt(),
                        shapesQuery.value(3).toInt());
    }

    QSqlQuery linksQuery("SELECT a, b FROM links");
    while (linksQuery.next())
        createLinkItem(linksQuery.value(0).toInt(), linksQuery.value(1).toInt());
}

// ---------------------------------------------------------------------------
// Рисование на сцене
// ---------------------------------------------------------------------------
void MainWindow::createShapeItem(int id, const QString &type, int w, int h)
{
    QPen pen(Qt::black);
    QBrush brush(QColor(173, 216, 230));
    QGraphicsItem *item = nullptr;

    if (type == TYPE_ELLIPSE) {
        item = scene->addEllipse(0, 0, w, h, pen, brush);
    } else if (type == TYPE_RECT) {
        item = scene->addRect(0, 0, w, h, pen, brush);
    } else {
        QPolygonF hexagon;   // шестиугольник, вписанный в прямоугольник w x h
        hexagon << QPointF(w * 0.25, 0) << QPointF(w * 0.75, 0)
                << QPointF(w, h * 0.5)
                << QPointF(w * 0.75, h) << QPointF(w * 0.25, h)
                << QPointF(0, h * 0.5);
        item = scene->addPolygon(hexagon, pen, brush);
    }

    // Фигуру можно двигать мышью и выделять
    item->setFlags(QGraphicsItem::ItemIsMovable | QGraphicsItem::ItemIsSelectable);
    // Случайное место на сцене
    item->setPos(QRandomGenerator::global()->bounded(20, 400),
                 QRandomGenerator::global()->bounded(20, 400));
    // Запоминаем в фигуре её номер из БД (ячейка данных №0)
    item->setData(0, id);

    // Подпись с номером в центре фигуры (дочерний элемент - двигается вместе с фигурой)
    auto *label = new QGraphicsSimpleTextItem(QString::number(id), item);
    label->setPos(w / 2.0 - 5, h / 2.0 - 9);
    label->setAcceptedMouseButtons(Qt::NoButton);   // подпись не перехватывает щелчки мыши

    shapeItems.insert(id, item);
}

void MainWindow::createLinkItem(int a, int b)
{
    QGraphicsLineItem *line = scene->addLine(0, 0, 0, 0, QPen(Qt::darkRed, 2));
    line->setZValue(-1);   // линия рисуется под фигурами
    links.append({a, b, line});
    updateLines();         // сразу поставить линию на место
}

// Линия всегда идёт от центра одной фигуры до центра другой
void MainWindow::updateLines()
{
    for (const Link &link : links) {
        QGraphicsItem *itemA = shapeItems.value(link.a);
        QGraphicsItem *itemB = shapeItems.value(link.b);
        if (!itemA || !itemB)
            continue;

        QLineF newLine(itemA->sceneBoundingRect().center(),
                       itemB->sceneBoundingRect().center());
        if (link.line->line() != newLine)   // меняем только если что-то сдвинулось
            link.line->setLine(newLine);
    }
}

void MainWindow::removeShapeFromScene(int id)
{
    // Сначала убираем все линии, которые касаются этой фигуры
    for (int i = links.size() - 1; i >= 0; --i) {
        if (links[i].a == id || links[i].b == id) {
            scene->removeItem(links[i].line);
            delete links[i].line;
            links.removeAt(i);
        }
    }
    // Потом саму фигуру
    QGraphicsItem *item = shapeItems.take(id);
    if (item) {
        scene->removeItem(item);
        delete item;
    }
}

// ---------------------------------------------------------------------------
// Обработчики кнопок
// ---------------------------------------------------------------------------
void MainWindow::onAddShape()
{
    QString type = typeCombo->currentText();
    int w = widthSpin->value();
    int h = heightSpin->value();

    int id = db.addShape(type, w, h);   // 1) записали в БД, получили номер
    if (id < 0)
        return;
    createShapeItem(id, type, w, h);    // 2) нарисовали на сцене
    model->select();                    // 3) обновили таблицу
}

void MainWindow::onAddLink()
{
    QList<QGraphicsItem*> selected = scene->selectedItems();
    if (selected.size() != 2) {
        QMessageBox::information(this, "Связь",
                                 "Выделите ровно две фигуры (Ctrl + щелчок мышью).");
        return;
    }

    int a = selected[0]->data(0).toInt();
    int b = selected[1]->data(0).toInt();

    if (!db.addLink(a, b)) {
        QMessageBox::information(this, "Связь", "Эти фигуры уже связаны.");
        return;
    }
    createLinkItem(a, b);
    model->select();
}

void MainWindow::onDeleteShape()
{
    QModelIndexList rows = table->selectionModel()->selectedRows();
    if (rows.isEmpty()) {
        QMessageBox::information(this, "Удаление", "Выберите строку в таблице.");
        return;
    }

    // Номер фигуры лежит в первом столбце выбранной строки
    int id = model->data(model->index(rows.first().row(), COL_ID)).toInt();

    db.deleteShape(id);          // удалить из БД (вместе со связями)
    removeShapeFromScene(id);    // удалить со сцены (вместе с линиями)
    model->select();             // обновить таблицу
}

void MainWindow::onApplyFilter()
{
    QStringList conditions;   // условия, которые потом склеим через AND

    // 1) Номера фигур: "1, 3, 5" -> id IN (1,3,5)
    QString idText = idFilterEdit->text().trimmed();
    if (!idText.isEmpty()) {
        QStringList ids;
        const QStringList parts = idText.split(",", Qt::SkipEmptyParts);
        for (const QString &part : parts) {
            bool ok = false;
            int n = part.trimmed().toInt(&ok);
            if (ok)
                ids << QString::number(n);
        }
        if (ids.isEmpty())
            conditions << "1 = 0";                               // ввели что-то неправильное - покажем пусто
        else
            conditions << QString("id IN (%1)").arg(ids.join(","));
    }

    // 2) Тип фигуры (индекс 0 - это "Все")
    if (typeFilterCombo->currentIndex() > 0)
        conditions << QString("type = '%1'").arg(typeFilterCombo->currentText());

    // 3) Количество фигур такого типа
    if (countFilterSpin->value() > 0)
        conditions << QString("total >= %1").arg(countFilterSpin->value());

    // Фильтр меняет только то, что показывает модель. В базе ничего не удаляется!
    model->setFilter(conditions.join(" AND "));
    model->select();
}

void MainWindow::onResetFilter()
{
    idFilterEdit->clear();
    typeFilterCombo->setCurrentIndex(0);
    countFilterSpin->setValue(0);
    onApplyFilter();   // пустые поля = условий нет = показать всё
}
