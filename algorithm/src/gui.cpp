#include "include/gui.h"
#include "include/manage_map.h"
#include "include/json.hpp"
#include "include/GamepadHandler.h"

#include <QApplication>
#include <QComboBox>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QRadioButton>
#include <QStatusBar>
#include <QTimer>
#include <QVBoxLayout>
#include <QDebug>
#include <string>
#include <iostream>
#include <fstream>

// ==========================================
// Constructor
// ==========================================

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("Fighting Game Algorithm Simulator");
    resize(1120, 760);
    setMinimumSize(900, 650);

    createUI();
    applyStyle();

    // Monitor algorithm status
    statusTimer = new QTimer(this);

    connect(statusTimer, &QTimer::timeout,
            this, &MainWindow::updateAlgorithmStatus);

    statusTimer->start(100);

    tcpInputTimer = new QTimer(this);
    tcpInputTimer->setTimerType(Qt::PreciseTimer);
    connect(tcpInputTimer, &QTimer::timeout, this, [this]() {
        if (tcpManager)
            GAMEPAD_TCP_HOOK
    });

    gamepadHandler.start();

    updateAlgorithmStatus();

    statusBar()->showMessage("Ready.");
}

MainWindow::~MainWindow()
{
    if (tcpManager) {
        tcpManager.get()->~HostTCPManager();
    }

    if (algorithmHandler) {
        algorithmHandler.get()->stop();
        algorithmHandler.get()->~AlgorithmCore();
    }

    gamepadHandler.releaseAll();
    gamepadHandler.stop();
}

// ==========================================
// Main GUI Construction
// ==========================================

void MainWindow::createUI()
{
    auto *central = new QWidget(this);
    auto *root = new QVBoxLayout(central);

    root->setContentsMargins(18, 18, 18, 14);
    root->setSpacing(14);

    // Heading
    auto *heading = new QLabel(
        "FIGHTING GAME SIMULATOR"
    );

    heading->setObjectName("heading");

    auto *subheading = new QLabel(
        "Configure your game and run combat algorithms"
    );

    subheading->setObjectName("subheading");

    root->addWidget(heading);
    root->addWidget(subheading);

    // Game selection
    root->addWidget(createGameGroup());

    // Bot control selection
    root->addWidget(createBotControlGroup());

    // Controller and algorithm configuration
    auto *bottomLayout = new QHBoxLayout;
    bottomLayout->setSpacing(14);

    bottomLayout->addWidget(createControllerGroup(), 3);
    bottomLayout->addWidget(createAlgorithmGroup(), 2);

    root->addLayout(bottomLayout, 1);

    setCentralWidget(central);
}

// ==========================================
// Game Selection
// ==========================================

QWidget *MainWindow::createGameGroup()
{
    QGroupBox *group = new QGroupBox("Game and CHaracter Selection");
    QHBoxLayout *layout = new QHBoxLayout(group);

    // Game selector
    QLabel *gameLabel = new QLabel("Game:");

    gameSelector = new QComboBox();
    gameSelector->addItems({
        "Mortal Kombat 11",
        "Injustice 2"
    });

    gameSelector->setMinimumWidth(180);

    // Character selector
    QLabel *characterLabel1 = new QLabel("Character 1:");
    QLabel *characterLabel2 = new QLabel("Character 2:");

    characterSelector1 = new QComboBox();
    characterSelector1->setMinimumWidth(180);

    characterSelector2 = new QComboBox();
    characterSelector2->setMinimumWidth(180);

    // Populate characters for the initially selected game
    updateCharacterList();

    // Update characters whenever the game changes
    connect(
        gameSelector,
        &QComboBox::currentTextChanged,
        this,
        [this](const QString &) {
            updateCharacterList();
        }
    );

    layout->addWidget(gameLabel);
    layout->addWidget(gameSelector);
    layout->addSpacing(20);

    layout->addWidget(characterLabel1);
    layout->addWidget(characterSelector1);

    layout->addSpacing(20);
    layout->addWidget(characterLabel2);
    layout->addWidget(characterSelector2);

    layout->addStretch();

    return group;
}

