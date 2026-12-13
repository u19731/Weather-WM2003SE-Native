#include <windows.h>
#include <commctrl.h>

#ifndef I_IMAGENONE
#define I_IMAGENONE (-2)
#endif

#if defined(_WIN32_WCE)
typedef enum _tagSIPSTATE
{
    SIP_UP = 0,
    SIP_DOWN = 1,
    SIP_FORCEDOWN = 2
} SIPSTATE;
#endif

#include <aygshell.h>
#include <tchar.h>
#include <stdio.h>
#include <string>
#include <vector>

#if defined(_WIN32_WCE)
#include <typeinfo>

type_info::~type_info() {}
#endif

#ifndef VK_TSOFT1
#define VK_TSOFT1 0x70
#endif
#ifndef VK_TSOFT2
#define VK_TSOFT2 0x71
#endif
#ifndef VK_APP1
#define VK_APP1 0xC1
#endif
#ifndef VK_APP2
#define VK_APP2 0xC2
#endif
#ifndef VK_APP3
#define VK_APP3 0xC3
#endif
#ifndef VK_APP4
#define VK_APP4 0xC4
#endif
#ifndef SHCMBM_OVERRIDEKEY
#define SHCMBM_OVERRIDEKEY (WM_USER + 403)
#endif
#ifndef SHMBOF_NODEFAULT
#define SHMBOF_NODEFAULT 0x00000001
#endif
#ifndef SHMBOF_NOTIFY
#define SHMBOF_NOTIFY 0x00000002
#endif

#include "WeatherApi.hpp"
#include "Storage.hpp"

typedef std::basic_string<TCHAR> TString;

enum ControlId
{
    ID_CITY_LABEL = 100,
    ID_CITY_EDIT,
    ID_PROXY_LABEL,
    ID_PROXY_EDIT,
    ID_FETCH_BTN,
    ID_STATUS_TEXT,
    ID_FORECAST_LIST,
    ID_SOFTKEY_BAR,
    ID_SOFT_LEFT,
    ID_SOFT_RIGHT,
    ID_HK_LEFT_F1 = 311,
    ID_HK_RIGHT_F2 = 312,
    ID_MENU_FETCH = 401,
    ID_MENU_ABOUT = 402
};

static const TCHAR* WindowClassName = TEXT("WeatherNativeWindow");
static const char* DefaultTlspProxy = "http://127.0.0.1:80";

static HINSTANCE AppInstance;
static HWND MainWindow;
static HWND MenuBarHwnd = 0;
static HWND SoftkeyBar;
static HWND CityLabel;
static HWND CityEdit;
static HWND ProxyLabel;
static HWND ProxyEdit;
static HWND FetchButton;
static HWND StatusText;
static HWND ForecastList;

static WNDPROC OrigCityEditProc = 0;
static WNDPROC OrigProxyEditProc = 0;
static WNDPROC OrigFetchButtonProc = 0;
static WNDPROC OrigForecastListProc = 0;

static bool MenuOpen = false;
static bool QuittingPrompt = false;
static std::string CurrentProxy = DefaultTlspProxy;
static std::string CurrentCity = "Amman";

static void Layout(HWND window);
static void FetchWeather();
static void ShowAbout();
static void PromptQuit();
static void UpdateSoftkeys();
static void ForceFullScreenRedraw();
static void UpdateButtonCursorHighlight(HWND focused);
static void CycleFocus(BOOL previous);
static void OnLeftSoftkey();
static void OnRightSoftkey();
static bool InterceptSoftkey(WPARAM key);
static bool RunCommandId(int cmdId);
static bool HandleSmartphoneKeyDown(WPARAM key);
static void UnregisterSoftkeyHotkeys(HWND window);
static void SetSoftkeyOverrides(HWND window, bool enabled);
static void SetupSmartphoneSoftkeys(HWND window);
static void CleanupSmartphoneSoftkeys(HWND window);
static void CloseActiveMenu();

static TString Utf8ToWide(const std::string& input)
{
    if (input.empty()) return TString();
    int count = MultiByteToWideChar(CP_UTF8, 0, input.c_str(),
                                    (int)input.size(), 0, 0);
    if (count <= 0) throw std::string("Could not decode UTF-8 text.");
    TString output(count, TEXT('\0'));
    if (MultiByteToWideChar(CP_UTF8, 0, input.c_str(), (int)input.size(),
                            &output[0], count) != count)
        throw std::string("Could not decode UTF-8 text.");
    return output;
}

