#ifndef DISCOFI_STORAGE_HPP
#define DISCOFI_STORAGE_HPP

#include <string>

namespace Storage
{
    std::string LoadProxy();
    void SaveProxy(const std::string& value);
    std::string LoadCity();
    void SaveCity(const std::string& value);
}

#endif