void MainWindow::updateCharacterList()
{
    characterSelector1->clear();

    if (gameSelector->currentText() == "Mortal Kombat 11")
    {
        characterSelector1->addItems({
            "Baraka",
            "Cassie Cage",
            "Cetrion",
            "D'Vorah",
            "Erron Black",
            "Frost",
            "Geras",
            "Jacqui Briggs",
            "Jade",
            "Jax Briggs",
            "Johnny Cage",
            "Kabal",
            "Kano",
            "Kitana",
            "Kollector",
            "Kotal Kahn",
            "Kung Lao",
            "Liu Kang",
            "Noob Saibot",
            "Raiden",
            "Scorpion",
            "Shang Tsung",
            "Shao Kahn",
            "Skarlet",
            "Sonya Blade",
            "Sub-Zero",
            "Terminator",
            "Nightwolf",
            "Sindel",
            "Spawn",
            "Fujin",
            "Sheeva",
            "Robocop",
            "Rambo"
        });
    }
    else if (gameSelector->currentText() == "Injustice 2")
    {
        characterSelector1->addItems({
            "Aquaman",
            "Atrocitus",
            "Bane",
            "Batman",
            "Black Adam",
            "Black Canary",
            "Blue Beetle",
            "Brainiac",
            "Captain Cold",
            "Cheetah",
            "Cyborg",
            "Darkseid",
            "Deadshot",
            "Doctor Fate",
            "Firestorm",
            "Flash",
            "Green Arrow",
            "Green Lantern",
            "Harley Quinn",
            "Hellboy",
            "Joker",
            "Poison Ivy",
            "Red Hood",
            "Robin",
            "Scarecrow",
            "Starfire",
            "Supergirl",
            "Superman",
            "Swamp Thing",
            "Wonder Woman",
            "Enchantress",
            "The Atom",
            "TMNT"
        });
    }


    characterSelector2->clear();

    if (gameSelector->currentText() == "Mortal Kombat 11")
    {
        characterSelector2->addItems({
            "Baraka",
            "Cassie Cage",
            "Cetrion",
            "D'Vorah",
            "Erron Black",
            "Frost",
            "Geras",
            "Jacqui Briggs",
            "Jade",
            "Jax Briggs",
            "Johnny Cage",
            "Kabal",
            "Kano",
            "Kitana",
            "Kollector",
            "Kotal Kahn",
            "Kung Lao",
            "Liu Kang",
            "Noob Saibot",
            "Raiden",
            "Scorpion",
            "Shang Tsung",
            "Shao Kahn",
            "Skarlet",
            "Sonya Blade",
            "Sub-Zero",
            "Terminator",
            "Nightwolf",
            "Sindel",
            "Spawn",
            "Fujin",
            "Sheeva",
            "Robocop",
            "Rambo"
        });
    }
    else if (gameSelector->currentText() == "Injustice 2")
    {
        characterSelector2->addItems({
            "Aquaman",
            "Atrocitus",
            "Bane",
            "Batman",
            "Black Adam",
            "Black Canary",
            "Blue Beetle",
            "Brainiac",
            "Captain Cold",
            "Cheetah",
            "Cyborg",
            "Darkseid",
            "Deadshot",
            "Doctor Fate",
            "Firestorm",
            "Flash",
            "Green Arrow",
            "Green Lantern",
            "Harley Quinn",
            "Hellboy",
            "Joker",
            "Poison Ivy",
            "Red Hood",
            "Robin",
            "Scarecrow",
            "Starfire",
            "Supergirl",
            "Superman",
            "Swamp Thing",
            "Wonder Woman",
            "Enchantress",
            "The Atom",
            "TMNT"
        });
    }
}

// ==========================================
// Bot Control Selection
// ==========================================

QWidget *MainWindow::createBotControlGroup()
{
    auto *group = new QGroupBox("BOT CONTROL");
    auto *layout = new QHBoxLayout(group);

    player1Radio = new QRadioButton("Player 1");
    player2Radio = new QRadioButton("Player 2");

    // Default bot-controlled player
    player1Radio->setChecked(true);

    layout->addWidget(new QLabel("Bot controls:"));
    layout->addWidget(player1Radio);
    layout->addWidget(player2Radio);
    layout->addStretch();

    connect(player1Radio, &QRadioButton::toggled,
            this, [this](bool checked) {
        if (checked) {
            statusBar()->showMessage(
                "Bot control assigned to Player 1.", 2500
            );
        }
        isPlayer1 = checked;
    });

    connect(player2Radio, &QRadioButton::toggled,
            this, [this](bool checked) {
        if (checked) {
            statusBar()->showMessage(
                "Bot control assigned to Player 2.", 2500
            );
        }
    });

    return group;
}

// ==========================================
// Get Selected Bot Player
// ==========================================