static std::string WideToUtf8(const TString& input)
{
    if (input.empty()) return std::string();
    int count = WideCharToMultiByte(CP_UTF8, 0, input.c_str(),
                                    (int)input.size(), 0, 0, 0, 0);
    if (count <= 0) throw std::string("Could not encode UTF-8 text.");
    std::string output(count, '\0');
    if (WideCharToMultiByte(CP_UTF8, 0, input.c_str(), (int)input.size(),
                            &output[0], count, 0, 0) != count)
        throw std::string("Could not encode UTF-8 text.");
    return output;
}

static TString ReadControl(HWND control)
{
    int length = GetWindowTextLength(control);
    TString value(length + 1, TEXT('\0'));
    GetWindowText(control, &value[0], length + 1);
    value.resize(length);
    return value;
}

static HWND AddControl(const TCHAR* type, const TCHAR* text, DWORD style,
                       int id, HWND parent)
{
    return CreateWindow(type, text, WS_CHILD | WS_VISIBLE | style,
                        0, 0, 10, 10, parent, (HMENU)id,
                        AppInstance, 0);
}

static void SetStatus(const std::string& value)
{
    if (StatusText != 0)
    {
        TString wide(Utf8ToWide(value));
        SetWindowText(StatusText, wide.c_str());
        InvalidateRect(StatusText, 0, TRUE);
        UpdateWindow(StatusText);
    }
}

static void UpdateButtonCursorHighlight(HWND focused)
{
    if (FetchButton != 0)
    {
        SetWindowText(FetchButton,
                      focused == FetchButton ? TEXT("[Fetch]") : TEXT("Fetch"));
        InvalidateRect(FetchButton, 0, TRUE);
    }
}

static void HideCloseButton(HWND window)
{
    if (window != 0)
        SHDoneButton(window, SHDB_HIDE);
}

static void UnregisterSoftkeyHotkeys(HWND window)
{
    if (window == 0) return;
    UnregisterHotKey(window, ID_SOFT_LEFT);
    UnregisterHotKey(window, ID_SOFT_RIGHT);
    UnregisterHotKey(window, ID_HK_LEFT_F1);
    UnregisterHotKey(window, ID_HK_RIGHT_F2);
}

static void SetSoftkeyOverrides(HWND window, bool enabled)
{
    if (window == 0) return;

    if (MenuBarHwnd != 0)
    {
        DWORD flag = enabled ? (SHMBOF_NODEFAULT | SHMBOF_NOTIFY) : 0;
        SendMessage(MenuBarHwnd, SHCMBM_OVERRIDEKEY, VK_TSOFT1,
                    MAKELPARAM(flag, SHMBOF_NODEFAULT | SHMBOF_NOTIFY));
        SendMessage(MenuBarHwnd, SHCMBM_OVERRIDEKEY, VK_TSOFT2,
                    MAKELPARAM(flag, SHMBOF_NODEFAULT | SHMBOF_NOTIFY));
    }

    if (enabled)
    {
        RegisterHotKey(window, ID_SOFT_LEFT, 0, VK_TSOFT1);
        RegisterHotKey(window, ID_SOFT_RIGHT, 0, VK_TSOFT2);
        RegisterHotKey(window, ID_HK_LEFT_F1, 0, VK_F1);
        RegisterHotKey(window, ID_HK_RIGHT_F2, 0, VK_F2);
    }
    else
    {
        UnregisterSoftkeyHotkeys(window);
    }
}

