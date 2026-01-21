#pragma once

#include <Windows.h>
#include <wrl.h>
#include <wil/com.h>
#include <WebView2.h>
#include <string>
#include <functional>

using namespace Microsoft::WRL;

class Browser {
public:
    Browser();
    ~Browser();

    bool Initialize(HINSTANCE hInstance);
    int Run();
    void Navigate(const std::wstring& url);

private:
    static LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
    void CreateControls(HWND hwnd);
    void ResizeControls();
    HRESULT InitializeWebView();
    void NavigateToURL();
    void GoBack();
    void GoForward();
    void Refresh();

    HWND m_hwnd = nullptr;
    HWND m_addressBar = nullptr;
    HWND m_backButton = nullptr;
    HWND m_forwardButton = nullptr;
    HWND m_refreshButton = nullptr;
    HWND m_goButton = nullptr;

    wil::com_ptr<ICoreWebView2Controller> m_webviewController;
    wil::com_ptr<ICoreWebView2> m_webview;

    static constexpr int ID_ADDRESSBAR = 1001;
    static constexpr int ID_BACK = 1002;
    static constexpr int ID_FORWARD = 1003;
    static constexpr int ID_REFRESH = 1004;
    static constexpr int ID_GO = 1005;

    static constexpr int TOOLBAR_HEIGHT = 40;
    static constexpr int BUTTON_WIDTH = 80;
    static constexpr int BUTTON_HEIGHT = 30;
    static constexpr int MARGIN = 5;
};
