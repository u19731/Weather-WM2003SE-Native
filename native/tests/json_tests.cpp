#include "../Json.hpp"
#include <iostream>
#include <stdlib.h>

static void Require(bool condition, const char* message)
{
    if (!condition)
    {
        std::cerr << "FAIL: " << message << std::endl;
        exit(1);
    }
}

int main()
{
    JsonValue root = JsonValue::Parse(
        "{\"id\":\"42\",\"name\":\"Cafe \\u00e9\","
        "\"values\":[true,null,3.5]}");
    Require(root.Get("id").AsString() == "42", "string field");
    Require(root.Get("name").AsString() == "Cafe \xc3\xa9", "unicode escape");
    Require(root.Get("values").Count() == 3, "array length");
    Require(root.Get("values").At(0).AsBool(false), "boolean value");
    Require(root.Get("values").At(1).GetType() == JsonValue::Null, "null value");
    Require(root.Get("values").At(2).AsString() == "3.5", "number text");
    Require(JsonValue::StringifyString("a\n\"b") == "\"a\\n\\\"b\"",
            "JSON string escaping");

    bool rejected = false;
    try { JsonValue::Parse("{\"x\":]"); }
    catch (const std::string&) { rejected = true; }
    Require(rejected, "reject malformed JSON");
    std::cout << "JSON tests passed." << std::endl;
    return 0;
}
