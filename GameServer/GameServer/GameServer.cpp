
#include <windows.h>
#include <iostream>
#include <string>
#include <cstdlib>
#include <ctime>
#include <cstring>
#include <random>
#include <algorithm>

const char* Start_Event = "RaidStartEvent";
const char* Pause_Event = "RaidPauseEvent";
const char* Continue_Event = "RaidContinueEvent";
const char* Stop_Event = "RaidStopEvent";

const char* ServerReady_Event = "ServerReadyEvent";

const char* Player_Attack_Event = "PlayerAttackEvent";

const int Max_Players = 10;

struct Boss {
    long long health = 2200000;
    int resist = 44;
    int damage = 73843;
    int specialDamage = 150000;
    int attackCooldown = 5;    
    int specialCooldown = 10;  
};

struct Player {
    char name[64];
    long long health = 500000;
    int damage = 12000;
    int specialDamage = 30000;
    int attackCooldown = 2;
    int specialCooldown = 5;
    int defense = 20;
    int dodgeChance = 15;
    long long totalDamage = 0;
};

struct BossAttackInfo {
    bool isActive = false;
    bool special = false;
    long long baseDamage = 0;
};

Boss boss;

Player* players;

BossAttackInfo* bossAttacks;

int playerCount = 0;

CRITICAL_SECTION cs;
CRITICAL_SECTION cs_log;

HANDLE hEvents[5];

HANDLE* attackOnPlayerEvents;

DWORD timeTotal = 0;

void logMessage(const char* msg)
{
    EnterCriticalSection(&cs_log);

    SYSTEMTIME st;
    GetLocalTime(&st);

    char currentTime[12];

    sprintf_s(currentTime, sizeof(currentTime), "%02d:%02d:%02d", st.wHour, st.wMinute, st.wSecond);

    std::cout << currentTime << " | " << msg << std::endl;

    LeaveCriticalSection(&cs_log);
}

DWORD WINAPI bossThread(LPVOID)
{
    DWORD lastRefreshTime = GetTickCount();
    DWORD threadActiveTime = 0;
    DWORD lastRegularAttackTime = 0;
    DWORD lastSpecialAttackTime = 0;

    while (true)
    {
        if (WaitForSingleObject(hEvents[3],0) == WAIT_OBJECT_0)
        {
            break;
        }

        if (WaitForSingleObject(hEvents[1],0) == WAIT_OBJECT_0)
        {
            HANDLE hContinueAndStop[2] = { hEvents[2], hEvents[3] };

            DWORD wait = WaitForMultipleObjects(2,hContinueAndStop,FALSE,INFINITE);
            
            if (wait == WAIT_OBJECT_0 + 1)
            {
                break;
            }

            lastRefreshTime = GetTickCount();
            continue;
        }

        DWORD currentTime = GetTickCount();
        threadActiveTime += currentTime - lastRefreshTime;
        lastRefreshTime = currentTime;
        timeTotal = threadActiveTime;

        EnterCriticalSection(&cs);

        bool allPlayersAlive = false;
        
        for (INT i = 0; i < playerCount; i++)
        {
            if (players[i].health > 0)
            {
                allPlayersAlive = true;
                break;
            }
        }

        if (allPlayersAlive == false)
        {
            logMessage("Игроки погибли. Победа босса");

            SetEvent(hEvents[3]);

            LeaveCriticalSection(&cs);
            break;
        }

        if (boss.health <= 0)
        {
            logMessage("Босс погиб. Победа игроков");

            SetEvent(hEvents[3]);

            LeaveCriticalSection(&cs);
            break;
        }

        if (threadActiveTime - lastRegularAttackTime >= (DWORD)boss.attackCooldown * 1000)
        {
            int alivePlayerId[Max_Players];
            int alivePlayerCount = 0;

            for (int i = 0; i < playerCount; i++)
            {
                if (players[i].health > 0)
                {
                    alivePlayerId[alivePlayerCount] = i;
                    alivePlayerCount++;
                }
            }

            if (alivePlayerCount > 0)
            {
                int randomId = alivePlayerId[rand() % alivePlayerCount];

                bossAttacks[randomId].isActive = true;
                bossAttacks[randomId].special = false;
                bossAttacks[randomId].baseDamage = boss.damage;

                char log[128];

                sprintf_s(log, sizeof(log), "Босс атакует %s", players[randomId].name);
                logMessage(log);

                SetEvent(attackOnPlayerEvents[randomId]);
            }
            lastRegularAttackTime = threadActiveTime;
        }

        if (threadActiveTime - lastSpecialAttackTime >= (DWORD)boss.specialCooldown * 1000)
        {
            int alivePlayerId[Max_Players];
            int alivePlayerCount = 0;

            for (int i = 0; i < playerCount; i++)
            {
                if (players[i].health > 0)
                {
                    alivePlayerId[alivePlayerCount] = i;
                    alivePlayerCount++;
                }
            }

            if (alivePlayerCount > 0)
            {
                long long effectiveDamage = ((long long)boss.specialDamage * (100 - 5 * (alivePlayerCount - 1)) / 100);

                for (int i = 0; i < playerCount; i++)
                {
                    if (players[i].health > 0)
                    {
                        bossAttacks[i].isActive = true;
                        bossAttacks[i].special = true;
                        bossAttacks[i].baseDamage = effectiveDamage;

                        SetEvent(attackOnPlayerEvents[i]);
                    }
                    
                }

                

                char log[128];

                sprintf_s(log, sizeof(log), "Босс атакует особой атакой по всем. Урон %lld", effectiveDamage);
                logMessage(log);

                
            }
            lastSpecialAttackTime = threadActiveTime;
        }

        LeaveCriticalSection(&cs);

        Sleep(100);
        
    }

    timeTotal = threadActiveTime;
    return 0;
}