int MainWindow::selectedBotPlayer() const
{
    return player1Radio->isChecked() ? 1 : 2;
}

// ==========================================
// Virtual Controller
// ==========================================

QWidget *MainWindow::createControllerGroup()
{
    auto *group = new QGroupBox("VIRTUAL CONTROLLER");
    auto *outer = new QVBoxLayout(group);

    auto *grid = new QGridLayout;
    grid->setSpacing(7);

    // Directional buttons
    addVirtualButton(grid, "↑", "UP", 0, 1);
    addVirtualButton(grid, "←", "LEFT", 1, 0);
    addVirtualButton(grid, "↓", "DOWN", 1, 1);
    addVirtualButton(grid, "→", "RIGHT", 1, 2);

    // Face buttons
    addVirtualButton(grid, "Y", "Y", 0, 5);
    addVirtualButton(grid, "X", "X", 1, 4);
    addVirtualButton(grid, "B", "B", 1, 6);
    addVirtualButton(grid, "A", "A", 2, 5);

    // Shoulder buttons
    addVirtualButton(grid, "LB", "LB", 3, 0);
    addVirtualButton(grid, "RB", "RB", 3, 2);

    // Triggers
    addVirtualButton(grid, "LT", "LT", 4, 0);
    addVirtualButton(grid, "RT", "RT", 4, 2);

    // System buttons
    addVirtualButton(grid, "VIEW", "VIEW", 3, 4);
    addVirtualButton(grid, "MENU", "MENU", 3, 6);

    outer->addLayout(grid);

    auto *hint = new QLabel(
        "Click a button to press it; click again to release it."
    );

    hint->setObjectName("hint");
    hint->setWordWrap(true);

    outer->addWidget(hint);

    // Release all buttons
    auto *releaseButton = new QPushButton(
        "RELEASE ALL BUTTONS"
    );

    releaseButton->setObjectName("dangerButton");

    connect(releaseButton, &QPushButton::clicked,
            this, [this]() {
        releaseAllButtons();
        statusBar()->showMessage(
            "All controller buttons released.", 2500
        );
    });

    outer->addWidget(releaseButton);

    return group;
}

// ==========================================
// Individual Virtual Buttons
// ==========================================

void MainWindow::addVirtualButton(
    QGridLayout *grid,
    const QString &label,
    const QString &inputName,
    int row,
    int column
)
{
    auto *button = new QPushButton(label);

    button->setCheckable(true);
    button->setMinimumSize(58, 48);
    button->setObjectName("virtualButton");

    connect(button, &QPushButton::toggled,
            this, [this, inputName](bool pressed) {

        QString action = pressed ? "pressed" : "released";

        qDebug().noquote()
            << QString("Player %1: %2 %3")
                   .arg(selectedBotPlayer())
                   .arg(inputName, action);

        statusBar()->showMessage(
            QString("Player %1 — %2 %3")
                .arg(selectedBotPlayer())
                .arg(inputName, action),
            1800
        );
    });

    virtualButtons.append(button);

    grid->addWidget(button, row, column);
}

// ==========================================
// Algorithm Configuration
// ==========================================

