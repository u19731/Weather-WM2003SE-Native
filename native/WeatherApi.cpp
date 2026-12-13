#include "WeatherApi.hpp"

#include "Json.hpp"

#include <winsock2.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char* kBrowserUserAgent =
    "Mozilla/5.0 (Windows NT 10.0; Win64; x64) "
    "AppleWebKit/537.36 (KHTML, like Gecko) "
    "Chrome/124.0.0.0 Safari/537.36";

static std::string TrimProxy(const std::string& raw)
{
    size_t start = 0;
    while (start < raw.size() &&
           (raw[start] == ' ' || raw[start] == '\t' ||
            raw[start] == '\r' || raw[start] == '\n'))
        ++start;
    size_t end = raw.size();
    while (end > start &&
           (raw[end - 1] == ' ' || raw[end - 1] == '\t' ||
            raw[end - 1] == '\r' || raw[end - 1] == '\n' ||
            raw[end - 1] == '/'))
        --end;
    return raw.substr(start, end - start);
}

static int FindHeaderEnd(const std::string& value)
{
    size_t position = value.find("\r\n\r\n");
    return position == std::string::npos ? -1 : (int)position;
}

static std::string Lower(const std::string& value)
{
    std::string result(value);
    for (size_t i = 0; i < result.size(); ++i)
        if (result[i] >= 'A' && result[i] <= 'Z')
            result[i] = (char)(result[i] - 'A' + 'a');
    return result;
}

static std::string DecodeChunked(const std::string& input)
{
    std::string output;
    size_t at = 0;
    for (;;)
    {
        size_t end = input.find("\r\n", at);
        if (end == std::string::npos)
            throw std::string("Invalid chunked response from proxy.");
        std::string number = input.substr(at, end - at);
        size_t extension = number.find(';');
        if (extension != std::string::npos) number.resize(extension);
        unsigned long size = 0;
        if (number.empty()) throw std::string("Invalid chunk size from proxy.");
        for (size_t i = 0; i < number.size(); ++i)
        {
            char c = number[i];
            unsigned int digit;
            if (c >= '0' && c <= '9') digit = c - '0';
            else if (c >= 'a' && c <= 'f') digit = c - 'a' + 10;
            else if (c >= 'A' && c <= 'F') digit = c - 'A' + 10;
            else throw std::string("Invalid chunk size from proxy.");
            if (size > 0x0fffffffUL)
                throw std::string("Weather response is too large.");
            size = size * 16 + digit;
        }
        at = end + 2;
        if (size == 0) return output;
        if ((size_t)size > input.size() - at || input.size() - at - size < 2)
            throw std::string("Truncated chunked response from proxy.");
        output.append(input, at, size);
        at += size;
        if (input.compare(at, 2, "\r\n") != 0)
            throw std::string("Invalid chunk terminator from proxy.");
        at += 2;
    }
}

static std::string UrlEncode(const std::string& value)
{
    static const char hex[] = "0123456789ABCDEF";
    std::string output;
    for (size_t i = 0; i < value.size(); ++i)
    {
        unsigned char c = (unsigned char)value[i];
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
            (c >= '0' && c <= '9') || c == '-' || c == '_' ||
            c == '.' || c == '~')
            output += (char)c;
        else
        {
            output += '%';
            output += hex[c >> 4];
            output += hex[c & 0x0f];
        }
    }
    return output;
}

