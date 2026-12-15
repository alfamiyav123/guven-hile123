#include <windows.h>
#include <iostream>
#include <fstream>
#include <tlhelp32.h>

#define RELOC_FLAG32(RelInfo) ((RelInfo >> 0x0C) == IMAGE_REL_BASED_HIGHLOW)
#define RELOC_FLAG64(RelInfo) ((RelInfo >> 0x0C) == IMAGE_REL_BASED_DIR64)
#ifdef _WIN64
#define RELOC_FLAG RELOC_FLAG64
#else
#define RELOC_FLAG RELOC_FLAG32
#endif

constexpr auto kInstanceMutexName = L"Local\\ytpavlov_cs2_single_instance_v1";

using f_LoadLibraryA = HINSTANCE(WINAPI*)(const char* lpLibFilename);
using f_GetProcAddress = FARPROC(WINAPI*)(HMODULE hModule, LPCSTR lpProcName);
using f_DLL_ENTRY_POINT = BOOL(WINAPI*)(void* hDll, DWORD dwReason, void* pReserved);
using f_RtlAddFunctionTable = BOOLEAN(WINAPI*)(PRUNTIME_FUNCTION functionTable, DWORD entryCount, DWORD64 baseAddress);
using f_RtlDeleteFunctionTable = BOOLEAN(WINAPI*)(PRUNTIME_FUNCTION functionTable);

struct MANUAL_MAPPING_DATA {
    f_LoadLibraryA pLoadLibraryA;
    f_GetProcAddress pGetProcAddress;
    f_RtlAddFunctionTable pRtlAddFunctionTable;
    f_RtlDeleteFunctionTable pRtlDeleteFunctionTable;
    BYTE* pbase;
    HINSTANCE hMod;
    DWORD status;
};

enum MAPPING_STATUS : DWORD {
    MAPPING_PENDING = 0,
    MAPPING_STARTED,
    MAPPING_IMPORT_MODULE_FAILED,
    MAPPING_IMPORT_PROC_FAILED,
    MAPPING_EXCEPTION_REGISTRATION_FAILED,
    MAPPING_DLL_ENTRY_FAILED,
    MAPPING_SUCCEEDED
};

