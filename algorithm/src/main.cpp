#include <QApplication>

#include "include/gui.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    MainWindow window;
    window.show();

    // // Anywhere in your GUI or future algorithm code, you can retrieve the currently selected game and character:
    // QString selectedGame = gameSelector->currentText();
    // QString selectedCharacter = characterSelector->currentText();

    // qDebug() << "Game:" << selectedGame;
    // qDebug() << "Character:" << selectedCharacter;

    return app.exec();
}