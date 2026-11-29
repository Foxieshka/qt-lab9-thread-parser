#include <QApplication>

#include "mainwindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    MainWindow window;
    window.show();

    // Цикл событий обязателен: он доставляет сигналы из рабочего потока
    // в главный (QueuedConnection) и обновляет интерфейс.
    return app.exec();
}
