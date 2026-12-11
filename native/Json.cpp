#include "Json.hpp"
#include <string.h>

class JsonParser
{
public:
    explicit JsonParser(const std::string& text) : text_(text), at_(0) {}

    JsonValue Parse()
    {
        JsonValue value = ParseValue();
        Space();
        if (at_ != text_.size())
            throw std::string("Extra data after JSON value.");
        return value;
    }

private:
    const std::string& text_;
    size_t at_;

    void Space()
    {
        while (at_ < text_.size() &&
               (text_[at_] == ' ' || text_[at_] == '\t' ||
                text_[at_] == '\r' || text_[at_] == '\n'))
            ++at_;
    }

    bool Take(char c)
    {
        Space();
        if (at_ < text_.size() && text_[at_] == c)
        {
            ++at_;
            return true;
        }
        return false;
    }

    static void Utf8(std::string& out, unsigned long cp)
    {
        if (cp <= 0x7f)
            out += (char)cp;
        else if (cp <= 0x7ff)
        {
            out += (char)(0xc0 | (cp >> 6));
            out += (char)(0x80 | (cp & 0x3f));
        }
        else if (cp <= 0xffff)
        {
            out += (char)(0xe0 | (cp >> 12));
            out += (char)(0x80 | ((cp >> 6) & 0x3f));
            out += (char)(0x80 | (cp & 0x3f));
        }
        else
        {
            out += (char)(0xf0 | (cp >> 18));
            out += (char)(0x80 | ((cp >> 12) & 0x3f));
            out += (char)(0x80 | ((cp >> 6) & 0x3f));
            out += (char)(0x80 | (cp & 0x3f));
        }
    }

    unsigned int Hex4()
    {
        if (at_ + 4 > text_.size())
            throw std::string("Incomplete JSON unicode escape.");
        unsigned int value = 0;
        for (int i = 0; i < 4; ++i)
        {
            char c = text_[at_++];
            value <<= 4;
            if (c >= '0' && c <= '9') value |= c - '0';
            else if (c >= 'a' && c <= 'f') value |= c - 'a' + 10;
            else if (c >= 'A' && c <= 'F') value |= c - 'A' + 10;
            else throw std::string("Invalid JSON unicode escape.");
        }
        return value;
    }

    std::string String()
    {
        if (!Take('"'))
            throw std::string("Expected a JSON string.");
        std::string out;
        while (at_ < text_.size())
        {
            unsigned char c = (unsigned char)text_[at_++];
            if (c == '"') return out;
            if (c < 0x20)
                throw std::string("Control character in JSON string.");
            if (c != '\\')
            {
                out += (char)c;
                continue;
            }
            if (at_ >= text_.size())
                throw std::string("Incomplete JSON escape.");
            char escaped = text_[at_++];
            switch (escaped)
            {
            case '"': out += '"'; break;
            case '\\': out += '\\'; break;
            case '/': out += '/'; break;
            case 'b': out += '\b'; break;
            case 'f': out += '\f'; break;
            case 'n': out += '\n'; break;
            case 'r': out += '\r'; break;
            case 't': out += '\t'; break;
            case 'u':
            {
                unsigned long cp = Hex4();
                if (cp >= 0xd800 && cp <= 0xdbff)
                {
                    if (at_ + 2 > text_.size() || text_[at_] != '\\' ||
                        text_[at_ + 1] != 'u')
                        throw std::string("Missing low surrogate in JSON string.");
                    at_ += 2;
                    unsigned long low = Hex4();
                    if (low < 0xdc00 || low > 0xdfff)
                        throw std::string("Invalid low surrogate in JSON string.");
                    cp = 0x10000 + ((cp - 0xd800) << 10) + (low - 0xdc00);
                }
                else if (cp >= 0xdc00 && cp <= 0xdfff)
                    throw std::string("Unexpected low surrogate in JSON string.");
                Utf8(out, cp);
                break;
            }
            default:
                throw std::string("Invalid JSON escape.");
            }
        }
        throw std::string("Unterminated JSON string.");
    }

    JsonValue ParseValue()
    {
        Space();
        if (at_ >= text_.size())
            throw std::string("Unexpected end of JSON.");
        if (text_[at_] == '"') {
            JsonValue value;
            value.type_ = JsonValue::String;
            value.text_ = String();
            return value;
        }
        if (text_[at_] == '{') return Object();
        if (text_[at_] == '[') return Array();
        if (Match("true"))
        {
            JsonValue value;
            value.type_ = JsonValue::Boolean;
            value.boolean_ = true;
            return value;
        }
        if (Match("false"))
        {
            JsonValue value;
            value.type_ = JsonValue::Boolean;
            value.boolean_ = false;
            return value;
        }
        if (Match("null")) return JsonValue();
        return Number();
    }

