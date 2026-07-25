#include <Windows.h>
#include <iostream>

HMODULE hOpenGL = NULL;

void InjectThread() {
    while (1) {
        if (hOpenGL == NULL) {
            hOpenGL = GetModuleHandleA("opengl32.dll");
        }

        Sleep(1);
    }
}

BOOL APIENTRY DllMain( HMODULE hModule,
                       DWORD  ul_reason_for_call,
                       LPVOID lpReserved
                     )
{
    switch (ul_reason_for_call)
    {
    case DLL_PROCESS_ATTACH:
        if (CreateThread(NULL, 0, reinterpret_cast<LPTHREAD_START_ROUTINE>(InjectThread), NULL, 0, NULL) == NULL) {
            exit(1337);
        }
    case DLL_THREAD_ATTACH:
    case DLL_THREAD_DETACH:
    case DLL_PROCESS_DETACH:
        break;
    }
    return TRUE;
}

