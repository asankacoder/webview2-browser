#include "Browser.h"
#include <shobjidl.h>
#include <string>
#include <algorithm>

Browser::Browser() {}

Browser::~Browser() {
    for (auto& tab : m_tabs) {
        if (tab->webviewController) {
            tab->webviewController->Close();
        }
        if (tab->tabButton) {
            DestroyWindow(tab->tabButton);
        }
        if (tab->closeButton) {
            DestroyWindow(tab->closeButton);
        }
    }
    m_tabs.clear();
}

bool Browser::Initialize(HINSTANCE hInstance) {
    const wchar_t CLASS_NAME[] = L"WebView2BrowserWindowClass";

    WNDCLASSW wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);

    RegisterClassW(&wc);

    m_hwnd = CreateWindowExW(
        0,
        CLASS_NAME,
        L"WebView2 Simple Browser",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 1200, 800,
        nullptr,
        nullptr,
        hInstance,
        this
    );

    if (m_hwnd == nullptr) {
        return false;
    }

    CreateControls(m_hwnd);
    ShowWindow(m_hwnd, SW_SHOW);
    UpdateWindow(m_hwnd);

    // Initialize WebView2
    if (FAILED(InitializeWebView())) {
        return false;
    }

    return true;
}

void Browser::CreateControls(HWND hwnd) {
    // Create new tab button first (so it's created before tab bar)
    m_newTabButton = CreateWindowW(
        L"BUTTON", L"+",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        MARGIN, 3, 30, TAB_HEIGHT,
        hwnd, (HMENU)ID_NEWTAB, nullptr, nullptr
    );

    // Create tab bar window with transparent extended style
    m_tabBarWindow = CreateWindowExW(
        WS_EX_TRANSPARENT,
        L"STATIC", L"",
        WS_CHILD | WS_VISIBLE,
        0, 0, 0, TAB_BAR_HEIGHT,
        hwnd, nullptr, nullptr, nullptr
    );

    // Create back button
    m_backButton = CreateWindowW(
        L"BUTTON", L"Back",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        MARGIN, TAB_BAR_HEIGHT + MARGIN, BUTTON_WIDTH, BUTTON_HEIGHT,
        hwnd, (HMENU)ID_BACK, nullptr, nullptr
    );

    // Create forward button
    m_forwardButton = CreateWindowW(
        L"BUTTON", L"Forward",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        MARGIN + BUTTON_WIDTH + MARGIN, TAB_BAR_HEIGHT + MARGIN, BUTTON_WIDTH, BUTTON_HEIGHT,
        hwnd, (HMENU)ID_FORWARD, nullptr, nullptr
    );

    // Create refresh button
    m_refreshButton = CreateWindowW(
        L"BUTTON", L"Refresh",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        MARGIN + (BUTTON_WIDTH + MARGIN) * 2, TAB_BAR_HEIGHT + MARGIN, BUTTON_WIDTH, BUTTON_HEIGHT,
        hwnd, (HMENU)ID_REFRESH, nullptr, nullptr
    );

    // Create address bar
    m_addressBar = CreateWindowW(
        L"EDIT", L"https://www.bing.com",
        WS_CHILD | WS_VISIBLE | WS_BORDER | ES_LEFT | ES_AUTOHSCROLL,
        MARGIN + (BUTTON_WIDTH + MARGIN) * 3, TAB_BAR_HEIGHT + MARGIN, 600, BUTTON_HEIGHT,
        hwnd, (HMENU)ID_ADDRESSBAR, nullptr, nullptr
    );

    // Create go button
    m_goButton = CreateWindowW(
        L"BUTTON", L"Go",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | BS_DEFPUSHBUTTON,
        MARGIN + (BUTTON_WIDTH + MARGIN) * 3 + 600 + MARGIN, TAB_BAR_HEIGHT + MARGIN, BUTTON_WIDTH, BUTTON_HEIGHT,
        hwnd, (HMENU)ID_GO, nullptr, nullptr
    );

    // Set font for all controls
    HFONT hFont = CreateFontW(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");

    SendMessage(m_backButton, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessage(m_forwardButton, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessage(m_refreshButton, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessage(m_addressBar, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessage(m_goButton, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessage(m_newTabButton, WM_SETFONT, (WPARAM)hFont, TRUE);
}

void Browser::ResizeControls() {
    if (!m_hwnd) return;

    RECT rc;
    GetClientRect(m_hwnd, &rc);

    int width = rc.right - rc.left;
    int height = rc.bottom - rc.top;

    // Resize tab bar
    SetWindowPos(m_tabBarWindow, nullptr, 0, 0, width, TAB_BAR_HEIGHT, SWP_NOZORDER);

    // Resize address bar to fill available space
    int addressBarWidth = width - (MARGIN + (BUTTON_WIDTH + MARGIN) * 4 + MARGIN);
    if (addressBarWidth < 200) addressBarWidth = 200;

    SetWindowPos(m_addressBar, nullptr,
        MARGIN + (BUTTON_WIDTH + MARGIN) * 3, TAB_BAR_HEIGHT + MARGIN,
        addressBarWidth, BUTTON_HEIGHT,
        SWP_NOZORDER);

    SetWindowPos(m_goButton, nullptr,
        MARGIN + (BUTTON_WIDTH + MARGIN) * 3 + addressBarWidth + MARGIN, TAB_BAR_HEIGHT + MARGIN,
        BUTTON_WIDTH, BUTTON_HEIGHT,
        SWP_NOZORDER);

    // Resize current tab's WebView
    if (!m_tabs.empty() && m_currentTabIndex < m_tabs.size()) {
        auto& currentTab = m_tabs[m_currentTabIndex];
        if (currentTab->webviewController) {
            RECT bounds;
            bounds.left = 0;
            bounds.top = TAB_BAR_HEIGHT + TOOLBAR_HEIGHT;
            bounds.right = width;
            bounds.bottom = height;
            currentTab->webviewController->put_Bounds(bounds);
        }
    }
}

HRESULT Browser::InitializeWebView() {
    // Create WebView2 environment
    HRESULT hr = CreateCoreWebView2EnvironmentWithOptions(
        nullptr, nullptr, nullptr,
        Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>(
            [this](HRESULT result, ICoreWebView2Environment* env) -> HRESULT {
                if (FAILED(result)) {
                    MessageBoxW(m_hwnd, L"Failed to create WebView2 environment", L"Error", MB_OK | MB_ICONERROR);
                    return result;
                }

                m_webviewEnvironment = env;

                // Create first tab
                CreateNewTab(L"https://www.bing.com");

                return S_OK;
            }).Get());

    return hr;
}

void Browser::NavigateToURL() {
    wchar_t url[2048];
    GetWindowTextW(m_addressBar, url, 2048);

    std::wstring urlStr(url);

    // Add https:// if no protocol specified
    if (urlStr.find(L"://") == std::wstring::npos) {
        urlStr = L"https://" + urlStr;
    }

    if (!m_tabs.empty() && m_currentTabIndex < m_tabs.size()) {
        auto& currentTab = m_tabs[m_currentTabIndex];
        if (currentTab->webview) {
            currentTab->webview->Navigate(urlStr.c_str());
        }
    }
}

void Browser::GoBack() {
    if (!m_tabs.empty() && m_currentTabIndex < m_tabs.size()) {
        auto& currentTab = m_tabs[m_currentTabIndex];
        if (currentTab->webview) {
            BOOL canGoBack = FALSE;
            currentTab->webview->get_CanGoBack(&canGoBack);
            if (canGoBack) {
                currentTab->webview->GoBack();
            }
        }
    }
}

void Browser::GoForward() {
    if (!m_tabs.empty() && m_currentTabIndex < m_tabs.size()) {
        auto& currentTab = m_tabs[m_currentTabIndex];
        if (currentTab->webview) {
            BOOL canGoForward = FALSE;
            currentTab->webview->get_CanGoForward(&canGoForward);
            if (canGoForward) {
                currentTab->webview->GoForward();
            }
        }
    }
}

void Browser::Refresh() {
    if (!m_tabs.empty() && m_currentTabIndex < m_tabs.size()) {
        auto& currentTab = m_tabs[m_currentTabIndex];
        if (currentTab->webview) {
            currentTab->webview->Reload();
        }
    }
}

void Browser::Navigate(const std::wstring& url) {
    if (!m_tabs.empty() && m_currentTabIndex < m_tabs.size()) {
        auto& currentTab = m_tabs[m_currentTabIndex];
        if (currentTab->webview) {
            currentTab->webview->Navigate(url.c_str());
        }
    }
}

void Browser::CreateNewTab(const std::wstring& url) {
    auto tab = std::make_shared<Tab>();
    tab->url = url;
    tab->title = L"New Tab";

    m_tabs.push_back(tab);
    size_t tabIndex = m_tabs.size() - 1;

    UpdateTabBar();
    CreateWebViewForTab(tab);
    SwitchToTab(tabIndex);
}

void Browser::SwitchToTab(size_t index) {
    if (index >= m_tabs.size()) return;

    // Hide current tab's webview
    if (!m_tabs.empty() && m_currentTabIndex < m_tabs.size()) {
        auto& oldTab = m_tabs[m_currentTabIndex];
        if (oldTab->webviewController) {
            oldTab->webviewController->put_IsVisible(FALSE);
        }
    }

    // Show new tab's webview
    m_currentTabIndex = index;
    auto& newTab = m_tabs[m_currentTabIndex];
    if (newTab->webviewController) {
        newTab->webviewController->put_IsVisible(TRUE);
        ResizeControls();
    }

    // Update address bar
    if (newTab->webview) {
        wil::unique_cotaskmem_string uri;
        newTab->webview->get_Source(&uri);
        if (uri.get()) {
            SetWindowTextW(m_addressBar, uri.get());
        }
    }

    UpdateTabBar();
}

void Browser::CloseTab(size_t index) {
    if (index >= m_tabs.size() || m_tabs.size() == 1) {
        // Don't close the last tab
        return;
    }

    auto& tab = m_tabs[index];

    // Unregister event handler
    if (tab->webview) {
        tab->webview->remove_NavigationCompleted(tab->navigationToken);
    }

    // Close webview controller
    if (tab->webviewController) {
        tab->webviewController->Close();
    }

    // Destroy tab buttons
    if (tab->tabButton) {
        DestroyWindow(tab->tabButton);
    }
    if (tab->closeButton) {
        DestroyWindow(tab->closeButton);
    }

    // Remove tab from vector
    m_tabs.erase(m_tabs.begin() + index);

    // Adjust current tab index
    if (m_currentTabIndex >= m_tabs.size()) {
        m_currentTabIndex = m_tabs.size() - 1;
    }

    UpdateTabBar();
    SwitchToTab(m_currentTabIndex);
}

void Browser::UpdateTabBar() {
    // Destroy existing tab buttons
    for (auto& tab : m_tabs) {
        if (tab->tabButton) {
            DestroyWindow(tab->tabButton);
            tab->tabButton = nullptr;
        }
        if (tab->closeButton) {
            DestroyWindow(tab->closeButton);
            tab->closeButton = nullptr;
        }
    }

    // Create tab buttons
    int xPos = 40; // Start after new tab button
    for (size_t i = 0; i < m_tabs.size(); i++) {
        auto& tab = m_tabs[i];

        // Create tab button - make it a child of the main window
        DWORD style = WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON;
        if (i == m_currentTabIndex) {
            style |= BS_DEFPUSHBUTTON;
        }

        tab->tabButton = CreateWindowW(
            L"BUTTON", tab->title.c_str(),
            style,
            xPos, 3, TAB_WIDTH - CLOSE_BUTTON_SIZE - 5, TAB_HEIGHT,
            m_hwnd, (HMENU)(ID_TAB_BASE + i), nullptr, nullptr
        );

        // Create close button for tab - also child of main window
        tab->closeButton = CreateWindowW(
            L"BUTTON", L"X",
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            xPos + TAB_WIDTH - CLOSE_BUTTON_SIZE - 5, 3, CLOSE_BUTTON_SIZE, TAB_HEIGHT,
            m_hwnd, (HMENU)(ID_CLOSE_TAB_BASE + i), nullptr, nullptr
        );

        // Set font
        HFONT hFont = CreateFontW(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
        SendMessage(tab->tabButton, WM_SETFONT, (WPARAM)hFont, TRUE);
        SendMessage(tab->closeButton, WM_SETFONT, (WPARAM)hFont, TRUE);

        xPos += TAB_WIDTH + MARGIN;
    }

    InvalidateRect(m_tabBarWindow, nullptr, TRUE);
}

HRESULT Browser::CreateWebViewForTab(std::shared_ptr<Tab> tab) {
    if (!m_webviewEnvironment) {
        return E_FAIL;
    }

    m_webviewEnvironment->CreateCoreWebView2Controller(m_hwnd,
        Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>(
            [this, tab](HRESULT result, ICoreWebView2Controller* controller) -> HRESULT {
                if (FAILED(result)) {
                    MessageBoxW(m_hwnd, L"Failed to create WebView2 controller", L"Error", MB_OK | MB_ICONERROR);
                    return result;
                }

                tab->webviewController = controller;
                tab->webviewController->get_CoreWebView2(&tab->webview);

                // Set bounds
                RECT rc;
                GetClientRect(m_hwnd, &rc);
                RECT bounds;
                bounds.left = 0;
                bounds.top = TAB_BAR_HEIGHT + TOOLBAR_HEIGHT;
                bounds.right = rc.right;
                bounds.bottom = rc.bottom;
                tab->webviewController->put_Bounds(bounds);

                // Register event handler
                tab->webview->add_NavigationCompleted(
                    Callback<ICoreWebView2NavigationCompletedEventHandler>(
                        [this, tab](ICoreWebView2* sender, ICoreWebView2NavigationCompletedEventArgs* args) -> HRESULT {
                            wil::unique_cotaskmem_string uri;
                            sender->get_Source(&uri);
                            if (uri.get()) {
                                tab->url = uri.get();

                                // Update address bar if this is the current tab
                                for (size_t i = 0; i < m_tabs.size(); i++) {
                                    if (m_tabs[i] == tab && i == m_currentTabIndex) {
                                        SetWindowTextW(m_addressBar, uri.get());
                                        break;
                                    }
                                }

                                // Update tab title (simplified - just use domain)
                                wil::unique_cotaskmem_string title;
                                sender->get_DocumentTitle(&title);
                                if (title.get() && wcslen(title.get()) > 0) {
                                    tab->title = title.get();
                                    if (tab->title.length() > 20) {
                                        tab->title = tab->title.substr(0, 17) + L"...";
                                    }
                                    UpdateTabBar();
                                }
                            }
                            return S_OK;
                        }).Get(), &tab->navigationToken);

                // Navigate to URL
                tab->webview->Navigate(tab->url.c_str());

                return S_OK;
            }).Get());

    return S_OK;
}

LRESULT CALLBACK Browser::WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    Browser* browser = nullptr;

    if (uMsg == WM_NCCREATE) {
        CREATESTRUCT* pCreate = reinterpret_cast<CREATESTRUCT*>(lParam);
        browser = reinterpret_cast<Browser*>(pCreate->lpCreateParams);
        SetWindowLongPtr(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(browser));
    } else {
        browser = reinterpret_cast<Browser*>(GetWindowLongPtr(hwnd, GWLP_USERDATA));
    }

    if (browser) {
        switch (uMsg) {
        case WM_SIZE:
            browser->ResizeControls();
            return 0;

        case WM_COMMAND:
            switch (LOWORD(wParam)) {
            case ID_GO:
                browser->NavigateToURL();
                return 0;
            case ID_BACK:
                browser->GoBack();
                return 0;
            case ID_FORWARD:
                browser->GoForward();
                return 0;
            case ID_REFRESH:
                browser->Refresh();
                return 0;
            case ID_NEWTAB:
                browser->CreateNewTab(L"https://www.bing.com");
                return 0;
            case ID_ADDRESSBAR:
                if (HIWORD(wParam) == EN_SETFOCUS) {
                    // Select all text when address bar gets focus
                    SendMessage(browser->m_addressBar, EM_SETSEL, 0, -1);
                }
                return 0;
            default:
                // Check if it's a tab button
                if (LOWORD(wParam) >= ID_TAB_BASE && LOWORD(wParam) < ID_TAB_BASE + 100) {
                    size_t tabIndex = LOWORD(wParam) - ID_TAB_BASE;
                    browser->SwitchToTab(tabIndex);
                    return 0;
                }
                // Check if it's a close tab button
                if (LOWORD(wParam) >= ID_CLOSE_TAB_BASE && LOWORD(wParam) < ID_CLOSE_TAB_BASE + 100) {
                    size_t tabIndex = LOWORD(wParam) - ID_CLOSE_TAB_BASE;
                    browser->CloseTab(tabIndex);
                    return 0;
                }
                break;
            }
            break;

        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        }
    }

    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

int Browser::Run() {
    MSG msg = {};
    while (GetMessage(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return static_cast<int>(msg.wParam);
}
