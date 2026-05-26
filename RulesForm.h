#pragma once

using namespace System;
using namespace System::Windows::Forms;
using namespace System::Drawing;

namespace SeaBattle {

    public ref class RulesForm : public Form
    {
    public:
        RulesForm()
        {
            InitializeComponent();
        }

    private:
        void InitializeComponent()
        {
            this->Text = L"ПРАВИЛА ИГРЫ - МОРСКОЙ БОЙ";
            this->Size = Drawing::Size(750, 650);
            this->StartPosition = FormStartPosition::CenterParent;
            this->MaximizeBox = false;
            this->MinimizeBox = false;
            this->BackColor = Color::FromArgb(15, 25, 45);

            Panel^ titlePanel = gcnew Panel();
            titlePanel->Dock = DockStyle::Top;
            titlePanel->Height = 80;
            titlePanel->BackColor = Color::FromArgb(0, 20, 40);

            Label^ titleLabel = gcnew Label();
            titleLabel->Text = L"📜 ПРАВИЛА ИГРЫ 📜";
            titleLabel->Font = gcnew Drawing::Font(L"Segoe UI", 24, FontStyle::Bold);
            titleLabel->ForeColor = Color::Gold;
            titleLabel->AutoSize = true;
            titleLabel->Location = Point(250, 20);
            titlePanel->Controls->Add(titleLabel);

            RichTextBox^ txtRules = gcnew RichTextBox();
            txtRules->Location = Point(20, 100);
            txtRules->Size = Drawing::Size(690, 420);
            txtRules->ReadOnly = true;
            txtRules->BackColor = Color::FromArgb(30, 40, 60);
            txtRules->ForeColor = Color::White;
            txtRules->Font = gcnew Drawing::Font(L"Segoe UI", 11);
            txtRules->Text =
                L"═══════════════════════════════════════════════════════════════════════\n"
                L"                          МОРСКОЙ БОЙ\n"
                L"═══════════════════════════════════════════════════════════════════════\n\n"
                L"【 ОСНОВНЫЕ ПРАВИЛА 】\n"
                L"───────────────────────────────────────────────────────────────────────\n"
                L"• Игра ведется на поле 10×10 клеток\n"
                L"• Каждый игрок имеет флот из 10 кораблей:\n"
                L"  - 1 четырёхпалубный корабль (4 клетки)  ████\n"
                L"  - 2 трёхпалубных корабля (3 клетки)     ███\n"
                L"  - 3 двухпалубных корабля (2 клетки)     ██\n"
                L"  - 4 однопалубных корабля (1 клетка)     █\n\n"
                L"【 РАССТАНОВКА КОРАБЛЕЙ 】\n"
                L"───────────────────────────────────────────────────────────────────────\n"
                L"• Корабли не могут соприкасаться друг с другом\n"
                L"• Между кораблями должна быть минимум 1 клетка\n"
                L"• Корабли располагаются горизонтально или вертикально\n"
                L"• Расстановка происходит автоматически в начале игры\n\n"
                L"【 ХОД ИГРЫ 】\n"
                L"───────────────────────────────────────────────────────────────────────\n"
                L"• Игроки ходят по очереди, выбирая клетку для выстрела\n"
                L"• При попадании в корабль - дополнительный ход\n"
                L"• Попадание отмечается ОРАНЖЕВЫМ цветом (💥)\n"
                L"• Промах отмечается СЕРЫМ цветом (•)\n"
                L"• Побеждает тот, кто первым уничтожит все корабли противника\n\n"
                L"───────────────────────────────────────────────────────────────────────\n"
                L"• F11 - полноэкранный режим\n"
                L"• ESC - выход из полноэкранного режима\n"
                L"• Кнопка «НОВАЯ ИГРА» - перезапуск текущей партии\n\n"
                L"【 ЦВЕТОВАЯ ИНДИКАЦИЯ 】\n"
                L"───────────────────────────────────────────────────────────────────────\n"
                L"🔵 ТЁМНО-СИНИЙ  - пустая клетка (вода)\n"
                L"⚫ ТЁМНО-СЕРЫЙ  - ваш корабль\n"
                L"🟠 ОРАНЖЕВЫЙ    - попадание в корабль\n"
                L"⬜ СЕРЫЙ        - промах\n"
                L"❓ СВЕТЛО-КРАСНЫЙ - неисследованная клетка противника\n\n"
                L"═══════════════════════════════════════════════════════════════════════\n"
                L"                      ЖЕЛАЕМ УДАЧИ, АДМИРАЛ!\n"
                L"═══════════════════════════════════════════════════════════════════════";

            Button^ btnOk = gcnew Button();
            btnOk->Text = L"ПОНЯТНО! ПРИСТУПИТЬ К ИГРЕ ▶";
            btnOk->Size = Drawing::Size(300, 55);
            btnOk->Location = Point(215, 540);
            btnOk->BackColor = Color::Gold;
            btnOk->ForeColor = Color::Black;
            btnOk->Font = gcnew Drawing::Font(L"Segoe UI", 14, FontStyle::Bold);
            btnOk->FlatStyle = FlatStyle::Flat;
            btnOk->Click += gcnew EventHandler(this, &RulesForm::OnOkClick);

            this->Controls->Add(titlePanel);
            this->Controls->Add(txtRules);
            this->Controls->Add(btnOk);
        }

        void OnOkClick(Object^ sender, EventArgs^ e)
        {
            this->Close();
        }
    };
}