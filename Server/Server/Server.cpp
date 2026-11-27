// Server.cpp : Этот файл содержит функцию "main". Здесь начинается и заканчивается выполнение программы.
//

#include <iostream>
#include <Windows.h>
#include <ctime>
#include <string>


using namespace std;




struct Bayum {
    long long health = 2200000;
    int resist = 44;
    int damage = 73843;
    int specialDamage = 150000;
    int attackCooldown = 5;
    int specialCooldown = 10;
};

struct Player {
    long long health = 500000;
    int damage = 12000;
    int specialDamage = 30000;
    int attackCooldown = 2;
    int specialCooldown = 5;
    int defense = 20;
    int dodgeChance = 15;
    char name[64];
    bool isAlive;
    DWORD lastAttackTime;
    DWORD lastSpecialTime;
    long long totalDamageDealt;
};


Bayum boss;
Player players[10];
int playerCount = 0;

CRITICAL_SECTION cs;


HANDLE hStartEvent;
HANDLE hPauseEvent;
HANDLE hStopEvent;
HANDLE hRunEvent;


bool isGameOver = false;
DWORD gameStartTime;

DWORD totalPausedTime = 0; 


void Print(string text) {

    EnterCriticalSection(&cs);


    DWORD time = (GetTickCount() - gameStartTime - totalPausedTime) / 1000;
    cout << "[" << time << "s] " << text << endl;

    LeaveCriticalSection(&cs);
}


int CalculateBossDamageToPlayer(int baseDamage, int defense) {
    return baseDamage * (100 - defense) / 100;
}



DWORD WINAPI BossThread(LPVOID lpParam) {
    srand(time(0) + GetCurrentThreadId());
    WaitForSingleObject(hStartEvent, INFINITE);

    while (!isGameOver && boss.health > 0) {

        WaitForSingleObject(hRunEvent, INFINITE);
        if (isGameOver) break;

        Sleep(100);


        DWORD battleTime = GetTickCount() - gameStartTime - totalPausedTime;

        // ульта 
        if (battleTime >= (DWORD)boss.specialCooldown * 1000) {
            EnterCriticalSection(&cs);
            int alivePlayers = 0;
            for (int i = 0; i < playerCount; i++) {
                if (players[i].isAlive) alivePlayers++;
            }

            if (alivePlayers > 0 && boss.health > 0) {
                int effectiveDamage = boss.specialDamage * (1.0 - 0.05 * (alivePlayers - 1));
                Print("БОСС УЛЬТАНУЛ -> Урон: " + to_string(effectiveDamage));

                for (int i = 0; i < playerCount; i++) {
                    if (players[i].isAlive) {
                        if (rand() % 100 < players[i].dodgeChance) {
                            Print("Игрок " + string(players[i].name) + " задоджил атаку");
                        }
                        else {
                            int finalDamage = CalculateBossDamageToPlayer(effectiveDamage, players[i].defense);
                            players[i].health -= finalDamage;
                            if (players[i].health <= 0) {
                                players[i].health = 0;
                                players[i].isAlive = false;
                                Print("Игрок " + string(players[i].name) + " ПОГИБ");
                            }
                        }
                    }
                }
            }
            LeaveCriticalSection(&cs);
            boss.specialCooldown += 10;
        }

        if (battleTime >= (DWORD)boss.attackCooldown * 1000) {
            EnterCriticalSection(&cs);
            int target = -1;
            int aliveCount = 0;

            for (int i = 0; i < playerCount; i++) {
                if (players[i].isAlive) aliveCount++;
            }

            if (aliveCount > 0 && boss.health > 0) {
                int randTarget = rand() % aliveCount;
                int current = 0;
                for (int i = 0; i < playerCount; i++) {
                    if (players[i].isAlive) {
                        if (current == randTarget) {
                            target = i;
                            break;
                        }
                        current++;
                    }
                }
            }

            if (target != -1) {
                if (rand() % 100 < players[target].dodgeChance) {
                    Print("Игрок " + string(players[target].name) + " задоджил атаку");
                }
                else {
                    int finalDamage = CalculateBossDamageToPlayer(boss.damage, players[target].defense);
                    players[target].health -= finalDamage;
                    Print("БОСС бьет " + string(players[target].name) + " -> Урон: " + to_string(finalDamage));

                    if (players[target].health <= 0) {
                        players[target].health = 0;
                        players[target].isAlive = false;
                        Print("Игрок " + string(players[target].name) + " ПОГИБ");
                    }
                }
            }
            LeaveCriticalSection(&cs);
            boss.attackCooldown += 5;
        }
    }
    return 0;
}