// Shellcode for Manual Mapping (Runs in CS2)
void __stdcall Shellcode(MANUAL_MAPPING_DATA* pData) {
    if (!pData) return;
    pData->status = MAPPING_STARTED;
    BYTE* pBase = pData->pbase;
    auto* pOpt = &reinterpret_cast<IMAGE_NT_HEADERS*>(pBase + reinterpret_cast<IMAGE_DOS_HEADER*>(pBase)->e_lfanew)->OptionalHeader;

    auto _LoadLibraryA = pData->pLoadLibraryA;
    auto _GetProcAddress = pData->pGetProcAddress;
    auto _RtlAddFunctionTable = pData->pRtlAddFunctionTable;
    auto _RtlDeleteFunctionTable = pData->pRtlDeleteFunctionTable;
    auto _DllMain = reinterpret_cast<f_DLL_ENTRY_POINT>(pBase + pOpt->AddressOfEntryPoint);

    // Relocations
    BYTE* LocationDelta = pBase - pOpt->ImageBase;
    if (LocationDelta) {
        if (pOpt->DataDirectory[IMAGE_DIRECTORY_ENTRY_BASERELOC].Size) {
            auto* pRelocData = reinterpret_cast<IMAGE_BASE_RELOCATION*>(pBase + pOpt->DataDirectory[IMAGE_DIRECTORY_ENTRY_BASERELOC].VirtualAddress);
            while (pRelocData->VirtualAddress) {
                UINT AmountOfEntries = (pRelocData->SizeOfBlock - sizeof(IMAGE_BASE_RELOCATION)) / sizeof(WORD);
                WORD* pRelativeInfo = reinterpret_cast<WORD*>(pRelocData + 1);

                for (UINT i = 0; i != AmountOfEntries; ++i, ++pRelativeInfo) {
                    if (RELOC_FLAG(*pRelativeInfo)) {
                        UINT_PTR* pPatch = reinterpret_cast<UINT_PTR*>(pBase + pRelocData->VirtualAddress + ((*pRelativeInfo) & 0xFFF));
                        *pPatch += reinterpret_cast<UINT_PTR>(LocationDelta);
                    }
                }
                pRelocData = reinterpret_cast<IMAGE_BASE_RELOCATION*>(reinterpret_cast<BYTE*>(pRelocData) + pRelocData->SizeOfBlock);
            }
        }
    }

    // Imports
    if (pOpt->DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].Size) {
        auto* pImportDescr = reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR*>(pBase + pOpt->DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress);
        while (pImportDescr->Name) {
            char* szMod = reinterpret_cast<char*>(pBase + pImportDescr->Name);
            HINSTANCE hDll = _LoadLibraryA(szMod);

            if (!hDll) {
                pData->status = MAPPING_IMPORT_MODULE_FAILED;
                return;
            }

            ULONG_PTR* pFuncRef = reinterpret_cast<ULONG_PTR*>(pBase + pImportDescr->FirstThunk);
            ULONG_PTR* pThunkRef = pImportDescr->OriginalFirstThunk
                ? reinterpret_cast<ULONG_PTR*>(pBase + pImportDescr->OriginalFirstThunk)
                : pFuncRef;

            for (; *pThunkRef; ++pThunkRef, ++pFuncRef) {
                FARPROC proc = nullptr;
                if (IMAGE_SNAP_BY_ORDINAL(*pThunkRef)) {
                    proc = _GetProcAddress(hDll, reinterpret_cast<char*>(*pThunkRef & 0xFFFF));
                } else {
                    auto* pImport = reinterpret_cast<IMAGE_IMPORT_BY_NAME*>(pBase + (*pThunkRef));
                    proc = _GetProcAddress(hDll, pImport->Name);
                }

                if (!proc) {
                    pData->status = MAPPING_IMPORT_PROC_FAILED;
                    return;
                }

                *pFuncRef = reinterpret_cast<ULONG_PTR>(proc);
            }
            ++pImportDescr;
        }
    }

    PRUNTIME_FUNCTION exceptionTable = nullptr;
    const auto& exceptionDirectory = pOpt->DataDirectory[IMAGE_DIRECTORY_ENTRY_EXCEPTION];
    if (exceptionDirectory.Size) {
        exceptionTable = reinterpret_cast<PRUNTIME_FUNCTION>(pBase + exceptionDirectory.VirtualAddress);
        constexpr auto runtimeFunctionSize = static_cast<DWORD>(sizeof(RUNTIME_FUNCTION));
        const auto entryCount = exceptionDirectory.Size / runtimeFunctionSize;
        if (!_RtlAddFunctionTable || !entryCount ||
            exceptionDirectory.Size % runtimeFunctionSize != 0 ||
            !_RtlAddFunctionTable(exceptionTable, entryCount, reinterpret_cast<DWORD64>(pBase))) {
            pData->status = MAPPING_EXCEPTION_REGISTRATION_FAILED;
            return;
        }
    }

    // Execute TLS callbacks if any
    if (pOpt->DataDirectory[IMAGE_DIRECTORY_ENTRY_TLS].Size) {
        auto* pTLS = reinterpret_cast<IMAGE_TLS_DIRECTORY*>(pBase + pOpt->DataDirectory[IMAGE_DIRECTORY_ENTRY_TLS].VirtualAddress);
        auto* pCallback = reinterpret_cast<PIMAGE_TLS_CALLBACK*>(pTLS->AddressOfCallBacks);
        for (; pCallback && *pCallback; ++pCallback)
            (*pCallback)(pBase, DLL_PROCESS_ATTACH, nullptr);
    }

    // Call DllMain
    if (!_DllMain(pBase, DLL_PROCESS_ATTACH, nullptr)) {
        if (exceptionTable && _RtlDeleteFunctionTable)
            _RtlDeleteFunctionTable(exceptionTable);
        pData->status = MAPPING_DLL_ENTRY_FAILED;
        return;
    }

    pData->hMod = reinterpret_cast<HINSTANCE>(pBase);
    pData->status = MAPPING_SUCCEEDED;
}

