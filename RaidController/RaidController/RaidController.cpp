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

const char* ServerReady_Event = "ServerReadyEvent";

int main()
{
    setlocale(LC_ALL, "Russian");
    HANDLE* hEvents = new HANDLE[5];

    try
    {

    
    

        hEvents[0] = CreateEventA(NULL, TRUE, FALSE, Start_Event);
        hEvents[1] = CreateEventA(NULL, TRUE, FALSE, Pause_Event);
        hEvents[2] = CreateEventA(NULL, TRUE, FALSE, Continue_Event);
        hEvents[3] = CreateEventA(NULL, TRUE, FALSE, Stop_Event);

        hEvents[4] = CreateEventA(NULL, TRUE, FALSE, ServerReady_Event);

    for (int i = 0; i < 5; i++)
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
            hEvents = NULL;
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

    if (!CreateProcessA(NULL, cmdLine, NULL, NULL, FALSE, CREATE_NEW_CONSOLE, NULL, NULL, &si, &pi)) {
        std::cerr << "Не удалось запустить GameServer.exe" << std::endl;

        for (int j = 0; j < 5; j++)
        {
            if (hEvents[j] != NULL)
            {
                CloseHandle(hEvents[j]);
            }

        }

        delete[] hEvents;
        hEvents = NULL;
        throw std::runtime_error("Ошибка создания процесса");
    }

    std::cout << "Сервер запущен." << std::endl;
    if (WaitForSingleObject(hEvents[4], 3000) != WAIT_OBJECT_0) // ожидает события, обозначающее готовность серввера
    {
        for (int j = 0; j < 5; j++)
        {
            if (hEvents[j] != NULL)
            {
                CloseHandle(hEvents[j]);
            }

        }

        delete[] hEvents;
        hEvents = NULL;

        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
        

        throw std::runtime_error("Сервер не готов");
    } 


    std::string cmd;
    while (true) {
        std::cout << "Команды: start, pause, resume, stop\n ";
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
        else {
            std::cout << "Неизвестная команда.\n";
        }
    }

    WaitForSingleObject(pi.hProcess, INFINITE);

    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);

    for (int i = 0; i < 5; i++)
    {
        CloseHandle(hEvents[i]);
    }

    delete[] hEvents;

    hEvents = NULL;

    return 0;
    }
    catch (const std::exception& e)
    {
        std::cerr << e.what() << " " << GetLastError() << std::endl;
    }
}

