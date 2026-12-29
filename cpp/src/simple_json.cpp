#include "exchange/simple_json.hpp"

#include <cctype>
#include <limits>

namespace exchange::simple_json {

namespace {

class Parser {
public:
    explicit Parser(const std::string& input) : input_(input) {}

    bool parse(Object& output, std::string& error) {
        skip_space();
        if (!consume('{')) return fail(error, "expected object");
        skip_space();
        if (consume('}')) return finish(error);

        while (position_ < input_.size()) {
            std::string key;
            if (!parse_string(key, error)) return false;
            skip_space();
            if (!consume(':')) return fail(error, "expected colon");
            skip_space();

            if (output.find(key) != output.end()) {
                return fail(error, "duplicate field");
            }
            Value value;
            if (!parse_value(value, error)) return false;
            output.emplace(std::move(key), std::move(value));

            skip_space();
            if (consume('}')) return finish(error);
            if (!consume(',')) return fail(error, "expected comma");
            skip_space();
        }
        return fail(error, "unterminated object");
    }

private:
    const std::string& input_;
    std::size_t position_ = 0;

    bool finish(std::string& error) {
        skip_space();
        if (position_ != input_.size()) return fail(error, "trailing data");
        return true;
    }

    void skip_space() {
        while (position_ < input_.size() &&
               std::isspace(static_cast<unsigned char>(input_[position_]))) {
            ++position_;
        }
    }

    bool consume(char expected) {
        if (position_ < input_.size() && input_[position_] == expected) {
            ++position_;
            return true;
        }
        return false;
    }

    bool fail(std::string& error, const char* message) {
        error = message;
        return false;
    }

    static int hex_value(char value) {
        if (value >= '0' && value <= '9') return value - '0';
        if (value >= 'a' && value <= 'f') return value - 'a' + 10;
        if (value >= 'A' && value <= 'F') return value - 'A' + 10;
        return -1;
    }

    bool parse_string(std::string& output, std::string& error) {
        if (!consume('"')) return fail(error, "expected string");
        output.clear();
        while (position_ < input_.size()) {
            const char value = input_[position_++];
            if (value == '"') return true;
            if (static_cast<unsigned char>(value) < 0x20) {
                return fail(error, "control character in string");
            }
            if (value != '\\') {
                output.push_back(value);
                continue;
            }
            if (position_ >= input_.size()) return fail(error, "unfinished escape");
            const char escaped = input_[position_++];
            switch (escaped) {
                case '"': output.push_back('"'); break;
                case '\\': output.push_back('\\'); break;
                case '/': output.push_back('/'); break;
                case 'b': output.push_back('\b'); break;
                case 'f': output.push_back('\f'); break;
                case 'n': output.push_back('\n'); break;
                case 'r': output.push_back('\r'); break;
                case 't': output.push_back('\t'); break;
                case 'u': {
                    if (position_ + 4 > input_.size()) {
                        return fail(error, "short unicode escape");
                    }
                    int codepoint = 0;
                    for (int i = 0; i < 4; ++i) {
                        int digit = hex_value(input_[position_++]);
                        if (digit < 0) return fail(error, "invalid unicode escape");
                        codepoint = codepoint * 16 + digit;
                    }
                    output.push_back(codepoint <= 0x7f ? static_cast<char>(codepoint) : '?');
                    break;
                }
                default: return fail(error, "invalid escape");
            }
        }
        return fail(error, "unterminated string");
    }

    bool parse_value(Value& output, std::string& error) {
        if (position_ >= input_.size()) return fail(error, "missing value");
        if (input_[position_] == '"') {
            output.type = Type::String;
            return parse_string(output.string, error);
        }
        if (input_.compare(position_, 4, "true") == 0) {
            position_ += 4;
            output.type = Type::Boolean;
            output.boolean = true;
            return true;
        }
        if (input_.compare(position_, 5, "false") == 0) {
            position_ += 5;
            output.type = Type::Boolean;
            output.boolean = false;
            return true;
        }
        if (input_.compare(position_, 4, "null") == 0) {
            position_ += 4;
            output.type = Type::Null;
            return true;
        }
        if (input_[position_] == '{' || input_[position_] == '[') {
            if (!skip_composite(error)) return false;
            output.type = Type::Unsupported;
            return true;
        }

        const std::size_t start = position_;
        if (input_[position_] == '-') ++position_;
        const std::size_t digits = position_;
        while (position_ < input_.size() &&
               std::isdigit(static_cast<unsigned char>(input_[position_]))) {
            ++position_;
        }
        if (digits == position_) return fail(error, "invalid value");

        bool integer_value = true;
        if (position_ < input_.size() &&
            (input_[position_] == '.' || input_[position_] == 'e' ||
             input_[position_] == 'E')) {
            integer_value = false;
            while (position_ < input_.size() &&
                   (std::isdigit(static_cast<unsigned char>(input_[position_])) ||
                    input_[position_] == '.' || input_[position_] == 'e' ||
                    input_[position_] == 'E' || input_[position_] == '+' ||
                    input_[position_] == '-')) {
                ++position_;
            }
        }
        if (!integer_value) {
            output.type = Type::Unsupported;
            return true;
        }

        try {
            std::size_t used = 0;
            output.integer = std::stoll(input_.substr(start, position_ - start), &used);
            if (used != position_ - start) return fail(error, "invalid integer");
        } catch (...) {
            return fail(error, "integer out of range");
        }
        output.type = Type::Integer;
        return true;
    }

