#include <windows.h>
#include <string>
#if defined(_WIN32_WCE)
#include <typeinfo>

type_info::~type_info() {}
#endif

#include "Storage.hpp"
#include "WeatherApi.hpp"

enum ControlId
{
    ID_CITY = 100,
    ID_GET_WEATHER,
    ID_PROXY,
    ID_STATUS,
    ID_CURRENT,
    ID_FORECAST,
    ID_ATTRIBUTION
};

static const TCHAR* WindowClassName = TEXT("WeatherNativeWindow");
static HINSTANCE AppInstance;
static HWND MainWindow;
static HWND CityEdit;
static HWND GetButton;
static HWND ProxyEdit;
static HWND StatusText;
static HWND CurrentText;
static HWND ForecastText;
static HWND AttributionText;

static void SearchWeather();

static std::wstring Utf8ToWide(const std::string& input)
{
    if (input.empty()) return std::wstring();
    int count = MultiByteToWideChar(CP_UTF8, 0, input.c_str(),
                                    (int)input.size(), 0, 0);
    if (count <= 0) throw std::string("Could not decode UTF-8 text.");
    std::wstring output(count, L'\0');
    if (MultiByteToWideChar(CP_UTF8, 0, input.c_str(), (int)input.size(),
                            &output[0], count) != count)
        throw std::string("Could not decode UTF-8 text.");
    return output;
}

static std::string WideToUtf8(const std::wstring& input)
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

static std::wstring ReadControl(HWND control)
{
    int length = GetWindowTextLength(control);
    std::wstring value(length + 1, L'\0');
    GetWindowText(control, &value[0], length + 1);
    value.resize(length);
    return value;
}

static HWND AddControl(const TCHAR* type, const TCHAR* text, DWORD style,
                       int id, HWND parent)
{
    return CreateWindow(type, text, WS_CHILD | WS_VISIBLE | style,
                        0, 0, 10, 10, parent, (HMENU)id, AppInstance, 0);
}

static bool IsEditControl(HWND hwnd)
{
    return hwnd == CityEdit || hwnd == ProxyEdit;
}

static void CycleFocus(BOOL previous)
{
    HWND current = GetFocus();
    if (!current || !IsChild(MainWindow, current))
    {
        if (CityEdit && IsWindowVisible(CityEdit)) SetFocus(CityEdit);
        return;
    }

    HWND next = GetNextDlgTabItem(MainWindow, current, previous);
    int safety = 0;
    while (next && next != current && safety < 24)
    {
        if (IsWindowVisible(next) && IsWindowEnabled(next))
        {
            SetFocus(next);
            return;
        }
        next = GetNextDlgTabItem(MainWindow, next, previous);
        ++safety;
    }
}

static bool HandleSmartphoneKeyDown(WPARAM key)
{
    HWND focused = GetFocus();

    if (key == VK_TAB)
    {
        CycleFocus((GetKeyState(VK_SHIFT) & 0x8000) != 0);
        return true;
    }

    if (key == VK_RETURN)
    {
        if (focused == GetButton)
        {
            SendMessage(GetButton, BM_CLICK, 0, 0);
            return true;
        }
        if (focused == CityEdit || focused == ProxyEdit)
        {
            SearchWeather();
            return true;
        }
    }

    if (!IsEditControl(focused))
    {
        if (key == VK_RIGHT || key == VK_DOWN)
        {
            CycleFocus(FALSE);
            return true;
        }
        if (key == VK_LEFT || key == VK_UP)
        {
            CycleFocus(TRUE);
            return true;
        }
    }

    return false;
}

static void Layout(HWND window)
{
    RECT client;
    GetClientRect(window, &client);
    int width = client.right - client.left;
    int height = client.bottom - client.top;
    int margin = 3;

    MoveWindow(CityEdit, margin, margin, width - 54, 20, TRUE);
    MoveWindow(GetButton, width - 48, margin, 45, 20, TRUE);
    MoveWindow(ProxyEdit, margin, 26, width - margin * 2, 20, TRUE);
    MoveWindow(StatusText, margin, 49, width - margin * 2, 20, TRUE);
    MoveWindow(CurrentText, margin, 71, width - margin * 2, 48, TRUE);
    MoveWindow(ForecastText, margin, 121, width - margin * 2,
               height - 144, TRUE);
    MoveWindow(AttributionText, margin, height - 20,
               width - margin * 2, 17, TRUE);
}

static void SetStatus(const std::string& value)
{
    std::wstring wide = Utf8ToWide(value);
    SetWindowText(StatusText, wide.c_str());
}

