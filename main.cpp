#include <windows.h>
#include <tlhelp32.h>
#include <iostream>
#include <string>

DWORD FindTargetProcess(const std::wstring& processName) {
    PROCESSENTRY32W entry;
    entry.dwSize = sizeof(PROCESSENTRY32W);
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);

    if (snapshot == INVALID_HANDLE_VALUE) return 0;

    if (Process32FirstW(snapshot, &entry)) {
        do {
            if (_wcsicmp(entry.szExeFile, processName.c_str()) == 0) {
                CloseHandle(snapshot);
                return entry.th32ProcessID;
            }
        } while (Process32NextW(snapshot, &entry));
    }

    CloseHandle(snapshot);
    return 0;
}

std::string GetLastErrorAsString() {
    DWORD error = GetLastError();
    if (error == 0) return "No error"; 

    LPSTR buffer = nullptr;
    size_t size = FormatMessageA(FORMAT_MESSAGE_ALLOCATE_BUFFER |
                                 FORMAT_MESSAGE_FROM_SYSTEM |
                                 FORMAT_MESSAGE_IGNORE_INSERTS,
                                 NULL, error, 0, (LPSTR)&buffer, 0, NULL);
    std::string message(buffer, size);
    LocalFree(buffer);
    return message;
}

bool InjectDLL(DWORD pid, const std::string& dllPath) {
    HANDLE hProc = OpenProcess(PROCESS_ALL_ACCESS, FALSE, pid);
    if (!hProc) {
        std::cerr << "Failed to open process: " << GetLastErrorAsString() << "\n";
        return false;
    }

    LPVOID allocMem = VirtualAllocEx(hProc, NULL, dllPath.length() + 1,
                                     MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    if (!allocMem) {
        std::cerr << "Failed to allocate memory in target: " << GetLastErrorAsString() << "\n";
        CloseHandle(hProc);
        return false;
    }

    WriteProcessMemory(hProc, allocMem, dllPath.c_str(), dllPath.length() + 1, NULL);

    HMODULE hKernel32 = GetModuleHandleA("kernel32.dll");
    FARPROC loadLib = GetProcAddress(hKernel32, "LoadLibraryA");

    HANDLE hThread = CreateRemoteThread(hProc, NULL, 0,
                                        (LPTHREAD_START_ROUTINE)loadLib,
                                        allocMem, 0, NULL);

    if (!hThread) {
        std::cerr << "Failed to create remote thread: " << GetLastErrorAsString() << "\n";
        VirtualFreeEx(hProc, allocMem, 0, MEM_RELEASE);
        CloseHandle(hProc);
        return false;
    }

    WaitForSingleObject(hThread, INFINITE);
    VirtualFreeEx(hProc, allocMem, 0, MEM_RELEASE);
    CloseHandle(hThread);
    CloseHandle(hProc);

    std::cout << "DLL successfully injected!\n";
    return true;
}

int main() {
    std::wstring targetProcess = L"notepad.exe";
    std::string dllPath = "C:\\Users\\Asus\\Desktop\\EHWS\\MailOpener.dll";

    std::cout << "Monitoring for notepad.exe...\n";

    while (true) {
        DWORD pid = FindTargetProcess(targetProcess);
        if (pid) {
            std::cout << "Found notepad.exe with PID: " << pid << "\n";

            if (InjectDLL(pid, dllPath)) {
                std::cout << "Injected DLL. Waiting for next instance...\n";
      
                HANDLE hProcess = OpenProcess(SYNCHRONIZE, FALSE, pid);
                if (hProcess) {
                    WaitForSingleObject(hProcess, INFINITE);
                    CloseHandle(hProcess);
                }
            } else {
                std::cerr << "Injection failed. Retrying...\n";
            }
        }

        Sleep(2000); 
    }

    return 0;
}

