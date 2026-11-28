#ifndef GUI_H
#define GUI_H

#include <QMainWindow>
#include <QList>
#include <QString>

#include <atomic>
#include <mutex>

#include "GamepadHandler.h"
#include "TCPManager.h"
#include "AlgorithmCore.h"
#include "json.hpp"

#include <memory>

class QComboBox;
class QPushButton;
class QLabel;
class QGridLayout;
class QRadioButton;
class QTimer;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    // Algorithm status management
    enum class AlgorithmStatus {
        NotRunning,
        Running,
        Error
    };

    void setAlgorithmRunning();
    void setAlgorithmStopped();
    void setAlgorithmError(const QString &error);

    // Selected bot player
    int selectedBotPlayer() const;

private:
    // Game selection
    QComboBox *gameSelector;
    
    QComboBox *characterSelector1;
    QComboBox *characterSelector2;

    // Bot player selection
    QRadioButton *player1Radio;
    QRadioButton *player2Radio;

    // Algorithm selection
    QComboBox *algorithmSelector;

    void updateCharacterList();

    // Virtual controller
    QList<QPushButton *> virtualButtons;

    // Algorithm status display
    QLabel *statusLED;
    QLabel *errorLabel;

    // Algorithm status tracking
    std::atomic<AlgorithmStatus> algorithmStatus {
        AlgorithmStatus::NotRunning
    };

    std::mutex errorMutex;
    QString algorithmError;

    QTimer *statusTimer;

    // 
    GamepadHandler gamepadHandler;
    std::unique_ptr<HostTCPManager> tcpManager;
    std::unique_ptr<AlgorithmCore> algorithm;

    // Thread Inputs
    bool isPlayer1 = true;

    // GUI construction
    void createUI();

    QWidget *createGameGroup();
    QWidget *createBotControlGroup();
    QWidget *createControllerGroup();
    QWidget *createAlgorithmGroup();

    // Virtual controller
    void addVirtualButton(
        QGridLayout *grid,
        const QString &label,
        const QString &inputName,
        int row,
        int column
    );

    void releaseAllButtons();

    // Algorithm status
    void updateAlgorithmStatus();

    // opening character map json
    nlohmann::json openCharacterMap(std::string, std::string);

    // Styling
    void applyStyle();


};

#endif // GUI_H