static void CreateBottomSoftkeyBar(HWND window)
{
    InitCommonControls();
    SoftkeyBar = CreateWindowEx(
        0, TOOLBARCLASSNAME, TEXT(""),
        WS_CHILD | WS_VISIBLE | TBSTYLE_FLAT | CCS_BOTTOM |
        CCS_NOPARENTALIGN | CCS_NORESIZE,
        0, 0, 100, 22, window, (HMENU)ID_SOFTKEY_BAR, AppInstance, 0);
    if (SoftkeyBar == 0) return;

    SendMessage(SoftkeyBar, TB_BUTTONSTRUCTSIZE, (WPARAM)sizeof(TBBUTTON), 0);
    SendMessage(SoftkeyBar, TB_SETBITMAPSIZE, 0, MAKELPARAM(0, 0));

    TBBUTTON btns[2];
    ZeroMemory(btns, sizeof(btns));

    btns[0].iBitmap = I_IMAGENONE;
    btns[0].idCommand = ID_SOFT_LEFT;
    btns[0].fsState = TBSTATE_ENABLED;
    btns[0].fsStyle = TBSTYLE_BUTTON;
    btns[0].iString = (INT_PTR)TEXT("Exit");

    btns[1].iBitmap = I_IMAGENONE;
    btns[1].idCommand = ID_SOFT_RIGHT;
    btns[1].fsState = TBSTATE_ENABLED;
    btns[1].fsStyle = TBSTYLE_BUTTON;
    btns[1].iString = (INT_PTR)TEXT("Menu");

    SendMessage(SoftkeyBar, TB_ADDBUTTONS, 2, (LPARAM)btns);
}

static void SetupSmartphoneSoftkeys(HWND window)
{
    if (window == 0) return;

    if (MenuBarHwnd == 0)
    {
        SHMENUBARINFO mbi;
        ZeroMemory(&mbi, sizeof(mbi));
        mbi.cbSize = sizeof(mbi);
        mbi.hwndParent = window;
        mbi.dwFlags = SHCMBF_EMPTYBAR;
        if (SHCreateMenuBar(&mbi))
            MenuBarHwnd = mbi.hwndMB;
    }

    CreateBottomSoftkeyBar(window);
    SetSoftkeyOverrides(window, true);
    UpdateSoftkeys();
}

static void CleanupSmartphoneSoftkeys(HWND window)
{
    SetSoftkeyOverrides(window, false);
    if (MenuBarHwnd != 0)
    {
        DestroyWindow(MenuBarHwnd);
        MenuBarHwnd = 0;
    }
    if (SoftkeyBar != 0)
    {
        DestroyWindow(SoftkeyBar);
        SoftkeyBar = 0;
    }
}

static void CloseActiveMenu()
{
    if (MenuOpen && MainWindow != 0)
    {
        SendMessage(MainWindow, WM_CANCELMODE, 0, 0);
        MenuOpen = false;
    }
}

static void UpdateSoftkeys()
{
    if (SoftkeyBar == 0 || MainWindow == 0) return;
    RECT client;
    GetClientRect(MainWindow, &client);
    int w = client.right - client.left;
    int h = 22;
    MoveWindow(SoftkeyBar, 0, (client.bottom - client.top) - h, w, h, TRUE);
    SendMessage(SoftkeyBar, TB_SETBUTTONWIDTH, 0, MAKELPARAM(w / 2, w / 2));
    ShowWindow(SoftkeyBar, SW_SHOW);
    InvalidateRect(SoftkeyBar, 0, TRUE);
    UpdateWindow(SoftkeyBar);
}

static void ForceFullScreenRedraw()
{
    if (MainWindow == 0 || !IsWindow(MainWindow)) return;
    Layout(MainWindow);
    UpdateSoftkeys();
    RedrawWindow(MainWindow, 0, 0,
                 RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_UPDATENOW);
}

static int ShowSystemDialog(const TCHAR* text, const TCHAR* caption, UINT type)
{
    CloseActiveMenu();
    SetSoftkeyOverrides(MainWindow, false);
    int result = MessageBox(MainWindow, text, caption, type);
    if (IsWindow(MainWindow))
    {
        SetSoftkeyOverrides(MainWindow, true);
        ForceFullScreenRedraw();
    }
    return result;
}

static void OnLeftSoftkey()
{
    PromptQuit();
}

static void OnRightSoftkey()
{
    if (MainWindow == 0 || MenuOpen) return;
    HMENU menu = CreatePopupMenu();
    if (menu == 0) return;

    AppendMenu(menu, MF_STRING, ID_MENU_FETCH, TEXT("Fetch Weather"));
    AppendMenu(menu, MF_STRING, ID_MENU_ABOUT, TEXT("About"));

    RECT client;
    GetClientRect(MainWindow, &client);
    POINT pt;
    pt.x = client.right - 2;
    pt.y = client.bottom - 24;
    ClientToScreen(MainWindow, &pt);

    MenuOpen = true;
    SetStatus("Menu open...");
    TrackPopupMenu(menu, TPM_RIGHTALIGN | TPM_BOTTOMALIGN,
                   pt.x, pt.y, 0, MainWindow, 0);
    MenuOpen = false;
    DestroyMenu(menu);
    UpdateSoftkeys();
}

