#pragma once

using namespace System;

namespace SeaBattle {

    public ref class GameBoard
    {
    private:
        array<array<int>^>^ grid;
        Random^ rand;

    public:
        GameBoard()
        {
            rand = gcnew Random();
            grid = gcnew array<array<int>^>(10);
            for (int i = 0; i < 10; i++)
            {
                grid[i] = gcnew array<int>(10);
                for (int j = 0; j < 10; j++)
                    grid[i][j] = 0;
            }
        }

        void Clear()
        {
            for (int i = 0; i < 10; i++)
                for (int j = 0; j < 10; j++)
                    grid[i][j] = 0;
        }

        void PlaceRandomShips()
        {
            Clear();
            int sizes[] = { 4, 3, 3, 2, 2, 2, 1, 1, 1, 1 };

            for (int s = 0; s < 10; s++)
            {
                int size = sizes[s];
                bool placed = false;

                while (!placed)
                {
                    int row = rand->Next(10);
                    int col = rand->Next(10);
                    bool horizontal = (rand->Next(2) == 0);

                    if (horizontal && col + size <= 10)
                    {
                        bool canPlace = true;
                        for (int i = 0; i < size; i++)
                            if (grid[row][col + i] != 0)
                            {
                                canPlace = false;
                                break;
                            }

                        if (canPlace)
                        {
                            for (int i = 0; i < size; i++)
                                grid[row][col + i] = 1;
                            placed = true;
                        }
                    }
                    else if (!horizontal && row + size <= 10)
                    {
                        bool canPlace = true;
                        for (int i = 0; i < size; i++)
                            if (grid[row + i][col] != 0)
                            {
                                canPlace = false;
                                break;
                            }

                        if (canPlace)
                        {
                            for (int i = 0; i < size; i++)
                                grid[row + i][col] = 1;
                            placed = true;
                        }
                    }
                }
            }
        }

        int GetCell(int row, int col) { return grid[row][col]; }
        void SetCell(int row, int col, int value) { grid[row][col] = value; }

        int Shoot(int row, int col)
        {
            if (grid[row][col] == 1) { grid[row][col] = 2; return 1; }
            else if (grid[row][col] == 0) { grid[row][col] = 3; return 0; }
            return -1;
        }

        bool IsDefeated()
        {
            for (int i = 0; i < 10; i++)
                for (int j = 0; j < 10; j++)
                    if (grid[i][j] == 1) return false;
            return true;
        }

        int GetShipsCount()
        {
            int count = 0;
            for (int i = 0; i < 10; i++)
                for (int j = 0; j < 10; j++)
                    if (grid[i][j] == 1) count++;
            return count;
        }
    };
}