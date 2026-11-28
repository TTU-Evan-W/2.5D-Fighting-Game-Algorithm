#include <QApplication>
#include <atomic>
#include <iostream>

#include "include/gui.h"

int main(int argc, char *argv[])
{
    // _putenv_s("PYTHONHOME", PYTHON_EXE_PATH); 

    QApplication app(argc, argv);

    MainWindow window;
    window.show();

    // std::atomic<int> stop_algorithm(0); // stops running algorithm when stop_algorithm = 1
    // std::cout << "stop_algorithm variable value: " << stop_algorithm << std::endl;

    // // Anywhere in your GUI or future algorithm code, you can retrieve the currently selected game and character:
    // QString selectedGame = gameSelector->currentText();
    // QString selectedCharacter = characterSelector->currentText();

    // qDebug() << "Game:" << selectedGame;
    // qDebug() << "Character:" << selectedCharacter;

    return app.exec();
}