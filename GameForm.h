#pragma once

#include "GameBoard.h"
#include "AIPlayer.h"
#include "HelpForm.h"

using namespace System;
using namespace System::Windows::Forms;
using namespace System::Drawing;
using namespace System::Threading;
using namespace System::Collections::Generic;
using namespace System::IO;
using namespace System::Runtime::InteropServices;

namespace SeaBattle {

    // ==================== ГЛАВНАЯ ФОРМА ИГРЫ ====================
    public ref class GameForm : public Form
    {
    private:
        // Игровые поля
        array<array<Button^>^>^ playerGrid;
        array<array<Button^>^>^ enemyGrid;
        GameBoard^ playerBoard;
        GameBoard^ enemyBoard;

        // Режимы игры
        bool isFriendGame;
        bool isPlayerTurn;

        // Имена игроков
        String^ player1Name;
        String^ player2Name;

        // Расстановка кораблей
        bool isPlacingShips;
        bool isPlayer1Placing;
        int currentShipSize;
        bool isPlacingHorizontal;
        array<int>^ player1Ships;
        array<int>^ player2Ships;
        int currentShipIdx;

        // Интерфейс
        bool isFullScreen;
        Label^ statusLabel;
        Label^ playerScoreLabel;
        Label^ enemyScoreLabel;
        Label^ playerTitle;
        Label^ enemyTitle;
        Label^ gameTitleLabel;
        Label^ statsLabel;
        Panel^ playerPanel;
        Panel^ enemyPanel;
        Panel^ topPanel;
        Panel^ bottomPanel;
        Random^ rand;

        // Кнопки
        Button^ fullScreenBtn;
        Button^ exitButton;
        Button^ restartButton;
        Button^ rotateButton;
        Button^ resetPlacementButton;
        Button^ helpButton;

        // Для анимации
        System::Windows::Forms::Timer^ animationTimer;
        int animationStep;

        // ИИ противника
        AIPlayer^ aiPlayer;

        // Для разметки полей
        array<Label^>^ playerRowLabels;
        array<Label^>^ playerColLabels;
        array<Label^>^ enemyRowLabels;
        array<Label^>^ enemyColLabels;

        // Статистика
        int totalPlayerWins;
        int totalComputerWins;
        int totalGamesPlayed;

        // WebView для HTML страницы
        System::Windows::Forms::WebBrowser^ webBrowser;

    public:
        GameForm(bool friendMode)
        {
            isFriendGame = friendMode;
            isPlayerTurn = true;
            isPlacingShips = true;
            isPlayer1Placing = true;
            isPlacingHorizontal = true;
            isFullScreen = false;
            rand = gcnew Random();
            animationStep = 0;

            // Инициализация статистики
            totalPlayerWins = 0;
            totalComputerWins = 0;
            totalGamesPlayed = 0;
            LoadStats();

            playerRowLabels = gcnew array<Label^>(10);
            playerColLabels = gcnew array<Label^>(10);
            enemyRowLabels = gcnew array<Label^>(10);
            enemyColLabels = gcnew array<Label^>(10);

            for (int i = 0; i < 10; i++)
            {
                playerRowLabels[i] = nullptr;
                playerColLabels[i] = nullptr;
                enemyRowLabels[i] = nullptr;
                enemyColLabels[i] = nullptr;
            }

            if (isFriendGame)
            {
                player1Name = GetPlayerName(L"ИГРОК 1", 1);
                player2Name = GetPlayerName(L"ИГРОК 2", 2);
            }
            else
            {
                player1Name = L"ВЫ";
                player2Name = L"КОМПЬЮТЕР";
            }

            aiPlayer = gcnew AIPlayer(1);
            playerBoard = gcnew GameBoard();
            enemyBoard = gcnew GameBoard();

            player1Ships = gcnew array<int> { 4, 3, 3, 2, 2, 2, 1, 1, 1, 1 };
            player2Ships = gcnew array<int> { 4, 3, 3, 2, 2, 2, 1, 1, 1, 1 };

            playerGrid = gcnew array<array<Button^>^>(10);
            enemyGrid = gcnew array<array<Button^>^>(10);
            for (int i = 0; i < 10; i++)
            {
                playerGrid[i] = gcnew array<Button^>(10);
                enemyGrid[i] = gcnew array<Button^>(10);
            }

            InitializeComponent();
            DrawGrids();
            DrawGridLabels();

            // Установка иконки
            try
            {
                if (File::Exists("favicon.ico"))
                {
                    this->Icon = gcnew System::Drawing::Icon("favicon.ico");
                }
            }
            catch (Exception^) {}

            if (isFriendGame)
                StartFriendGame();
            else
                StartComputerGame();
        }

    protected:
        virtual void OnFormClosing(FormClosingEventArgs^ e) override
        {
            if (e->CloseReason == CloseReason::UserClosing)
            {
                ResetStats();
            }
            __super::OnFormClosing(e);
        }

    private:
        // ==================== СТАТИСТИКА ====================

        void LoadStats()
        {
            try
            {
                String^ statsFile = "game_stats.txt";
                if (File::Exists(statsFile))
                {
                    array<String^>^ lines = File::ReadAllLines(statsFile);
                    if (lines->Length >= 3)
                    {
                        totalPlayerWins = Int32::Parse(lines[0]);
                        totalComputerWins = Int32::Parse(lines[1]);
                        totalGamesPlayed = Int32::Parse(lines[2]);
                    }
                }
            }
            catch (Exception^) {}
        }

        void SaveStats()
        {
            try
            {
                String^ statsFile = "game_stats.txt";
                array<String^>^ lines = gcnew array<String^> {
                    totalPlayerWins.ToString(),
                        totalComputerWins.ToString(),
                        totalGamesPlayed.ToString()
                };
                File::WriteAllLines(statsFile, lines);
            }
            catch (Exception^) {}
        }

        void ResetStats()
        {
            totalPlayerWins = 0;
            totalComputerWins = 0;
            totalGamesPlayed = 0;
            SaveStats();
            if (statsLabel != nullptr)
            {
                statsLabel->Text = String::Format(L"📊 ИГР: {0} | ПОБЕД: {1} | ПОРАЖ.: {2}",
                    totalGamesPlayed, totalPlayerWins, totalComputerWins);
            }
        }

        void UpdateStatsDisplay()
        {
            if (statsLabel != nullptr && !isFriendGame)
            {
                statsLabel->Text = String::Format(L"📊 ИГР: {0} | ПОБЕД: {1} | ПОРАЖ.: {2}",
                    totalGamesPlayed, totalPlayerWins, totalComputerWins);
                statsLabel->Visible = true;
            }
        }

        void SaveGameResult(String^ winnerName, String^ loserName, int winnerScore, int loserScore, bool isPlayerVsComputer)
        {
            try
            {
                String^ filePath = "game_results.txt";
                String^ timestamp = DateTime::Now.ToString("yyyy-MM-dd HH:mm:ss");
                String^ gameType = isPlayerVsComputer ? "ПРОТИВ КОМПЬЮТЕРА" : "ДРУЗЬЯ";

                int winnerPoints = 20 - loserScore;
                int loserPoints = 20 - winnerScore;

                String^ resultLine = String::Format("[{0}] {1} | ПОБЕДИТЕЛЬ: {2} | СЧЕТ: {3}:{4} | ОЧКИ: {5}:{6} | {7} vs {8}\r\n",
                    timestamp, gameType, winnerName, winnerScore, loserScore, winnerPoints, loserPoints, winnerName, loserName);

                if (File::Exists(filePath))
                {
                    File::AppendAllText(filePath, resultLine);
                }
                else
                {
                    String^ header = "=== ИСТОРИЯ ИГР В МОРСКОЙ БОЙ ===\r\n";
                    header += "Дата и время | Тип игры | ПОБЕДИТЕЛЬ | СЧЕТ | ОЧКИ | ИГРОКИ\r\n";
                    header += "====================================================================\r\n";
                    File::WriteAllText(filePath, header + resultLine);
                }
            }
            catch (Exception^ ex)
            {
                System::Diagnostics::Debug::WriteLine("Ошибка сохранения: " + ex->Message);
            }
        }

        String^ GetPlayerName(String^ defaultName, int playerNum)
        {
            String^ input = Microsoft::VisualBasic::Interaction::InputBox(
                String::Format(L"Введите имя {0}:", defaultName),
                L"ИМЯ ИГРОКА",
                defaultName,
                -1, -1);
            if (input != nullptr && input->Length > 0)
                return input;
            return defaultName;
        }

        // ==================== ИНИЦИАЛИЗАЦИЯ ====================

        void InitializeComponent()
        {
            this->Text = isFriendGame ? L"МОРСКОЙ БОЙ - ДРУЗЬЯ" : L"МОРСКОЙ БОЙ - ПРОТИВ КОМПЬЮТЕРА";
            this->WindowState = FormWindowState::Maximized;
            this->BackColor = Color::FromArgb(15, 25, 45);
            this->KeyPreview = true;
            this->KeyDown += gcnew KeyEventHandler(this, &GameForm::OnKeyDown);
            this->MinimumSize = Drawing::Size(1024, 768);

            animationTimer = gcnew System::Windows::Forms::Timer();
            animationTimer->Interval = 50;
            animationTimer->Tick += gcnew EventHandler(this, &GameForm::OnAnimationTick);

            // Верхняя панель
            topPanel = gcnew Panel();
            topPanel->Dock = DockStyle::Top;
            topPanel->Height = 50;
            topPanel->BackColor = Color::FromArgb(0, 20, 40);

            // Кнопка СПРАВКА
            helpButton = gcnew Button();
            helpButton->Text = L"СПРАВКА";
            helpButton->Size = Drawing::Size(80, 35);
            helpButton->BackColor = Color::FromArgb(60, 60, 80);
            helpButton->ForeColor = Color::White;
            helpButton->FlatStyle = FlatStyle::Flat;
            helpButton->FlatAppearance->BorderSize = 0;
            helpButton->Font = gcnew Drawing::Font(L"Segoe UI", 9, FontStyle::Bold);
            helpButton->Cursor = Cursors::Hand;
            helpButton->Click += gcnew EventHandler(this, &GameForm::OnHelpClick);

            fullScreenBtn = gcnew Button();
            fullScreenBtn->Text = L"ПОЛНЫЙ ЭКРАН";
            fullScreenBtn->Size = Drawing::Size(120, 35);
            fullScreenBtn->BackColor = Color::FromArgb(0, 100, 150);
            fullScreenBtn->ForeColor = Color::White;
            fullScreenBtn->FlatStyle = FlatStyle::Flat;
            fullScreenBtn->FlatAppearance->BorderSize = 0;
            fullScreenBtn->Font = gcnew Drawing::Font(L"Segoe UI", 9, FontStyle::Bold);
            fullScreenBtn->Cursor = Cursors::Hand;
            fullScreenBtn->Click += gcnew EventHandler(this, &GameForm::ToggleFullScreen);

            rotateButton = gcnew Button();
            rotateButton->Text = L"ПОВЕРНУТЬ";
            rotateButton->Size = Drawing::Size(100, 35);
            rotateButton->BackColor = Color::FromArgb(80, 80, 40);
            rotateButton->ForeColor = Color::White;
            rotateButton->FlatStyle = FlatStyle::Flat;
            rotateButton->FlatAppearance->BorderSize = 0;
            rotateButton->Font = gcnew Drawing::Font(L"Segoe UI", 9, FontStyle::Bold);
            rotateButton->Cursor = Cursors::Hand;
            rotateButton->Click += gcnew EventHandler(this, &GameForm::OnRotateClick);

            resetPlacementButton = gcnew Button();
            resetPlacementButton->Text = L"СБРОС";
            resetPlacementButton->Size = Drawing::Size(80, 35);
            resetPlacementButton->BackColor = Color::FromArgb(150, 80, 30);
            resetPlacementButton->ForeColor = Color::White;
            resetPlacementButton->FlatStyle = FlatStyle::Flat;
            resetPlacementButton->FlatAppearance->BorderSize = 0;
            resetPlacementButton->Font = gcnew Drawing::Font(L"Segoe UI", 9, FontStyle::Bold);
            resetPlacementButton->Cursor = Cursors::Hand;
            resetPlacementButton->Click += gcnew EventHandler(this, &GameForm::OnResetPlacementClick);

            exitButton = gcnew Button();
            exitButton->Text = L"ВЫХОД";
            exitButton->Size = Drawing::Size(80, 35);
            exitButton->BackColor = Color::FromArgb(150, 30, 30);
            exitButton->ForeColor = Color::White;
            exitButton->FlatStyle = FlatStyle::Flat;
            exitButton->FlatAppearance->BorderSize = 0;
            exitButton->Font = gcnew Drawing::Font(L"Segoe UI", 9, FontStyle::Bold);
            exitButton->Cursor = Cursors::Hand;
            exitButton->Click += gcnew EventHandler(this, &GameForm::OnExitClick);

            topPanel->Controls->Add(helpButton);
            topPanel->Controls->Add(fullScreenBtn);
            topPanel->Controls->Add(rotateButton);
            topPanel->Controls->Add(resetPlacementButton);
            topPanel->Controls->Add(exitButton);

            // Заголовок
            gameTitleLabel = gcnew Label();
            gameTitleLabel->Text = L"МОРСКОЙ БОЙ";
            gameTitleLabel->Font = gcnew Drawing::Font(L"Segoe UI", 28, FontStyle::Bold | FontStyle::Italic);
            gameTitleLabel->ForeColor = Color::FromArgb(255, 215, 0);
            gameTitleLabel->BackColor = Color::Transparent;
            gameTitleLabel->TextAlign = ContentAlignment::MiddleCenter;
            gameTitleLabel->AutoSize = false;
            gameTitleLabel->Size = Drawing::Size(400, 60);

            // Статистика
            statsLabel = gcnew Label();
            statsLabel->Font = gcnew Drawing::Font(L"Segoe UI", 10, FontStyle::Bold);
            statsLabel->ForeColor = Color::FromArgb(200, 200, 200);
            statsLabel->BackColor = Color::FromArgb(0, 0, 0, 80);
            statsLabel->TextAlign = ContentAlignment::MiddleCenter;
            statsLabel->AutoSize = false;
            statsLabel->Size = Drawing::Size(300, 25);

            playerTitle = gcnew Label();
            playerTitle->Font = gcnew Drawing::Font(L"Segoe UI", 18, FontStyle::Bold);
            playerTitle->AutoSize = true;
            playerTitle->BackColor = Color::Transparent;
            playerTitle->ForeColor = Color::White;

            enemyTitle = gcnew Label();
            enemyTitle->Font = gcnew Drawing::Font(L"Segoe UI", 18, FontStyle::Bold);
            enemyTitle->AutoSize = true;
            enemyTitle->BackColor = Color::Transparent;
            enemyTitle->ForeColor = Color::White;

            playerPanel = gcnew Panel();
            playerPanel->BackColor = Color::FromArgb(0, 40, 80);
            playerPanel->BorderStyle = BorderStyle::Fixed3D;

            enemyPanel = gcnew Panel();
            enemyPanel->BackColor = Color::FromArgb(80, 20, 30);
            enemyPanel->BorderStyle = BorderStyle::Fixed3D;

            bottomPanel = gcnew Panel();
            bottomPanel->Dock = DockStyle::Bottom;
            bottomPanel->Height = 90;
            bottomPanel->BackColor = Color::FromArgb(0, 20, 40);

            statusLabel = gcnew Label();
            statusLabel->Font = gcnew Drawing::Font(L"Segoe UI", 14, FontStyle::Bold);
            statusLabel->ForeColor = Color::White;
            statusLabel->TextAlign = ContentAlignment::MiddleCenter;
            statusLabel->Dock = DockStyle::Top;
            statusLabel->Height = 45;
            statusLabel->BackColor = Color::FromArgb(0, 0, 0, 100);

            playerScoreLabel = gcnew Label();
            playerScoreLabel->Font = gcnew Drawing::Font(L"Segoe UI", 12, FontStyle::Bold);
            playerScoreLabel->BackColor = Color::FromArgb(0, 60, 100);
            playerScoreLabel->ForeColor = Color::White;
            playerScoreLabel->TextAlign = ContentAlignment::MiddleCenter;
            playerScoreLabel->BorderStyle = BorderStyle::FixedSingle;

            enemyScoreLabel = gcnew Label();
            enemyScoreLabel->Font = gcnew Drawing::Font(L"Segoe UI", 12, FontStyle::Bold);
            enemyScoreLabel->BackColor = Color::FromArgb(100, 30, 40);
            enemyScoreLabel->ForeColor = Color::White;
            enemyScoreLabel->TextAlign = ContentAlignment::MiddleCenter;
            enemyScoreLabel->BorderStyle = BorderStyle::FixedSingle;

            restartButton = gcnew Button();
            restartButton->Text = L"НОВАЯ ИГРА";
            restartButton->Size = Drawing::Size(140, 35);
            restartButton->BackColor = Color::FromArgb(60, 60, 80);
            restartButton->ForeColor = Color::White;
            restartButton->FlatStyle = FlatStyle::Flat;
            restartButton->FlatAppearance->BorderSize = 0;
            restartButton->Font = gcnew Drawing::Font(L"Segoe UI", 10, FontStyle::Bold);
            restartButton->Cursor = Cursors::Hand;
            restartButton->Click += gcnew EventHandler(this, &GameForm::OnRestartClick);

            bottomPanel->Controls->Add(statusLabel);
            bottomPanel->Controls->Add(playerScoreLabel);
            bottomPanel->Controls->Add(enemyScoreLabel);
            bottomPanel->Controls->Add(restartButton);

            this->Controls->Add(topPanel);
            this->Controls->Add(bottomPanel);
            this->Controls->Add(gameTitleLabel);
            this->Controls->Add(statsLabel);
            this->Controls->Add(playerTitle);
            this->Controls->Add(enemyTitle);
            this->Controls->Add(playerPanel);
            this->Controls->Add(enemyPanel);

            this->Resize += gcnew EventHandler(this, &GameForm::OnResize);
            OnResize(nullptr, nullptr);
        }

        void DrawGridLabels()
        {
            if (playerPanel == nullptr || enemyPanel == nullptr) return;

            array<String^>^ colLetters = gcnew array<String^> { L"А", L"Б", L"В", L"Г", L"Д", L"Е", L"Ё", L"Ж", L"З", L"И" };

            for (int i = 0; i < 10; i++)
            {
                if (playerRowLabels[i] == nullptr)
                {
                    playerRowLabels[i] = gcnew Label();
                    playerRowLabels[i]->Font = gcnew Drawing::Font(L"Segoe UI", 12, FontStyle::Bold);
                    playerRowLabels[i]->ForeColor = Color::FromArgb(200, 200, 200);
                    playerRowLabels[i]->BackColor = Color::Transparent;
                    playerRowLabels[i]->TextAlign = ContentAlignment::MiddleRight;
                    playerRowLabels[i]->AutoSize = false;
                    playerRowLabels[i]->Size = Drawing::Size(25, 35);
                    playerPanel->Controls->Add(playerRowLabels[i]);
                }
                playerRowLabels[i]->Text = (i + 1).ToString();

                if (playerColLabels[i] == nullptr)
                {
                    playerColLabels[i] = gcnew Label();
                    playerColLabels[i]->Font = gcnew Drawing::Font(L"Segoe UI", 12, FontStyle::Bold);
                    playerColLabels[i]->ForeColor = Color::FromArgb(200, 200, 200);
                    playerColLabels[i]->BackColor = Color::Transparent;
                    playerColLabels[i]->TextAlign = ContentAlignment::BottomCenter;
                    playerColLabels[i]->AutoSize = false;
                    playerColLabels[i]->Size = Drawing::Size(35, 25);
                    playerPanel->Controls->Add(playerColLabels[i]);
                }
                playerColLabels[i]->Text = colLetters[i];

                if (enemyRowLabels[i] == nullptr)
                {
                    enemyRowLabels[i] = gcnew Label();
                    enemyRowLabels[i]->Font = gcnew Drawing::Font(L"Segoe UI", 12, FontStyle::Bold);
                    enemyRowLabels[i]->ForeColor = Color::FromArgb(200, 200, 200);
                    enemyRowLabels[i]->BackColor = Color::Transparent;
                    enemyRowLabels[i]->TextAlign = ContentAlignment::MiddleRight;
                    enemyRowLabels[i]->AutoSize = false;
                    enemyRowLabels[i]->Size = Drawing::Size(25, 35);
                    enemyPanel->Controls->Add(enemyRowLabels[i]);
                }
                enemyRowLabels[i]->Text = (i + 1).ToString();

                if (enemyColLabels[i] == nullptr)
                {
                    enemyColLabels[i] = gcnew Label();
                    enemyColLabels[i]->Font = gcnew Drawing::Font(L"Segoe UI", 12, FontStyle::Bold);
                    enemyColLabels[i]->ForeColor = Color::FromArgb(200, 200, 200);
                    enemyColLabels[i]->BackColor = Color::Transparent;
                    enemyColLabels[i]->TextAlign = ContentAlignment::BottomCenter;
                    enemyColLabels[i]->AutoSize = false;
                    enemyColLabels[i]->Size = Drawing::Size(35, 25);
                    enemyPanel->Controls->Add(enemyColLabels[i]);
                }
                enemyColLabels[i]->Text = colLetters[i];
            }
        }

        void UpdateGridLabelsPosition()
        {
            if (playerPanel == nullptr || playerPanel->Width == 0) return;

            int cellSize = Math::Min((playerPanel->Width - 40) / 10, (playerPanel->Height - 40) / 10);
            if (cellSize < 5) cellSize = 35;

            for (int i = 0; i < 10; i++)
            {
                if (playerRowLabels[i] != nullptr)
                {
                    playerRowLabels[i]->Location = Point(5, i * cellSize + cellSize / 2 - 15 + 30);
                    playerRowLabels[i]->Size = Drawing::Size(25, 30);
                }
                if (playerColLabels[i] != nullptr)
                {
                    playerColLabels[i]->Location = Point(i * cellSize + cellSize / 2 - 15 + 30, 5);
                    playerColLabels[i]->Size = Drawing::Size(30, 25);
                }
                if (enemyRowLabels[i] != nullptr)
                {
                    enemyRowLabels[i]->Location = Point(5, i * cellSize + cellSize / 2 - 15 + 30);
                    enemyRowLabels[i]->Size = Drawing::Size(25, 30);
                }
                if (enemyColLabels[i] != nullptr)
                {
                    enemyColLabels[i]->Location = Point(i * cellSize + cellSize / 2 - 15 + 30, 5);
                    enemyColLabels[i]->Size = Drawing::Size(30, 25);
                }
            }
        }

        void OnResize(Object^ sender, EventArgs^ e)
        {
            int width = this->ClientSize.Width;
            int height = this->ClientSize.Height;
            int panelSize = Math::Min(420, height - 180);
            int startY = 130;

            if (gameTitleLabel != nullptr)
            {
                gameTitleLabel->Location = Point((width - 400) / 2 + 50, 60);
            }

            if (statsLabel != nullptr)
            {
                statsLabel->Location = Point(10, height - 35);
                statsLabel->Width = 300;
            }

            int btnRight = width - 20;
            if (exitButton != nullptr)
            {
                exitButton->Location = Point(btnRight - exitButton->Width, 10);
                btnRight -= exitButton->Width + 8;
            }
            if (resetPlacementButton != nullptr)
            {
                resetPlacementButton->Location = Point(btnRight - resetPlacementButton->Width, 10);
                btnRight -= resetPlacementButton->Width + 8;
            }
            if (rotateButton != nullptr)
            {
                rotateButton->Location = Point(btnRight - rotateButton->Width, 10);
                btnRight -= rotateButton->Width + 8;
            }
            if (fullScreenBtn != nullptr)
            {
                fullScreenBtn->Location = Point(btnRight - fullScreenBtn->Width, 10);
                btnRight -= fullScreenBtn->Width + 8;
            }
            if (helpButton != nullptr)
            {
                helpButton->Location = Point(btnRight - helpButton->Width, 10);
                btnRight -= helpButton->Width + 8;
            }

            if (playerTitle != nullptr)
            {
                playerTitle->Location = Point(width / 4 - playerTitle->Width / 2, startY - 30);
            }
            if (enemyTitle != nullptr)
            {
                enemyTitle->Location = Point(3 * width / 4 - enemyTitle->Width / 2, startY - 30);
            }

            if (playerPanel != nullptr)
            {
                playerPanel->Size = Drawing::Size(panelSize + 40, panelSize + 40);
                playerPanel->Location = Point(width / 4 - (panelSize + 40) / 2, startY);
            }
            if (enemyPanel != nullptr)
            {
                enemyPanel->Size = Drawing::Size(panelSize + 40, panelSize + 40);
                enemyPanel->Location = Point(3 * width / 4 - (panelSize + 40) / 2, startY);
            }

            if (playerScoreLabel != nullptr)
            {
                playerScoreLabel->Size = Drawing::Size(200, 35);
                playerScoreLabel->Location = Point(width / 4 - 100, height - 75);
            }
            if (enemyScoreLabel != nullptr)
            {
                enemyScoreLabel->Size = Drawing::Size(200, 35);
                enemyScoreLabel->Location = Point(3 * width / 4 - 100, height - 75);
            }

            if (restartButton != nullptr)
            {
                restartButton->Size = Drawing::Size(140, 35);
                restartButton->Location = Point(width / 2 - 70, height - 75);
            }

            ResizeGrids();
            UpdateGridLabelsPosition();
        }

        void ResizeGrids()
        {
            if (playerPanel != nullptr && playerPanel->Width > 0 && playerPanel->Height > 0)
            {
                int cellSize = Math::Min((playerPanel->Width - 40) / 10, (playerPanel->Height - 40) / 10);
                if (cellSize < 5) cellSize = 35;

                for (int i = 0; i < 10; i++)
                {
                    for (int j = 0; j < 10; j++)
                    {
                        if (playerGrid[i][j] != nullptr)
                        {
                            playerGrid[i][j]->Size = Drawing::Size(cellSize, cellSize);
                            playerGrid[i][j]->Location = Point(j * cellSize + 30, i * cellSize + 30);
                            playerGrid[i][j]->Font = gcnew Drawing::Font(L"Segoe UI", Math::Max(10, cellSize / 3), FontStyle::Bold);
                        }
                        if (enemyGrid[i][j] != nullptr)
                        {
                            enemyGrid[i][j]->Size = Drawing::Size(cellSize, cellSize);
                            enemyGrid[i][j]->Location = Point(j * cellSize + 30, i * cellSize + 30);
                            enemyGrid[i][j]->Font = gcnew Drawing::Font(L"Segoe UI", Math::Max(10, cellSize / 3), FontStyle::Bold);
                        }
                    }
                }
            }
        }

        void OnAnimationTick(Object^ sender, EventArgs^ e)
        {
            animationStep++;
            if (animationStep > 10)
            {
                animationTimer->Stop();
                animationStep = 0;
                if (statusLabel != nullptr)
                    statusLabel->BackColor = Color::FromArgb(0, 0, 0, 100);
            }
            else if (animationStep % 2 == 0)
            {
                if (statusLabel != nullptr)
                    statusLabel->BackColor = Color::FromArgb(0, 0, 0, 100);
            }
            else
            {
                if (statusLabel != nullptr)
                    statusLabel->BackColor = Color::FromArgb(50, 50, 50, 200);
            }
        }

        void DrawGrids()
        {
            if (playerPanel == nullptr || enemyPanel == nullptr) return;

            playerPanel->Controls->Clear();
            enemyPanel->Controls->Clear();

            int cellSize = 35;

            for (int i = 0; i < 10; i++)
            {
                for (int j = 0; j < 10; j++)
                {
                    Button^ btn = gcnew Button();
                    btn->Size = Drawing::Size(cellSize, cellSize);
                    btn->Location = Point(j * cellSize + 30, i * cellSize + 30);
                    btn->FlatStyle = FlatStyle::Flat;
                    btn->FlatAppearance->BorderSize = 1;
                    btn->FlatAppearance->BorderColor = Color::FromArgb(100, 100, 100);
                    btn->Font = gcnew Drawing::Font(L"Segoe UI", Math::Max(10, cellSize / 3), FontStyle::Bold);
                    btn->Tag = i * 10 + j;
                    btn->Cursor = Cursors::Hand;

                    int val = playerBoard->GetCell(i, j);
                    if (val == 1) btn->BackColor = Color::FromArgb(70, 130, 180);
                    else if (val == 2) btn->BackColor = Color::OrangeRed;
                    else if (val == 3) btn->BackColor = Color::FromArgb(60, 60, 70);
                    else btn->BackColor = Color::FromArgb(30, 60, 100);

                    playerPanel->Controls->Add(btn);
                    playerGrid[i][j] = btn;
                }
            }

            for (int i = 0; i < 10; i++)
            {
                for (int j = 0; j < 10; j++)
                {
                    Button^ btn = gcnew Button();
                    btn->Size = Drawing::Size(cellSize, cellSize);
                    btn->Location = Point(j * cellSize + 30, i * cellSize + 30);
                    btn->FlatStyle = FlatStyle::Flat;
                    btn->FlatAppearance->BorderSize = 1;
                    btn->FlatAppearance->BorderColor = Color::FromArgb(100, 100, 100);
                    btn->Font = gcnew Drawing::Font(L"Segoe UI", Math::Max(10, cellSize / 3), FontStyle::Bold);
                    btn->Tag = i * 10 + j;
                    btn->Cursor = Cursors::Hand;

                    int val = enemyBoard->GetCell(i, j);
                    if (val == 2) btn->BackColor = Color::OrangeRed;
                    else if (val == 3) btn->BackColor = Color::FromArgb(60, 60, 70);
                    else btn->BackColor = Color::FromArgb(100, 40, 50);

                    enemyPanel->Controls->Add(btn);
                    enemyGrid[i][j] = btn;
                }
            }
        }

        // ==================== РЕЖИМ С ДРУГОМ ====================

        void StartFriendGame()
        {
            playerBoard->Clear();
            enemyBoard->Clear();

            for (int i = 0; i < 10; i++)
            {
                for (int j = 0; j < 10; j++)
                {
                    if (playerGrid[i][j] != nullptr)
                    {
                        playerGrid[i][j]->BackColor = Color::FromArgb(30, 60, 100);
                        playerGrid[i][j]->Text = L"";
                        playerGrid[i][j]->Enabled = false;
                        playerGrid[i][j]->Click -= gcnew EventHandler(this, &GameForm::OnFriendPlaceShipClick);
                        playerGrid[i][j]->Click -= gcnew EventHandler(this, &GameForm::OnFriendAttackClick);
                        playerGrid[i][j]->Click -= gcnew EventHandler(this, &GameForm::OnPlayer2AttackClick);
                        playerGrid[i][j]->MouseEnter -= gcnew EventHandler(this, &GameForm::OnFriendCellMouseEnter);
                        playerGrid[i][j]->MouseLeave -= gcnew EventHandler(this, &GameForm::OnFriendCellMouseLeave);
                    }
                    if (enemyGrid[i][j] != nullptr)
                    {
                        enemyGrid[i][j]->BackColor = Color::FromArgb(100, 40, 50);
                        enemyGrid[i][j]->Text = L"";
                        enemyGrid[i][j]->Enabled = false;
                        enemyGrid[i][j]->Click -= gcnew EventHandler(this, &GameForm::OnFriendPlaceShipClick);
                        enemyGrid[i][j]->Click -= gcnew EventHandler(this, &GameForm::OnFriendAttackClick);
                        enemyGrid[i][j]->MouseEnter -= gcnew EventHandler(this, &GameForm::OnFriendCellMouseEnter);
                        enemyGrid[i][j]->MouseLeave -= gcnew EventHandler(this, &GameForm::OnFriendCellMouseLeave);
                    }
                }
            }

            isPlacingShips = true;
            isPlayer1Placing = true;
            currentShipIdx = 0;
            isPlacingHorizontal = true;

            rotateButton->Visible = true;
            resetPlacementButton->Visible = true;

            playerTitle->Text = String::Format(L"{0} - РАССТАНОВКА", player1Name);
            playerTitle->ForeColor = Color::FromArgb(100, 200, 255);
            enemyTitle->Text = String::Format(L"{0} - ОЖИДАНИЕ", player2Name);
            enemyTitle->ForeColor = Color::FromArgb(255, 150, 100);

            EnableFriendPlacementForPlayer1();
            UpdatePlacementStatus();
        }

        void EnableFriendPlacementForPlayer1()
        {
            playerBoard->Clear();

            for (int i = 0; i < 10; i++)
            {
                for (int j = 0; j < 10; j++)
                {
                    if (playerGrid[i][j] != nullptr)
                    {
                        playerGrid[i][j]->Enabled = true;
                        playerGrid[i][j]->BackColor = Color::FromArgb(30, 60, 100);
                        playerGrid[i][j]->Text = L"";
                        playerGrid[i][j]->Tag = i * 10 + j;
                        playerGrid[i][j]->Click += gcnew EventHandler(this, &GameForm::OnFriendPlaceShipClick);
                        playerGrid[i][j]->MouseEnter += gcnew EventHandler(this, &GameForm::OnFriendCellMouseEnter);
                        playerGrid[i][j]->MouseLeave += gcnew EventHandler(this, &GameForm::OnFriendCellMouseLeave);
                    }
                }
            }

            for (int i = 0; i < 10; i++)
            {
                for (int j = 0; j < 10; j++)
                {
                    if (enemyGrid[i][j] != nullptr)
                    {
                        enemyGrid[i][j]->Enabled = false;
                        enemyGrid[i][j]->BackColor = Color::FromArgb(100, 40, 50);
                        enemyGrid[i][j]->Text = L"";
                    }
                }
            }
        }

        void EnableFriendPlacementForPlayer2()
        {
            enemyBoard->Clear();
            currentShipIdx = 0;
            isPlacingHorizontal = true;

            for (int i = 0; i < 10; i++)
            {
                for (int j = 0; j < 10; j++)
                {
                    if (enemyGrid[i][j] != nullptr)
                    {
                        enemyGrid[i][j]->Enabled = true;
                        enemyGrid[i][j]->BackColor = Color::FromArgb(30, 60, 100);
                        enemyGrid[i][j]->Text = L"";
                        enemyGrid[i][j]->Tag = i * 10 + j;
                        enemyGrid[i][j]->Click += gcnew EventHandler(this, &GameForm::OnFriendPlaceShipClick);
                        enemyGrid[i][j]->MouseEnter += gcnew EventHandler(this, &GameForm::OnFriendCellMouseEnter);
                        enemyGrid[i][j]->MouseLeave += gcnew EventHandler(this, &GameForm::OnFriendCellMouseLeave);
                    }
                }
            }

            for (int i = 0; i < 10; i++)
            {
                for (int j = 0; j < 10; j++)
                {
                    if (playerGrid[i][j] != nullptr)
                    {
                        playerGrid[i][j]->Enabled = false;
                    }
                }
            }
        }

        void UpdatePlacementStatus()
        {
            array<int>^ currentShips = isPlayer1Placing ? player1Ships : player2Ships;

            if (currentShipIdx >= currentShips->Length)
            {
                if (isPlayer1Placing)
                {
                    isPlayer1Placing = false;

                    playerTitle->Text = String::Format(L"{0} - ГОТОВ", player1Name);
                    enemyTitle->Text = String::Format(L"{0} - РАССТАНОВКА", player2Name);
                    statusLabel->Text = L"ПЕРЕДАЙТЕ УСТРОЙСТВО ВТОРОМУ ИГРОКУ";
                    statusLabel->ForeColor = Color::Gold;

                    for (int i = 0; i < 10; i++)
                    {
                        for (int j = 0; j < 10; j++)
                        {
                            if (playerGrid[i][j] != nullptr && playerBoard->GetCell(i, j) == 1)
                            {
                                playerGrid[i][j]->BackColor = Color::FromArgb(30, 60, 100);
                            }
                        }
                    }

                    EnableFriendPlacementForPlayer2();
                    UpdatePlacementStatus();
                    return;
                }
                else
                {
                    isPlacingShips = false;
                    rotateButton->Visible = false;
                    resetPlacementButton->Visible = false;
                    isPlayerTurn = true;

                    playerTitle->Text = player1Name;
                    enemyTitle->Text = player2Name;

                    for (int i = 0; i < 10; i++)
                    {
                        for (int j = 0; j < 10; j++)
                        {
                            if (playerGrid[i][j] != nullptr)
                            {
                                if (playerBoard->GetCell(i, j) == 1)
                                {
                                    playerGrid[i][j]->BackColor = Color::FromArgb(30, 60, 100);
                                }
                                else if (playerBoard->GetCell(i, j) == 2)
                                {
                                    playerGrid[i][j]->BackColor = Color::OrangeRed;
                                }
                                else if (playerBoard->GetCell(i, j) == 3)
                                {
                                    playerGrid[i][j]->BackColor = Color::FromArgb(60, 60, 70);
                                }
                                playerGrid[i][j]->Enabled = false;
                            }

                            if (enemyGrid[i][j] != nullptr)
                            {
                                if (enemyBoard->GetCell(i, j) == 2)
                                {
                                    enemyGrid[i][j]->BackColor = Color::OrangeRed;
                                    enemyGrid[i][j]->Enabled = false;
                                }
                                else if (enemyBoard->GetCell(i, j) == 3)
                                {
                                    enemyGrid[i][j]->BackColor = Color::FromArgb(60, 60, 70);
                                    enemyGrid[i][j]->Enabled = false;
                                }
                                else
                                {
                                    enemyGrid[i][j]->BackColor = Color::FromArgb(100, 40, 50);
                                    enemyGrid[i][j]->Text = L"";
                                    enemyGrid[i][j]->Enabled = true;
                                    enemyGrid[i][j]->Click += gcnew EventHandler(this, &GameForm::OnFriendAttackClick);
                                }
                            }
                        }
                    }

                    UpdateFriendStatus();
                    UpdateScores();
                    return;
                }
            }

            currentShipSize = currentShips[currentShipIdx];
            String^ playerName = isPlayer1Placing ? player1Name : player2Name;
            String^ shipType = GetShipTypeName(currentShipSize);
            int shipsLeft = currentShips->Length - currentShipIdx;

            statusLabel->Text = String::Format(L"{0}: РАССТАВЬТЕ {1} КОРАБЛЬ | Осталось: {2} | Ориентация: {3}",
                playerName, shipType, shipsLeft, isPlacingHorizontal ? L"ГОРИЗОНТАЛЬ" : L"ВЕРТИКАЛЬ");
            statusLabel->ForeColor = Color::Gold;
        }

        void OnFriendPlaceShipClick(Object^ sender, EventArgs^ e)
        {
            if (!isPlacingShips) return;

            Button^ btn = safe_cast<Button^>(sender);
            int pos = safe_cast<int>(btn->Tag);
            int row = pos / 10;
            int col = pos % 10;

            GameBoard^ currentBoard = isPlayer1Placing ? playerBoard : enemyBoard;
            array<array<Button^>^>^ currentGrid = isPlayer1Placing ? playerGrid : enemyGrid;

            if (CanPlaceShip(currentBoard, row, col, currentShipSize, isPlacingHorizontal))
            {
                for (int i = 0; i < currentShipSize; i++)
                {
                    if (isPlacingHorizontal)
                        currentBoard->SetCell(row, col + i, 1);
                    else
                        currentBoard->SetCell(row + i, col, 1);
                }

                for (int i = 0; i < 10; i++)
                {
                    for (int j = 0; j < 10; j++)
                    {
                        if (currentBoard->GetCell(i, j) == 1)
                        {
                            currentGrid[i][j]->BackColor = Color::FromArgb(70, 130, 180);
                            currentGrid[i][j]->Text = L"";
                            currentGrid[i][j]->Enabled = false;
                        }
                    }
                }

                currentShipIdx++;
                UpdatePlacementStatus();
                if (animationTimer != nullptr) animationTimer->Start();
            }
            else
            {
                statusLabel->Text = L"НЕЛЬЗЯ РАЗМЕСТИТЬ КОРАБЛЬ ЗДЕСЬ";
                statusLabel->ForeColor = Color::Red;
                if (animationTimer != nullptr) animationTimer->Start();
            }
        }

        bool CanPlaceShip(GameBoard^ board, int row, int col, int size, bool horizontal)
        {
            if (horizontal && col + size > 10) return false;
            if (!horizontal && row + size > 10) return false;

            for (int i = -1; i <= size; i++)
            {
                for (int j = -1; j <= 1; j++)
                {
                    int r = horizontal ? row + j : row + i;
                    int c = horizontal ? col + i : col + j;
                    if (r >= 0 && r < 10 && c >= 0 && c < 10)
                    {
                        if (board->GetCell(r, c) == 1)
                            return false;
                    }
                }
            }

            for (int i = 0; i < size; i++)
            {
                int r = horizontal ? row : row + i;
                int c = horizontal ? col + i : col;
                if (board->GetCell(r, c) != 0)
                    return false;
            }

            return true;
        }

        void OnFriendCellMouseEnter(Object^ sender, EventArgs^ e)
        {
            if (!isPlacingShips) return;

            Button^ btn = safe_cast<Button^>(sender);
            int pos = safe_cast<int>(btn->Tag);
            int row = pos / 10;
            int col = pos % 10;

            GameBoard^ currentBoard = isPlayer1Placing ? playerBoard : enemyBoard;
            array<array<Button^>^>^ currentGrid = isPlayer1Placing ? playerGrid : enemyGrid;

            if (CanPlaceShip(currentBoard, row, col, currentShipSize, isPlacingHorizontal))
            {
                for (int i = 0; i < currentShipSize; i++)
                {
                    int r = isPlacingHorizontal ? row : row + i;
                    int c = isPlacingHorizontal ? col + i : col;

                    if (r >= 0 && r < 10 && c >= 0 && c < 10 && currentBoard->GetCell(r, c) == 0)
                    {
                        currentGrid[r][c]->BackColor = Color::FromArgb(100, 200, 100);
                    }
                }
            }
        }

        void OnFriendCellMouseLeave(Object^ sender, EventArgs^ e)
        {
            if (!isPlacingShips) return;

            Button^ btn = safe_cast<Button^>(sender);
            int pos = safe_cast<int>(btn->Tag);
            int row = pos / 10;
            int col = pos % 10;

            array<array<Button^>^>^ currentGrid = isPlayer1Placing ? playerGrid : enemyGrid;
            GameBoard^ currentBoard = isPlayer1Placing ? playerBoard : enemyBoard;

            for (int i = 0; i < currentShipSize; i++)
            {
                int r = isPlacingHorizontal ? row : row + i;
                int c = isPlacingHorizontal ? col + i : col;

                if (r >= 0 && r < 10 && c >= 0 && c < 10)
                {
                    if (currentBoard->GetCell(r, c) == 0)
                    {
                        currentGrid[r][c]->BackColor = Color::FromArgb(30, 60, 100);
                    }
                    else if (currentBoard->GetCell(r, c) == 1)
                    {
                        currentGrid[r][c]->BackColor = Color::FromArgb(70, 130, 180);
                    }
                }
            }
        }

        void OnFriendAttackClick(Object^ sender, EventArgs^ e)
        {
            if (isPlacingShips) return;
            if (!isPlayerTurn) return;

            Button^ btn = safe_cast<Button^>(sender);
            int pos = safe_cast<int>(btn->Tag);
            int row = pos / 10;
            int col = pos % 10;

            if (enemyBoard->GetCell(row, col) >= 2) return;

            int shotResult = enemyBoard->Shoot(row, col);

            if (shotResult == 1)
            {
                btn->BackColor = Color::OrangeRed;
                btn->Enabled = false;

                statusLabel->Text = String::Format(L"ПОПАДАНИЕ! КЛЕТКА [{0},{1}]", row + 1, col + 1);
                statusLabel->ForeColor = Color::Lime;

                if (IsEnemyShipDestroyed(row, col))
                {
                    HighlightDestroyedEnemyShip(row, col);
                    statusLabel->Text = L"КОРАБЛЬ УНИЧТОЖЕН! ДОПОЛНИТЕЛЬНЫЙ ХОД";
                    statusLabel->ForeColor = Color::Magenta;
                }

                UpdateScores();

                if (enemyBoard->IsDefeated())
                {
                    totalGamesPlayed++;
                    totalPlayerWins++;
                    SaveStats();
                    UpdateStatsDisplay();
                    SaveGameResult(player1Name, player2Name, playerBoard->GetShipsCount(), enemyBoard->GetShipsCount(), !isFriendGame);
                    ShowAnimatedResult(true, player1Name, player2Name, playerBoard->GetShipsCount(), enemyBoard->GetShipsCount());
                    return;
                }

                if (animationTimer != nullptr) animationTimer->Start();
            }
            else
            {
                btn->BackColor = Color::FromArgb(60, 60, 70);
                btn->Enabled = false;

                statusLabel->Text = L"ПРОМАХ! ХОД ПЕРЕХОДИТ ВТОРОМУ ИГРОКУ";
                statusLabel->ForeColor = Color::Yellow;

                isPlayerTurn = false;
                UpdateFriendStatus();

                for (int i = 0; i < 10; i++)
                {
                    for (int j = 0; j < 10; j++)
                    {
                        if (playerGrid[i][j] != nullptr && playerBoard->GetCell(i, j) < 2)
                        {
                            playerGrid[i][j]->Enabled = true;
                            playerGrid[i][j]->Click += gcnew EventHandler(this, &GameForm::OnPlayer2AttackClick);
                            playerGrid[i][j]->BackColor = Color::FromArgb(30, 60, 100);
                            playerGrid[i][j]->Text = L"";
                        }
                    }
                }
                if (animationTimer != nullptr) animationTimer->Start();
            }
        }

        void OnPlayer2AttackClick(Object^ sender, EventArgs^ e)
        {
            if (isPlacingShips) return;
            if (isPlayerTurn) return;

            Button^ btn = safe_cast<Button^>(sender);
            int pos = safe_cast<int>(btn->Tag);
            int row = pos / 10;
            int col = pos % 10;

            if (playerBoard->GetCell(row, col) >= 2) return;

            int shotResult = playerBoard->Shoot(row, col);

            if (shotResult == 1)
            {
                btn->BackColor = Color::OrangeRed;
                btn->Enabled = false;

                statusLabel->Text = String::Format(L"ПОПАДАНИЕ! КЛЕТКА [{0},{1}]", row + 1, col + 1);
                statusLabel->ForeColor = Color::Lime;

                if (IsPlayerShipDestroyed(row, col))
                {
                    HighlightDestroyedPlayerShip(row, col);
                    statusLabel->Text = L"КОРАБЛЬ УНИЧТОЖЕН! ДОПОЛНИТЕЛЬНЫЙ ХОД";
                    statusLabel->ForeColor = Color::Magenta;
                }

                UpdateScores();

                if (playerBoard->IsDefeated())
                {
                    totalGamesPlayed++;
                    totalComputerWins++;
                    SaveStats();
                    UpdateStatsDisplay();
                    SaveGameResult(player2Name, player1Name, playerBoard->GetShipsCount(), enemyBoard->GetShipsCount(), !isFriendGame);
                    ShowAnimatedResult(false, player1Name, player2Name, playerBoard->GetShipsCount(), enemyBoard->GetShipsCount());
                    return;
                }

                if (animationTimer != nullptr) animationTimer->Start();
            }
            else
            {
                btn->BackColor = Color::FromArgb(60, 60, 70);
                btn->Enabled = false;

                statusLabel->Text = L"ПРОМАХ! ХОД ПЕРЕХОДИТ ПЕРВОМУ ИГРОКУ";
                statusLabel->ForeColor = Color::Yellow;

                for (int i = 0; i < 10; i++)
                {
                    for (int j = 0; j < 10; j++)
                    {
                        if (playerGrid[i][j] != nullptr)
                        {
                            playerGrid[i][j]->Enabled = false;
                            playerGrid[i][j]->Click -= gcnew EventHandler(this, &GameForm::OnPlayer2AttackClick);
                        }
                    }
                }

                isPlayerTurn = true;
                UpdateFriendStatus();
                if (animationTimer != nullptr) animationTimer->Start();
            }
        }

        // ==================== РЕЖИМ С КОМПЬЮТЕРОМ ====================

        void StartComputerGame()
        {
            isPlacingShips = true;
            playerBoard->Clear();
            enemyBoard->Clear();
            currentShipIdx = 0;
            isPlacingHorizontal = true;

            rotateButton->Visible = true;
            resetPlacementButton->Visible = true;

            aiPlayer->Reset();

            playerTitle->Text = String::Format(L"{0} - РАССТАНОВКА", player1Name);
            enemyTitle->Text = L"КОМПЬЮТЕР";
            playerTitle->ForeColor = Color::FromArgb(100, 200, 255);
            enemyTitle->ForeColor = Color::FromArgb(255, 150, 100);

            PlaceComputerShips();

            for (int i = 0; i < 10; i++)
            {
                for (int j = 0; j < 10; j++)
                {
                    if (playerGrid[i][j] != nullptr)
                    {
                        playerGrid[i][j]->Enabled = true;
                        playerGrid[i][j]->BackColor = Color::FromArgb(30, 60, 100);
                        playerGrid[i][j]->Text = L"";
                        playerGrid[i][j]->Tag = i * 10 + j;
                        playerGrid[i][j]->Click += gcnew EventHandler(this, &GameForm::OnComputerPlaceShipClick);
                        playerGrid[i][j]->MouseEnter += gcnew EventHandler(this, &GameForm::OnComputerCellMouseEnter);
                        playerGrid[i][j]->MouseLeave += gcnew EventHandler(this, &GameForm::OnComputerCellMouseLeave);
                    }
                    if (enemyGrid[i][j] != nullptr)
                    {
                        enemyGrid[i][j]->Enabled = false;
                        enemyGrid[i][j]->BackColor = Color::FromArgb(100, 40, 50);
                        enemyGrid[i][j]->Text = L"";
                    }
                }
            }

            UpdateComputerPlacementStatus();
        }

        void PlaceComputerShips()
        {
            enemyBoard->Clear();
            array<int>^ ships = gcnew array<int> { 4, 3, 3, 2, 2, 2, 1, 1, 1, 1 };

            for each (int size in ships)
            {
                bool placed = false;
                int attempts = 0;

                while (!placed && attempts < 1000)
                {
                    attempts++;
                    int row = rand->Next(10);
                    int col = rand->Next(10);
                    bool horizontal = (rand->Next(2) == 0);

                    if (CanPlaceShip(enemyBoard, row, col, size, horizontal))
                    {
                        for (int i = 0; i < size; i++)
                        {
                            if (horizontal)
                                enemyBoard->SetCell(row, col + i, 1);
                            else
                                enemyBoard->SetCell(row + i, col, 1);
                        }
                        placed = true;
                    }
                }

                if (!placed)
                {
                    PlaceComputerShips();
                    return;
                }
            }
        }

        void UpdateComputerPlacementStatus()
        {
            if (currentShipIdx >= player1Ships->Length)
            {
                isPlacingShips = false;
                rotateButton->Visible = false;
                resetPlacementButton->Visible = false;

                for (int i = 0; i < 10; i++)
                {
                    for (int j = 0; j < 10; j++)
                    {
                        if (playerGrid[i][j] != nullptr && playerBoard->GetCell(i, j) == 1)
                        {
                            playerGrid[i][j]->BackColor = Color::FromArgb(30, 60, 100);
                        }
                        playerGrid[i][j]->Enabled = false;
                    }
                }

                for (int i = 0; i < 10; i++)
                {
                    for (int j = 0; j < 10; j++)
                    {
                        if (enemyGrid[i][j] != nullptr && enemyBoard->GetCell(i, j) < 2)
                        {
                            enemyGrid[i][j]->Enabled = true;
                            enemyGrid[i][j]->BackColor = Color::FromArgb(100, 40, 50);
                            enemyGrid[i][j]->Text = L"";
                            enemyGrid[i][j]->Click += gcnew EventHandler(this, &GameForm::OnComputerGameAttack);
                        }
                    }
                }

                UpdateStatus();
                UpdateScores();
                return;
            }

            currentShipSize = player1Ships[currentShipIdx];
            String^ shipType = GetShipTypeName(currentShipSize);
            int shipsLeft = player1Ships->Length - currentShipIdx;

            statusLabel->Text = String::Format(L"РАССТАВЬТЕ {0} КОРАБЛЬ | Осталось: {1} | Ориентация: {2}",
                shipType, shipsLeft, isPlacingHorizontal ? L"ГОРИЗОНТАЛЬ" : L"ВЕРТИКАЛЬ");
            statusLabel->ForeColor = Color::Gold;
        }

        void OnComputerPlaceShipClick(Object^ sender, EventArgs^ e)
        {
            if (!isPlacingShips) return;

            Button^ btn = safe_cast<Button^>(sender);
            int pos = safe_cast<int>(btn->Tag);
            int row = pos / 10;
            int col = pos % 10;

            if (CanPlaceShip(playerBoard, row, col, currentShipSize, isPlacingHorizontal))
            {
                for (int i = 0; i < currentShipSize; i++)
                {
                    if (isPlacingHorizontal)
                        playerBoard->SetCell(row, col + i, 1);
                    else
                        playerBoard->SetCell(row + i, col, 1);
                }

                for (int i = 0; i < 10; i++)
                {
                    for (int j = 0; j < 10; j++)
                    {
                        if (playerBoard->GetCell(i, j) == 1)
                        {
                            playerGrid[i][j]->BackColor = Color::FromArgb(70, 130, 180);
                            playerGrid[i][j]->Text = L"";
                            playerGrid[i][j]->Enabled = false;
                        }
                    }
                }

                currentShipIdx++;
                UpdateComputerPlacementStatus();
                if (animationTimer != nullptr) animationTimer->Start();
            }
            else
            {
                statusLabel->Text = L"НЕЛЬЗЯ РАЗМЕСТИТЬ КОРАБЛЬ ЗДЕСЬ";
                statusLabel->ForeColor = Color::Red;
                if (animationTimer != nullptr) animationTimer->Start();
            }
        }

        void OnComputerCellMouseEnter(Object^ sender, EventArgs^ e)
        {
            if (!isPlacingShips) return;

            Button^ btn = safe_cast<Button^>(sender);
            int pos = safe_cast<int>(btn->Tag);
            int row = pos / 10;
            int col = pos % 10;

            if (CanPlaceShip(playerBoard, row, col, currentShipSize, isPlacingHorizontal))
            {
                for (int i = 0; i < currentShipSize; i++)
                {
                    int r = isPlacingHorizontal ? row : row + i;
                    int c = isPlacingHorizontal ? col + i : col;

                    if (r >= 0 && r < 10 && c >= 0 && c < 10 && playerBoard->GetCell(r, c) == 0)
                    {
                        playerGrid[r][c]->BackColor = Color::FromArgb(100, 200, 100);
                    }
                }
            }
        }

        void OnComputerCellMouseLeave(Object^ sender, EventArgs^ e)
        {
            if (!isPlacingShips) return;

            Button^ btn = safe_cast<Button^>(sender);
            int pos = safe_cast<int>(btn->Tag);
            int row = pos / 10;
            int col = pos % 10;

            for (int i = 0; i < currentShipSize; i++)
            {
                int r = isPlacingHorizontal ? row : row + i;
                int c = isPlacingHorizontal ? col + i : col;

                if (r >= 0 && r < 10 && c >= 0 && c < 10)
                {
                    if (playerBoard->GetCell(r, c) == 0)
                    {
                        playerGrid[r][c]->BackColor = Color::FromArgb(30, 60, 100);
                    }
                    else if (playerBoard->GetCell(r, c) == 1)
                    {
                        playerGrid[r][c]->BackColor = Color::FromArgb(70, 130, 180);
                    }
                }
            }
        }

        void OnComputerGameAttack(Object^ sender, EventArgs^ e)
        {
            if (isPlacingShips) return;
            if (!isPlayerTurn) return;

            Button^ btn = safe_cast<Button^>(sender);
            int pos = safe_cast<int>(btn->Tag);
            int row = pos / 10;
            int col = pos % 10;

            if (enemyBoard->GetCell(row, col) >= 2) return;

            int shotResult = enemyBoard->Shoot(row, col);

            if (shotResult == 1)
            {
                btn->BackColor = Color::OrangeRed;
                btn->Enabled = false;

                statusLabel->Text = String::Format(L"ПОПАДАНИЕ! КЛЕТКА [{0},{1}]", row + 1, col + 1);
                statusLabel->ForeColor = Color::Lime;

                if (IsEnemyShipDestroyed(row, col))
                {
                    HighlightDestroyedEnemyShip(row, col);
                    statusLabel->Text = L"КОРАБЛЬ УНИЧТОЖЕН! ДОПОЛНИТЕЛЬНЫЙ ХОД";
                    statusLabel->ForeColor = Color::Magenta;
                }

                UpdateScores();

                if (enemyBoard->IsDefeated())
                {
                    totalGamesPlayed++;
                    totalPlayerWins++;
                    SaveStats();
                    UpdateStatsDisplay();
                    SaveGameResult(player1Name, player2Name, playerBoard->GetShipsCount(), enemyBoard->GetShipsCount(), !isFriendGame);
                    ShowAnimatedResult(true, player1Name, player2Name, playerBoard->GetShipsCount(), enemyBoard->GetShipsCount());
                    return;
                }

                if (animationTimer != nullptr) animationTimer->Start();
            }
            else
            {
                btn->BackColor = Color::FromArgb(60, 60, 70);
                btn->Enabled = false;

                statusLabel->Text = L"ПРОМАХ! ХОД КОМПЬЮТЕРА";
                statusLabel->ForeColor = Color::Yellow;

                isPlayerTurn = false;
                UpdateStatus();
                this->Refresh();
                Thread::Sleep(500);

                ComputerTurn();
                if (animationTimer != nullptr) animationTimer->Start();
            }

            UpdateScores();
        }

        void ComputerTurn()
        {
            if (isPlacingShips) return;
            if (isPlayerTurn) return;
            if (playerBoard->IsDefeated()) return;

            statusLabel->Text = L"ХОД КОМПЬЮТЕРА";
            statusLabel->ForeColor = Color::Cyan;
            this->Refresh();
            Thread::Sleep(600);

            int row, col;
            aiPlayer->GetMove(row, col, playerBoard);

            int computerShot = playerBoard->Shoot(row, col);
            bool isHit = (computerShot == 1);

            for (int i = 0; i < 10; i++)
            {
                for (int j = 0; j < 10; j++)
                {
                    int val = playerBoard->GetCell(i, j);
                    if (val == 2)
                    {
                        playerGrid[i][j]->BackColor = Color::OrangeRed;
                    }
                    else if (val == 3)
                    {
                        playerGrid[i][j]->BackColor = Color::FromArgb(60, 60, 70);
                    }
                }
            }

            UpdateScores();

            if (isHit)
            {
                statusLabel->Text = String::Format(L"КОМПЬЮТЕР ПОПАЛ В КЛЕТКУ [{0},{1}]", row + 1, col + 1);
                statusLabel->ForeColor = Color::Red;
                this->Refresh();
                Thread::Sleep(600);

                if (playerBoard->IsDefeated())
                {
                    totalGamesPlayed++;
                    totalComputerWins++;
                    SaveStats();
                    UpdateStatsDisplay();
                    SaveGameResult(player2Name, player1Name, playerBoard->GetShipsCount(), enemyBoard->GetShipsCount(), !isFriendGame);
                    ShowAnimatedResult(false, player1Name, player2Name, playerBoard->GetShipsCount(), enemyBoard->GetShipsCount());
                    return;
                }

                bool wasDestroyed = IsPlayerShipDestroyed(row, col);
                aiPlayer->RecordHit(row, col, true, playerBoard);

                if (wasDestroyed)
                {
                    statusLabel->Text = L"КОРАБЛЬ УНИЧТОЖЕН! КОМПЬЮТЕР ПРОДОЛЖАЕТ АТАКУ";
                    statusLabel->ForeColor = Color::Magenta;
                    this->Refresh();
                    Thread::Sleep(800);
                }

                ComputerTurn();
            }
            else
            {
                statusLabel->Text = String::Format(L"КОМПЬЮТЕР ПРОМАХНУЛСЯ! КЛЕТКА [{0},{1}]", row + 1, col + 1);
                statusLabel->ForeColor = Color::Yellow;
                this->Refresh();
                Thread::Sleep(600);

                aiPlayer->RecordHit(row, col, false, playerBoard);

                isPlayerTurn = true;
                UpdateStatus();
            }
        }

        // ==================== ОБЩИЕ ФУНКЦИИ ====================

        bool IsEnemyShipDestroyed(int hitRow, int hitCol)
        {
            List<Point>^ shipCells = gcnew List<Point>();
            FindEnemyShipCells(hitRow, hitCol, shipCells);

            for each (Point p in shipCells)
            {
                if (enemyBoard->GetCell(p.X, p.Y) != 2)
                    return false;
            }
            return true;
        }

        bool IsPlayerShipDestroyed(int hitRow, int hitCol)
        {
            List<Point>^ shipCells = gcnew List<Point>();
            FindPlayerShipCells(hitRow, hitCol, shipCells);

            for each (Point p in shipCells)
            {
                if (playerBoard->GetCell(p.X, p.Y) != 2)
                    return false;
            }
            return true;
        }

        void FindEnemyShipCells(int row, int col, List<Point>^ shipCells)
        {
            if (shipCells->Contains(Point(row, col)))
                return;

            shipCells->Add(Point(row, col));

            if (row > 0 && enemyBoard->GetCell(row - 1, col) == 2)
                FindEnemyShipCells(row - 1, col, shipCells);
            if (row < 9 && enemyBoard->GetCell(row + 1, col) == 2)
                FindEnemyShipCells(row + 1, col, shipCells);
            if (col > 0 && enemyBoard->GetCell(row, col - 1) == 2)
                FindEnemyShipCells(row, col - 1, shipCells);
            if (col < 9 && enemyBoard->GetCell(row, col + 1) == 2)
                FindEnemyShipCells(row, col + 1, shipCells);
        }

        void FindPlayerShipCells(int row, int col, List<Point>^ shipCells)
        {
            if (shipCells->Contains(Point(row, col)))
                return;

            shipCells->Add(Point(row, col));

            if (row > 0 && playerBoard->GetCell(row - 1, col) == 2)
                FindPlayerShipCells(row - 1, col, shipCells);
            if (row < 9 && playerBoard->GetCell(row + 1, col) == 2)
                FindPlayerShipCells(row + 1, col, shipCells);
            if (col > 0 && playerBoard->GetCell(row, col - 1) == 2)
                FindPlayerShipCells(row, col - 1, shipCells);
            if (col < 9 && playerBoard->GetCell(row, col + 1) == 2)
                FindPlayerShipCells(row, col + 1, shipCells);
        }

        void HighlightDestroyedEnemyShip(int hitRow, int hitCol)
        {
            List<Point>^ shipCells = gcnew List<Point>();
            FindEnemyShipCells(hitRow, hitCol, shipCells);

            for each (Point p in shipCells)
            {
                for (int i = -1; i <= 1; i++)
                {
                    for (int j = -1; j <= 1; j++)
                    {
                        int newRow = p.X + i;
                        int newCol = p.Y + j;
                        if (newRow >= 0 && newRow < 10 && newCol >= 0 && newCol < 10)
                        {
                            if (enemyBoard->GetCell(newRow, newCol) == 0)
                            {
                                enemyBoard->SetCell(newRow, newCol, 3);
                                if (enemyGrid[newRow][newCol] != nullptr)
                                {
                                    enemyGrid[newRow][newCol]->BackColor = Color::FromArgb(60, 60, 70);
                                    enemyGrid[newRow][newCol]->Enabled = false;
                                }
                            }
                        }
                    }
                }
            }
        }

        void HighlightDestroyedPlayerShip(int hitRow, int hitCol)
        {
            List<Point>^ shipCells = gcnew List<Point>();
            FindPlayerShipCells(hitRow, hitCol, shipCells);

            for each (Point p in shipCells)
            {
                for (int i = -1; i <= 1; i++)
                {
                    for (int j = -1; j <= 1; j++)
                    {
                        int newRow = p.X + i;
                        int newCol = p.Y + j;
                        if (newRow >= 0 && newRow < 10 && newCol >= 0 && newCol < 10)
                        {
                            if (playerBoard->GetCell(newRow, newCol) == 0)
                            {
                                playerBoard->SetCell(newRow, newCol, 3);
                                if (playerGrid[newRow][newCol] != nullptr)
                                {
                                    playerGrid[newRow][newCol]->BackColor = Color::FromArgb(60, 60, 70);
                                    playerGrid[newRow][newCol]->Enabled = false;
                                }
                            }
                        }
                    }
                }
            }
        }

        void UpdateScores()
        {
            if (playerScoreLabel == nullptr || enemyScoreLabel == nullptr) return;

            int playerShips = playerBoard->GetShipsCount();
            int enemyShips = enemyBoard->GetShipsCount();
            playerScoreLabel->Text = String::Format(L"КОРАБЛЕЙ: {0}", playerShips);
            enemyScoreLabel->Text = String::Format(L"КОРАБЛЕЙ: {0}", enemyShips);
        }

        void UpdateStatus()
        {
            if (isPlacingShips) return;
            if (statusLabel == nullptr) return;

            if (isFriendGame)
            {
                UpdateFriendStatus();
            }
            else
            {
                if (isPlayerTurn)
                {
                    statusLabel->Text = L"ВАШ ХОД! АТАКУЙТЕ";
                    statusLabel->ForeColor = Color::Lime;
                }
                else
                {
                    statusLabel->Text = L"ХОД КОМПЬЮТЕРА";
                    statusLabel->ForeColor = Color::Orange;
                }
            }
        }

        void UpdateFriendStatus()
        {
            if (statusLabel == nullptr) return;

            if (isPlayerTurn)
            {
                statusLabel->Text = String::Format(L"ХОД {0} - АТАКУЙТЕ", player1Name->ToUpper());
                statusLabel->ForeColor = Color::Cyan;
            }
            else
            {
                statusLabel->Text = String::Format(L"ХОД {0} - АТАКУЙТЕ", player2Name->ToUpper());
                statusLabel->ForeColor = Color::Orange;
            }
        }

        String^ GetShipTypeName(int size)
        {
            switch (size)
            {
            case 4: return L"ЧЕТЫРЕХПАЛУБНЫЙ";
            case 3: return L"ТРЕХПАЛУБНЫЙ";
            case 2: return L"ДВУХПАЛУБНЫЙ";
            case 1: return L"ОДНОПАЛУБНЫЙ";
            default: return L"";
            }
        }

        // ==================== АНИМАЦИЯ РЕЗУЛЬТАТА ====================

        void ShowAnimatedResult(bool player1Won, String^ name1, String^ name2, int score1, int score2)
        {
            String^ winnerName = player1Won ? name1 : name2;
            String^ loserName = player1Won ? name2 : name1;
            int winnerScore = player1Won ? score1 : score2;
            int loserScore = player1Won ? score2 : score1;

            int winnerPoints = 20 - loserScore;
            int loserPoints = 20 - winnerScore;

            Form^ resultForm = gcnew Form();
            resultForm->Text = L"РЕЗУЛЬТАТ ИГРЫ";
            resultForm->Size = Drawing::Size(700, 650);
            resultForm->StartPosition = FormStartPosition::CenterParent;
            resultForm->MaximizeBox = false;
            resultForm->MinimizeBox = false;
            resultForm->BackColor = Color::FromArgb(15, 25, 45);
            resultForm->Tag = resultForm;

            // Установка иконки
            try
            {
                if (File::Exists("favicon.ico"))
                {
                    resultForm->Icon = gcnew System::Drawing::Icon("favicon.ico");
                }
            }
            catch (Exception^) {}

            Panel^ animationPanel = gcnew Panel();
            animationPanel->Size = Drawing::Size(700, 650);
            animationPanel->Location = Point(0, 0);
            animationPanel->BackColor = Color::Transparent;
            resultForm->Controls->Add(animationPanel);

            Random^ randPart = gcnew Random();
            array<Label^>^ particles = gcnew array<Label^>(60);
            array<Point>^ particleVelocities = gcnew array<Point>(60);

            array<Color>^ colors = gcnew array<Color> {
                Color::Gold, Color::Orange, Color::Yellow, Color::Red, Color::Lime, Color::Cyan, Color::Magenta
            };

            for (int i = 0; i < 60; i++)
            {
                particles[i] = gcnew Label();
                particles[i]->Text = (randPart->Next(0, 3) == 0) ? L"●" : ((randPart->Next(0, 2) == 0) ? L"♦" : L"■");
                particles[i]->Font = gcnew Drawing::Font(L"Segoe UI", randPart->Next(10, 20));
                particles[i]->ForeColor = colors[randPart->Next(0, colors->Length)];
                particles[i]->Size = Drawing::Size(20, 20);
                particles[i]->BackColor = Color::Transparent;
                particles[i]->Visible = false;
                animationPanel->Controls->Add(particles[i]);
                particleVelocities[i] = Point(randPart->Next(-3, 4), randPart->Next(2, 8));
            }

            Panel^ winnerPanel = gcnew Panel();
            winnerPanel->Size = Drawing::Size(400, 100);
            winnerPanel->BackColor = Color::FromArgb(0, 0, 0, 150);
            winnerPanel->BorderStyle = BorderStyle::None;

            Label^ winnerTitleLabel = gcnew Label();
            winnerTitleLabel->Font = gcnew Drawing::Font(L"Segoe UI", 18, FontStyle::Bold);
            winnerTitleLabel->ForeColor = Color::FromArgb(255, 200, 100);
            winnerTitleLabel->Text = L"ПОБЕДИТЕЛЬ";
            winnerTitleLabel->TextAlign = ContentAlignment::MiddleCenter;
            winnerTitleLabel->Size = Drawing::Size(380, 35);
            winnerTitleLabel->Location = Point(10, 10);
            winnerTitleLabel->BackColor = Color::Transparent;
            winnerPanel->Controls->Add(winnerTitleLabel);

            Label^ winnerNameLabel = gcnew Label();
            winnerNameLabel->Font = gcnew Drawing::Font(L"Segoe UI", 28, FontStyle::Bold);
            winnerNameLabel->ForeColor = player1Won ? Color::Gold : Color::LightGreen;
            winnerNameLabel->Text = winnerName->ToUpper();
            winnerNameLabel->TextAlign = ContentAlignment::MiddleCenter;
            winnerNameLabel->Size = Drawing::Size(380, 50);
            winnerNameLabel->Location = Point(10, 45);
            winnerNameLabel->BackColor = Color::Transparent;
            winnerPanel->Controls->Add(winnerNameLabel);

            resultForm->Controls->Add(winnerPanel);
            winnerPanel->BringToFront();

            Panel^ scoreCard = gcnew Panel();
            scoreCard->Size = Drawing::Size(300, 120);
            scoreCard->BackColor = Color::FromArgb(0, 0, 0, 100);
            scoreCard->BorderStyle = BorderStyle::FixedSingle;

            Label^ scoreTitle = gcnew Label();
            scoreTitle->Font = gcnew Drawing::Font(L"Segoe UI", 14, FontStyle::Bold);
            scoreTitle->ForeColor = Color::White;
            scoreTitle->Text = L"ИТОГОВЫЙ СЧЕТ";
            scoreTitle->TextAlign = ContentAlignment::MiddleCenter;
            scoreTitle->Size = Drawing::Size(280, 30);
            scoreTitle->Location = Point(10, 10);
            scoreTitle->BackColor = Color::Transparent;
            scoreCard->Controls->Add(scoreTitle);

            Label^ scoreValueLabel = gcnew Label();
            scoreValueLabel->Font = gcnew Drawing::Font(L"Segoe UI", 32, FontStyle::Bold);
            scoreValueLabel->ForeColor = Color::Gold;
            scoreValueLabel->Text = String::Format(L"{0}  :  {1}", winnerScore, loserScore);
            scoreValueLabel->TextAlign = ContentAlignment::MiddleCenter;
            scoreValueLabel->Size = Drawing::Size(280, 50);
            scoreValueLabel->Location = Point(10, 45);
            scoreValueLabel->BackColor = Color::Transparent;
            scoreCard->Controls->Add(scoreValueLabel);

            resultForm->Controls->Add(scoreCard);
            scoreCard->BringToFront();

            Panel^ pointsCard = gcnew Panel();
            pointsCard->Size = Drawing::Size(300, 100);
            pointsCard->BackColor = Color::FromArgb(0, 0, 0, 100);
            pointsCard->BorderStyle = BorderStyle::FixedSingle;

            Label^ pointsValueLabel = gcnew Label();
            pointsValueLabel->Font = gcnew Drawing::Font(L"Segoe UI", 18, FontStyle::Bold);
            pointsValueLabel->ForeColor = Color::Orange;
            pointsValueLabel->Text = String::Format(L"⭐ {0} : {1} ОЧКОВ ⭐", winnerName->ToUpper(), winnerPoints);
            pointsValueLabel->TextAlign = ContentAlignment::MiddleCenter;
            pointsValueLabel->Size = Drawing::Size(280, 60);
            pointsValueLabel->Location = Point(10, 20);
            pointsValueLabel->BackColor = Color::Transparent;
            pointsCard->Controls->Add(pointsValueLabel);

            resultForm->Controls->Add(pointsCard);
            pointsCard->BringToFront();

            Label^ statsLabel_Result = gcnew Label();
            statsLabel_Result->Font = gcnew Drawing::Font(L"Segoe UI", 12);
            statsLabel_Result->ForeColor = Color::FromArgb(180, 180, 180);
            statsLabel_Result->Text = String::Format(L"📊 ВСЕГО ИГР: {0} | ПОБЕД: {1} | ПОРАЖ.: {2}",
                totalGamesPlayed, totalPlayerWins, totalComputerWins);
            statsLabel_Result->TextAlign = ContentAlignment::MiddleCenter;
            statsLabel_Result->Size = Drawing::Size(400, 30);
            statsLabel_Result->BackColor = Color::FromArgb(0, 0, 0, 80);
            resultForm->Controls->Add(statsLabel_Result);
            statsLabel_Result->BringToFront();

            Button^ newGameBtn = gcnew Button();
            newGameBtn->Text = L"НОВАЯ ИГРА";
            newGameBtn->Size = Drawing::Size(180, 45);
            newGameBtn->BackColor = Color::FromArgb(0, 100, 150);
            newGameBtn->ForeColor = Color::White;
            newGameBtn->FlatStyle = FlatStyle::Flat;
            newGameBtn->Font = gcnew Drawing::Font(L"Segoe UI", 12, FontStyle::Bold);
            newGameBtn->Cursor = Cursors::Hand;
            newGameBtn->FlatAppearance->BorderSize = 0;
            newGameBtn->Click += gcnew EventHandler(this, &GameForm::NewGameFromResult);
            newGameBtn->Tag = resultForm;
            resultForm->Controls->Add(newGameBtn);
            newGameBtn->BringToFront();

            Button^ exitGameBtn = gcnew Button();
            exitGameBtn->Text = L"ВЫХОД";
            exitGameBtn->Size = Drawing::Size(180, 45);
            exitGameBtn->BackColor = Color::FromArgb(150, 30, 30);
            exitGameBtn->ForeColor = Color::White;
            exitGameBtn->FlatStyle = FlatStyle::Flat;
            exitGameBtn->Font = gcnew Drawing::Font(L"Segoe UI", 12, FontStyle::Bold);
            exitGameBtn->Cursor = Cursors::Hand;
            exitGameBtn->FlatAppearance->BorderSize = 0;
            exitGameBtn->Click += gcnew EventHandler(this, &GameForm::ExitFromResult);
            exitGameBtn->Tag = resultForm;
            resultForm->Controls->Add(exitGameBtn);
            exitGameBtn->BringToFront();

            winnerPanel->Location = Point(150, 30);
            scoreCard->Location = Point(200, 160);
            pointsCard->Location = Point(200, 290);
            statsLabel_Result->Location = Point(150, 410);
            newGameBtn->Location = Point(120, 470);
            exitGameBtn->Location = Point(400, 470);

            System::Windows::Forms::Timer^ particleTimer = gcnew System::Windows::Forms::Timer();
            particleTimer->Interval = 50;
            particleTimer->Tick += gcnew EventHandler(this, &GameForm::ParticleTimerTick);
            particleTimer->Tag = gcnew array<Object^> { particles, particleVelocities, randPart, colors, animationPanel };
            particleTimer->Start();

            System::Windows::Forms::Timer^ pulseTimer = gcnew System::Windows::Forms::Timer();
            pulseTimer->Interval = 200;
            pulseTimer->Tag = winnerPanel;
            pulseTimer->Tick += gcnew EventHandler(this, &GameForm::PulseTimerTick);
            pulseTimer->Start();

            resultForm->ShowDialog();

            particleTimer->Stop();
            pulseTimer->Stop();
            delete particleTimer;
            delete pulseTimer;

            this->Close();
        }

        void ParticleTimerTick(Object^ sender, EventArgs^ e)
        {
            System::Windows::Forms::Timer^ timer = safe_cast<System::Windows::Forms::Timer^>(sender);
            array<Object^>^ data = safe_cast<array<Object^>^>(timer->Tag);

            array<Label^>^ particles = safe_cast<array<Label^>^>(data[0]);
            array<Point>^ particleVelocities = safe_cast<array<Point>^>(data[1]);
            Random^ randPart = safe_cast<Random^>(data[2]);
            array<Color>^ colors = safe_cast<array<Color>^>(data[3]);

            static int particleFrame = 0;
            particleFrame++;

            if (particleFrame % 2 == 0)
            {
                for (int i = 0; i < 60; i++)
                {
                    if (!particles[i]->Visible && randPart->Next(0, 100) < 20)
                    {
                        particles[i]->Visible = true;
                        particles[i]->Text = (randPart->Next(0, 3) == 0) ? L"●" : ((randPart->Next(0, 2) == 0) ? L"♦" : L"■");
                        particles[i]->Location = Point(randPart->Next(0, 680), -20);
                        particles[i]->ForeColor = colors[randPart->Next(0, colors->Length)];
                        particles[i]->Font = gcnew Drawing::Font(L"Segoe UI", randPart->Next(10, 20));
                        particleVelocities[i] = Point(randPart->Next(-4, 5), randPart->Next(3, 10));
                    }
                }
            }

            for (int i = 0; i < 60; i++)
            {
                if (particles[i]->Visible)
                {
                    int newX = particles[i]->Location.X + particleVelocities[i].X;
                    int newY = particles[i]->Location.Y + particleVelocities[i].Y;
                    if (newY > 650 || newX < -20 || newX > 700)
                    {
                        particles[i]->Visible = false;
                    }
                    else
                    {
                        particles[i]->Location = Point(newX, newY);
                        if (particleFrame % 4 == 0)
                        {
                            particles[i]->ForeColor = colors[randPart->Next(0, colors->Length)];
                        }
                    }
                }
            }
        }

        void PulseTimerTick(Object^ sender, EventArgs^ e)
        {
            System::Windows::Forms::Timer^ timer = safe_cast<System::Windows::Forms::Timer^>(sender);
            Panel^ winnerPanel = safe_cast<Panel^>(timer->Tag);

            static int pulseStep = 0;
            pulseStep++;
            int newSize = 400 + (pulseStep % 8) * 2;
            winnerPanel->Size = Drawing::Size(newSize, 100);
            winnerPanel->Location = Point((700 - newSize) / 2, 30);

            if (pulseStep > 20)
            {
                pulseStep = 0;
            }
        }

        void NewGameFromResult(Object^ sender, EventArgs^ e)
        {
            Button^ btn = safe_cast<Button^>(sender);
            Form^ resultForm = safe_cast<Form^>(btn->Tag);
            if (resultForm != nullptr)
            {
                resultForm->Close();
            }
            OnRestartClick(nullptr, nullptr);
        }

        void ExitFromResult(Object^ sender, EventArgs^ e)
        {
            Button^ btn = safe_cast<Button^>(sender);
            Form^ resultForm = safe_cast<Form^>(btn->Tag);
            if (resultForm != nullptr)
            {
                resultForm->Close();
            }
            this->Close();
        }

        // ==================== ОБРАБОТЧИКИ КНОПОК ====================

        void OnHelpClick(Object^ sender, EventArgs^ e)
        {
            HelpForm^ help = gcnew HelpForm();
            help->ShowDialog(this);
            // И открываем CHM файл
            String^ path =" C:\Users\Lera\OneDrive\Desktop\C++\SeaBattle2\SeaBattle2help.chm";
        }

        void OnRotateClick(Object^ sender, EventArgs^ e)
        {
            if (isPlacingShips)
            {
                isPlacingHorizontal = !isPlacingHorizontal;

                if (isFriendGame)
                    UpdatePlacementStatus();
                else
                    UpdateComputerPlacementStatus();

                if (animationTimer != nullptr) animationTimer->Start();
            }
        }

        void OnResetPlacementClick(Object^ sender, EventArgs^ e)
        {
            if (isPlacingShips)
            {
                if (isFriendGame)
                {
                    if (isPlayer1Placing)
                    {
                        playerBoard->Clear();
                        for (int i = 0; i < 10; i++)
                        {
                            for (int j = 0; j < 10; j++)
                            {
                                if (playerGrid[i][j] != nullptr)
                                {
                                    playerGrid[i][j]->BackColor = Color::FromArgb(30, 60, 100);
                                    playerGrid[i][j]->Text = L"";
                                    playerGrid[i][j]->Enabled = true;
                                    playerGrid[i][j]->Click += gcnew EventHandler(this, &GameForm::OnFriendPlaceShipClick);
                                    playerGrid[i][j]->MouseEnter += gcnew EventHandler(this, &GameForm::OnFriendCellMouseEnter);
                                    playerGrid[i][j]->MouseLeave += gcnew EventHandler(this, &GameForm::OnFriendCellMouseLeave);
                                }
                            }
                        }
                        currentShipIdx = 0;
                        isPlacingHorizontal = true;
                        UpdatePlacementStatus();
                    }
                    else
                    {
                        enemyBoard->Clear();
                        for (int i = 0; i < 10; i++)
                        {
                            for (int j = 0; j < 10; j++)
                            {
                                if (enemyGrid[i][j] != nullptr)
                                {
                                    enemyGrid[i][j]->BackColor = Color::FromArgb(30, 60, 100);
                                    enemyGrid[i][j]->Text = L"";
                                    enemyGrid[i][j]->Enabled = true;
                                    enemyGrid[i][j]->Click += gcnew EventHandler(this, &GameForm::OnFriendPlaceShipClick);
                                    enemyGrid[i][j]->MouseEnter += gcnew EventHandler(this, &GameForm::OnFriendCellMouseEnter);
                                    enemyGrid[i][j]->MouseLeave += gcnew EventHandler(this, &GameForm::OnFriendCellMouseLeave);
                                }
                            }
                        }
                        currentShipIdx = 0;
                        isPlacingHorizontal = true;
                        UpdatePlacementStatus();
                    }
                }
                else
                {
                    playerBoard->Clear();
                    currentShipIdx = 0;
                    isPlacingHorizontal = true;

                    for (int i = 0; i < 10; i++)
                    {
                        for (int j = 0; j < 10; j++)
                        {
                            if (playerGrid[i][j] != nullptr)
                            {
                                playerGrid[i][j]->BackColor = Color::FromArgb(30, 60, 100);
                                playerGrid[i][j]->Text = L"";
                                playerGrid[i][j]->Enabled = true;
                                playerGrid[i][j]->Click += gcnew EventHandler(this, &GameForm::OnComputerPlaceShipClick);
                                playerGrid[i][j]->MouseEnter += gcnew EventHandler(this, &GameForm::OnComputerCellMouseEnter);
                                playerGrid[i][j]->MouseLeave += gcnew EventHandler(this, &GameForm::OnComputerCellMouseLeave);
                            }
                        }
                    }

                    UpdateComputerPlacementStatus();
                }
                if (animationTimer != nullptr) animationTimer->Start();
            }
        }

        void ToggleFullScreen(Object^ sender, EventArgs^ e)
        {
            isFullScreen = !isFullScreen;
            if (isFullScreen)
            {
                this->FormBorderStyle = System::Windows::Forms::FormBorderStyle::None;
                this->WindowState = System::Windows::Forms::FormWindowState::Maximized;
                if (fullScreenBtn != nullptr) fullScreenBtn->Text = L"ВЫХОД";
            }
            else
            {
                this->FormBorderStyle = System::Windows::Forms::FormBorderStyle::Sizable;
                this->WindowState = System::Windows::Forms::FormWindowState::Normal;
                if (fullScreenBtn != nullptr) fullScreenBtn->Text = L"ПОЛНЫЙ ЭКРАН";
            }
        }

        void OnKeyDown(Object^ sender, KeyEventArgs^ e)
        {
            if (e->KeyCode == Keys::F11) ToggleFullScreen(nullptr, nullptr);
            if (e->KeyCode == Keys::Escape && isFullScreen) ToggleFullScreen(nullptr, nullptr);
            if (isPlacingShips && e->KeyCode == Keys::R) OnRotateClick(nullptr, nullptr);
        }

        void OnExitClick(Object^ sender, EventArgs^ e)
        {
            System::Windows::Forms::DialogResult result = MessageBox::Show(this, L"Вы уверены, что хотите выйти?",
                L"Подтверждение", MessageBoxButtons::YesNo, MessageBoxIcon::Question);
            if (result == System::Windows::Forms::DialogResult::Yes)
            {
                this->Close();
            }
        }

        void OnRestartClick(Object^ sender, EventArgs^ e)
        {
            System::Windows::Forms::DialogResult result = MessageBox::Show(this, L"Начать новую игру?",
                L"Новая игра", MessageBoxButtons::YesNo, MessageBoxIcon::Question);
            if (result == System::Windows::Forms::DialogResult::Yes)
            {
                playerBoard->Clear();
                enemyBoard->Clear();
                isPlayerTurn = true;
                isPlacingShips = true;
                isPlayer1Placing = true;
                currentShipIdx = 0;
                isPlacingHorizontal = true;

                if (rotateButton != nullptr) rotateButton->Visible = true;
                if (resetPlacementButton != nullptr) resetPlacementButton->Visible = true;

                DrawGrids();
                DrawGridLabels();

                if (isFriendGame)
                {
                    StartFriendGame();
                }
                else
                {
                    StartComputerGame();
                }
            }
        }
    };
}