DWORD WINAPI playerThread(LPVOID param)
{
    int index = (int)(INT_PTR)param;

    Player& player = players[index];

    DWORD lastRefreshTime = GetTickCount();
    DWORD threadActiveTime = 0;
    DWORD lastRegularAttackTime = 0;
    DWORD lastSpecialAttackTime = 0;

    while (true)
    {
        if (WaitForSingleObject(hEvents[3], 0) == WAIT_OBJECT_0)
        {
            break;
        }

        if (WaitForSingleObject(hEvents[1], 0) == WAIT_OBJECT_0)
        {
            HANDLE hContinueAndStop[2] = { hEvents[2], hEvents[3] };

            DWORD wait = WaitForMultipleObjects(2, hContinueAndStop, FALSE, INFINITE);

            if (wait == WAIT_OBJECT_0 + 1)
            {
                break;
            }

            lastRefreshTime = GetTickCount();
            continue;
        }

        DWORD currentTime = GetTickCount();
        threadActiveTime += currentTime - lastRefreshTime;
        lastRefreshTime = currentTime;

       

        if (WaitForSingleObject(attackOnPlayerEvents[index],0) == WAIT_OBJECT_0)
        {

            EnterCriticalSection(&cs);

            if (bossAttacks[index].isActive && player.health > 0)
            {
                char log[128];

                if ((rand() % 100) < player.dodgeChance)
                {
                    sprintf_s(log, sizeof(log), "%s уклонился", player.name);
                    logMessage(log);
                }
                else
                {
                    long long effectiveDmg = bossAttacks[index].baseDamage * (100 - player.defense) / 100;

                    player.health -= effectiveDmg;

                    if (player.health < 0) player.health = 0;

                    sprintf_s(log, sizeof(log), "%s теряет %lld здоровья. Здоровье: %lld", player.name, effectiveDmg, player.health);
                    logMessage(log);

                    if (player.health == 0)
                    {
                        sprintf_s(log, sizeof(log), "%s погиб", player.name);
                        logMessage(log);
                    }


                }

                bossAttacks[index].isActive = false;
            }
            LeaveCriticalSection(&cs);
            
            
        }

        if (player.health <= 0)
        {
            break;
        }

        if (threadActiveTime - lastRegularAttackTime >= (DWORD)player.attackCooldown * 1000)
        {
            EnterCriticalSection(&cs);

            if (boss.health > 0)
            {
                long long effectiveDmg = ((long long)player.damage * (100 - boss.resist)) / 100;

                if (boss.health < effectiveDmg)
                {
                    effectiveDmg = boss.health;
                }
                boss.health -= effectiveDmg;

                

                player.totalDamage += effectiveDmg;

                char log[128];
                
                sprintf_s(log, sizeof(log), "%s нанес урон боссу на %lld. Здоровье босса: %lld", player.name,effectiveDmg,boss.health);
                logMessage(log);

            }

            LeaveCriticalSection(&cs);

            lastRegularAttackTime = threadActiveTime;
        }

        if (threadActiveTime - lastSpecialAttackTime >= (DWORD)player.specialCooldown * 1000)
        {
            EnterCriticalSection(&cs);

            if (boss.health > 0)
            {
                long long effectiveDmg = (long long)player.specialDamage * (100 - boss.resist) / 100;

                if (boss.health < effectiveDmg)
                {
                    effectiveDmg = boss.health;
                }
                boss.health -= effectiveDmg;



                player.totalDamage += effectiveDmg;

                char log[128];

                sprintf_s(log, sizeof(log), "%s нанес урон боссу особой атакой на %lld. Здоровье босса: %lld", player.name, effectiveDmg, boss.health);
                logMessage(log);

            }

            LeaveCriticalSection(&cs);

            lastSpecialAttackTime = threadActiveTime;
        }

        

        Sleep(100);
    }

    return 0;
}

