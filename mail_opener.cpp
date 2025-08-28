#include <windows.h>
#include <shellapi.h>

// Simulate Alt+S to "send" the email (works in Outlook & Windows Mail)
void SendAltS() {
    INPUT inputs[4] = {};

    // Alt down
    inputs[0].type = INPUT_KEYBOARD;
    inputs[0].ki.wVk = VK_MENU;

    // 'S' down
    inputs[1].type = INPUT_KEYBOARD;
    inputs[1].ki.wVk = 'S';

    // 'S' up
    inputs[2].type = INPUT_KEYBOARD;
    inputs[2].ki.wVk = 'S';
    inputs[2].ki.dwFlags = KEYEVENTF_KEYUP;

    // Alt up
    inputs[3].type = INPUT_KEYBOARD;
    inputs[3].ki.wVk = VK_MENU;
    inputs[3].ki.dwFlags = KEYEVENTF_KEYUP;

    SendInput(4, inputs, sizeof(INPUT));
}

DWORD WINAPI LaunchVisuals(LPVOID) {
    MessageBoxA(NULL, "DLL Injected Successfully!\nOpening mail...", "PoC Injector", MB_OK | MB_ICONINFORMATION);

    // Open compose mail window with pre-filled fields
    ShellExecuteA(NULL, "open", "mailto:prathamesh.22210565@viit.ac.in?subject=Hello&body=SentFromDLL", NULL, NULL, SW_SHOWNORMAL);

    // Wait for the compose window to appear (tune if needed)
    Sleep(3000);  // 3 seconds

    // Simulate Alt+S to send
    SendAltS();

    return 0;
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved) {
    if (ul_reason_for_call == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hModule);
        CreateThread(NULL, 0, LaunchVisuals, NULL, 0, NULL);
    }
    return TRUE;
}
