#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include "PatternSearch.hpp"
#include <Windows.h>
#include <detours/detours.h>
#include "pluginsdk.h"

template <size_t N>
std::string_view Wide(const wchar_t(&s)[N]) {
    return { reinterpret_cast<const char*>(s), N * sizeof(wchar_t) - 1 };
}

// This is for BNSR until it inherits the same change as AION2.
static int64_t(__fastcall* oNCGuardLoadModule)(int64_t, int64_t, int64_t, int64_t);
static int64_t __fastcall hkNCGuardLoadModule(int64_t a1, int64_t a2, int64_t a3, int64_t a4)
{
    return 1LL;
}

// NCGuard SDK initializer (primarily targets AION2)
static bool(__fastcall* oInitNCGuard)();
static bool hkInitNCGuard()
{
    // Simplified reference of how it works, currently just returning true is fine.
    /*
        FString* gameId = FindGameId(settings, region, environment);
        if (!gameId || gameId->IsEmpty()) { 
            g_NCGuardError = 10;
            return false;
        }

        int err = NCGuard_Init(gameId, L""); // This eventually calls NCGuardLoadModule
        if (err) {
            g_NCGuardError = err;
            return false;
        }

        FString version = "2.0.18"; 
        if (FileExists("<dir>Data/Version.ini"))
            GConfig->GetString("Version", "AppVersion", version, ini);

        if (g_NCGuardReady)
            NCGuard->SetProperty("GAME_VERSION", version);

        g_NCGuardInitDone = true;
        return true;
    */
    return true;
}

bool __cdecl init([[maybe_unused]] const Version client_version)
{
    if (const auto module = image::get_module()) {
        const auto data = module->code_bytes();

        if (data.empty())
            return false;

        DetourTransactionBegin();
        DetourUpdateThread(NtCurrentThread());

        uintptr_t result = PatternSearch::ResolveFunction(module, { "NCGuardSDK\\Libraries\\", "bb64.dll" });
        if (result) {
            oNCGuardLoadModule = reinterpret_cast<decltype(oNCGuardLoadModule)>(result);
            DetourAttach(&(PVOID&)oNCGuardLoadModule, hkNCGuardLoadModule);
        }

        result = 0;
        result = PatternSearch::ResolveFunction(module, { Wide(L"GAME_VERSION"), Wide(L"%sData/Version.ini") });
        if (result) {
            oInitNCGuard = reinterpret_cast<decltype(oInitNCGuard)>(result);
            DetourAttach(&(PVOID&)oInitNCGuard, hkInitNCGuard);
        }

        DetourTransactionCommit();
    }

    return true;
}

BOOLEAN WINAPI DllMain(HMODULE hModule, DWORD dwReason, LPVOID lpReserved) {

    if (dwReason == DLL_PROCESS_ATTACH)
        NtCurrentPeb()->BeingDebugged = FALSE;

    return TRUE;
}

extern "C" __declspec(dllexport) PluginInfo GPluginInfo = {
  .hide_from_peb = true,
  .erase_pe_header = true,
  .init = init,
  .priority = 99999,
  .target_apps = L"BNSR.exe;AION2.exe"
};