    bool Match(const char* literal)
    {
        size_t length = strlen(literal);
        if (text_.compare(at_, length, literal) != 0)
            return false;
        at_ += length;
        return true;
    }

    JsonValue Object()
    {
        ++at_;
        JsonValue object;
        object.type_ = JsonValue::Object;
        if (Take('}')) return object;
        for (;;)
        {
            std::string key = String();
            if (!Take(':'))
                throw std::string("Expected ':' in JSON object.");
            object.keys_.push_back(key);
            object.values_.push_back(ParseValue());
            if (Take('}')) return object;
            if (!Take(','))
                throw std::string("Expected ',' in JSON object.");
        }
    }

    JsonValue Array()
    {
        ++at_;
        JsonValue array;
        array.type_ = JsonValue::Array;
        if (Take(']')) return array;
        for (;;)
        {
            array.values_.push_back(ParseValue());
            if (Take(']')) return array;
            if (!Take(','))
                throw std::string("Expected ',' in JSON array.");
        }
    }

    JsonValue Number()
    {
        size_t start = at_;
        if (at_ < text_.size() && text_[at_] == '-') ++at_;
        if (at_ >= text_.size() || text_[at_] < '0' || text_[at_] > '9')
            throw std::string("Invalid JSON value.");
        if (text_[at_] == '0') ++at_;
        else while (at_ < text_.size() && text_[at_] >= '0' && text_[at_] <= '9') ++at_;
        if (at_ < text_.size() && text_[at_] == '.')
        {
            ++at_;
            size_t digits = at_;
            while (at_ < text_.size() && text_[at_] >= '0' && text_[at_] <= '9') ++at_;
            if (digits == at_) throw std::string("Invalid JSON number.");
        }
        if (at_ < text_.size() && (text_[at_] == 'e' || text_[at_] == 'E'))
        {
            ++at_;
            if (at_ < text_.size() && (text_[at_] == '+' || text_[at_] == '-')) ++at_;
            size_t digits = at_;
            while (at_ < text_.size() && text_[at_] >= '0' && text_[at_] <= '9') ++at_;
            if (digits == at_) throw std::string("Invalid JSON exponent.");
        }
        JsonValue value;
        value.type_ = JsonValue::Number;
        value.text_ = text_.substr(start, at_ - start);
        return value;
    }
};

JsonValue::JsonValue() : type_(Null), boolean_(false) {}
JsonValue::Type JsonValue::GetType() const { return type_; }

const std::string& JsonValue::AsString() const { return text_; }
bool JsonValue::AsBool(bool fallback) const
{
    return type_ == Boolean ? boolean_ : fallback;
}

int JsonValue::Count() const { return (int)values_.size(); }

const JsonValue& JsonValue::At(int index) const
{
    static JsonValue empty;
    return index >= 0 && (size_t)index < values_.size() ? values_[index] : empty;
}

const JsonValue& JsonValue::Get(const char* key) const
{
    static JsonValue empty;
    if (type_ != Object || key == 0) return empty;
    for (size_t i = 0; i < keys_.size(); ++i)
        if (keys_[i] == key) return values_[i];
    return empty;
}

bool JsonValue::Has(const char* key) const
{
    if (type_ != Object || key == 0) return false;
    for (size_t i = 0; i < keys_.size(); ++i)
        if (keys_[i] == key) return true;
    return false;
}

JsonValue JsonValue::Parse(const std::string& text)
{
    JsonParser parser(text);
    return parser.Parse();
}

std::string JsonValue::StringifyString(const std::string& text)
{
    std::string out("\"");
    for (size_t i = 0; i < text.size(); ++i)
    {
        unsigned char c = (unsigned char)text[i];
        switch (c)
        {
        case '"': out += "\\\""; break;
        case '\\': out += "\\\\"; break;
        case '\b': out += "\\b"; break;
        case '\f': out += "\\f"; break;
        case '\n': out += "\\n"; break;
        case '\r': out += "\\r"; break;
        case '\t': out += "\\t"; break;
        default:
            if (c < 0x20)
            {
                static const char hex[] = "0123456789abcdef";
                out += "\\u00";
                out += hex[(c >> 4) & 0xf];
                out += hex[c & 0xf];
            }
            else out += (char)c;
        }
    }
    out += '"';
    return out;
}
