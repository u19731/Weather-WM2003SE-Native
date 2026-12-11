#ifndef WEATHER_API_HPP
#define WEATHER_API_HPP

#include <string>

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
    std::string condition;
    std::string temperature;
    std::string feelsLike;
    std::string humidity;
    std::string wind;
    ForecastDay days[5];
    int dayCount;
};

WeatherReport LoadWeather(const std::string& proxy, const std::string& city);
std::string WeatherCodeDescription(int code);

#endif