QWidget *MainWindow::createAlgorithmGroup()
{
    auto *group = new QGroupBox("ALGORITHM");
    auto *layout = new QVBoxLayout(group);

    algorithmSelector = new QComboBox;

    algorithmSelector->addItems({
        G_MANUAL,
        G_BRUTE_FORCE,
        G_GENETIC_TRN,
        G_GENETIC,
        G_QLEARN_TRN, 
        G_QLEARN
    });

    auto *description = new QLabel(
        "Select the algorithm used to generate controller inputs."
    );

    description->setObjectName("hint");
    description->setWordWrap(true);

    // Algorithm status
    auto *statusGroup = new QGroupBox("ALGORITHM STATUS");
    auto *statusLayout = new QVBoxLayout(statusGroup);

    statusLED = new QLabel;
    statusLED->setObjectName("statusLED");

    errorLabel = new QLabel;
    errorLabel->setObjectName("errorLabel");
    errorLabel->setWordWrap(true);
    errorLabel->hide();

    statusLayout->addWidget(statusLED);
    statusLayout->addWidget(errorLabel);

    // Run and stop
    auto *runButton = new QPushButton("RUN ALGORITHM");
    runButton->setObjectName("accentButton");

    auto *stopButton = new QPushButton("STOP");
    stopButton->setObjectName("dangerButton");

    connect(runButton, &QPushButton::clicked, this, [this]() {
        // Placeholder until algorithm engine is connected
        {
            std::lock_guard<std::mutex> lock(errorMutex);
            algorithmError.clear();
        }

        setAlgorithmRunning();

        statusBar()->showMessage(
            QString("Starting %1 for Player %2.")
                .arg(algorithmSelector->currentText())
                .arg(selectedBotPlayer())
        );

        // selected game and character logic
        QString selectedGame = gameSelector->currentText();
        std::cout << "Game: " << selectedGame.toStdString() << std::endl;

        QString selectedCharacter1 = characterSelector1->currentText();
        std::cout << "Character 1: " << selectedCharacter1.toStdString() << std::endl;

        QString selectedCharacter2 = characterSelector2->currentText();
        std::cout << "Character 2: " << selectedCharacter2.toStdString() << std::endl;

        //map_demo();
        openCharacterMap(selectedGame.toStdString(), selectedCharacter1.toStdString());
        openCharacterMap(selectedGame.toStdString(), selectedCharacter2.toStdString());
    });

    connect(stopButton, &QPushButton::clicked,
            this, [this]() {

        releaseAllButtons();
        setAlgorithmStopped();

        statusBar()->showMessage(
            "Algorithm stopped.", 2500
        );
    });

    layout->addWidget(new QLabel("Algorithm mode"));
    layout->addWidget(algorithmSelector);
    layout->addWidget(description);

    layout->addWidget(statusGroup);

    layout->addStretch();

    layout->addWidget(runButton);
    layout->addWidget(stopButton);

    return group;
}

// ==========================================
// Algorithm Status Management
// ==========================================

void MainWindow::setAlgorithmRunning()
{
    algorithmStatus.store(
        AlgorithmStatus::Running,
        std::memory_order_release
    );

    isTraining = false;

    bool manualChosen = false;

    switch (algorithmTable[algorithmSelector->currentText()])
    {
    case G_MANUAL_I:
        manualChosen = true;
        std::cout << "Selecting: MANUAL" << std::endl;
        break;
    case G_BRUTE_FORCE_I:
        algorithmChosen = alg_BruteForce;
        std::cout << "Selecting: BF" << std::endl;
        break;
    case G_GENETIC_TRN_I:
        isTraining = true;
        std::cout << "With training...";
    case G_GENETIC_I:
        algorithmChosen = alg_Genetic;
        std::cout << "Selecting: Genetic" << std::endl;
        break;
    case G_QLEARN_TRN_I:
        isTraining = true;
        std::cout << "With training...";
    case G_QLEARN_I:
        algorithmChosen = alg_QLearning;
        std::cout << "Selecting: QLearning" << std::endl;
    }
    std::cout << "Is player 1 && training: " << isPlayer1 << " | " << isTraining << std::endl;

    if (manualChosen)
    {
        tcpManager = std::make_unique<HostTCPManager>();
        tcpInputTimer->start(15);
    }
    else 
    {// gamepad, pid, program name, chosen alg, bot is p1, bot map, enemy map, training boolean
        algorithmHandler = std::make_unique<AlgorithmCore>(
            gamepadHandler, /*insert PID variable*/, /*insert program name string variable*/,
            isPlayer1, isPlayer1 ? player1MoveMap : player2MoveMap, 
            isPlayer1 ? player2MoveMap : player1MoveMap);
    }
}

void MainWindow::setAlgorithmStopped()
{
    {
        std::lock_guard<std::mutex> lock(errorMutex);
        algorithmError.clear();
    }

    algorithmStatus.store(
        AlgorithmStatus::NotRunning,
        std::memory_order_release
    );

    // Stop Algorithm Handler
    if (algorithmHandler)
        algorithmHandler.get()->stop();
    algorithmHandler.reset();

    // Stop TCP Manager
    tcpInputTimer->stop();
    tcpManager.reset();

    gamepadHandler.releaseAll();
}

void MainWindow::setAlgorithmError(const QString &error)
{
    {
        std::lock_guard<std::mutex> lock(errorMutex);
        algorithmError = error;
    }

    algorithmStatus.store(
        AlgorithmStatus::Error,
        std::memory_order_release
    );
}

// ==========================================
// Update Algorithm Status Display
// ==========================================