static bool InterceptSoftkey(WPARAM key)
{
    if (key == VK_TSOFT1 || key == VK_F1 || key == VK_APP1 || key == VK_APP2)
    {
        OnLeftSoftkey();
        return true;
    }
    if (key == VK_TSOFT2 || key == VK_F2 || key == VK_APP3 || key == VK_APP4)
    {
        OnRightSoftkey();
        return true;
    }
    return false;
}

static bool RunCommandId(int cmdId)
{
    switch (cmdId)
    {
    case ID_SOFT_LEFT:
    case ID_HK_LEFT_F1:
        OnLeftSoftkey();
        return true;
    case ID_SOFT_RIGHT:
    case ID_HK_RIGHT_F2:
        OnRightSoftkey();
        return true;
    case ID_MENU_FETCH:
    case ID_FETCH_BTN:
        MenuOpen = false;
        FetchWeather();
        return true;
    case ID_MENU_ABOUT:
        MenuOpen = false;
        ShowAbout();
        return true;
    default:
        return false;
    }
}

static void BuildFocusOrder(std::vector<HWND>& out)
{
    out.clear();
    HWND candidates[4] = { CityEdit, ProxyEdit, FetchButton, ForecastList };
    int i = 0;
    for (i = 0; i < 4; ++i)
    {
        HWND h = candidates[i];
        if (h != 0 && IsWindowVisible(h) && IsWindowEnabled(h))
            out.push_back(h);
    }
}

static void CycleFocus(BOOL previous)
{
    std::vector<HWND> order;
    BuildFocusOrder(order);
    if (order.empty()) return;

    HWND current = GetFocus();
    int found = -1;
    size_t i = 0;
    for (i = 0; i < order.size(); ++i)
    {
        if (order[i] == current)
        {
            found = (int)i;
            break;
        }
    }

    int n = (int)order.size();
    int nextIdx = 0;
    if (found < 0)
        nextIdx = previous ? (n - 1) : 0;
    else if (previous)
        nextIdx = (found - 1 + n) % n;
    else
        nextIdx = (found + 1) % n;

    SetFocus(order[nextIdx]);
    UpdateButtonCursorHighlight(order[nextIdx]);
}

