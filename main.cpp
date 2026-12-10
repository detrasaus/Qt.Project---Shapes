#include <QApplication>
#include "mainwindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);   // объект приложения: без него Qt-окна не работают

    MainWindow window;              // наше главное окно
    window.show();                  // показать окно на экране

    return app.exec();              // запустить цикл обработки событий (клики, перерисовка...)
}