void MainWindow::updateAlgorithmStatus()
{
    AlgorithmStatus currentStatus = algorithmStatus.load(
        std::memory_order_acquire
    );

    switch (currentStatus) {

    case AlgorithmStatus::NotRunning:

        statusLED->setText("● NOT RUNNING");

        statusLED->setStyleSheet(
            "color: #9ba4b5; font-weight: bold;"
        );

        errorLabel->hide();

        break;

    case AlgorithmStatus::Running:

        statusLED->setText("● RUNNING");

        statusLED->setStyleSheet(
            "color: #75d69a; font-weight: bold;"
        );

        errorLabel->hide();

        break;

    case AlgorithmStatus::Error:
    {
        statusLED->setText("● ERROR");

        statusLED->setStyleSheet(
            "color: #ff5964; font-weight: bold;"
        );

        QString error;

        {
            std::lock_guard<std::mutex> lock(errorMutex);
            error = algorithmError;
        }

        errorLabel->setText(
            "Algorithm Error: " + error
        );

        errorLabel->show();

        break;
    }

    }
}

// ==========================================
// Release All Buttons
// ==========================================

void MainWindow::releaseAllButtons()
{
    for (auto *button : virtualButtons) {
        button->setChecked(false);
    }
}

// open character map json file
void MainWindow::openCharacterMap(std::string game, std::string character) {
    std::string filename;

    if(game == "Mortal Kombat 11"){
        filename = "mortal_kombat_11_map.json";
    } else if (game == "Injustice 2"){
        //filename = PROJECT_ROOT + "/algorithm/json_files/ij2_character_map.json";
        std::cout << PROJECT_ROOT << std::endl;
    } else {
        std::cout << "Game not recognized: " << game << std::endl;
        return;
    }
    
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cout << "Failed to open file: " << filename << std::endl;
        return;
    }

    nlohmann::json jsonData;
    try {
        file >> jsonData;
    } catch (const nlohmann::json::parse_error& e) {
        std::cout << "JSON parse error: " << e.what() << std::endl;
        return;
    }

    if (jsonData.contains(character)) {
        nlohmann::json characterData = jsonData[character];
        std::cout << "Character data for " << character << ": " << characterData.dump(4) << std::endl;
    } else {
        std::cout << "Character not found in JSON: " << character << std::endl;
    }

}

// ==========================================
// Application Styling
// ==========================================

void MainWindow::applyStyle()
{
    setStyleSheet(R"(
        QMainWindow, QWidget {
            background-color: #171a21;
            color: #e7eaf0;
            font-family: "Segoe UI", "Arial";
            font-size: 10pt;
        }

        QLabel#heading {
            color: white;
            font-size: 22pt;
            font-weight: 800;
            letter-spacing: 2px;
        }

        QLabel#subheading, QLabel#hint {
            color: #9ba4b5;
        }

        QGroupBox {
            border: 1px solid #343b49;
            border-radius: 9px;
            margin-top: 13px;
            padding: 13px 10px 10px 10px;
            font-weight: 700;
            color: #69b7ff;
        }

        QGroupBox::title {
            subcontrol-origin: margin;
            left: 12px;
            padding: 0 6px;
        }

        QComboBox {
            background: #242a35;
            border: 1px solid #414b5d;
            border-radius: 5px;
            padding: 8px;
            min-height: 22px;
        }

        QComboBox QAbstractItemView {
            background: #242a35;
            selection-background-color: #1769aa;
        }

        QRadioButton {
            spacing: 8px;
            padding: 5px;
        }

        QRadioButton::indicator {
            width: 17px;
            height: 17px;
        }

        QPushButton {
            background: #2a3240;
            border: 1px solid #465267;
            border-radius: 6px;
            padding: 9px 13px;
            font-weight: 700;
        }

        QPushButton:hover {
            background: #39465a;
            border-color: #69b7ff;
        }

        QPushButton:pressed, QPushButton:checked {
            background: #1769aa;
            border-color: #80c7ff;
            color: white;
        }

        QPushButton#virtualButton {
            min-width: 48px;
            min-height: 38px;
            font-size: 11pt;
        }

        QPushButton#accentButton {
            background: #1769aa;
            border: 1px solid #278bd7;
        }

        QPushButton#accentButton:hover {
            background: #2184cc;
        }

        QPushButton#dangerButton {
            background: #842f3b;
            border: 1px solid #b34a58;
        }

        QPushButton#dangerButton:hover {
            background: #a83b4b;
        }

        QLabel#errorLabel {
            color: #ff5964;
            font-weight: bold;
        }

        QStatusBar {
            background: #11141a;
            color: #aeb8c8;
        }
    )");
}
