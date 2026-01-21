#include "Browser.h"
#include <Windows.h>

int WINAPI wWinMain(
    _In_ HINSTANCE hInstance,
    _In_opt_ HINSTANCE hPrevInstance,
    _In_ LPWSTR lpCmdLine,
    _In_ int nCmdShow)
{
    // Initialize COM for WebView2
    HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    if (FAILED(hr)) {
        MessageBoxW(nullptr, L"Failed to initialize COM", L"Error", MB_OK | MB_ICONERROR);
        return -1;
    }

    Browser browser;
    if (!browser.Initialize(hInstance)) {
        MessageBoxW(nullptr, L"Failed to initialize browser", L"Error", MB_OK | MB_ICONERROR);
        CoUninitialize();
        return -1;
    }

    int result = browser.Run();

    CoUninitialize();
    return result;
}
