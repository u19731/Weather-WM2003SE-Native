#ifndef WEATHER_API_HPP
#define WEATHER_API_HPP

#include <string>
#include <vector>

struct ForecastDay
{
    std::string date;
    std::string summary;
    std::string minimum;
    std::string maximum;
};

struct WeatherReport
{
    std::string place;
    std::string temperature;
    std::string feelsLike;
    std::string humidity;
    std::string wind;
    std::string condition;
    std::vector<ForecastDay> days;
    int dayCount;

    WeatherReport() : dayCount(0) {}
};

std::string WeatherCodeDescription(int code);
WeatherReport LoadWeather(const std::string& proxy, const std::string& city,
                          const std::string& unit = "C");

#endif