// Injector logic
bool ManualMap(HANDLE hProc, const char* szDllFile) {
    BYTE* pSrcData = nullptr;
    IMAGE_NT_HEADERS* pOldNtHeader = nullptr;
    IMAGE_OPTIONAL_HEADER* pOldOptHeader = nullptr;
    IMAGE_FILE_HEADER* pOldFileHeader = nullptr;
    BYTE* pTargetBase = nullptr;

    std::ifstream File(szDllFile, std::ios::binary | std::ios::ate);
    if (File.fail()) { printf("[-] Failed to read DLL: %s\n", szDllFile); return false; }
    auto FileSize = File.tellg();
    pSrcData = new BYTE[static_cast<UINT_PTR>(FileSize)];
    if (!pSrcData) { File.close(); return false; }
    File.seekg(0, std::ios::beg);
    File.read(reinterpret_cast<char*>(pSrcData), FileSize);
    File.close();

    auto* pDosHeader = reinterpret_cast<IMAGE_DOS_HEADER*>(pSrcData);
    if (pDosHeader->e_magic != 0x5A4D) { printf("[-] Invalid PE file!\n"); delete[] pSrcData; return false; }

    pOldNtHeader = reinterpret_cast<IMAGE_NT_HEADERS*>(pSrcData + pDosHeader->e_lfanew);
    pOldOptHeader = &pOldNtHeader->OptionalHeader;
    pOldFileHeader = &pOldNtHeader->FileHeader;

    if (pOldFileHeader->Machine != IMAGE_FILE_MACHINE_AMD64) {
        printf("[-] DLL is not x64!\n"); delete[] pSrcData; return false;
    }

    pTargetBase = reinterpret_cast<BYTE*>(VirtualAllocEx(hProc, reinterpret_cast<void*>(pOldOptHeader->ImageBase), pOldOptHeader->SizeOfImage, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
    if (!pTargetBase) {
        pTargetBase = reinterpret_cast<BYTE*>(VirtualAllocEx(hProc, nullptr, pOldOptHeader->SizeOfImage, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
        if (!pTargetBase) { printf("[-] Memory allocation failed!\n"); delete[] pSrcData; return false; }
    }

    MANUAL_MAPPING_DATA data{ 0 };
    data.pLoadLibraryA = LoadLibraryA;
    data.pGetProcAddress = reinterpret_cast<f_GetProcAddress>(GetProcAddress);
    data.pRtlAddFunctionTable = RtlAddFunctionTable;
    data.pRtlDeleteFunctionTable = RtlDeleteFunctionTable;
    data.pbase = pTargetBase;
    data.status = MAPPING_PENDING;

    // Headers
    if (!WriteProcessMemory(hProc, pTargetBase, pSrcData, pOldOptHeader->SizeOfHeaders, nullptr)) {
        printf("[-] Failed to write PE headers. Error: %lu\n", GetLastError());
        VirtualFreeEx(hProc, pTargetBase, 0, MEM_RELEASE);
        delete[] pSrcData;
        return false;
    }

    // Sections
    IMAGE_SECTION_HEADER* pSectionHeader = IMAGE_FIRST_SECTION(pOldNtHeader);
    for (UINT i = 0; i != pOldFileHeader->NumberOfSections; ++i, ++pSectionHeader) {
        if (pSectionHeader->SizeOfRawData) {
            if (!WriteProcessMemory(hProc, pTargetBase + pSectionHeader->VirtualAddress, pSrcData + pSectionHeader->PointerToRawData, pSectionHeader->SizeOfRawData, nullptr)) {
                printf("[-] Failed to write PE section. Error: %lu\n", GetLastError());
                VirtualFreeEx(hProc, pTargetBase, 0, MEM_RELEASE);
                delete[] pSrcData;
                return false;
            }
        }
    }

    // Shellcode Memory
    void* pShellcode = VirtualAllocEx(hProc, nullptr, 0x1000, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    if (!pShellcode) { printf("[-] Shellcode allocation failed!\n"); VirtualFreeEx(hProc, pTargetBase, 0, MEM_RELEASE); delete[] pSrcData; return false; }

    void* pRemoteData = VirtualAllocEx(hProc, nullptr, sizeof(MANUAL_MAPPING_DATA), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!pRemoteData) {
        printf("[-] Mapping data allocation failed!\n");
        VirtualFreeEx(hProc, pShellcode, 0, MEM_RELEASE);
        VirtualFreeEx(hProc, pTargetBase, 0, MEM_RELEASE);
        delete[] pSrcData;
        return false;
    }

    if (!WriteProcessMemory(hProc, pShellcode, Shellcode, 0x1000, nullptr) ||
        !WriteProcessMemory(hProc, pRemoteData, &data, sizeof(data), nullptr)) {
        printf("[-] Failed to write shellcode or mapping data. Error: %lu\n", GetLastError());
        VirtualFreeEx(hProc, pRemoteData, 0, MEM_RELEASE);
        VirtualFreeEx(hProc, pShellcode, 0, MEM_RELEASE);
        VirtualFreeEx(hProc, pTargetBase, 0, MEM_RELEASE);
        delete[] pSrcData;
        return false;
    }

    HANDLE hThread = CreateRemoteThread(hProc, nullptr, 0, reinterpret_cast<LPTHREAD_START_ROUTINE>(pShellcode), pRemoteData, 0, nullptr);
    if (!hThread) {
        printf("[-] Thread creation failed! Trying fallback...\n");
        // Try NtCreateThreadEx
        typedef NTSTATUS(NTAPI* fnNtCreateThreadEx)(PHANDLE, ACCESS_MASK, PVOID, HANDLE, PVOID, PVOID, ULONG, SIZE_T, SIZE_T, SIZE_T, PVOID);
        fnNtCreateThreadEx NtCreateThreadEx = (fnNtCreateThreadEx)GetProcAddress(GetModuleHandleA("ntdll.dll"), "NtCreateThreadEx");
        if (NtCreateThreadEx) {
            NtCreateThreadEx(&hThread, THREAD_ALL_ACCESS, nullptr, hProc, pShellcode, pRemoteData, 0, 0, 0, 0, nullptr);
        }
    }

    if (!hThread) {
        printf("[-] Injection failed!\n");
        VirtualFreeEx(hProc, pRemoteData, 0, MEM_RELEASE);
        VirtualFreeEx(hProc, pTargetBase, 0, MEM_RELEASE);
        VirtualFreeEx(hProc, pShellcode, 0, MEM_RELEASE);
        delete[] pSrcData;
        return false;
    }

    const DWORD waitResult = WaitForSingleObject(hThread, 15000);
    if (waitResult != WAIT_OBJECT_0) {
        if (waitResult == WAIT_TIMEOUT) {
            printf("[-] Mapping did not finish within 15s. Remote memory kept allocated to keep the game stable.\n");
        } else {
            printf("[-] Mapping thread wait failed: %lu\n", GetLastError());
        }

        CloseHandle(hThread);
        delete[] pSrcData;
        return false;
    }

    MANUAL_MAPPING_DATA result{};
    SIZE_T bytesRead = 0;
    const bool resultRead = ReadProcessMemory(hProc, pRemoteData, &result, sizeof(result), &bytesRead) && bytesRead == sizeof(result);

    VirtualFreeEx(hProc, pRemoteData, 0, MEM_RELEASE);
    VirtualFreeEx(hProc, pShellcode, 0, MEM_RELEASE);
    CloseHandle(hThread);
    delete[] pSrcData;

    if (!resultRead) {
        printf("[-] Failed to read mapping result. Error: %lu\n", GetLastError());
        return false;
    }

    if (result.status != MAPPING_SUCCEEDED || !result.hMod) {
        printf("[-] DLL entry point did not run. Mapping status: %lu\n", result.status);
        VirtualFreeEx(hProc, pTargetBase, 0, MEM_RELEASE);
        return false;
    }

    return true;
}

// Which build this injector belongs to. Undefined means the full version, so
// a plain build of this project behaves exactly as it always did.
#if !defined( YTPAVLOV_TIER )
#   define YTPAVLOV_TIER 6
#endif

#if !defined( YTPAVLOV_BOOSTER )
#   define YTPAVLOV_BOOSTER 0
#endif

#if   YTPAVLOV_BOOSTER != 0
#   define TIER_DLL_NAME  "ytpavlov_booster.dll"
#   define TIER_LABEL     "BOOSTER"
#elif YTPAVLOV_TIER == 0
#   define TIER_DLL_NAME  "ytpavlov_free.dll"
#   define TIER_LABEL     "FREE"
#elif YTPAVLOV_TIER == 6
#   define TIER_DLL_NAME  "ytpavlov.dll"
#   define TIER_LABEL     "FULL"
#else
#   define TIER_STR2( x ) #x
#   define TIER_STR( x )  TIER_STR2( x )
#   define TIER_DLL_NAME  "ytpavlov_k" TIER_STR( YTPAVLOV_TIER ) ".dll"
#   define TIER_LABEL     "KATIL " TIER_STR( YTPAVLOV_TIER )
#endif

int main() {
    printf("\n========================================\n");
    printf("   YTPAVLOV CS2 MANUAL MAP INJECTOR\n");
    printf("   %s\n", TIER_LABEL);
    printf("========================================\n\n");

    char dllPath[MAX_PATH];
    GetModuleFileNameA(NULL, dllPath, MAX_PATH);
    char* slash = strrchr(dllPath, '\\');
    if (slash) *(slash + 1) = 0;

    // Each build looks for its own dll name. Sharing one name across seven
    // folders is how someone ends up injecting the free build and reporting
    // that the paid features are missing.
    char candidate1[MAX_PATH];
    strcpy_s(candidate1, dllPath);
    strcat_s(candidate1, TIER_DLL_NAME);

    char candidate2[MAX_PATH];
    strcpy_s(candidate2, dllPath);
    strcat_s(candidate2, "bin\\" TIER_DLL_NAME);

    char targetDll[MAX_PATH];
    if (GetFileAttributesA(candidate1) != INVALID_FILE_ATTRIBUTES) {
        strcpy_s(targetDll, candidate1);
    } else if (GetFileAttributesA(candidate2) != INVALID_FILE_ATTRIBUTES) {
        strcpy_s(targetDll, candidate2);
    } else {
        strcpy_s(targetDll, candidate1);
    }

    if (GetFileAttributesA(targetDll) == INVALID_FILE_ATTRIBUTES) {
        printf("[-] DLL not found: %s\n", targetDll);
        printf("[!] Place %s next to the injector or in the bin folder.\n", TIER_DLL_NAME);
        system("pause"); return 1;
    }
    printf("[+] DLL found: %s\n", targetDll);

    HWND hGame = FindWindowA(NULL, "Counter-Strike 2");
    if (!hGame) {
        printf("[*] Waiting for CS2...\n");
        while (!hGame) {
            hGame = FindWindowA(NULL, "Counter-Strike 2");
            Sleep(1000);
        }
    }
    
    DWORD pid;
    GetWindowThreadProcessId(hGame, &pid);
    printf("[+] CS2 found! PID: %lu\n", pid);

    const auto existingInstance = OpenMutexW(SYNCHRONIZE, FALSE, kInstanceMutexName);
    if (existingInstance) {
        CloseHandle(existingInstance);
        printf("[!] ytpavlov is already injected into this CS2 session. Second injection blocked.\n");
        printf("Press ENTER to close...\n");
        getchar();
        return 0;
    }
    
    printf("[*] Waiting 3 seconds...\n");
    Sleep(3000);

    HANDLE hProc = OpenProcess(PROCESS_ALL_ACCESS, FALSE, pid);
    if (!hProc) {
        printf("[-] OpenProcess error: %lu. RUN AS ADMINISTRATOR!\n", GetLastError());
        system("pause"); return 1;
    }

    printf("[*] Manual mapping started...\n");
    if (ManualMap(hProc, targetDll)) {
        printf("\n=====================================\n");
        printf(" [+] INJECTION SUCCESSFUL!\n");
        printf(" [+] LoadLibrary bypassed.\n");
        printf("=====================================\n");
        printf(" INSERT = Open menu\n END = Unload\n");
    } else {
        printf("[-] Manual map failed.\n");
    }

    CloseHandle(hProc);
    printf("\nPress ENTER to close...\n");
    getchar();
    return 0;
}
