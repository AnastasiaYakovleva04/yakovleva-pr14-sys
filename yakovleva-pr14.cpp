#include <iostream>
#include <windows.h>

#define MAX_CLIENTS 20
#define CLUB_CAPACITY 4
#define SM

using namespace std;

struct ClientRecord {
    DWORD threadId;
    DWORD arriveTick;   // Время прихода посетителя
    DWORD startTick;    // Время начала обслуживания
    DWORD endTick;      // Время завершения обслуживания
    BOOL served;        // Был ли обслужен
    BOOL timeout;       // Ушел ли по таймауту
};

struct ClubState {
    ClientRecord clients[MAX_CLIENTS];
    LONG currentVisitors;   // Текущее число занятых мест
    LONG maxVisitors;       // Максимум одновременно занятых мест
    LONG servedCount;       // Количество обслуженных посетителей
    LONG timeoutCount;      // Количество ушедших по таймауту
};

bool all = false;
#ifdef SM
HANDLE hSemaphore;
#endif

DWORD WINAPI VisitorThread(LPVOID lpParam) {
    ClubState* club = (ClubState*)lpParam;
    int index = -1;

    for (int i = 0; i < MAX_CLIENTS; i++) {
        
        if (club->clients[i].threadId == GetCurrentThreadId()) {
            index = i;
            break;
        }
    }

    while (true) {
        

#ifdef SM
        DWORD res = WaitForSingleObject(hSemaphore, 3000);
        if (res != WAIT_TIMEOUT) {
#endif
            club->clients[index].arriveTick = GetTickCount();
            club->currentVisitors++;

            if (club->currentVisitors > club->maxVisitors)
                club->maxVisitors = club->currentVisitors;

            club->clients[index].startTick = GetTickCount();
            Sleep(rand() % (5000 - 2000 + 1) + 2000);
            club->clients[index].endTick = GetTickCount();
            club->servedCount++;
            club->clients[index].served = TRUE;
            club->clients[index].timeout = FALSE;
            club->currentVisitors--;
#ifdef SM
            ReleaseSemaphore(hSemaphore, 1, NULL);
#endif
            break;
        
#ifdef SM
        }
#endif
        if (GetTickCount() - club->clients[index].arriveTick >= 3000) {
            club->timeoutCount++;
            club->clients[index].endTick = GetTickCount();
            club->clients[index].timeout = TRUE;
            club->clients[index].served = FALSE;
            break;
        }
    }
    return 0;
}

DWORD WINAPI ListenerThread(LPVOID lpParam) {
    ClubState* club = (ClubState*)lpParam;

    while (!all) {
        Sleep(500);
        cout << "Занятых мест: " << club->currentVisitors << endl;
        cout << "Обслуженных посетителей: " << club->servedCount << endl;
        cout << "Посетителей, ушедших по таймауту: " << club->timeoutCount << endl;
        cout << endl;
    }

    double waitTime = 0;
    double servedTime = 0;

    for (int i = 0; i < MAX_CLIENTS; i++) {
        waitTime += club->clients[i].endTick - club->clients[i].arriveTick;
        servedTime += club->clients[i].endTick - club->clients[i].startTick;
        if (club->clients[i].timeout)
            cout << "Поток " << club->clients[i].threadId << " не дождался свободного места" << endl;
    }
    cout << "Среднее время ожидания: " << waitTime / MAX_CLIENTS << endl;
    cout << "Среднее время обслуживания: " << servedTime / club->servedCount << endl;
    cout << "Количество одновременно занятых мест : " << club->maxVisitors << endl;

    return 0;
}

int main()
{
    setlocale(0, "rus");
    srand(time(NULL));

    ClubState club;
    club.currentVisitors = 0;
    club.maxVisitors = 0;
    club.servedCount = 0;
    club.timeoutCount = 0;

    for (int i = 0; i < MAX_CLIENTS; i++) {
        club.clients[i].threadId = 0;
    }

#ifdef SM
    hSemaphore = CreateSemaphore(NULL, CLUB_CAPACITY, CLUB_CAPACITY, NULL);
#endif
    HANDLE hListener;
    HANDLE hThreads[MAX_CLIENTS];
    DWORD threadIds[MAX_CLIENTS + 1];

    hListener = CreateThread(NULL, 0, ListenerThread, &club, 0, &threadIds[0]);     //поток слушатель
    for (int i = 1; i < MAX_CLIENTS + 1; i++) {
        hThreads[i - 1] = CreateThread(NULL, 0, VisitorThread, &club, 0, &threadIds[i]);
        if (i < 8)
            SetThreadPriority(hThreads[i-1], THREAD_PRIORITY_NORMAL);
        else if (i > 16)
            SetThreadPriority(hThreads[i-1], THREAD_PRIORITY_HIGHEST);
        else
            SetThreadPriority(hThreads[i-1], THREAD_PRIORITY_BELOW_NORMAL);
        club.clients[i-1].threadId = threadIds[i];
    }

    WaitForMultipleObjects(MAX_CLIENTS, hThreads, TRUE, INFINITE);
    Sleep(500);
    all = true;

    WaitForSingleObject(hListener, INFINITE);
#ifdef SM
    CloseHandle(hSemaphore);
#endif
    Sleep(500);
    CloseHandle(hListener);
    for (int i = 0; i < MAX_CLIENTS; i++)
        CloseHandle(hThreads[i]);

    return 0;
}