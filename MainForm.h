#pragma once
#include "GameForm.h"
#include "RulesForm.h"

using namespace System;
using namespace System::Windows::Forms;
using namespace System::Drawing;

namespace SeaBattle {

    public ref class MainForm : public Form
    {
    private:
        Button^ btnComputer;
        Button^ btnFriend;
        Button^ btnRules;
        Button^ btnExit;
        Label^ lblTitle;
        Panel^ titlePanel;

    public:
        MainForm()
        {
            InitializeComponent();
        }

    private:
        void InitializeComponent()
        {
            this->Text = L"МОРСКОЙ БОЙ";
            this->Size = Drawing::Size(900, 700);
            this->StartPosition = FormStartPosition::CenterScreen;
            this->BackColor = Color::FromArgb(15, 25, 45);
            this->MaximizeBox = false;
            // Заголовочная панель
            titlePanel = gcnew Panel();
            titlePanel->Dock = DockStyle::Top;
            titlePanel->Height = 120;
            titlePanel->BackColor = Color::FromArgb(0, 20, 40);

            lblTitle = gcnew Label();
            lblTitle->Text = L"⚓ МОРСКОЙ БОЙ ⚓";
            lblTitle->Font = gcnew Drawing::Font(L"Segoe UI", 48, FontStyle::Bold | FontStyle::Italic);
            lblTitle->ForeColor = Color::Gold;
            lblTitle->AutoSize = true;
            lblTitle->Location = Point(220, 35);

            titlePanel->Controls->Add(lblTitle);

            // Кнопки
            btnComputer = gcnew Button();
            btnComputer->Text = L"🎮 ПРОТИВ КОМПЬЮТЕРА 🎮";
            btnComputer->Size = Drawing::Size(400, 80);
            btnComputer->Location = Point(250, 200);
            btnComputer->BackColor = Color::FromArgb(0, 80, 120);
            btnComputer->ForeColor = Color::White;
            btnComputer->Font = gcnew Drawing::Font(L"Segoe UI", 16, FontStyle::Bold);
            btnComputer->FlatStyle = FlatStyle::Flat;
            btnComputer->FlatAppearance->BorderSize = 2;
            btnComputer->FlatAppearance->BorderColor = Color::Gold;
            btnComputer->Cursor = Cursors::Hand;
            btnComputer->Click += gcnew EventHandler(this, &MainForm::OnComputerClick);

            btnFriend = gcnew Button();
            btnFriend->Text = L"👥 ПРОТИВ ДРУГА 👥";
            btnFriend->Size = Drawing::Size(400, 80);
            btnFriend->Location = Point(250, 320);
            btnFriend->BackColor = Color::FromArgb(120, 40, 40);
            btnFriend->ForeColor = Color::White;
            btnFriend->Font = gcnew Drawing::Font(L"Segoe UI", 16, FontStyle::Bold);
            btnFriend->FlatStyle = FlatStyle::Flat;
            btnFriend->FlatAppearance->BorderSize = 2;
            btnFriend->FlatAppearance->BorderColor = Color::Gold;
            btnFriend->Cursor = Cursors::Hand;
            btnFriend->Click += gcnew EventHandler(this, &MainForm::OnFriendClick);

            btnRules = gcnew Button();
            btnRules->Text = L"📖 ПРАВИЛА ИГРЫ 📖";
            btnRules->Size = Drawing::Size(190, 50);
            btnRules->Location = Point(250, 460);
            btnRules->BackColor = Color::FromArgb(80, 80, 40);
            btnRules->ForeColor = Color::White;
            btnRules->Font = gcnew Drawing::Font(L"Segoe UI", 12, FontStyle::Bold);
            btnRules->FlatStyle = FlatStyle::Flat;
            btnRules->FlatAppearance->BorderSize = 1;
            btnRules->FlatAppearance->BorderColor = Color::Gold;
            btnRules->Cursor = Cursors::Hand;
            btnRules->Click += gcnew EventHandler(this, &MainForm::OnRulesClick);

            btnExit = gcnew Button();
            btnExit->Text = L"❌ ВЫХОД ❌";
            btnExit->Size = Drawing::Size(190, 50);
            btnExit->Location = Point(460, 460);
            btnExit->BackColor = Color::FromArgb(80, 30, 30);
            btnExit->ForeColor = Color::White;
            btnExit->Font = gcnew Drawing::Font(L"Segoe UI", 12, FontStyle::Bold);
            btnExit->FlatStyle = FlatStyle::Flat;
            btnExit->FlatAppearance->BorderSize = 1;
            btnExit->FlatAppearance->BorderColor = Color::Gold;
            btnExit->Cursor = Cursors::Hand;
            btnExit->Click += gcnew EventHandler(this, &MainForm::OnExitClick);

            this->Controls->Add(titlePanel);
            this->Controls->Add(btnComputer);
            this->Controls->Add(btnFriend);
            this->Controls->Add(btnRules);
            this->Controls->Add(btnExit);
        }

        void OnComputerClick(Object^ sender, EventArgs^ e)
        {
            GameForm^ game = gcnew GameForm(false);
            game->ShowDialog();
        }

        void OnFriendClick(Object^ sender, EventArgs^ e)
        {
            GameForm^ game = gcnew GameForm(true);
            game->ShowDialog();
        }

        void OnRulesClick(Object^ sender, EventArgs^ e)
        {
            RulesForm^ rules = gcnew RulesForm();
            rules->ShowDialog();
        }

        void OnExitClick(Object^ sender, EventArgs^ e)
        {
            Application::Exit();
        }
    };
}