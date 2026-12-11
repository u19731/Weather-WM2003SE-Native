# Weather for Windows Mobile 2003SE Smartphone

A native C++ weather app for Windows Mobile 2003SE Smartphone (ARMV4). It does not need .NET Compact Framework, Java, or another runtime.

Enter a city to see current conditions and a five-day forecast. The app uses the free [Open-Meteo API](https://open-meteo.com/) for geocoding and weather data; no API key or account is required.

## Use on the phone

1. Download `Weather.exe` from the repository's **Releases** page.
2. Copy it to the phone using ActiveSync or a storage card.
3. Start `tlsp` and configure TLS forwarding for both `geocoding-api.open-meteo.com:443` and `api.open-meteo.com:443`. The app sends plain HTTP to the local proxy; the proxy must forward each request to the named host over TLS.
4. Launch `Weather.exe`, enter a city, and tap **Get**. The proxy field defaults to `http://127.0.0.1:80`.

The last city and proxy are saved as `city.txt` and `proxy.txt` beside the executable. Use a writable folder on the phone.

Weather data is provided by Open-Meteo. See [Open-Meteo's terms and attribution requirements](https://open-meteo.com/en/terms).

## Build on Windows XP

1. Install eMbedded Visual C++ 4.0 with its ARM compiler.
2. Install the [Windows Mobile 2003 Smartphone SDK](https://archive.org/download/WindowsMobileSDK/en_smartphone_2003_sdk.msi).
3. Open `WeatherNative.vcw` in eVC++ 4. Select **Win32 (WCE ARMV4) Release** and choose **Build > Rebuild All**.
4. The executable is created at `ARMV4Rel\Weather.exe`.

The Smartphone SDK supplies the device headers and libraries, not the C++ compiler. Use licensed eVC++ installation media. This repository does not redistribute either SDK installer or product keys.

## Build with GitHub Actions

The `Build native Windows Mobile weather app` workflow verifies the Microsoft signature on the archived eVC++ installer, builds the ARMV4 executable on a Windows runner, and uploads `Weather.exe` as a workflow artifact. Tagged builds publish a release automatically.

## Project files

- `WeatherNative.vcw` and `WeatherNative.vcp`: eVC++ 4 ARMV4 workspace and project
- `native/main.cpp`: Windows Mobile user interface
- `native/WeatherApi.cpp`: HTTP-to-proxy transport, Open-Meteo geocoding, and forecast parsing
- `native/Json.cpp`: compact JSON parser compatible with eVC++ 4
- `native/Storage.cpp`: persistence for city and proxy settings
- `native/tests/json_tests.cpp`: host-side portable JSON parser tests

Run the portable parser tests on Linux or another host with a C++98 compiler:

```sh
g++ -std=c++98 -Wall -Wextra -pedantic \
  native/Json.cpp native/tests/json_tests.cpp -o /tmp/weather-json-tests
/tmp/weather-json-tests
```

The project has not yet been tested on a physical Smartphone 2003SE.
