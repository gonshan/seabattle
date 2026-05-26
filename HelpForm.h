#pragma once

using namespace System;
using namespace System::Windows::Forms;
using namespace System::Drawing;
using namespace System::IO;

namespace SeaBattle {

    public ref class HelpForm : public Form
    {
    private:
        RichTextBox^ txtContent;
        Button^ btnClose;

    public:
        HelpForm()
        {
            this->Text = L"СПРАВКА - МОРСКОЙ БОЙ";
            this->Size = Drawing::Size(550, 650);
            this->StartPosition = FormStartPosition::CenterParent;
            this->BackColor = Color::FromArgb(15, 25, 45);
            this->MaximizeBox = false;
            this->MinimizeBox = false;

            // Установка иконки
            try
            {
                if (File::Exists("favicon.ico"))
                {
                    this->Icon = gcnew System::Drawing::Icon("favicon.ico");
                }
            }
            catch (Exception^) {}

            txtContent = gcnew RichTextBox();
            txtContent->Dock = DockStyle::Fill;
            txtContent->ReadOnly = true;
            txtContent->BackColor = Color::FromArgb(30, 30, 40);
            txtContent->ForeColor = Color::White;
            txtContent->Font = gcnew Drawing::Font(L"Segoe UI", 11);
            txtContent->BorderStyle = BorderStyle::None;

            txtContent->Text =
                L"═══════════════════════════════════════════════════════\n"
                L"                    МОРСКОЙ БОЙ\n"
                L"═══════════════════════════════════════════════════════\n\n"
                L"【 ОБ ИГРЕ 】\n"
                L"Классическая игра 'Морской бой' с современным интерфейсом.\n"
                L"Цель: уничтожить все корабли противника.\n\n"
                L"═══════════════════════════════════════════════════════\n\n"
                L"【 УПРАВЛЕНИЕ 】\n"
                L"• ЛКМ по клетке противника - атака\n"
                L"• F11 - полный экран\n"
                L"• ESC - выход из полноэкранного режима\n"
                L"• R - повернуть корабль при расстановке\n\n"
                L"═══════════════════════════════════════════════════════\n\n"
                L"【 РАССТАНОВКА КОРАБЛЕЙ 】\n"
                L"• Кликните по клетке, чтобы разместить корабль\n"
                L"• Нажмите 'ПОВЕРНУТЬ' или клавишу R\n"
                L"• Нажмите 'СБРОС' чтобы очистить поле\n"
                L"• Корабли не должны соприкасаться углами!\n\n"
                L"═══════════════════════════════════════════════════════\n\n"
                L"【 ПРАВИЛА ИГРЫ 】\n"
                L"• Игроки ходят по очереди\n"
                L"• При попадании - дополнительный ход\n"
                L"• При промахе - ход переходит противнику\n"
                L"• Победитель уничтоживший все корабли\n\n"
                L"═══════════════════════════════════════════════════════\n\n"
                L"【 СТАТИСТИКА 】\n"
                L"• Результаты игр сохраняются в game_results.txt\n"
                L"• Статистика побед/поражений - в game_stats.txt\n"
                L"═══════════════════════════════════════════════════════\n";

            btnClose = gcnew Button();
            btnClose->Text = L"ЗАКРЫТЬ";
            btnClose->Size = Drawing::Size(120, 40);
            btnClose->BackColor = Color::FromArgb(0, 100, 150);
            btnClose->ForeColor = Color::White;
            btnClose->FlatStyle = FlatStyle::Flat;
            btnClose->Font = gcnew Drawing::Font(L"Segoe UI", 12, FontStyle::Bold);
            btnClose->Cursor = Cursors::Hand;
            btnClose->Dock = DockStyle::Bottom;
            btnClose->Click += gcnew EventHandler(this, &HelpForm::OnCloseClick);

            this->Controls->Add(txtContent);
            this->Controls->Add(btnClose);
        }

    private:
        void OnCloseClick(Object^ sender, EventArgs^ e)
        {
            this->Close();
        }
    };
}