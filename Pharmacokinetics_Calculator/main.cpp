#include "mainwindow.h"

#include <QApplication>
#include <QDir>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    // pk_records.txt (the saved runs) is kept next to the program
    QDir::setCurrent(QCoreApplication::applicationDirPath());

    MainWindow w;
    w.resize(1280, 720);
    w.show();
    return a.exec();
}
