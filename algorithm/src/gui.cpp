#include "include/gui.h"

#include <QApplication>
#include <QComboBox>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QStatusBar>
#include <QVBoxLayout>
#include <QDebug>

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
    updateCharacterLists();
    updateActivePlayer();

    statusBar()->showMessage("Ready. Controller is in virtual mode.");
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
    auto *heading = new QLabel("FIGHTING GAME SIMULATOR");
    heading->setObjectName("heading");

    auto *subheading = new QLabel(
        "Configure players, test controller inputs, and run algorithms"
    );

    subheading->setObjectName("subheading");

    root->addWidget(heading);
    root->addWidget(subheading);

    // Game selection
    root->addWidget(createGameGroup());

    // Player configuration
    auto *playerLayout = new QHBoxLayout;
    playerLayout->setSpacing(14);

    playerLayout->addWidget(createPlayerGroup(1));
    playerLayout->addWidget(createPlayerGroup(2));

    root->addLayout(playerLayout, 2);

    // Controller and algorithm configuration
    auto *bottomLayout = new QHBoxLayout;
    bottomLayout->setSpacing(14);

    bottomLayout->addWidget(createControllerGroup(), 3);
    bottomLayout->addWidget(createAlgorithmGroup(), 2);

    root->addLayout(bottomLayout, 3);

    // Bottom action buttons
    auto *actionLayout = new QHBoxLayout;
    actionLayout->addStretch();

    auto *releaseButton = new QPushButton("RELEASE ALL BUTTONS");
    releaseButton->setObjectName("dangerButton");

    transferButton = new QPushButton;
    transferButton->setObjectName("accentButton");

    connect(releaseButton, &QPushButton::clicked,
            this, [this]() {
        releaseAllButtons();
        statusBar()->showMessage(
            "All controller buttons released.", 3000
        );
    });

    connect(transferButton, &QPushButton::clicked,
            this, [this]() {
        activePlayer = (activePlayer == 1) ? 2 : 1;
        updateActivePlayer();

        statusBar()->showMessage(
            QString("Control transferred to Player %1.")
                .arg(activePlayer), 3000
        );
    });

    actionLayout->addWidget(releaseButton);
    actionLayout->addWidget(transferButton);

    root->addLayout(actionLayout);

    setCentralWidget(central);
}

// ==========================================
// Game Selection
// ==========================================

QWidget *MainWindow::createGameGroup()
{
    auto *group = new QGroupBox("GAME SELECTION");
    auto *layout = new QHBoxLayout(group);

    gameSelector = new QComboBox;

    gameSelector->addItems({
        "Mortal Kombat 11",
        "Injustice 2"
    });

    gameSelector->setMinimumWidth(240);

    layout->addWidget(new QLabel("Selected game:"));
    layout->addWidget(gameSelector);
    layout->addStretch();

    connect(gameSelector,
            &QComboBox::currentTextChanged,
            this,
            [this]() {
                updateCharacterLists();
            });

    return group;
}

// ==========================================
// Player Configuration
// ==========================================

QWidget *MainWindow::createPlayerGroup(int player)
{
    auto *group = new QGroupBox(
        QString("PLAYER %1").arg(player)
    );

    auto *layout = new QGridLayout(group);

    auto *controller = new QComboBox;

    controller->addItems({
        "Controller 1",
        "Controller 2",
        "Keyboard"
    });

    auto *character = new QComboBox;
    character->setMinimumWidth(190);

    // Store player-specific widgets
    if (player == 1) {
        player1Controller = controller;
        player1Character = character;
    }
    else {
        player2Controller = controller;
        player2Character = character;
    }

    layout->addWidget(new QLabel("Input device"), 0, 0);
    layout->addWidget(controller, 0, 1);

    layout->addWidget(new QLabel("Character"), 1, 0);
    layout->addWidget(character, 1, 1);

    auto *state = new QLabel;

    if (player == 1) {
        player1State = state;
    }
    else {
        player2State = state;
    }

    layout->addWidget(state, 2, 0, 1, 2);

    connect(controller,
            &QComboBox::currentTextChanged,
            this,
            [this, player](const QString &device) {
                statusBar()->showMessage(
                    QString("Player %1 input device: %2")
                        .arg(player).arg(device), 2500
                );
            });

    connect(character,
            &QComboBox::currentTextChanged,
            this,
            [this, player](const QString &name) {
                statusBar()->showMessage(
                    QString("Player %1 character: %2")
                        .arg(player).arg(name), 2500
                );
            });

    return group;
}

// ==========================================
// Virtual Controller
// ==========================================

