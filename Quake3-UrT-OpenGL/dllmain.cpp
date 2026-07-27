#include <Windows.h>

#define GL_ALWAYS 0x0207
#define GL_LEQUAL 0x0203

void (__stdcall *glDepthFunc)(unsigned int) = NULL;
void (__stdcall *glDepthRange)(double, double) = NULL;

HMODULE hOpenGL = NULL;

DWORD OldProtect, ReturnAddress = 0, Count = 0;
unsigned char* HookLocation;

// opcodes
DWORD o_jmp = 0xE9;
DWORD o_nop = 0x90;

void __stdcall CallDepthFunc() {
   if (Count > 500) {
       (*glDepthFunc)(GL_ALWAYS);
       (*glDepthRange)(0, 0);
   }
   else {
       (*glDepthFunc)(GL_LEQUAL);
       (*glDepthRange)(0, 1);
   }
}

__declspec(naked) void Cave() {
    __asm {
        pushad
        mov eax, dword ptr ds : [esp + 0x10]
        mov Count, eax
        popad
        pushad
    }

    __asm {
        call CallDepthFunc
    }

    __asm {
        popad
        mov esi, dword ptr ds : [esi + 0xA18]
        jmp ReturnAddress;
    }
}

void InjectThread() {
    // continously search because the module may not be loaded yet
    while (1) {
        if (hOpenGL == NULL) {
            hOpenGL = GetModuleHandleA("opengl32.dll");
            if (hOpenGL == NULL) { // if still NULL aka GMH failed
                exit(69);
            }
        }

		if (hOpenGL != NULL) {
			// ptr to fn that returns void, uses __stdcall convention, and takes a u32 as an arg
			// looks ugly as hell but very simple
			glDepthFunc = reinterpret_cast<void (__stdcall*)(unsigned int)>(GetProcAddress(hOpenGL, "glDepthFunc"));
			glDepthRange = reinterpret_cast<void (__stdcall*)(double, double)>(GetProcAddress(hOpenGL, "glDepthRange"));

			HookLocation = reinterpret_cast<unsigned char*>(GetProcAddress(hOpenGL, "glDrawElements"));
			// hooking to mov esi, dword ptr ds:[esi+0xA18]
			HookLocation += 0x16; // difference in start of function to hook location

			if (VirtualProtect(reinterpret_cast<LPVOID>(HookLocation), 5, PAGE_EXECUTE_READWRITE, &OldProtect) == 0) {
				exit(420);
			}

			*HookLocation = o_jmp;
			*reinterpret_cast<DWORD*>(HookLocation + 1) = 
			 reinterpret_cast<DWORD>(&Cave) - (reinterpret_cast<DWORD>(HookLocation) + 5);
			*(HookLocation + 5) = o_nop;

			ReturnAddress = reinterpret_cast<DWORD>(HookLocation + 0x6);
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
    case DLL_PROCESS_ATTACH: {
        if (CreateThread(NULL, 0, reinterpret_cast<LPTHREAD_START_ROUTINE>(InjectThread), NULL, 0, NULL) == NULL) {
            exit(1337);
        }
    }
    case DLL_THREAD_ATTACH:
    case DLL_THREAD_DETACH:
    case DLL_PROCESS_DETACH:
        break;
    }
    return TRUE;
}

