#include "ChachaQt.h"
#include <QtWidgets/QApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    ChachaQt window;
    window.show();
    return app.exec();
}
