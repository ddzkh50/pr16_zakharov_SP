#include <Windows.h>
#include <conio.h>
#include <iostream>
using namespace std;

const char START_EVENT[64] = "Local\\PR16_StartGame";
const char PAUSE_EVENT[64] = "Local\\PR16_Pause";
const char RESUME_EVENT[64] = "Local\\PR16_Resume";
const char STOP_EVENT[64] = "Local\\PR16_Stop";
const char RUN_EVENT[64] = "Local\\PR16_Run";
const char GAMEOVER_EVENT[64] = "Local\\PR16_GameOver";

int main(){
    int playerCount = 0;
    while (true) {
        system("cls");
        cout << "Enter players count (1-10): ";
        cin >> playerCount;
        if (playerCount < 1 || playerCount > 10){
            cin.clear();
            cin.ignore(1000, '\n');
            cout << "\nWrong players count\n";
            Sleep(800);
            continue;
        }
        cin.ignore(1000, '\n');
        break;
    }

    HANDLE hStartEvent = CreateEventA(NULL, TRUE, FALSE, START_EVENT);
    HANDLE hPauseEvent = CreateEventA(NULL, FALSE, FALSE, PAUSE_EVENT);
    HANDLE hResumeEvent = CreateEventA(NULL, FALSE, FALSE, RESUME_EVENT);
    HANDLE hStopEvent = CreateEventA(NULL, TRUE, FALSE, STOP_EVENT);
    HANDLE hRunEvent = CreateEventA(NULL, TRUE, FALSE, RUN_EVENT);
    HANDLE hGameOverEvent = CreateEventA(NULL, TRUE, FALSE, GAMEOVER_EVENT);

    if (hStartEvent == NULL || hPauseEvent == NULL || hResumeEvent == NULL ||
        hStopEvent == NULL || hRunEvent == NULL || hGameOverEvent == NULL){
        cout << "\nError: events are not created\n";
        return 1;
    }

    char cmdLine[32] = "game.exe ";
    int pos = 9;
    if (playerCount == 10){
        cmdLine[pos] = '1';
        pos++;
    }
    cmdLine[pos] = '0' + (playerCount % 10);
    pos++;
    cmdLine[pos] = 0;

    STARTUPINFOA startupInfo;
    ZeroMemory(&startupInfo, sizeof(startupInfo));
    startupInfo.cb = sizeof(startupInfo);
    PROCESS_INFORMATION processInfo;
    ZeroMemory(&processInfo, sizeof(processInfo));

    if (!CreateProcessA(NULL, cmdLine, NULL, NULL, FALSE, CREATE_NEW_CONSOLE, NULL, NULL, &startupInfo, &processInfo)){
        cout << "\nError: game server is not started\n";
        return 1;
    }
    CloseHandle(processInfo.hThread);

    bool fightStarted = false;
    while (true) {
        system("cls");
        cout << "Raid control\n\n"
            << "Players count: " << playerCount << "\n\n"
            << "1. Start fight\n"
            << "2. Pause\n"
            << "3. Resume\n"
            << "4. Stop fight\n"
            << "E. Exit\n\n";

        if (WaitForSingleObject(hGameOverEvent, 0) == WAIT_OBJECT_0){
            cout << "Status: fight is over\n";
        }
        else if (fightStarted){
            cout << "Status: fight is in progress\n";
        }
        else{
            cout << "Status: fight is not started\n";
        }

        switch (_getch()) {
            case '1':
                SetEvent(hStartEvent);
                fightStarted = true;
                break;
            case '2':
                SetEvent(hPauseEvent);
                break;
            case '3':
                SetEvent(hResumeEvent);
                break;
            case '4':
                SetEvent(hStopEvent);
                break;
            case 'e':
                SetEvent(hStopEvent);
                WaitForSingleObject(hGameOverEvent, 3000);
                CloseHandle(processInfo.hProcess);
                CloseHandle(hStartEvent);
                CloseHandle(hPauseEvent);
                CloseHandle(hResumeEvent);
                CloseHandle(hStopEvent);
                CloseHandle(hRunEvent);
                CloseHandle(hGameOverEvent);
                return 0;
        }
    }

    return 0;
}