DWORD WINAPI PlayerThread(LPVOID lpParam) {

    Player* p = (Player*)lpParam;
    srand(time(0) + GetCurrentThreadId());

    WaitForSingleObject(hStartEvent, INFINITE);

    while (!isGameOver && boss.health > 0 && p->isAlive) {

        WaitForSingleObject(hRunEvent, INFINITE);

        if (isGameOver || !p->isAlive) break;

        Sleep(100);


        DWORD battleTime = GetTickCount() - gameStartTime - totalPausedTime;

        if (battleTime - p->lastAttackTime >= (DWORD)p->attackCooldown * 1000) {
            EnterCriticalSection(&cs);
            if (boss.health > 0 && p->isAlive) {
                int finalDmg = p->damage * (100 - boss.resist) / 100;
                boss.health -= finalDmg;
                if (boss.health < 0) boss.health = 0;
                p->totalDamageDealt += finalDmg;
                Print("Игрок " + string(p->name) + " бьет БОССА -> Урон: " + to_string(finalDmg) + ". ХП Босса: " + to_string(boss.health));
            }
            LeaveCriticalSection(&cs);
            p->lastAttackTime = battleTime;
        }

        if (battleTime - p->lastSpecialTime >= (DWORD)p->specialCooldown * 1000) {
            EnterCriticalSection(&cs);
            if (boss.health > 0 && p->isAlive) {
                int finalDmg = p->specialDamage * (100 - boss.resist) / 100;
                boss.health -= finalDmg;
                if (boss.health < 0) boss.health = 0;
                p->totalDamageDealt += finalDmg;
                Print("Игрок " + string(p->name) + " СПЕЦАТАКУЕТ -> Урон: " + to_string(finalDmg) + ". ХП Босса: " + to_string(boss.health));
            }
            LeaveCriticalSection(&cs);
            p->lastSpecialTime = battleTime;
        }
    }
    return 0;
}

