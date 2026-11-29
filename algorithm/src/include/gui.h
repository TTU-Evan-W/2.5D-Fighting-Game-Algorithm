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

#define GAMEPAD_TCP_HOOK gamepadHandler.setInput(tcpManager.get()->convertDataToBitMask(tcpManager.get()->get_latest_data(), 0.5f));

#define G_MANUAL "Manual Control"
#define G_BRUTE_FORCE "Brute Force Algorithm"
#define G_GENETIC "Genetic Algorithm"
#define G_GENETIC_TRN "Genetic Algorithm (Training)"
#define G_QLEARN "QLearning"
#define G_QLEARN_TRN "QLearning (Training)"

#define G_MANUAL_I 1
#define G_BRUTE_FORCE_I 2
#define G_GENETIC_I 3
#define G_GENETIC_TRN_I 4
#define G_QLEARN_I 5
#define G_QLEARN_TRN_I 6

static const QHash<QString, int> algorithmTable = {
    { G_MANUAL,      G_MANUAL_I },
    { G_BRUTE_FORCE, G_BRUTE_FORCE_I },
    { G_GENETIC,     G_GENETIC_I },
    { G_GENETIC_TRN, G_GENETIC_TRN_I },
    { G_QLEARN,      G_QLEARN_I },
    { G_QLEARN_TRN,  G_QLEARN_TRN_I }
};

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
    chosen_alg algorithmChosen;
    bool isTraining = false;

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

    // Timers
    QTimer *statusTimer;
    QTimer* tcpInputTimer;

    // Handlers
    GamepadHandler gamepadHandler;
    std::unique_ptr<HostTCPManager> tcpManager;
    std::unique_ptr<AlgorithmCore> algorithmHandler;


    bool isPlayer1 = true;

    // HashMaps (for moves)
    std::unordered_map<uint64_t, Move> player1MoveMap;
    std::unordered_map<uint64_t, Move> player2MoveMap;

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