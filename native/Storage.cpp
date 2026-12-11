#include "Storage.hpp"

#include <windows.h>
#include <tchar.h>
#include <string.h>

static std::basic_string<TCHAR> FilePath(const char* name)
{
    TCHAR path[MAX_PATH];
    DWORD length = GetModuleFileName(0, path, MAX_PATH);
    if (length == 0 || length >= MAX_PATH)
        throw std::string("Could not locate the application folder.");
    TCHAR* slash = _tcsrchr(path, TEXT('\\'));
    if (slash == 0) throw std::string("Could not locate the application folder.");
    slash[1] = 0;
    size_t nameLength = strlen(name);
    size_t pathLength = _tcslen(path);
    if (pathLength + nameLength + 1 > MAX_PATH)
        throw std::string("Settings file path is too long.");
    TCHAR fullPath[MAX_PATH];
    _tcscpy(fullPath, path);
    for (size_t i = 0; i < nameLength; ++i)
        fullPath[pathLength + i] = (TCHAR)name[i];
    fullPath[pathLength + nameLength] = 0;
    return std::basic_string<TCHAR>(fullPath);
}

static std::string ReadSettingFile(const char* name)
{
    std::basic_string<TCHAR> path = FilePath(name);
    HANDLE file = CreateFile(path.c_str(), GENERIC_READ, FILE_SHARE_READ,
                             0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
    if (file == INVALID_HANDLE_VALUE)
    {
        if (GetLastError() == ERROR_FILE_NOT_FOUND) return "";
        throw std::string("Could not read settings file ") + name + ".";
    }
    DWORD size = GetFileSize(file, 0);
    if (size == INVALID_FILE_SIZE || size > 65536)
    {
        CloseHandle(file);
        throw std::string("Settings file is too large or could not be read.");
    }
    std::string value(size, '\0');
    DWORD read = 0;
    BOOL ok = size == 0 || ::ReadFile(file, &value[0], size, &read, 0);
    CloseHandle(file);
    if (!ok || read != size)
        throw std::string("Could not read settings file ") + name + ".";
    return value;
}

static void WriteSettingFile(const char* name, const std::string& value)
{
    std::basic_string<TCHAR> path = FilePath(name);
    HANDLE file = CreateFile(path.c_str(), GENERIC_WRITE, 0, 0,
                             CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
    if (file == INVALID_HANDLE_VALUE)
        throw std::string("Could not write settings file ") + name + ".";
    DWORD written = 0;
    BOOL ok = value.empty() || ::WriteFile(file, value.data(),
                                           (DWORD)value.size(), &written, 0);
    CloseHandle(file);
    if (!ok || written != value.size())
        throw std::string("Could not write settings file ") + name + ".";
}

namespace Storage
{
    std::string LoadProxy()
    {
        std::string value = ReadSettingFile("proxy.txt");
        return value.empty() ? "http://127.0.0.1:80" : value;
    }

    void SaveProxy(const std::string& value) { WriteSettingFile("proxy.txt", value); }
    std::string LoadCity() { return ReadSettingFile("city.txt"); }
    void SaveCity(const std::string& value) { WriteSettingFile("city.txt", value); }
}