static std::string HttpGet(const std::string& rawProxy, const char* host,
                           const std::string& requestedPath)
{
    std::string proxy = TrimProxy(rawProxy);
    if (proxy.empty()) proxy = "http://127.0.0.1:80";
    if (proxy.compare(0, 7, "http://") != 0)
        throw std::string("Proxy URL must begin with http://.");

    std::string authority = proxy.substr(7);
    size_t slash = authority.find('/');
    if (slash != std::string::npos) authority.resize(slash);
    size_t colon = authority.rfind(':');
    std::string proxyHost = colon == std::string::npos
        ? authority : authority.substr(0, colon);
    int port = colon == std::string::npos
        ? 80 : atoi(authority.substr(colon + 1).c_str());
    if (proxyHost.empty() || port < 1 || port > 65535)
        throw std::string("Proxy URL has an invalid host or port.");

    std::string path = requestedPath;
    if (path.empty() || path[0] != '/') path.insert(0, "/");
    std::string fullUrl = std::string("http://") + host + path;

    std::string request = "GET " + fullUrl + " HTTP/1.1\r\n";
    request += "Host: ";
    request += host;
    request += "\r\nAccept: application/json\r\n";
    request += std::string("User-Agent: ") + kBrowserUserAgent + "\r\n";
    request += "Connection: close\r\n\r\n";

    WSADATA data;
    if (WSAStartup(MAKEWORD(2, 0), &data) != 0)
        throw std::string("Winsock could not be initialized.");

    SOCKET socketHandle = INVALID_SOCKET;
    std::string response;
    bool failed = false;
    std::string failMessage;

    sockaddr_in address;
    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_port = htons((u_short)port);

    unsigned long ipAddr = inet_addr(proxyHost.c_str());
    if (ipAddr != INADDR_NONE)
    {
        address.sin_addr.s_addr = ipAddr;
    }
    else
    {
        hostent* resolved = gethostbyname(proxyHost.c_str());
        if (resolved == 0 || resolved->h_addr_list == 0 ||
            resolved->h_addr_list[0] == 0)
        {
            failed = true;
            failMessage = "Could not resolve the proxy host.";
        }
        else
        {
            memcpy(&address.sin_addr, resolved->h_addr_list[0], resolved->h_length);
        }
    }

    if (!failed)
    {
        socketHandle = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (socketHandle == INVALID_SOCKET)
        {
            failed = true;
            failMessage = "Could not create a TCP socket.";
        }
    }

    if (!failed)
    {
        int timeout = 30000;
        setsockopt(socketHandle, SOL_SOCKET, SO_RCVTIMEO,
                   (const char*)&timeout, sizeof(timeout));
        setsockopt(socketHandle, SOL_SOCKET, SO_SNDTIMEO,
                   (const char*)&timeout, sizeof(timeout));

        if (connect(socketHandle, (sockaddr*)&address, sizeof(address)) ==
            SOCKET_ERROR)
        {
            failed = true;
            failMessage = "Could not connect to the HTTP-to-TLS proxy.";
        }
    }

    if (!failed)
    {
        size_t sent = 0;
        while (sent < request.size())
        {
            int amount = send(socketHandle, request.data() + sent,
                              (int)(request.size() - sent), 0);
            if (amount == SOCKET_ERROR || amount == 0)
            {
                failed = true;
                failMessage = "Could not send request to the proxy.";
                break;
            }
            sent += amount;
        }
    }

    if (!failed)
    {
        char buffer[2048];
        for (;;)
        {
            int amount = recv(socketHandle, buffer, sizeof(buffer), 0);
            if (amount == 0) break;
            if (amount == SOCKET_ERROR)
            {
                failed = true;
                failMessage = "Weather response timed out or was interrupted.";
                break;
            }
            if (response.size() + amount > 256 * 1024)
            {
                failed = true;
                failMessage = "Weather response exceeded the size limit.";
                break;
            }
            response.append(buffer, amount);
        }
    }

    if (socketHandle != INVALID_SOCKET) closesocket(socketHandle);
    WSACleanup();

    if (failed) throw failMessage;

    int headerEnd = FindHeaderEnd(response);
    if (headerEnd < 0)
        throw std::string("Proxy returned an invalid HTTP response.");
    std::string headers = response.substr(0, headerEnd);
    std::string body = response.substr(headerEnd + 4);
    std::string lowerHeaders = Lower(headers);
    if (lowerHeaders.find("transfer-encoding: chunked") != std::string::npos)
        body = DecodeChunked(body);

    size_t lineEnd = headers.find("\r\n");
    std::string statusLine = headers.substr(0, lineEnd);
    size_t space = statusLine.find(' ');
    int status = space == std::string::npos
        ? 0 : atoi(statusLine.c_str() + space + 1);
    if (status < 200 || status >= 300)
        throw std::string("Weather service returned ") + statusLine + ".";
    return body;
}

static int Number(const JsonValue& value, const char* field)
{
    const JsonValue& item = value.Get(field);
    if (item.GetType() != JsonValue::Number)
        throw std::string("Weather service returned incomplete data (") +
              field + ").";
    return atoi(item.AsString().c_str());
}

