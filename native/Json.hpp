#ifndef DISCOFI_JSON_HPP
#define DISCOFI_JSON_HPP

#include <string>
#include <vector>

class JsonValue
{
public:
    enum Type
    {
        Null,
        Boolean,
        Number,
        String,
        Array,
        Object
    };

    JsonValue();

    Type GetType() const;
    const std::string& AsString() const;
    bool AsBool(bool fallback) const;
    int Count() const;
    const JsonValue& At(int index) const;
    const JsonValue& Get(const char* key) const;
    bool Has(const char* key) const;

    static JsonValue Parse(const std::string& text);
    static std::string StringifyString(const std::string& text);

private:
    Type type_;
    bool boolean_;
    std::string text_;
    std::vector<std::string> keys_;
    std::vector<JsonValue> values_;

    friend class JsonParser;
};

#endif
