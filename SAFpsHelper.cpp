// SAFpsHelper.cpp - build as 32-bit (x86) DLL, rename output to SAFpsHelper.asi
// Put the .asi in the GTA SA folder (needs an ASI loader, e.g. Ultimate ASI Loader / dinput8.dll).
// No game memory patching: it only fixes OS-level causes of frame-time jitter.
#include <windows.h>
#include <mmsystem.h>
#pragma comment(lib, "winmm.lib")

static bool g_timerSet = false;

static DWORD WINAPI Worker(LPVOID)
{
    // Wait until the game and SA-MP have finished starting.
    Sleep(5000);

    // 1) 1 ms timer resolution: makes Sleep() and the frame limiter precise,
    //    which reduces uneven frame pacing (a major cause of "laggy aim").
    if (timeBeginPeriod(1) == TIMERR_NOERROR)
        g_timerSet = true;

    HANDLE proc = GetCurrentProcess();

    // 2) Slightly higher CPU priority than normal.
    SetPriorityClass(proc, ABOVE_NORMAL_PRIORITY_CLASS);

    // 3) Stop Windows 10/11 from throttling the process or ignoring timer resolution.
    PROCESS_POWER_THROTTLING_STATE st = {};
    st.Version     = PROCESS_POWER_THROTTLING_CURRENT_VERSION;
    st.ControlMask = PROCESS_POWER_THROTTLING_EXECUTION_SPEED |
                     PROCESS_POWER_THROTTLING_IGNORE_TIMER_RESOLUTION;
    st.StateMask   = 0; // 0 = throttling disabled
    SetProcessInformation(proc, ProcessPowerThrottling, &st, sizeof(st));

    return 0;
}

BOOL WINAPI DllMain(HINSTANCE hInst, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH)
    {
        DisableThreadLibraryCalls(hInst);
        HANDLE h = CreateThread(nullptr, 0, Worker, nullptr, 0, nullptr);
        if (h) CloseHandle(h);
    }
    else if (reason == DLL_PROCESS_DETACH)
    {
        if (g_timerSet) timeEndPeriod(1);
    }
    return TRUE;
}
