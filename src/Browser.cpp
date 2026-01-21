#include "Browser.h"
#include <shobjidl.h>
#include <string>

Browser::Browser() {}

Browser::~Browser() {
    if (m_webviewController) {
        m_webviewController->Close();
    }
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
    // Create back button
    m_backButton = CreateWindowW(
        L"BUTTON", L"Back",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        MARGIN, MARGIN, BUTTON_WIDTH, BUTTON_HEIGHT,
        hwnd, (HMENU)ID_BACK, nullptr, nullptr
    );

    // Create forward button
    m_forwardButton = CreateWindowW(
        L"BUTTON", L"Forward",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        MARGIN + BUTTON_WIDTH + MARGIN, MARGIN, BUTTON_WIDTH, BUTTON_HEIGHT,
        hwnd, (HMENU)ID_FORWARD, nullptr, nullptr
    );

    // Create refresh button
    m_refreshButton = CreateWindowW(
        L"BUTTON", L"Refresh",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        MARGIN + (BUTTON_WIDTH + MARGIN) * 2, MARGIN, BUTTON_WIDTH, BUTTON_HEIGHT,
        hwnd, (HMENU)ID_REFRESH, nullptr, nullptr
    );

    // Create address bar
    m_addressBar = CreateWindowW(
        L"EDIT", L"https://www.bing.com",
        WS_CHILD | WS_VISIBLE | WS_BORDER | ES_LEFT | ES_AUTOHSCROLL,
        MARGIN + (BUTTON_WIDTH + MARGIN) * 3, MARGIN, 600, BUTTON_HEIGHT,
        hwnd, (HMENU)ID_ADDRESSBAR, nullptr, nullptr
    );

    // Create go button
    m_goButton = CreateWindowW(
        L"BUTTON", L"Go",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | BS_DEFPUSHBUTTON,
        MARGIN + (BUTTON_WIDTH + MARGIN) * 3 + 600 + MARGIN, MARGIN, BUTTON_WIDTH, BUTTON_HEIGHT,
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
}

void Browser::ResizeControls() {
    if (!m_hwnd) return;

    RECT rc;
    GetClientRect(m_hwnd, &rc);

    int width = rc.right - rc.left;
    int height = rc.bottom - rc.top;

    // Resize address bar to fill available space
    int addressBarWidth = width - (MARGIN + (BUTTON_WIDTH + MARGIN) * 4 + MARGIN);
    if (addressBarWidth < 200) addressBarWidth = 200;

    SetWindowPos(m_addressBar, nullptr,
        MARGIN + (BUTTON_WIDTH + MARGIN) * 3, MARGIN,
        addressBarWidth, BUTTON_HEIGHT,
        SWP_NOZORDER);

    SetWindowPos(m_goButton, nullptr,
        MARGIN + (BUTTON_WIDTH + MARGIN) * 3 + addressBarWidth + MARGIN, MARGIN,
        BUTTON_WIDTH, BUTTON_HEIGHT,
        SWP_NOZORDER);

    // Resize WebView
    if (m_webviewController) {
        RECT bounds;
        bounds.left = 0;
        bounds.top = TOOLBAR_HEIGHT;
        bounds.right = width;
        bounds.bottom = height;
        m_webviewController->put_Bounds(bounds);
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

                // Create WebView2 controller
                env->CreateCoreWebView2Controller(m_hwnd,
                    Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>(
                        [this](HRESULT result, ICoreWebView2Controller* controller) -> HRESULT {
                            if (FAILED(result)) {
                                MessageBoxW(m_hwnd, L"Failed to create WebView2 controller", L"Error", MB_OK | MB_ICONERROR);
                                return result;
                            }

                            m_webviewController = controller;
                            m_webviewController->get_CoreWebView2(&m_webview);

                            // Resize WebView to fit the window
                            ResizeControls();

                            // Register event handlers
                            EventRegistrationToken token;
                            m_webview->add_NavigationCompleted(
                                Callback<ICoreWebView2NavigationCompletedEventHandler>(
                                    [this](ICoreWebView2* sender, ICoreWebView2NavigationCompletedEventArgs* args) -> HRESULT {
                                        wil::unique_cotaskmem_string uri;
                                        sender->get_Source(&uri);
                                        if (uri.get()) {
                                            SetWindowTextW(m_addressBar, uri.get());
                                        }
                                        return S_OK;
                                    }).Get(), &token);

                            // Navigate to initial URL
                            m_webview->Navigate(L"https://www.bing.com");

                            return S_OK;
                        }).Get());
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

    if (m_webview) {
        m_webview->Navigate(urlStr.c_str());
    }
}

void Browser::GoBack() {
    if (m_webview) {
        BOOL canGoBack = FALSE;
        m_webview->get_CanGoBack(&canGoBack);
        if (canGoBack) {
            m_webview->GoBack();
        }
    }
}

void Browser::GoForward() {
    if (m_webview) {
        BOOL canGoForward = FALSE;
        m_webview->get_CanGoForward(&canGoForward);
        if (canGoForward) {
            m_webview->GoForward();
        }
    }
}

void Browser::Refresh() {
    if (m_webview) {
        m_webview->Reload();
    }
}

void Browser::Navigate(const std::wstring& url) {
    if (m_webview) {
        m_webview->Navigate(url.c_str());
    }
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
            case ID_ADDRESSBAR:
                if (HIWORD(wParam) == EN_SETFOCUS) {
                    // Select all text when address bar gets focus
                    SendMessage(browser->m_addressBar, EM_SETSEL, 0, -1);
                }
                return 0;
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