static void SearchWeather()
{
    try
    {
        std::string city = WideToUtf8(ReadControl(CityEdit));
        std::string proxy = WideToUtf8(ReadControl(ProxyEdit));
        SetStatus("Loading weather...");
        SetWindowText(CurrentText, TEXT(""));
        SetWindowText(ForecastText, TEXT(""));
        UpdateWindow(MainWindow);

        Storage::SaveCity(city);
        Storage::SaveProxy(proxy);
        WeatherReport report = LoadWeather(proxy, city);

        std::wstring current = Utf8ToWide(report.place);
        current += TEXT("\r\n");
        current += Utf8ToWide(report.condition);
        current += TEXT("  ");
        current += Utf8ToWide(report.temperature);
        current += TEXT(" C\r\nFeels ");
        current += Utf8ToWide(report.feelsLike);
        current += TEXT(" C  Humidity ");
        current += Utf8ToWide(report.humidity);
        current += TEXT("%  Wind ");
        current += Utf8ToWide(report.wind);
        current += TEXT(" km/h");
        SetWindowText(CurrentText, current.c_str());

        std::wstring forecast;
        for (int i = 0; i < report.dayCount; ++i)
        {
            std::string date = report.days[i].date;
            if (date.size() >= 10) date = date.substr(5, 5);
            forecast += Utf8ToWide(date);
            forecast += TEXT("  ");
            forecast += Utf8ToWide(report.days[i].summary);
            forecast += TEXT("  ");
            forecast += Utf8ToWide(report.days[i].minimum);
            forecast += TEXT("/");
            forecast += Utf8ToWide(report.days[i].maximum);
            forecast += TEXT(" C\r\n");
        }
        SetWindowText(ForecastText, forecast.c_str());
        SetStatus("Updated.");
    }
    catch (const std::string& error)
    {
        SetStatus(error);
    }
}

static LRESULT CALLBACK WindowProcedure(HWND window, UINT message,
                                        WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_CREATE:
        CityEdit = AddControl(TEXT("EDIT"), TEXT(""),
            WS_BORDER | ES_AUTOHSCROLL | WS_TABSTOP, ID_CITY, window);
        GetButton = AddControl(TEXT("BUTTON"), TEXT("Get"),
            BS_PUSHBUTTON | WS_TABSTOP, ID_GET_WEATHER, window);
        ProxyEdit = AddControl(TEXT("EDIT"), TEXT("http://127.0.0.1:80"),
            WS_BORDER | ES_AUTOHSCROLL | WS_TABSTOP, ID_PROXY, window);
        StatusText = AddControl(TEXT("STATIC"),
            TEXT("Use D-pad/keys, Enter to fetch."), SS_LEFT, ID_STATUS, window);
        CurrentText = AddControl(TEXT("STATIC"), TEXT(""),
            SS_LEFT, ID_CURRENT, window);
        ForecastText = AddControl(TEXT("STATIC"), TEXT(""),
            SS_LEFT, ID_FORECAST, window);
        AttributionText = AddControl(TEXT("STATIC"),
            TEXT("Weather data: Open-Meteo"), SS_LEFT, ID_ATTRIBUTION, window);
        try
        {
            std::string city = Storage::LoadCity();
            std::string proxy = Storage::LoadProxy();
            if (!city.empty())
            {
                std::wstring wideCity = Utf8ToWide(city);
                SetWindowText(CityEdit, wideCity.c_str());
            }
            std::wstring wideProxy = Utf8ToWide(proxy);
            SetWindowText(ProxyEdit, wideProxy.c_str());
        }
        catch (const std::string& error)
        {
            SetStatus(error);
        }
        Layout(window);
        if (CityEdit) SetFocus(CityEdit);
        return 0;

    case WM_SIZE:
        Layout(window);
        return 0;

    case WM_KEYDOWN:
        if (HandleSmartphoneKeyDown(wParam))
            return 0;
        break;

    case WM_COMMAND:
        if (LOWORD(wParam) == ID_GET_WEATHER &&
            HIWORD(wParam) == BN_CLICKED)
            SearchWeather();
        return 0;

    case WM_DESTROY:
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
    if (!RegisterClass(&windowClass)) return 1;

    int width = GetSystemMetrics(SM_CXSCREEN);
    int height = GetSystemMetrics(SM_CYSCREEN);
    MainWindow = CreateWindow(WindowClassName, TEXT("Weather"),
        WS_VISIBLE | WS_CAPTION | WS_SYSMENU, 0, 0, width, height,
        0, 0, instance, 0);
    if (MainWindow == 0) return 1;
    ShowWindow(MainWindow, showCommand);
    UpdateWindow(MainWindow);

    MSG message;
    while (GetMessage(&message, 0, 0, 0) > 0)
    {
        if (message.message == WM_KEYDOWN && HandleSmartphoneKeyDown(message.wParam))
            continue;
        TranslateMessage(&message);
        DispatchMessage(&message);
    }
    return (int)message.wParam;
}