QWidget *MainWindow::createControllerGroup()
{
    auto *group = new QGroupBox("VIRTUAL CONTROLLER");
    auto *outer = new QVBoxLayout(group);

    activePlayerLabel = new QLabel;
    activePlayerLabel->setObjectName("activePlayerLabel");

    outer->addWidget(activePlayerLabel);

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

    // Trigger buttons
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

    return group;
}

// ==========================================
// Create Individual Virtual Buttons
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

    button->setToolTip(
        QString("Virtual input: %1").arg(inputName)
    );

    connect(button, &QPushButton::toggled,
            this, [this, inputName](bool pressed) {

        QString action = pressed ? "pressed" : "released";

        qDebug().noquote()
            << QString("Player %1: %2 %3")
                   .arg(activePlayer)
                   .arg(inputName, action);

        statusBar()->showMessage(
            QString("Player %1 — %2 %3")
                .arg(activePlayer)
                .arg(inputName, action),
            1800
        );
    });

    virtualButtons.append(button);

    grid->addWidget(button, row, column);
}

// ==========================================
// Algorithm Selection
// ==========================================

QWidget *MainWindow::createAlgorithmGroup()
{
    auto *group = new QGroupBox("ALGORITHM");
    auto *layout = new QVBoxLayout(group);

    algorithmSelector = new QComboBox;

    algorithmSelector->addItems({
        "Manual Control",
        "Brute Force",
        "Breadth-First Search (BFS)",
        "Depth-First Search (DFS)",
        "A* Search",
        "Genetic Algorithm",
        "Custom Algorithm"
    });

    auto *description = new QLabel(
        "Choose the strategy that will generate controller inputs. "
        "Algorithm execution will be connected to the backend."
    );

    description->setObjectName("hint");
    description->setWordWrap(true);

    auto *runButton = new QPushButton("RUN ALGORITHM");
    runButton->setObjectName("accentButton");

    auto *stopButton = new QPushButton("STOP");
    stopButton->setObjectName("dangerButton");

    connect(algorithmSelector,
            &QComboBox::currentTextChanged,
            this,
            [this](const QString &name) {
                statusBar()->showMessage(
                    "Selected algorithm: " + name, 2500
                );
            });

    connect(runButton, &QPushButton::clicked,
            this, [this]() {
        statusBar()->showMessage(
            "Run requested: " + algorithmSelector->currentText()
            + " (backend not connected).", 4000
        );
    });

    connect(stopButton, &QPushButton::clicked,
            this, [this]() {
        releaseAllButtons();

        statusBar()->showMessage(
            "Stop requested. Virtual inputs released.", 3000
        );
    });

    layout->addWidget(new QLabel("Algorithm mode"));
    layout->addWidget(algorithmSelector);
    layout->addWidget(description);

    layout->addStretch();

    layout->addWidget(runButton);
    layout->addWidget(stopButton);

    return group;
}

// ==========================================
// Character Lists
// ==========================================

QStringList MainWindow::mk11Characters() const
{
    return {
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
    };
}

QStringList MainWindow::injusticeCharacters() const
{
    return {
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
    };
}

void MainWindow::updateCharacterLists()
{
    QStringList characters;

    if (gameSelector->currentIndex() == 0) {
        characters = mk11Characters();
    }
    else {
        characters = injusticeCharacters();
    }

    player1Character->clear();
    player2Character->clear();

    player1Character->addItems(characters);
    player2Character->addItems(characters);
}

// ==========================================
// Controller Management
// ==========================================

void MainWindow::releaseAllButtons()
{
    for (auto *button : virtualButtons) {
        button->setChecked(false);
    }
}

void MainWindow::updateActivePlayer()
{
    player1State->setText(
        activePlayer == 1 ? "● ACTIVE PLAYER" : "○ STANDBY"
    );

    player2State->setText(
        activePlayer == 2 ? "● ACTIVE PLAYER" : "○ STANDBY"
    );

    player1State->setObjectName(
        activePlayer == 1 ? "activeState" : "standbyState"
    );

    player2State->setObjectName(
        activePlayer == 2 ? "activeState" : "standbyState"
    );

    player1State->style()->unpolish(player1State);
    player1State->style()->polish(player1State);

    player2State->style()->unpolish(player2State);
    player2State->style()->polish(player2State);

    activePlayerLabel->setText(
        QString("CURRENT CONTROL: PLAYER %1").arg(activePlayer)
    );

    transferButton->setText(
        activePlayer == 1
            ? "TRANSFER CONTROL → PLAYER 2"
            : "TRANSFER CONTROL → PLAYER 1"
    );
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

        QLabel#activePlayerLabel, QLabel#activeState {
            color: #75d69a;
            font-weight: 800;
        }

        QLabel#standbyState {
            color: #8d96a6;
            font-weight: 700;
        }

        QStatusBar {
            background: #11141a;
            color: #aeb8c8;
        }
    )");
}
