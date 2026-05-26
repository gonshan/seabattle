#pragma once

using namespace System;
using namespace System::IO;
using namespace System::Windows::Forms;

namespace SeaBattle {

    public ref class PlayerProfile
    {
    private:
        String^ savePath;

    public:
        int TotalMoney;
        int TotalWins;
        int TotalLosses;
        int TotalShots;
        int TotalHits;
        int GamesPlayed;

        // Купленное снаряжение
        bool hasRadar;
        bool hasDoubleShot;
        bool hasScanner;
        bool hasRepair;
        int radarUses;
        int doubleShotUses;
        int scannerUses;
        int repairUses;

        PlayerProfile()
        {
            savePath = Path::Combine(Application::LocalUserAppDataPath, L"SeaBattleSave.dat");
            Load();
        }

        void Load()
        {
            if (File::Exists(savePath))
            {
                try
                {
                    array<unsigned char>^ data = File::ReadAllBytes(savePath);
                    if (data->Length >= 44)
                    {
                        TotalMoney = BitConverter::ToInt32(data, 0);
                        TotalWins = BitConverter::ToInt32(data, 4);
                        TotalLosses = BitConverter::ToInt32(data, 8);
                        TotalShots = BitConverter::ToInt32(data, 12);
                        TotalHits = BitConverter::ToInt32(data, 16);
                        GamesPlayed = BitConverter::ToInt32(data, 20);
                        hasRadar = (data[24] == 1);
                        hasDoubleShot = (data[25] == 1);
                        hasScanner = (data[26] == 1);
                        hasRepair = (data[27] == 1);
                        radarUses = BitConverter::ToInt32(data, 28);
                        doubleShotUses = BitConverter::ToInt32(data, 32);
                        scannerUses = BitConverter::ToInt32(data, 36);
                        repairUses = BitConverter::ToInt32(data, 40);
                    }
                    else
                    {
                        SetDefaults();
                    }
                }
                catch (...)
                {
                    SetDefaults();
                }
            }
            else
            {
                SetDefaults();
            }
        }

        void SetDefaults()
        {
            TotalMoney = 500;
            TotalWins = 0;
            TotalLosses = 0;
            TotalShots = 0;
            TotalHits = 0;
            GamesPlayed = 0;
            hasRadar = false;
            hasDoubleShot = false;
            hasScanner = false;
            hasRepair = false;
            radarUses = 0;
            doubleShotUses = 0;
            scannerUses = 0;
            repairUses = 0;
        }

        void Save()
        {
            try
            {
                array<unsigned char>^ data = gcnew array<unsigned char>(44);
                array<unsigned char>^ bytes;

                bytes = BitConverter::GetBytes(TotalMoney);
                Array::Copy(bytes, 0, data, 0, 4);

                bytes = BitConverter::GetBytes(TotalWins);
                Array::Copy(bytes, 0, data, 4, 4);

                bytes = BitConverter::GetBytes(TotalLosses);
                Array::Copy(bytes, 0, data, 8, 4);

                bytes = BitConverter::GetBytes(TotalShots);
                Array::Copy(bytes, 0, data, 12, 4);

                bytes = BitConverter::GetBytes(TotalHits);
                Array::Copy(bytes, 0, data, 16, 4);

                bytes = BitConverter::GetBytes(GamesPlayed);
                Array::Copy(bytes, 0, data, 20, 4);

                data[24] = hasRadar ? (unsigned char)1 : (unsigned char)0;
                data[25] = hasDoubleShot ? (unsigned char)1 : (unsigned char)0;
                data[26] = hasScanner ? (unsigned char)1 : (unsigned char)0;
                data[27] = hasRepair ? (unsigned char)1 : (unsigned char)0;

                bytes = BitConverter::GetBytes(radarUses);
                Array::Copy(bytes, 0, data, 28, 4);

                bytes = BitConverter::GetBytes(doubleShotUses);
                Array::Copy(bytes, 0, data, 32, 4);

                bytes = BitConverter::GetBytes(scannerUses);
                Array::Copy(bytes, 0, data, 36, 4);

                bytes = BitConverter::GetBytes(repairUses);
                Array::Copy(bytes, 0, data, 40, 4);

                File::WriteAllBytes(savePath, data);
            }
            catch (...)
            {
                // Ошибка сохранения
            }
        }

        void AddMoney(int amount)
        {
            TotalMoney += amount;
            Save();
        }

        bool SpendMoney(int amount)
        {
            if (TotalMoney >= amount)
            {
                TotalMoney -= amount;
                Save();
                return true;
            }
            return false;
        }

        void RecordWin(int moneyEarned)
        {
            TotalWins++;
            GamesPlayed++;
            TotalMoney += moneyEarned;
            Save();
        }

        void RecordLoss()
        {
            TotalLosses++;
            GamesPlayed++;
            Save();
        }

        void Reset()
        {
            SetDefaults();
            Save();
        }

        double GetAccuracy()
        {
            if (TotalShots == 0) return 0;
            return (double)TotalHits / TotalShots * 100;
        }

        void AddShot(bool wasHit)
        {
            TotalShots++;
            if (wasHit) TotalHits++;
            Save();
        }
    };
}