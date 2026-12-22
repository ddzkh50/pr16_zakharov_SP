#include <Windows.h>
#include <conio.h>
#include <cstdlib>
#include <iostream>
#include <string>
using namespace std;

const char START_EVENT[64] = "Local\\PR16_StartGame";
const char PAUSE_EVENT[64] = "Local\\PR16_Pause";
const char RESUME_EVENT[64] = "Local\\PR16_Resume";
const char STOP_EVENT[64] = "Local\\PR16_Stop";
const char RUN_EVENT[64] = "Local\\PR16_Run";
const char GAMEOVER_EVENT[64] = "Local\\PR16_GameOver";

struct Bayum{
    long long health = 2200000;
    int resist = 44;
    int damage = 73843;
    int specialDamage = 150000;
    int attackCooldown = 5;
    int specialCooldown = 10;
};

struct Player{
    long long health = 500000;
    int damage = 12000;
    int specialDamage = 30000;
    int attackCooldown = 2;
    int specialCooldown = 5;
    int defense = 20;
    int dodgeChance = 15;
    char name[64];
    long long totalDamage = 0;
    long long nextAttack = 0;
    long long nextSpecial = 0;
};

Bayum Boss;
Player players[10];
int playerCount = 1;
bool gameOver = false;
int gameResult = 0;
long long fightTime = 0;
long long bossNextAttack = 0;
long long bossNextSpecial = 0;
LONG randomCounter = 0;
CRITICAL_SECTION Section;

HANDLE hStartEvent;
HANDLE hPauseEvent;
HANDLE hResumeEvent;
HANDLE hStopEvent;
HANDLE hRunEvent;
HANDLE hGameOverEvent;

int GetPlayerCount(){
    char* cmd = GetCommandLineA();

    if (*cmd == '"'){
        cmd++;
        while (*cmd != 0 && *cmd != '"') cmd++;
        if (*cmd == '"') cmd++;
    }
    else{
        while (*cmd != 0 && *cmd != ' ') cmd++;
    }
    while (*cmd == ' ') cmd++;

    int count = 0;
    while (*cmd >= '0' && *cmd <= '9'){
        count = count * 10 + (*cmd - '0');
        cmd++;
    }
    if (count < 1 || count > 10) count = 1;
    return count;
}

void PrintTime(){
    SYSTEMTIME time;
    GetLocalTime(&time);

    if (time.wHour < 10) cout << "0";
    cout << time.wHour << ":";
    if (time.wMinute < 10) cout << "0";
    cout << time.wMinute << ":";
    if (time.wSecond < 10) cout << "0";
    cout << time.wSecond << "  ";
}

int RandomInt(int max){
    srand(GetCurrentProcessId());
    return (rand() % max);
}

void SetPlayerName(Player* player, int index){
    string base = "Player " + to_string(index);
    char name[24];

    strcpy_s(player->name, sizeof(player->name), base.c_str());
}

int CountAlivePlayers(){
    int count = 0;
    for (int i = 0; i < playerCount; i++){
        if (players[i].health > 0) count++;
    }
    return count;
}

bool WaitForStart(){
    HANDLE handles[2] = { hStartEvent, hStopEvent };
    return WaitForMultipleObjects(2, handles, FALSE, INFINITE) == WAIT_OBJECT_0;
}

void CheckBossDeath(){
    if (Boss.health <= 0){
        Boss.health = 0;
        gameOver = true;
        gameResult = 1;
        PrintTime();
        cout << "Boss is defeated, players win\n";
        SetEvent(hStopEvent);
    }
}

void PlayerAttack(Player* player, long long now){
    int damage = player->damage * (100 - Boss.resist) / 100;
    Boss.health -= damage;
    if (Boss.health < 0) Boss.health = 0;
    player->totalDamage += damage;
    player->nextAttack = now + player->attackCooldown * 100;

    PrintTime();
    cout << player->name << " attack boss for " << damage << " damage. Boss HP: " << Boss.health << "\n";

    CheckBossDeath();
}

void SpecialAttack(Player* player, long long now){
    int damage = player->specialDamage * (100 - Boss.resist) / 100;
    Boss.health -= damage;
    if (Boss.health < 0) Boss.health = 0;
    player->totalDamage += damage;
    player->nextSpecial = now + player->specialCooldown * 100;

    PrintTime();
    cout << player->name << " use special attack for " << damage << " damage. Boss HP: " << Boss.health << "\n";

    CheckBossDeath();
}

