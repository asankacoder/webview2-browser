#pragma once

#include <Windows.h>
#include <wrl.h>
#include <wil/com.h>
#include <WebView2.h>
#include <string>
#include <functional>
#include <vector>
#include <memory>

using namespace Microsoft::WRL;

struct Tab {
    std::wstring title;
    std::wstring url;
    wil::com_ptr<ICoreWebView2Controller> webviewController;
    wil::com_ptr<ICoreWebView2> webview;
    HWND tabButton = nullptr;
    HWND closeButton = nullptr;
    EventRegistrationToken navigationToken;
};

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

    // Tab management
    void CreateNewTab(const std::wstring& url = L"https://www.bing.com");
    void SwitchToTab(size_t index);
    void CloseTab(size_t index);
    void UpdateTabBar();
    HRESULT CreateWebViewForTab(std::shared_ptr<Tab> tab);

    HWND m_hwnd = nullptr;
    HWND m_addressBar = nullptr;
    HWND m_backButton = nullptr;
    HWND m_forwardButton = nullptr;
    HWND m_refreshButton = nullptr;
    HWND m_goButton = nullptr;
    HWND m_newTabButton = nullptr;
    HWND m_tabBarWindow = nullptr;

    wil::com_ptr<ICoreWebView2Environment> m_webviewEnvironment;
    std::vector<std::shared_ptr<Tab>> m_tabs;
    size_t m_currentTabIndex = 0;

    static constexpr int ID_ADDRESSBAR = 1001;
    static constexpr int ID_BACK = 1002;
    static constexpr int ID_FORWARD = 1003;
    static constexpr int ID_REFRESH = 1004;
    static constexpr int ID_GO = 1005;
    static constexpr int ID_NEWTAB = 1006;
    static constexpr int ID_TAB_BASE = 2000;
    static constexpr int ID_CLOSE_TAB_BASE = 3000;

    static constexpr int TAB_BAR_HEIGHT = 35;
    static constexpr int TOOLBAR_HEIGHT = 40;
    static constexpr int BUTTON_WIDTH = 80;
    static constexpr int BUTTON_HEIGHT = 30;
    static constexpr int TAB_WIDTH = 180;
    static constexpr int TAB_HEIGHT = 28;
    static constexpr int CLOSE_BUTTON_SIZE = 20;
    static constexpr int MARGIN = 5;
};
