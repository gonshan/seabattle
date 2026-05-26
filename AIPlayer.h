#pragma once
#include "GameBoard.h"

using namespace System;
using namespace System::Drawing;
using namespace System::Collections::Generic;

namespace SeaBattle {

    public ref class AIPlayer
    {
    private:
        int difficulty;  // 0-легкий, 1-средний, 2-сложный
        Random^ rand;

        // Для умной стрельбы
        Queue<Point>^ targetQueue;     // Очередь целей для добивания
        List<Point>^ hitPoints;        // Точки попаданий в текущем корабле
        bool isHunting;                 // Режим охоты
        Point lastShot;                 // Последний выстрел

        // Статистика для адаптации
        int totalShots;                 // Всего выстрелов
        int hitCount;                   // Попаданий
        List<Point>^ possibleShipLocations; // Возможные расположения оставшихся кораблей

    public:
        AIPlayer(int diff)
        {
            difficulty = diff;
            rand = gcnew Random();
            targetQueue = gcnew Queue<Point>();
            hitPoints = gcnew List<Point>();
            possibleShipLocations = gcnew List<Point>();
            isHunting = false;
            totalShots = 0;
            hitCount = 0;
            lastShot = Point(-1, -1);
        }

        void GetMove(int% row, int% col, GameBoard^ enemyBoard)
        {
            totalShots++;

            if (difficulty == 0) // ЛЁГКИЙ - случайные выстрелы
            {
                do
                {
                    row = rand->Next(10);
                    col = rand->Next(10);
                } while (enemyBoard->GetCell(row, col) >= 2);
            }
            else if (difficulty == 1) // СРЕДНИЙ - добивает раненые корабли
            {
                // Сначала проверяем очередь целей
                if (targetQueue->Count > 0)
                {
                    Point target = targetQueue->Dequeue();
                    if (enemyBoard->GetCell(target.X, target.Y) < 2)
                    {
                        row = target.X;
                        col = target.Y;
                        return;
                    }
                }

                // Приоритет на клетки вокруг уже найденных попаданий
                if (hitPoints->Count > 0)
                {
                    for each (Point p in hitPoints)
                    {
                        array<Point>^ neighbors = GetNeighbors(p.X, p.Y);
                        for each (Point n in neighbors)
                        {
                            if (enemyBoard->GetCell(n.X, n.Y) == 0)
                            {
                                row = n.X;
                                col = n.Y;
                                return;
                            }
                        }
                    }
                }

                // Случайный выстрел
                do
                {
                    row = rand->Next(10);
                    col = rand->Next(10);
                } while (enemyBoard->GetCell(row, col) >= 2);
            }
            else // СЛОЖНЫЙ - умный поиск с тактикой
            {
                // Приоритет 1: добивание раненого корабля
                if (targetQueue->Count > 0)
                {
                    Point target = targetQueue->Dequeue();
                    if (enemyBoard->GetCell(target.X, target.Y) == 0)
                    {
                        row = target.X;
                        col = target.Y;
                        return;
                    }
                }

                // Приоритет 2: поиск вокруг уже найденных попаданий
                if (hitPoints->Count > 0)
                {
                    // Сортируем попадания по приоритету (свежие важнее)
                    for (int i = hitPoints->Count - 1; i >= 0; i--)
                    {
                        array<Point>^ neighbors = GetNeighbors(hitPoints[i].X, hitPoints[i].Y);
                        for each (Point n in neighbors)
                        {
                            if (enemyBoard->GetCell(n.X, n.Y) == 0)
                            {
                                row = n.X;
                                col = n.Y;
                                return;
                            }
                        }
                    }
                }

                // Приоритет 3: шахматный порядок для поиска новых кораблей
                for (int i = 0; i < 10; i++)
                {
                    for (int j = 0; j < 10; j++)
                    {
                        if ((i + j) % 2 == 0 && enemyBoard->GetCell(i, j) == 0)
                        {
                            row = i;
                            col = j;
                            return;
                        }
                    }
                }

                // Приоритет 4: случайный выстрел среди неатакованных клеток
                List<Point>^ available = gcnew List<Point>();
                for (int i = 0; i < 10; i++)
                {
                    for (int j = 0; j < 10; j++)
                    {
                        if (enemyBoard->GetCell(i, j) == 0)
                            available->Add(Point(i, j));
                    }
                }

                if (available->Count > 0)
                {
                    int idx = rand->Next(available->Count);
                    row = available[idx].X;
                    col = available[idx].Y;
                    return;
                }

                // Запасной вариант
                do
                {
                    row = rand->Next(10);
                    col = rand->Next(10);
                } while (enemyBoard->GetCell(row, col) >= 2);
            }
        }

        void RecordHit(int row, int col, bool wasHit, GameBoard^ enemyBoard)
        {
            lastShot = Point(row, col);

            if (wasHit)
            {
                hitCount++;
                hitPoints->Add(Point(row, col));
                isHunting = true;

                // Проверяем, уничтожен ли корабль
                bool shipDestroyed = IsShipDestroyed(row, col, enemyBoard);

                if (shipDestroyed)
                {
                    // Корабль уничтожен - очищаем цели и обводим его
                    MarkDestroyedShip(row, col, enemyBoard);
                    targetQueue->Clear();
                    hitPoints->Clear();
                    isHunting = false;
                }
                else
                {
                    // Добавляем умные цели вокруг попадания
                    AddSmartTargets(row, col, enemyBoard);
                }
            }
            else
            {
                // При промахе на сложном уровне не сбрасываем все цели
                if (difficulty == 1)
                {
                    if (targetQueue->Count == 0)
                    {
                        isHunting = false;
                    }
                }
            }
        }

        void AddSmartTargets(int row, int col, GameBoard^ enemyBoard)
        {
            // Определяем направление корабля по已有的 попаданиям
            if (hitPoints->Count >= 2)
            {
                // Проверяем горизонтальную линию
                bool horizontalLine = true;
                int firstRow = hitPoints[0].X;
                for each (Point p in hitPoints)
                {
                    if (p.X != firstRow)
                    {
                        horizontalLine = false;
                        break;
                    }
                }

                // Проверяем вертикальную линию
                bool verticalLine = true;
                int firstCol = hitPoints[0].Y;
                for each (Point p in hitPoints)
                {
                    if (p.Y != firstCol)
                    {
                        verticalLine = false;
                        break;
                    }
                }

                if (horizontalLine)
                {
                    // Горизонтальный корабль - стреляем только влево и вправо
                    int minCol = 10, maxCol = -1;
                    for each (Point p in hitPoints)
                    {
                        if (p.Y < minCol) minCol = p.Y;
                        if (p.Y > maxCol) maxCol = p.Y;
                    }

                    // Влево
                    if (minCol > 0)
                    {
                        Point left = Point(firstRow, minCol - 1);
                        if (enemyBoard->GetCell(left.X, left.Y) == 0 && !TargetExists(left))
                            targetQueue->Enqueue(left);
                    }

                    // Вправо
                    if (maxCol < 9)
                    {
                        Point right = Point(firstRow, maxCol + 1);
                        if (enemyBoard->GetCell(right.X, right.Y) == 0 && !TargetExists(right))
                            targetQueue->Enqueue(right);
                    }
                    return;
                }

                if (verticalLine)
                {
                    // Вертикальный корабль - стреляем только вверх и вниз
                    int minRow = 10, maxRow = -1;
                    for each (Point p in hitPoints)
                    {
                        if (p.X < minRow) minRow = p.X;
                        if (p.X > maxRow) maxRow = p.X;
                    }

                    // Вверх
                    if (minRow > 0)
                    {
                        Point up = Point(minRow - 1, firstCol);
                        if (enemyBoard->GetCell(up.X, up.Y) == 0 && !TargetExists(up))
                            targetQueue->Enqueue(up);
                    }

                    // Вниз
                    if (maxRow < 9)
                    {
                        Point down = Point(maxRow + 1, firstCol);
                        if (enemyBoard->GetCell(down.X, down.Y) == 0 && !TargetExists(down))
                            targetQueue->Enqueue(down);
                    }
                    return;
                }
            }

            // Первое или второе попадание - добавляем все четыре направления
            array<Point>^ directions = GetNeighbors(row, col);
            for each (Point p in directions)
            {
                if (enemyBoard->GetCell(p.X, p.Y) == 0 && !TargetExists(p))
                    targetQueue->Enqueue(p);
            }
        }

        array<Point>^ GetNeighbors(int row, int col)
        {
            List<Point>^ neighbors = gcnew List<Point>();

            if (row > 0) neighbors->Add(Point(row - 1, col));
            if (row < 9) neighbors->Add(Point(row + 1, col));
            if (col > 0) neighbors->Add(Point(row, col - 1));
            if (col < 9) neighbors->Add(Point(row, col + 1));

            return neighbors->ToArray();
        }

        bool TargetExists(Point target)
        {
            for each (Point p in targetQueue)
            {
                if (p.X == target.X && p.Y == target.Y)
                    return true;
            }
            return false;
        }

        bool IsShipDestroyed(int hitRow, int hitCol, GameBoard^ board)
        {
            List<Point>^ shipCells = gcnew List<Point>();
            FindShipCells(hitRow, hitCol, board, shipCells);

            for each (Point p in shipCells)
            {
                if (board->GetCell(p.X, p.Y) != 2)
                    return false;
            }
            return true;
        }

        void FindShipCells(int row, int col, GameBoard^ board, List<Point>^ shipCells)
        {
            if (shipCells->Contains(Point(row, col)))
                return;

            shipCells->Add(Point(row, col));

            if (row > 0 && board->GetCell(row - 1, col) == 2)
                FindShipCells(row - 1, col, board, shipCells);
            if (row < 9 && board->GetCell(row + 1, col) == 2)
                FindShipCells(row + 1, col, board, shipCells);
            if (col > 0 && board->GetCell(row, col - 1) == 2)
                FindShipCells(row, col - 1, board, shipCells);
            if (col < 9 && board->GetCell(row, col + 1) == 2)
                FindShipCells(row, col + 1, board, shipCells);
        }

        void MarkDestroyedShip(int hitRow, int hitCol, GameBoard^ board)
        {
            List<Point>^ shipCells = gcnew List<Point>();
            FindShipCells(hitRow, hitCol, board, shipCells);

            // Обводим все клетки корабля красным (это будет обработано в GameForm)
            // Здесь просто сохраняем, что корабль уничтожен
        }

        void Reset()
        {
            targetQueue->Clear();
            hitPoints->Clear();
            possibleShipLocations->Clear();
            isHunting = false;
            totalShots = 0;
            hitCount = 0;
            lastShot = Point(-1, -1);
        }

        bool HasTargets()
        {
            return targetQueue->Count > 0;
        }

        int GetHitPercentage()
        {
            if (totalShots == 0) return 0;
            return (hitCount * 100) / totalShots;
        }
    };
}