void BossAttack(long long now){
    int alive[10];
    int aliveCount = 0;
    for (int i = 0; i < playerCount; i++){
        if (players[i].health > 0){
            alive[aliveCount] = i;
            aliveCount++;
        }
    }
    if (aliveCount == 0) return;

    Player* target = &players[alive[RandomInt(aliveCount)]];
    bossNextAttack = now + Boss.attackCooldown * 100;

    if (RandomInt(100) < target->dodgeChance){
        PrintTime();
        cout << "Boss attacks " << target->name << ", but " << target->name << " dodged\n";
        return;
    }

    int damage = Boss.damage * (100 - target->defense) / 100;
    target->health -= damage;
    if (target->health < 0) target->health = 0;

    PrintTime();
    cout << "Boss attacks " << target->name << " for " << damage << " damage. " << target->name << " HP: " << target->health << "\n";

    if (target->health <= 0){
        PrintTime();
        cout << target->name << " is dead\n";

        if (CountAlivePlayers() == 0){
            gameOver = true;
            gameResult = 2;
            PrintTime();
            cout << "All players are dead, boss wins\n";
            SetEvent(hStopEvent);
        }
    }
}

void BossSpecial(long long now){
    int aliveCount = CountAlivePlayers();
    if (aliveCount == 0) return;

    bossNextSpecial = now + Boss.specialCooldown * 100;

    int special = (int)(Boss.specialDamage * (1.0 - 0.05 * (aliveCount - 1)));

    PrintTime();
    cout << "Boss use special attack\n";

    for (int i = 0; i < playerCount; i++){
        Player* target = &players[i];
        if (target->health <= 0) continue;

        if (RandomInt(100) < target->dodgeChance){
            PrintTime();
            cout << target->name << " dodged special attack\n";
            continue;
        }

        int damage = special * (100 - target->defense) / 100;
        target->health -= damage;
        if (target->health < 0) target->health = 0;

        PrintTime();
        cout << target->name << " takes " << damage << " damage from special attack. " << target->name << " HP: " << target->health << "\n";

        if (target->health <= 0){
            PrintTime();
            cout << target->name << " is dead\n";
        }
    }

    if (CountAlivePlayers() == 0){
        gameOver = true;
        gameResult = 2;
        PrintTime();
        cout << "All players are dead, boss wins\n";
        SetEvent(hStopEvent);
    }
}

DWORD WINAPI PlayerThread(LPVOID param){
    Player* player = (Player*)param;
    if (!WaitForStart()) return 0;

    HANDLE handles[2] = { hStopEvent, hRunEvent };
    while (true) {
        DWORD waitResult = WaitForMultipleObjects(2, handles, FALSE, INFINITE);
        if (waitResult != WAIT_OBJECT_0 + 1) break;

        EnterCriticalSection(&Section);
        if (gameOver || player->health <= 0 || Boss.health <= 0){
            LeaveCriticalSection(&Section);
            break;
        }

        long long now = fightTime;
        if (now >= player->nextAttack){
            PlayerAttack(player, now);
        }
        if (!gameOver && now >= player->nextSpecial){
            SpecialAttack(player, now);
        }
        LeaveCriticalSection(&Section);

        Sleep(5);
    }

    return 0;
}

DWORD WINAPI BossThread(LPVOID param){
    if (!WaitForStart()) return 0;

    HANDLE handles[2] = { hStopEvent, hRunEvent };
    while (true) {
        DWORD waitResult = WaitForMultipleObjects(2, handles, FALSE, INFINITE);
        if (waitResult != WAIT_OBJECT_0 + 1) break;

        EnterCriticalSection(&Section);
        if (gameOver || Boss.health <= 0){
            LeaveCriticalSection(&Section);
            break;
        }

        long long now = fightTime;
        if (now >= bossNextAttack){
            BossAttack(now);
        }
        if (!gameOver && now >= bossNextSpecial){
            BossSpecial(now);
        }
        LeaveCriticalSection(&Section);

        Sleep(5);
    }

    return 0;
}

DWORD WINAPI TimerThread(LPVOID param){
    if (!WaitForStart()) return 0;

    DWORD last = GetTickCount();
    while (true) {
        if (WaitForSingleObject(hStopEvent, 10) != WAIT_TIMEOUT) break;

        DWORD now = GetTickCount();
        DWORD k = now - last;
        last = now;

        if (WaitForSingleObject(hRunEvent, 0) == WAIT_OBJECT_0){
            EnterCriticalSection(&Section);
            if (!gameOver) fightTime += k;
            LeaveCriticalSection(&Section);
        }
    }

    return 0;
}

