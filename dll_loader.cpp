#include <windows.h>
#include <iostream>

int main() {
    HMODULE hDll = LoadLibrary("CalcOpener.dll");
    if (!hDll) {
        std::cerr << "Failed to load DLL!\n";
        return 1;
    }

    FARPROC func = GetProcAddress(hDll, "OpenCalculator");
    if (!func) {
        std::cerr << "Failed to find function!\n";
        return 2;
    }

    std::cout << "Calling DLL...\n";
    func(); 
    std::cout << "Done.\n";

    FreeLibrary(hDll);
    return 0;
}
