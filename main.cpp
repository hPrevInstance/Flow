#include "mainwindow.h"

#include <QApplication>
#include <QFile>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    QFile f(QStringLiteral(":/flow.qss"));
    if (f.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        a.setStyleSheet(QString::fromUtf8(f.readAll()));
        f.close();
    }

    MainWindow w;
    w.show();
    return QApplication::exec();
}