DWORD WINAPI ControlThread(LPVOID param){
    HANDLE startHandles[2] = { hStartEvent, hStopEvent };
    if (WaitForMultipleObjects(2, startHandles, FALSE, INFINITE) != WAIT_OBJECT_0) return 0;

    EnterCriticalSection(&Section);
    PrintTime();
    cout << "Raid control: fight started\n";
    LeaveCriticalSection(&Section);
    SetEvent(hRunEvent);

    bool paused = false;
    HANDLE handles[3] = { hPauseEvent, hResumeEvent, hStopEvent };
    while (true) {
        DWORD waitResult = WaitForMultipleObjects(3, handles, FALSE, INFINITE);

        if (waitResult == WAIT_OBJECT_0 + 2) break;
        if (WaitForSingleObject(hStopEvent, 0) == WAIT_OBJECT_0) break;

        if (waitResult == WAIT_OBJECT_0){
            if (!paused){
                paused = true;
                ResetEvent(hRunEvent);

                EnterCriticalSection(&Section);
                PrintTime();
                cout << "Raid control: fight paused\n";
                LeaveCriticalSection(&Section);
            }
        }
        else if (waitResult == WAIT_OBJECT_0 + 1){
            if (paused){
                paused = false;
                SetEvent(hRunEvent);

                EnterCriticalSection(&Section);
                PrintTime();
                cout << "Raid control: fight resumed\n";
                LeaveCriticalSection(&Section);
            }
        }
    }

    return 0;
}

int main(){
    playerCount = GetPlayerCount();

    hStartEvent = OpenEventA(SYNCHRONIZE, FALSE, START_EVENT);
    hPauseEvent = OpenEventA(SYNCHRONIZE, FALSE, PAUSE_EVENT);
    hResumeEvent = OpenEventA(SYNCHRONIZE, FALSE, RESUME_EVENT);
    hStopEvent = OpenEventA(SYNCHRONIZE | EVENT_MODIFY_STATE, FALSE, STOP_EVENT);
    hRunEvent = OpenEventA(SYNCHRONIZE | EVENT_MODIFY_STATE, FALSE, RUN_EVENT);
    hGameOverEvent = OpenEventA(EVENT_MODIFY_STATE, FALSE, GAMEOVER_EVENT);

    if (hStartEvent == NULL || hPauseEvent == NULL || hResumeEvent == NULL ||
        hStopEvent == NULL || hRunEvent == NULL || hGameOverEvent == NULL){
        cout << "Error, no open events\n";
        return 1;
    }

    InitializeCriticalSection(&Section);

    for (int i = 0; i < playerCount; i++){
        SetPlayerName(&players[i], i + 1);
    }

    cout << "Game server started, players: " << playerCount << "\n";
    cout << "Waiting for start...\n";

    HANDLE threads[13];
    for (int i = 0; i < playerCount; i++){
        threads[i] = CreateThread(NULL, 0, PlayerThread, &players[i], 0, NULL);
    }
    threads[playerCount] = CreateThread(NULL, 0, BossThread, NULL, 0, NULL);
    threads[playerCount + 1] = CreateThread(NULL, 0, TimerThread, NULL, 0, NULL);
    threads[playerCount + 2] = CreateThread(NULL, 0, ControlThread, NULL, 0, NULL);

    WaitForMultipleObjects(playerCount + 3, threads, TRUE, INFINITE);

    EnterCriticalSection(&Section);
    cout << "\n\n";

    if (gameResult == 1){
        cout << "Players win, boss defeated.\n";
    }
    else if (gameResult == 2){
        cout << "Boos win, all players are dead.\n";
    }
    else{
        cout << "Fight stopped, winner is unknown.\n";
    }

    DWORD ms = (DWORD)(fightTime % 1000);
    cout << "Fight duration: " << fightTime / 1000 << ".";
    if (ms < 100) cout << "0";
    if (ms < 10) cout << "0";
    cout << ms << " s\n";

    cout << "\ntop 3 players by damage:\n";
    bool used[10];
    for (int i = 0; i < playerCount; i++) used[i] = false;

    int places = playerCount < 3 ? playerCount : 3;
    for (int place = 0; place < places; place++){
        int best = -1;
        for (int i = 0; i < playerCount; i++){
            if (!used[i] && (best == -1 || players[i].totalDamage > players[best].totalDamage)){
                best = i;
            }
        }
        used[best] = true;
        cout << place + 1 << ". " << players[best].name << " - " << players[best].totalDamage << " damage\n";
    }
    LeaveCriticalSection(&Section);

    SetEvent(hGameOverEvent);
    cout << "\nPress any key to close server...";
    _getch();

    for (int i = 0; i < playerCount + 3; i++){
        CloseHandle(threads[i]);
    }
    CloseHandle(hStartEvent);
    CloseHandle(hPauseEvent);
    CloseHandle(hResumeEvent);
    CloseHandle(hStopEvent);
    CloseHandle(hRunEvent);
    CloseHandle(hGameOverEvent);
    DeleteCriticalSection(&Section);

    return 0;
}