int main(int argc, char* argv[])
{
    
    setlocale(LC_ALL,"Russian");

    srand((unsigned)time(nullptr));

    playerCount = 2;

    if (argc > 1)
    {
        playerCount = std::atoi(argv[1]);
    }

    if (playerCount < 1)
    {
        playerCount = 1;
    }

    if (playerCount > Max_Players)
    {
        playerCount = Max_Players;
    }

    players = new Player[playerCount];

    bossAttacks = new BossAttackInfo[playerCount];

    attackOnPlayerEvents = new HANDLE[playerCount]();

    hEvents[0] = CreateEventA(NULL, TRUE, FALSE, Start_Event);
    hEvents[1] = CreateEventA(NULL, TRUE, FALSE, Pause_Event);
    hEvents[2] = CreateEventA(NULL, TRUE, FALSE, Continue_Event);
    hEvents[3] = CreateEventA(NULL, TRUE, FALSE, Stop_Event);

    hEvents[4] = CreateEventA(NULL, TRUE, FALSE, ServerReady_Event);

    bool eventError = false;

    for (int i = 0; i < 5; i++)
    {
        if (hEvents[i] == NULL)
        {
            std::cerr << "Ошибка создания событий" << std::endl;

            eventError = true;
            break;
        }
    }

    if (eventError)
    {
        for (int i = 0; i < 5; i++)
        {
            if (hEvents[i])
            {
                CloseHandle(hEvents[i]);
            }
        }
        
        delete[] players;
        delete[] bossAttacks;
        delete[] attackOnPlayerEvents;
        attackOnPlayerEvents = NULL;

        return -1;
    }

    for (int i = 0; i < playerCount; i++)
    {
        char eventName[32];

        sprintf_s(eventName, sizeof(eventName), "%s%d", Player_Attack_Event, i);


        attackOnPlayerEvents[i] = CreateEventA(NULL,FALSE,FALSE,eventName);

        if (attackOnPlayerEvents[i] == NULL)
        {
            std::cerr << "Ошибка создания события для атаки босса по игрокам" << std::endl;

            eventError = true;
            break;
        }
    }

    if (eventError)
    {
        for (int i = 0; i < playerCount; i++)
        {
            


            if (attackOnPlayerEvents[i] != NULL)
            {
                CloseHandle(attackOnPlayerEvents[i]);
            }

            
        }

        for (int i = 0; i < 5; i++)
        {
            if (hEvents[i])
            {
                CloseHandle(hEvents[i]);
            }
        }

        delete[] players;
        delete[] bossAttacks;
        delete[] attackOnPlayerEvents;
        attackOnPlayerEvents = NULL;

        return -1;
    }

    InitializeCriticalSection(&cs);
    InitializeCriticalSection(&cs_log);

    for (int i = 0; i < playerCount; i++)
    {
        sprintf_s(players[i].name, sizeof(players[i].name), "Игрок %d", i + 1);

    }

    logMessage("Запуск сервера");

    SetEvent(hEvents[4]);

    WaitForSingleObject(hEvents[0],INFINITE);
    logMessage("Начало боя");

    HANDLE* playerThreads = new HANDLE[playerCount]();

    for (int i = 0; i < playerCount; i++)
    {
        playerThreads[i] = CreateThread(NULL,0,playerThread,(LPVOID)(INT_PTR)i,0,NULL);

        if (playerThreads[i] == NULL)
        {
            SetEvent(hEvents[3]);

            for (int j = 0; j < i; j++)
            {
                if (playerThreads[j])
                {
                    WaitForSingleObject(playerThreads[j], INFINITE);
                }
            }
            std::cerr << "Ошибка создания потока игрока" << std::endl;

            for (int j = 0; j < playerCount; j++)
            {
                if (attackOnPlayerEvents[j] != NULL)
                {
                    CloseHandle(attackOnPlayerEvents[j]);
                }

                if (playerThreads[j] != NULL)
                {
                    CloseHandle(playerThreads[j]);
                }
            }

            for (int j = 0; j < 5; j++)
            {
                if (hEvents[j])
                {
                    CloseHandle(hEvents[j]);
                }
            }

            delete[] players;
            delete[] bossAttacks;
            delete[] attackOnPlayerEvents;
            delete[] playerThreads;
            attackOnPlayerEvents = NULL;

            DeleteCriticalSection(&cs);
            DeleteCriticalSection(&cs_log);

            return -1;
        }
    }

    HANDLE hBoss = CreateThread(NULL, 0, bossThread, NULL, 0, NULL);

    if (hBoss == NULL)
    {
        std::cerr << "Ошибка создания потока босса" << std::endl;
        SetEvent(hEvents[3]);

        WaitForMultipleObjects(playerCount,playerThreads,TRUE, INFINITE);

        for (int i = 0; i < playerCount; i++) 
        {
            if (playerThreads[i])
            {
                CloseHandle(playerThreads[i]);
            }

            if (attackOnPlayerEvents[i]) 
            {
                CloseHandle(attackOnPlayerEvents[i]); 
            }
        }
        
        for (int i = 0; i < 5; i++) 
        {
            if (hEvents[i]) 
            { 
                CloseHandle(hEvents[i]); 
            }
        }

        delete[] playerThreads;
        delete[] players;
        delete[] bossAttacks;
        delete[] attackOnPlayerEvents;

        DeleteCriticalSection(&cs);
        DeleteCriticalSection(&cs_log);

        return -1;
    }

    WaitForSingleObject(hEvents[3],INFINITE);
    logMessage("Бой завершен");

    WaitForMultipleObjects(playerCount, playerThreads, TRUE, INFINITE);
    WaitForSingleObject(hBoss, INFINITE);

    EnterCriticalSection(&cs);

    


    std::sort(players, players + playerCount,
        [](const Player& a, const Player& b)
        {
            return a.totalDamage > b.totalDamage;
        });

    logMessage("Итоги боя");
    logMessage(boss.health <= 0 ? "Победитель: игроки"
        : "Победитель: босс");

    char timeLog[64];
    sprintf_s(timeLog, sizeof(timeLog),"Продолжительность: %lu сек.",timeTotal / 1000);
    logMessage(timeLog);

    logMessage("Топ-3 по урону:");
    for (int i = 0; i < 3 && i < playerCount; ++i)
    {
        Player& p = players[i];
        char log[64];
        sprintf_s(log, sizeof(log), "%d. %s — %lld",
            i + 1, p.name, p.totalDamage);
        logMessage(log);
    }

    LeaveCriticalSection(&cs);

    for (int i = 0; i < playerCount; ++i) 
    {
        if (playerThreads[i]) CloseHandle(playerThreads[i]);

        
    }

    if (hBoss) CloseHandle(hBoss);

    for (int i = 0; i < 5; i++)
    {
        if (hEvents[i])
        {
            CloseHandle(hEvents[i]);
        }
    }

    for (int i = 0; i < playerCount; ++i)
        if (attackOnPlayerEvents[i]) CloseHandle(attackOnPlayerEvents[i]);

    DeleteCriticalSection(&cs);
    DeleteCriticalSection(&cs_log);

    delete[] players;
    delete[] bossAttacks;
    delete[] attackOnPlayerEvents;
    delete[] playerThreads;
    attackOnPlayerEvents = NULL;

    return 0;
}


