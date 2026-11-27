// prakt16_Evsyukov_SP.cpp : Этот файл содержит функцию "main". Здесь начинается и заканчивается выполнение программы.
//

#include <iostream>
#include <string>
#include <windows.h>
#include <ctime>

using namespace std;


int main()
{
    setlocale(LC_ALL, "rus");

    int playerCount = 0;

    cout << "Введите количество игроков: ";
    cin >> playerCount;

    if (playerCount < 1) playerCount = 1;
    if (playerCount > 10) playerCount = 10;

    string path = "C:\\Users\\st312-01\\Desktop\\Server\\x64\\Debug\\Server.exe"; // путь

    string cmd = path + " " + to_string(playerCount);

    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    ZeroMemory(&si, sizeof(STARTUPINFOA));
    si.cb = sizeof(STARTUPINFOA);
    ZeroMemory(&pi, sizeof(PROCESS_INFORMATION));

    char cmdLine[512];
    strcpy_s(cmdLine, sizeof(cmdLine), cmd.c_str());

    cout << "\n\t--- ЗАПУСКАЕМ СЕРВЕР ---" << endl;
    if (!CreateProcessA(NULL, cmdLine, NULL, NULL, FALSE, CREATE_NEW_CONSOLE, NULL, NULL, &si, &pi)) {
        cout << "Ошибка запуска сервера. Код: " << GetLastError() << endl;
        return 1;
    }

    Sleep(1000);

    HANDLE hStart = OpenEventA(EVENT_MODIFY_STATE, FALSE, "RaidStartEvent");
    HANDLE hPause = OpenEventA(EVENT_MODIFY_STATE, FALSE, "RaidPauseEvent");
    HANDLE hStop = OpenEventA(EVENT_MODIFY_STATE, FALSE, "RaidStopEvent");

    if (hStart == NULL) {
        cout << "\n\t--- Сервер не создал события" << endl;
        return 1;
    }

    char choice;
    do {
        cout << "\n--- ПАНЕЛЬ УПРАВЛЕНИЯ РЕЙДОМ ---" << endl;
        cout << "1. Старт сражения" << endl;
        cout << "2. Пауза" << endl;
        cout << "3. Продолжить" << endl;
        cout << "4. Досрочно завершить" << endl;
        cout << "5. Выход" << endl;
        cout << "Выберите команду: ";
        cin >> choice;

        if (choice == '1') {
            SetEvent(hStart);
            cout << "Команда 'Старт' отправлена." << endl;
        }
        else if (choice == '2') {
            SetEvent(hPause);
            cout << "Команда 'Пауза' отправлена." << endl;
        }
        else if (choice == '3') {
            ResetEvent(hPause); 
            cout << "Команда 'Продолжить' отправлена." << endl;
        }
        else if (choice == '4') {
            SetEvent(hStop);
            cout << "Команда 'Стоп' отправлена." << endl;
        }

    } while (choice != '5');

    WaitForSingleObject(pi.hProcess, 2000);

    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    CloseHandle(hStart);
    CloseHandle(hPause);
    CloseHandle(hStop);

}