    bool skip_composite(std::string& error) {
        const char opening = input_[position_++];
        const char closing = opening == '{' ? '}' : ']';
        int depth = 1;
        bool in_string = false;
        bool escaped = false;
        while (position_ < input_.size()) {
            const char value = input_[position_++];
            if (in_string) {
                if (escaped) escaped = false;
                else if (value == '\\') escaped = true;
                else if (value == '"') in_string = false;
                continue;
            }
            if (value == '"') in_string = true;
            else if (value == opening) ++depth;
            else if (value == closing && --depth == 0) return true;
        }
        return fail(error, "unterminated composite value");
    }
};

// Strict UTF-8 validation (rejects overlong forms, surrogates, stray
// continuation bytes, truncated sequences). Contract 2 transport is UTF-8
// without BOM; strict parsers (starter engines, the portal harness) reject
// invalid bytes outright, so we must never echo them back (ME-27).
namespace detail {
bool is_valid_utf8_impl(const std::string& text) {
    std::size_t i = 0;
    while (i < text.size()) {
        const auto lead = static_cast<unsigned char>(text[i]);
        if (lead < 0x80) { ++i; continue; }
        std::size_t extra = 0;
        std::uint32_t minimum = 0;
        if ((lead & 0xE0) == 0xC0) { extra = 1; minimum = 0x80; }
        else if ((lead & 0xF0) == 0xE0) { extra = 2; minimum = 0x800; }
        else if ((lead & 0xF8) == 0xF0) { extra = 3; minimum = 0x10000; }
        else return false;
        if (i + 1 + extra > text.size()) return false;
        std::uint32_t codepoint = lead & (extra == 1 ? 0x1F : extra == 2 ? 0x0F : 0x07);
        for (std::size_t k = 1; k <= extra; ++k) {
            const auto cont = static_cast<unsigned char>(text[i + k]);
            if ((cont & 0xC0) != 0x80) return false;
            codepoint = (codepoint << 6) | (cont & 0x3F);
        }
        if (codepoint < minimum || codepoint > 0x10FFFF ||
            (codepoint >= 0xD800 && codepoint <= 0xDFFF)) {
            return false;
        }
        i += extra + 1;
    }
    return true;
}

// Number of Unicode characters (starter-engine counting rule: every byte
// that is not a UTF-8 continuation byte starts one character).
std::size_t utf8_char_count_impl(const std::string& text) {
    std::size_t count = 0;
    for (const char c : text) {
        count += (static_cast<unsigned char>(c) & 0xC0) != 0x80;
    }
    return count;
}
}  // namespace detail

}  // namespace

bool is_valid_utf8(const std::string& input) {
    return detail::is_valid_utf8_impl(input);
}

std::size_t character_count(const std::string& text) {
    return detail::utf8_char_count_impl(text);
}

bool parse_object(const std::string& input, Object& output, std::string& error) {
    output.clear();
    if (!detail::is_valid_utf8_impl(input)) {
        error = "invalid utf-8";
        return false;
    }
    Parser parser(input);
    return parser.parse(output, error);
}

std::string quote(const std::string& input) {
    std::string output = "\"";
    for (unsigned char value : input) {
        switch (value) {
            case '"': output += "\\\""; break;
            case '\\': output += "\\\\"; break;
            case '\b': output += "\\b"; break;
            case '\f': output += "\\f"; break;
            case '\n': output += "\\n"; break;
            case '\r': output += "\\r"; break;
            case '\t': output += "\\t"; break;
            default:
                if (value < 0x20) output += "?";
                else output.push_back(static_cast<char>(value));
        }
    }
    output += '"';
    return output;
}

std::string integer(std::int64_t value) {
    return std::to_string(value);
}

}  // namespace exchange::simple_json
