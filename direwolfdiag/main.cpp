// Direwolf360 Diagnostic v0.1 — Xbox 360, read-only XInput polling.
// This module intentionally does NOT intercept USB, patch the kernel,
// bypass controller authentication, send vendor commands, or install hooks.
// It can only report what the standard XInput layer already exposes.
#include <xtl.h>
#include <stdio.h>
#include <string.h>

static const DWORD kDurationMs = 300000; // 5 min: allow time after BadUpdate plugin startup
static const DWORD kPollMs = 100;
static const DWORD kMinChangeLogMs = 180;
static const DWORD kHeartbeatMs = 2000;

struct PlayerSnapshot {
    DWORD previousStatus;
    DWORD lastLogMs;
    DWORD pollCount;
    DWORD successfulPolls;
    DWORD stateChanges;
    bool initialized;
    bool hasGamepad;
    XINPUT_GAMEPAD lastGamepad;
};

static int AbsInt(int n) { return n < 0 ? -n : n; }

static bool MeaningfulChange(const XINPUT_GAMEPAD* a, const XINPUT_GAMEPAD* b) {
    if (a->wButtons != b->wButtons ||
        a->bLeftTrigger != b->bLeftTrigger ||
        a->bRightTrigger != b->bRightTrigger)
        return true;
    // Ignore insignificant idle jitter from sticks.
    return AbsInt((int)a->sThumbLX - (int)b->sThumbLX) >= 1800 ||
           AbsInt((int)a->sThumbLY - (int)b->sThumbLY) >= 1800 ||
           AbsInt((int)a->sThumbRX - (int)b->sThumbRX) >= 1800 ||
           AbsInt((int)a->sThumbRY - (int)b->sThumbRY) >= 1800;
}

static FILE* OpenLog(const char** selectedPath) {
    static const char* kPaths[] = {
        "HDD:\\direwolf360-diag-v01.txt",
        "Hdd1:\\direwolf360-diag-v01.txt",
        "USB0:\\direwolf360-diag-v01.txt",
        "GAME:\\direwolf360-diag-v01.txt"
    };
    for (unsigned i = 0; i < sizeof(kPaths) / sizeof(kPaths[0]); ++i) {
        FILE* file = fopen(kPaths[i], "w");
        if (file) {
            *selectedPath = kPaths[i];
            return file;
        }
    }
    *selectedPath = "(no writable drive alias)";
    return NULL;
}

static DWORD WINAPI DiagnosticThread(LPVOID) {
    const char* path = NULL;
    FILE* file = OpenLog(&path);
    DbgPrint("DIREWOLF360 DIAG V0.1: started, log=%s\r\n", path);
    if (!file) {
        DbgPrint("DIREWOLF360 DIAG V0.1: could not open a log file; aborting\r\n");
        return 1;
    }

    fprintf(file, "DIREWOLF360 DIAGNOSTIC V0.1 | read-only XInputGetState\n");
    fprintf(file, "FILE=%s\n", path);
    fprintf(file, "DURATION_MS=%lu POLL_MS=%lu\n",
        (unsigned long)kDurationMs, (unsigned long)kPollMs);
    fprintf(file, "SCOPE=post-XInput only; NOT USB enumeration/auth/handshake/endpoint diagnostics\n");
    fprintf(file, "TEST=begin unplugged, plug dongle, press A three times, move left stick, press LT/RT\n");
    fprintf(file, "FIELDS=t_ms,slot,status_hex,packet,buttons_hex,LT,RT,LX,LY,RX,RY\n");
    fflush(file);

    PlayerSnapshot players[4];
    memset(players, 0, sizeof(players));
    DWORD started = GetTickCount();

    while ((DWORD)(GetTickCount() - started) < kDurationMs) {
        DWORD elapsed = GetTickCount() - started;
        for (DWORD slot = 0; slot < 4; ++slot) {
            PlayerSnapshot* p = &players[slot];
            XINPUT_STATE state;
            memset(&state, 0, sizeof(state));
            const DWORD status = XInputGetState(slot, &state);
            ++p->pollCount;
            if (status == ERROR_SUCCESS)
                ++p->successfulPolls;

            const bool statusChanged = !p->initialized || status != p->previousStatus;
            const bool changed = status == ERROR_SUCCESS &&
                (!p->hasGamepad || MeaningfulChange(&p->lastGamepad, &state.Gamepad));
            if (changed)
                ++p->stateChanges;

            const bool heartbeatDue = !p->initialized ||
                (DWORD)(elapsed - p->lastLogMs) >= kHeartbeatMs;
            const bool changeDue = changed &&
                (DWORD)(elapsed - p->lastLogMs) >= kMinChangeLogMs;

            if (statusChanged || heartbeatDue || changeDue) {
                if (status == ERROR_SUCCESS) {
                    fprintf(file, "%lu,%lu,0x%08lX,%lu,0x%04X,%u,%u,%d,%d,%d,%d\n",
                        (unsigned long)elapsed, (unsigned long)slot,
                        (unsigned long)status, (unsigned long)state.dwPacketNumber,
                        (unsigned)state.Gamepad.wButtons,
                        (unsigned)state.Gamepad.bLeftTrigger,
                        (unsigned)state.Gamepad.bRightTrigger,
                        (int)state.Gamepad.sThumbLX, (int)state.Gamepad.sThumbLY,
                        (int)state.Gamepad.sThumbRX, (int)state.Gamepad.sThumbRY);
                } else {
                    fprintf(file, "%lu,%lu,0x%08lX,-,-,-,-,-,-,-,-\n",
                        (unsigned long)elapsed, (unsigned long)slot, (unsigned long)status);
                }
                p->lastLogMs = elapsed;
            }

            p->initialized = true;
            p->previousStatus = status;
            if (status == ERROR_SUCCESS) {
                p->lastGamepad = state.Gamepad;
                p->hasGamepad = true;
            } else {
                p->hasGamepad = false;
            }
        }

        fflush(file); // Survive a title change or unexpected stop with a partial log.
        Sleep(kPollMs);
    }

    fprintf(file, "SUMMARY\n");
    for (DWORD i = 0; i < 4; ++i) {
        fprintf(file, "slot=%lu polls=%lu success=%lu meaningful_changes=%lu last_status=0x%08lX\n",
            (unsigned long)i, (unsigned long)players[i].pollCount,
            (unsigned long)players[i].successfulPolls,
            (unsigned long)players[i].stateChanges,
            (unsigned long)players[i].previousStatus);
    }
    fprintf(file, "END=complete\n");
    fflush(file);
    fclose(file);
    DbgPrint("DIREWOLF360 DIAG V0.1: completed, log=%s\r\n", path);
    return 0;
}

BOOL APIENTRY DllMain(HANDLE, DWORD reason, PVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        HANDLE thread = NULL;
        // Same system-thread startup pattern used by the existing HidDriver360.
        ExCreateThread(&thread, 0, 0, XapiThreadStartup,
            (LPTHREAD_START_ROUTINE)DiagnosticThread, NULL,
            (EX_CREATE_FLAG_SUSPENDED | EX_CREATE_FLAG_SYSTEM | 0x18000424));
        if (!thread) {
            DbgPrint("DIREWOLF360 DIAG V0.1: thread creation failed\r\n");
            return TRUE;
        }
        XSetThreadProcessor(thread, 4);
        SetThreadPriority(thread, THREAD_PRIORITY_NORMAL);
        ResumeThread(thread);
        CloseHandle(thread);
    }
    return TRUE;
}
