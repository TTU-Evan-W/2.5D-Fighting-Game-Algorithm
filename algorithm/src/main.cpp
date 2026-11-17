#include <QApplication>

#include "include/gui.h"
#include "include/create_map.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    MainWindow window;
    window.show();

    //load_json("test-json.json");

    return app.exec();
}