std::string WeatherCodeDescription(int code)
{
    if (code == 0) return "Clear";
    if (code == 1) return "Mostly clear";
    if (code == 2) return "Partly cloudy";
    if (code == 3) return "Overcast";
    if (code == 45 || code == 48) return "Fog";
    if (code >= 51 && code <= 57) return "Drizzle";
    if (code >= 61 && code <= 67) return "Rain";
    if (code >= 71 && code <= 77) return "Snow";
    if (code >= 80 && code <= 82) return "Rain showers";
    if (code == 85 || code == 86) return "Snow showers";
    if (code == 95 || code == 96 || code == 99) return "Thunderstorm";
    return "Unknown";
}

WeatherReport LoadWeather(const std::string& proxy, const std::string& city,
                          const std::string& unit)
{
    if (city.empty()) throw std::string("Enter a city name.");
    std::string locationPath =
        "/v1/search?name=" + UrlEncode(city) +
        "&count=1&language=en&format=json";
    JsonValue locations = JsonValue::Parse(
        HttpGet(proxy, "geocoding-api.open-meteo.com", locationPath));
    if (locations.Get("results").Count() == 0)
        throw std::string("City not found. Check the spelling and try again.");
    const JsonValue& location = locations.Get("results").At(0);

    const JsonValue& latitude = location.Get("latitude");
    const JsonValue& longitude = location.Get("longitude");
    if (latitude.GetType() != JsonValue::Number ||
        longitude.GetType() != JsonValue::Number)
        throw std::string("Location lookup returned invalid coordinates.");

    bool useFahrenheit = (unit == "F" || unit == "f");
    char query[512];
    sprintf(query,
        "/v1/forecast?latitude=%s&longitude=%s"
        "&current=temperature_2m,relative_humidity_2m,apparent_temperature,"
        "weather_code,wind_speed_10m"
        "&daily=weather_code,temperature_2m_max,temperature_2m_min"
        "&timezone=auto&forecast_days=5%s",
        latitude.AsString().c_str(), longitude.AsString().c_str(),
        useFahrenheit ? "&temperature_unit=fahrenheit" : "");
    JsonValue response = JsonValue::Parse(
        HttpGet(proxy, "api.open-meteo.com", query));
    const JsonValue& current = response.Get("current");
    const JsonValue& daily = response.Get("daily");
    const JsonValue& codes = daily.Get("weather_code");
    const JsonValue& minimums = daily.Get("temperature_2m_min");
    const JsonValue& maximums = daily.Get("temperature_2m_max");
    const JsonValue& dates = daily.Get("time");

    if (current.Get("temperature_2m").GetType() != JsonValue::Number ||
        current.Get("apparent_temperature").GetType() != JsonValue::Number ||
        current.Get("relative_humidity_2m").GetType() != JsonValue::Number ||
        current.Get("wind_speed_10m").GetType() != JsonValue::Number)
        throw std::string("Weather service returned incomplete current conditions.");

    WeatherReport report;
    report.place = location.Get("name").AsString();
    if (location.Has("admin1") && !location.Get("admin1").AsString().empty())
        report.place += ", " + location.Get("admin1").AsString();
    if (location.Has("country") && !location.Get("country").AsString().empty())
        report.place += ", " + location.Get("country").AsString();
    report.temperature = current.Get("temperature_2m").AsString();
    report.feelsLike = current.Get("apparent_temperature").AsString();
    report.humidity = current.Get("relative_humidity_2m").AsString();
    report.wind = current.Get("wind_speed_10m").AsString();
    report.condition = WeatherCodeDescription(Number(current, "weather_code"));
    report.dayCount = codes.Count();
    if (report.dayCount == 0 || dates.Count() < report.dayCount ||
        minimums.Count() < report.dayCount ||
        maximums.Count() < report.dayCount)
        throw std::string("Weather service returned an incomplete forecast.");
    if (report.dayCount > 5) report.dayCount = 5;
    report.days.resize((size_t)report.dayCount);

    for (int i = 0; i < report.dayCount; ++i)
    {
        report.days[i].date = dates.At(i).AsString();
        report.days[i].summary = WeatherCodeDescription(atoi(codes.At(i).AsString().c_str()));
        report.days[i].minimum = minimums.At(i).AsString();
        report.days[i].maximum = maximums.At(i).AsString();
    }
    return report;
}
