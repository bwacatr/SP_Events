// RaidController.cpp : Этот файл содержит функцию "main". Здесь начинается и заканчивается выполнение программы.
//
#include <windows.h>
#include <iostream>
#include <string>
#include <stdexcept>



const char* Start_Event = "RaidStartEvent";
const char* Pause_Event = "RaidPauseEvent";
const char* Continue_Event = "RaidContinueEvent";
const char* Stop_Event = "RaidStopEvent";

int main()
{
    try
    {

    
    HANDLE* hEvents = new HANDLE[4];

    hEvents[0] = CreateEventA(NULL, TRUE, FALSE, Start_Event);
    hEvents[1] = CreateEventA(NULL, TRUE, FALSE, Pause_Event);
    hEvents[2] = CreateEventA(NULL, TRUE, FALSE, Continue_Event);
    hEvents[3] = CreateEventA(NULL, TRUE, FALSE, Stop_Event);

    for (int i = 0; i < 4; i++)
    {
        if (hEvents[i] == NULL)
        {
            std::cerr << "Ошибка создания события: " << GetLastError() << std::endl;

            for (int j = 0; j < 4; j++)
            {
                if (hEvents[j] != NULL)
                {
                    CloseHandle(hEvents[j]);
                }
                
            }

            delete[] hEvents;
            throw std::runtime_error("Ошибка создания события");
        }

        ResetEvent(hEvents[i]);
    }

    int playerCount;
    std::cout << "Введите количество игроков (1-10): ";
    std::cin >> playerCount;

    if (playerCount < 1) playerCount = 1;
    if (playerCount > 10) playerCount = 10;

    char cmdLine[128];
    sprintf_s(cmdLine, sizeof(cmdLine), "GameServer.exe %d", playerCount);

    STARTUPINFOA si = { sizeof(si) };
    PROCESS_INFORMATION pi;

    if (!CreateProcessA(NULL, cmdLine, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) {
        std::cerr << "Не удалось запустить GameServer.exe" << std::endl;

        for (int j = 0; j < 4; j++)
        {
            if (hEvents[j] != NULL)
            {
                CloseHandle(hEvents[j]);
            }

        }

        delete[] hEvents;

        return 1;
    }

    std::cout << "Сервер запущен. Ожидание инициализации..." << std::endl;
    Sleep(1000);

    std::string cmd;
    while (true) {
        std::cout << "Команды: start, pause, resume, stop, exit\n> ";
        std::cin >> cmd;

        if (cmd == "start") {
            SetEvent(hEvents[0]);
            std::cout << "Старт.\n";
        }
        else if (cmd == "pause") {
            SetEvent(hEvents[1]);
            ResetEvent(hEvents[2]);
            std::cout << "Пауза.\n";
        }
        else if (cmd == "resume") {
            SetEvent(hEvents[2]);
            ResetEvent(hEvents[1]);
            std::cout << "Продолжение.\n";
        }
        else if (cmd == "stop") {
            SetEvent(hEvents[3]);
            std::cout << "Досрочное завершение.\n";
            break;
        }
        else if (cmd == "exit") {
            SetEvent(hEvents[3]);
            break;
        }
        else {
            std::cout << "Неизвестная команда.\n";
        }
    }

    WaitForSingleObject(pi.hProcess, INFINITE);

    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);

    for (int i = 0; i < 4; i++)
    {
        CloseHandle(hEvents[i]);
    }

    delete[] hEvents;

    return 0;
    }
    catch (const std::exception& e)
    {
        std::cerr << e.what() << " " << GetLastError() << std::endl;
    }
}