int main(int argc, char* argv[]) {

    setlocale(LC_ALL, "rus");
    srand(time(0) + GetCurrentProcessId());
    InitializeCriticalSection(&cs);

    if (argc >= 2) {
        playerCount = atoi(argv[1]);
        if (playerCount < 1) playerCount = 1;
        if (playerCount > 10) playerCount = 10;
    }
    else {
        playerCount = 3;
    }

    cout << "Сервер запущен для " << playerCount << " игроков" << endl;

    hStartEvent = CreateEventA(NULL, TRUE, FALSE, "RaidStartEvent");
    hPauseEvent = CreateEventA(NULL, TRUE, FALSE, "RaidPauseEvent");
    hStopEvent = CreateEventA(NULL, TRUE, FALSE, "RaidStopEvent");


    hRunEvent = CreateEventA(NULL, TRUE, TRUE, NULL);


    cout << "\n\tОжидание команды -СТАРТ-" << endl;
    WaitForSingleObject(hStartEvent, INFINITE);

    gameStartTime = GetTickCount();
    cout << "\n\t--- БОЙ НАЧАЛСЯ ---" << endl;

    HANDLE playerThreads[10];
    for (int i = 0; i < playerCount; i++) {
        sprintf_s(players[i].name, "Игрок_%d", i + 1);
        players[i].isAlive = true;
        players[i].lastAttackTime = 0;
        players[i].lastSpecialTime = 0;
        players[i].totalDamageDealt = 0;
        playerThreads[i] = CreateThread(NULL, 0, PlayerThread, &players[i], 0, NULL);
    }

    HANDLE hBoss = CreateThread(NULL, 0, BossThread, NULL, 0, NULL);

    bool isCurrentlyPaused = false;
    DWORD pauseStartTime = 0;
    string winner = "Нет";

    while (true) {
        bool allDead = true;

        for (int i = 0; i < playerCount; i++) if (players[i].isAlive) {

            allDead = false;

        } 

        if (boss.health <= 0) {
            winner = "Игроки";
            cout << "\n\t--- БОСС ПОВЕРЖЕН---" << endl;
            isGameOver = true;
            break;
        }
        if (allDead) {
            winner = "Босс";
            cout << "\n\t--- ВСЕ ИГРОКИ ПОГИБЛИ ---" << endl;
            isGameOver = true;
            break;
        }
        if (WaitForSingleObject(hStopEvent, 0) == WAIT_OBJECT_0) {
            if (isCurrentlyPaused) {
                totalPausedTime += GetTickCount() - pauseStartTime;
            }
            winner = "Никто (бой остановлен)";
            cout << "\n\t---БОЙ ДОСРОЧНО ОСТАНОВЛЕН ---" << endl;
            isGameOver = true;
            break;
        }



        if (WaitForSingleObject(hPauseEvent, 0) == WAIT_OBJECT_0) {
            if (!isCurrentlyPaused) {

                ResetEvent(hRunEvent); 

                pauseStartTime = GetTickCount();

                isCurrentlyPaused = true;

                EnterCriticalSection(&cs);
                cout << "\n\t--- БОЙ НА ПАУЗЕ ---" << endl;
                LeaveCriticalSection(&cs);
            }
        }
        else {

            if (isCurrentlyPaused) {

                totalPausedTime += GetTickCount() - pauseStartTime;

                isCurrentlyPaused = false;

                EnterCriticalSection(&cs);
                cout << "\n\t--- БОЙ ПРОДОЛЖЕН ---" << endl;
                LeaveCriticalSection(&cs);

                SetEvent(hRunEvent);
            }
        }

        Sleep(100);
    }


    DWORD totalSeconds = (GetTickCount() - gameStartTime - totalPausedTime) / 1000;

    SetEvent(hRunEvent);
    WaitForSingleObject(hBoss, INFINITE);
    for (int i = 0; i < playerCount; i++) {
        WaitForSingleObject(playerThreads[i], INFINITE);
    }

    for (int i = 0; i < playerCount - 1; i++) {
        for (int j = 0; j < playerCount - i - 1; j++) {
            if (players[j].totalDamageDealt < players[j + 1].totalDamageDealt) {
                Player temp = players[j];
                players[j] = players[j + 1];
                players[j + 1] = temp;
            }
        }
    }
    cout << "\n\t--- СТАТИСТИКА ---" << endl;
    cout << "Победитель: " << winner << endl;
    cout << "Продолжительность боя: " << totalSeconds << " сек." << endl;
    cout << "\nТоп-3 игрока по урону:" << endl;

    int top = playerCount < 3 ? playerCount : 3;

    for (int i = 0; i < top; i++) {
        cout << i + 1 << ". " << players[i].name << " нанес урона: " << players[i].totalDamageDealt << endl;
    }

    CloseHandle(hBoss);

    for (int i = 0; i < playerCount; i++) {

        CloseHandle(playerThreads[i]);

    }
    CloseHandle(hStartEvent);
    CloseHandle(hPauseEvent);
    CloseHandle(hStopEvent);
    CloseHandle(hRunEvent);

    DeleteCriticalSection(&cs);

    system("pause");
}


