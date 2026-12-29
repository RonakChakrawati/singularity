#pragma once

#include <cstdint>
#include <map>
#include <string>

namespace exchange::simple_json {

enum class Type { Null, Integer, Boolean, String, Unsupported };

struct Value {
    Type type = Type::Null;
    std::int64_t integer = 0;
    bool boolean = false;
    std::string string;

    bool is_integer() const { return type == Type::Integer; }
    bool is_string() const { return type == Type::String; }
};

using Object = std::map<std::string, Value>;

bool parse_object(const std::string& input, Object& output, std::string& error);
bool is_valid_utf8(const std::string& input);
// Unicode character count (starter-engine rule: non-continuation bytes).
std::size_t character_count(const std::string& input);
std::string quote(const std::string& input);
std::string integer(std::int64_t value);

}  // namespace exchange::simple_json
