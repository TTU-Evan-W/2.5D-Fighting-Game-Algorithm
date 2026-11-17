#ifndef GUI_H
#define GUI_H

#include <QMainWindow>
#include <QList>

class QComboBox;
class QPushButton;
class QLabel;

class QGridLayout;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override = default;

private:
    // Game selection
    QComboBox *gameSelector;

    // Player configuration
    QComboBox *player1Character;
    QComboBox *player2Character;

    QComboBox *player1Controller;
    QComboBox *player2Controller;

    // Algorithm selection
    QComboBox *algorithmSelector;

    // Player status
    QLabel *activePlayerLabel;
    QLabel *player1State;
    QLabel *player2State;

    // Control management
    QPushButton *transferButton;

    // Virtual controller
    QList<QPushButton *> virtualButtons;

    int activePlayer = 1;

    // GUI construction
    void createUI();
    QWidget *createGameGroup();
    QWidget *createPlayerGroup(int player);
    QWidget *createControllerGroup();
    QWidget *createAlgorithmGroup();

    // Virtual controller functionality
    void addVirtualButton(
        QGridLayout *grid,
        const QString &label,
        const QString &inputName,
        int row,
        int column
    );

    void releaseAllButtons();
    void updateActivePlayer();

    // Game functionality
    void updateCharacterLists();

    QStringList mk11Characters() const;
    QStringList injusticeCharacters() const;

    // Styling
    void applyStyle();
};

#endif // GUI_H