static LRESULT CALLBACK ButtonSubclassProc(HWND hwnd, UINT msg,
                                           WPARAM wParam, LPARAM lParam)
{
    if (msg == WM_SETFOCUS)
        UpdateButtonCursorHighlight(hwnd);
    if (msg == WM_KEYDOWN || msg == WM_SYSKEYDOWN)
    {
        if (InterceptSoftkey(wParam))
            return 0;
        if (wParam == VK_RETURN || wParam == VK_SPACE)
        {
            RunCommandId(GetDlgCtrlID(hwnd));
            return 0;
        }
        if (wParam == VK_UP || wParam == VK_LEFT)
        {
            CycleFocus(TRUE);
            return 0;
        }
        if (wParam == VK_DOWN || wParam == VK_RIGHT)
        {
            CycleFocus(FALSE);
            return 0;
        }
    }
    if (OrigFetchButtonProc)
        return CallWindowProc(OrigFetchButtonProc, hwnd, msg, wParam, lParam);
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

static LRESULT CALLBACK EditSubclassProc(HWND hwnd, UINT msg,
                                         WPARAM wParam, LPARAM lParam)
{
    if (msg == WM_SETFOCUS)
        UpdateButtonCursorHighlight(hwnd);
    if (msg == WM_KEYDOWN || msg == WM_SYSKEYDOWN)
    {
        if (InterceptSoftkey(wParam))
            return 0;
        if (wParam == VK_UP)
        {
            CycleFocus(TRUE);
            return 0;
        }
        if (wParam == VK_DOWN)
        {
            CycleFocus(FALSE);
            return 0;
        }
        if (wParam == VK_RETURN)
        {
            FetchWeather();
            return 0;
        }
    }

    if (hwnd == CityEdit && OrigCityEditProc)
        return CallWindowProc(OrigCityEditProc, hwnd, msg, wParam, lParam);
    if (hwnd == ProxyEdit && OrigProxyEditProc)
        return CallWindowProc(OrigProxyEditProc, hwnd, msg, wParam, lParam);
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

static LRESULT CALLBACK ListSubclassProc(HWND hwnd, UINT msg,
                                         WPARAM wParam, LPARAM lParam)
{
    if ((msg == WM_KEYDOWN || msg == WM_SYSKEYDOWN) && InterceptSoftkey(wParam))
        return 0;
    if (OrigForecastListProc)
        return CallWindowProc(OrigForecastListProc, hwnd, msg, wParam, lParam);
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

static bool IsEditControl(HWND hwnd)
{
    return hwnd == CityEdit || hwnd == ProxyEdit;
}

static bool HandleSmartphoneKeyDown(WPARAM key)
{
    if (InterceptSoftkey(key))
        return true;

    HWND focused = GetFocus();

    if (key == VK_TAB)
    {
        CycleFocus((GetKeyState(VK_SHIFT) & 0x8000) != 0);
        return true;
    }
    if (key == VK_RETURN || key == VK_SPACE)
    {
        if (focused == FetchButton)
        {
            FetchWeather();
            return true;
        }
        if (key == VK_RETURN && IsEditControl(focused))
        {
            FetchWeather();
            return true;
        }
    }
    if (key == VK_UP)
    {
        if (focused == ForecastList)
        {
            int cur = (int)SendMessage(ForecastList, LB_GETCURSEL, 0, 0);
            if (cur != LB_ERR && cur > 0)
            {
                SendMessage(ForecastList, LB_SETCURSEL, cur - 1, 0);
                return true;
            }
        }
        CycleFocus(TRUE);
        return true;
    }
    if (key == VK_DOWN)
    {
        if (focused == ForecastList)
        {
            int count = (int)SendMessage(ForecastList, LB_GETCOUNT, 0, 0);
            int cur = (int)SendMessage(ForecastList, LB_GETCURSEL, 0, 0);
            if (cur != LB_ERR && cur + 1 < count)
            {
                SendMessage(ForecastList, LB_SETCURSEL, cur + 1, 0);
                return true;
            }
        }
        CycleFocus(FALSE);
        return true;
    }
    if (!IsEditControl(focused))
    {
        if (key == VK_RIGHT)
        {
            CycleFocus(FALSE);
            return true;
        }
        if (key == VK_LEFT)
        {
            CycleFocus(TRUE);
            return true;
        }
    }
    return false;
}

static void ShowAbout()
{
    ShowSystemDialog(TEXT("Weather Native\r\nWM2003SE / Smartphone"),
                     TEXT("About Weather"), MB_OK | MB_ICONINFORMATION);
    SetStatus("About shown.");
}

static void PromptQuit()
{
    if (QuittingPrompt) return;
    QuittingPrompt = true;
    int answer = ShowSystemDialog(TEXT("Quit Weather Native?"),
                                  TEXT("Weather"),
                                  MB_YESNO | MB_ICONQUESTION);
    QuittingPrompt = false;
    if (answer == IDYES)
    {
        CloseActiveMenu();
        CleanupSmartphoneSoftkeys(MainWindow);
        DestroyWindow(MainWindow);
    }
}

static void AddForecastLine(const std::string& line)
{
    if (line.empty()) return;
    TString wideLine(Utf8ToWide(line));
    SendMessage(ForecastList, LB_ADDSTRING, 0, (LPARAM)wideLine.c_str());
}

static void FetchWeather()
{
    try
    {
        CurrentCity = WideToUtf8(ReadControl(CityEdit));
        CurrentProxy = WideToUtf8(ReadControl(ProxyEdit));
        if (CurrentCity.empty()) CurrentCity = "Amman";
        if (CurrentProxy.empty()) CurrentProxy = DefaultTlspProxy;

        Storage::SaveCity(CurrentCity);
        Storage::SaveProxy(CurrentProxy);

        SetStatus("Fetching weather...");
        SendMessage(ForecastList, LB_RESETCONTENT, 0, 0);

        WeatherReport report = LoadWeather(CurrentProxy, CurrentCity);

        std::string header = report.place.empty() ? CurrentCity : report.place;
        if (!report.temperature.empty()) header += " - " + report.temperature;
        if (!report.condition.empty()) header += " (" + report.condition + ")";
        AddForecastLine(header);

        std::string details;
        if (!report.feelsLike.empty()) details += "Feels: " + report.feelsLike;
        if (!report.humidity.empty())
        {
            if (!details.empty()) details += " | ";
            details += "Hum: " + report.humidity;
        }
        if (!report.wind.empty())
        {
            if (!details.empty()) details += " | ";
            details += "Wind: " + report.wind;
        }
        if (!details.empty()) AddForecastLine(details);

        int count = report.dayCount;
        if (count < 0) count = 0;
        if (count > 5) count = 5;

        int i = 0;
        for (i = 0; i < count; ++i)
        {
            const ForecastDay& day = report.days[i];
            std::string dayLine;
            if (!day.date.empty()) dayLine += day.date + ": ";
            if (!day.summary.empty()) dayLine += day.summary + " ";
            if (!day.minimum.empty() || !day.maximum.empty())
                dayLine += "(" + day.minimum + ".." + day.maximum + ")";
            AddForecastLine(dayLine);
        }

        if ((int)SendMessage(ForecastList, LB_GETCOUNT, 0, 0) > 0)
            SendMessage(ForecastList, LB_SETCURSEL, 0, 0);

        SetStatus("Updated: " + (report.place.empty() ? CurrentCity : report.place));
    }
    catch (const std::string& error)
    {
        SetStatus(error);
    }
}

static void Layout(HWND window)
{
    RECT client;
    GetClientRect(window, &client);
    int width = client.right - client.left;
    int height = client.bottom - client.top;
    int margin = 2;
    int editHeight = 19;
    int softHeight = 22;

    if (SoftkeyBar != 0)
    {
        MoveWindow(SoftkeyBar, 0, height - softHeight, width, softHeight, TRUE);
        SendMessage(SoftkeyBar, TB_SETBUTTONWIDTH, 0,
                    MAKELPARAM(width / 2, width / 2));
    }

    MoveWindow(CityLabel, margin, 2, width - margin * 2, 14, TRUE);
    MoveWindow(CityEdit, margin, 17, width - margin * 2, editHeight, TRUE);
    MoveWindow(ProxyLabel, margin, 38, width - margin * 2, 14, TRUE);
    MoveWindow(ProxyEdit, margin, 53, width - margin * 2, editHeight, TRUE);
    MoveWindow(FetchButton, margin, 75, width - margin * 2, 20, TRUE);
    MoveWindow(StatusText, margin, 97, width - margin * 2, 16, TRUE);

    int listTop = 115;
    int listBottom = height - softHeight - 2;
    if (listBottom < listTop + 24) listBottom = listTop + 24;
    MoveWindow(ForecastList, margin, listTop, width - margin * 2,
               listBottom - listTop, TRUE);
}

static void CreateControls(HWND window)
{
    CityLabel = AddControl(TEXT("STATIC"), TEXT("City"), SS_LEFT,
                           ID_CITY_LABEL, window);
    CityEdit = AddControl(TEXT("EDIT"), TEXT(""), WS_BORDER | ES_AUTOHSCROLL |
                          WS_TABSTOP, ID_CITY_EDIT, window);
    ProxyLabel = AddControl(TEXT("STATIC"), TEXT("TLSP proxy (127.0.0.1:80)"),
                            SS_LEFT, ID_PROXY_LABEL, window);
    ProxyEdit = AddControl(TEXT("EDIT"), TEXT(""), WS_BORDER | ES_AUTOHSCROLL |
                           WS_TABSTOP, ID_PROXY_EDIT, window);
    FetchButton = AddControl(TEXT("BUTTON"), TEXT("Fetch"), BS_PUSHBUTTON |
                             WS_TABSTOP, ID_FETCH_BTN, window);
    StatusText = AddControl(TEXT("STATIC"), TEXT("Ready"), SS_LEFT,
                            ID_STATUS_TEXT, window);
    ForecastList = AddControl(TEXT("LISTBOX"), TEXT(""), LBS_NOTIFY |
                              LBS_NOINTEGRALHEIGHT | WS_BORDER | WS_VSCROLL |
                              WS_TABSTOP, ID_FORECAST_LIST, window);

    OrigCityEditProc = (WNDPROC)SetWindowLong(CityEdit, GWL_WNDPROC,
                                              (LONG)EditSubclassProc);
    OrigProxyEditProc = (WNDPROC)SetWindowLong(ProxyEdit, GWL_WNDPROC,
                                               (LONG)EditSubclassProc);
    OrigFetchButtonProc = (WNDPROC)SetWindowLong(FetchButton, GWL_WNDPROC,
                                                 (LONG)ButtonSubclassProc);
    OrigForecastListProc = (WNDPROC)SetWindowLong(ForecastList, GWL_WNDPROC,
                                                  (LONG)ListSubclassProc);

    std::string city = Storage::LoadCity();
    std::string proxy = Storage::LoadProxy();
    if (city.empty()) city = CurrentCity;
    if (proxy.empty()) proxy = DefaultTlspProxy;
    CurrentCity = city;
    CurrentProxy = proxy;

    SetWindowText(CityEdit, Utf8ToWide(CurrentCity).c_str());
    SetWindowText(ProxyEdit, Utf8ToWide(CurrentProxy).c_str());
    Layout(window);
    UpdateSoftkeys();
    UpdateButtonCursorHighlight(CityEdit);
    if (CityEdit) SetFocus(CityEdit);
}

static LRESULT CALLBACK WindowProcedure(HWND window, UINT message,
                                        WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_CREATE:
        MainWindow = window;
        HideCloseButton(window);
        SetupSmartphoneSoftkeys(window);
        try { CreateControls(window); }
        catch (const std::string& error)
        {
            CleanupSmartphoneSoftkeys(window);
            ShowSystemDialog(Utf8ToWide(error).c_str(), TEXT("Weather"),
                             MB_OK | MB_ICONERROR);
            return -1;
        }
        return 0;

    case WM_ACTIVATE:
        if (LOWORD(wParam) != WA_INACTIVE)
        {
            HideCloseButton(window);
            SetSoftkeyOverrides(window, true);
            ForceFullScreenRedraw();
        }
        else
        {
            CloseActiveMenu();
            SetSoftkeyOverrides(window, false);
        }
        break;

    case WM_SIZE:
        if (CityEdit != 0) Layout(window);
        return 0;

    case WM_HOTKEY:
        if (RunCommandId((int)wParam))
            return 0;
        if (InterceptSoftkey((WPARAM)LOWORD(lParam)) ||
            InterceptSoftkey((WPARAM)HIWORD(lParam)))
            return 0;
        break;

    case WM_KEYDOWN:
    case WM_SYSKEYDOWN:
        if (HandleSmartphoneKeyDown(wParam))
            return 0;
        break;

    case WM_NOTIFY:
        {
            NMHDR* hdr = (NMHDR*)lParam;
            if (hdr && hdr->hwndFrom == SoftkeyBar && hdr->code == NM_CLICK)
            {
                NMMOUSE* nm = (NMMOUSE*)lParam;
                if (nm->dwItemSpec == 0)
                {
                    OnLeftSoftkey();
                    return TRUE;
                }
                if (nm->dwItemSpec == 1)
                {
                    OnRightSoftkey();
                    return TRUE;
                }
            }
        }
        break;

    case WM_COMMAND:
        if (RunCommandId((int)LOWORD(wParam)))
            return 0;
        return 0;

    case WM_DESTROY:
        CloseActiveMenu();
        CleanupSmartphoneSoftkeys(window);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(window, message, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPTSTR, int showCommand)
{
    AppInstance = instance;
    WNDCLASS windowClass;
    ZeroMemory(&windowClass, sizeof(windowClass));
    windowClass.style = CS_HREDRAW | CS_VREDRAW;
    windowClass.lpfnWndProc = WindowProcedure;
    windowClass.hInstance = instance;
    windowClass.hCursor = LoadCursor(0, IDC_ARROW);
    windowClass.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    windowClass.lpszClassName = WindowClassName;
    if (!RegisterClass(&windowClass))
        return 1;

    int width = GetSystemMetrics(SM_CXSCREEN);
    int height = GetSystemMetrics(SM_CYSCREEN);
    HWND window = CreateWindow(WindowClassName, TEXT("Weather Native"),
                               WS_VISIBLE | WS_CAPTION,
                               0, 0, width, height, 0, 0, instance, 0);
    if (window == 0) return 1;
    ShowWindow(window, showCommand);
    UpdateWindow(window);

    MSG message;
    while (GetMessage(&message, 0, 0, 0) > 0)
    {
        TranslateMessage(&message);
        DispatchMessage(&message);
    }
    return (int)message.wParam;
}
