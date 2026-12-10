#include "core/Json.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <stdexcept>

#include "core/TextUtil.h"

// ---------------------------------------------------------------- доступ ---

JsonValue JsonValue::array() {
    JsonValue v;
    v.type_ = Type::Array;
    return v;
}

JsonValue JsonValue::object() {
    JsonValue v;
    v.type_ = Type::Object;
    return v;
}

bool JsonValue::asBool() const {
    if (type_ != Type::Bool) throw std::runtime_error("JSON: очікувалось true/false");
    return bool_;
}

double JsonValue::asNumber() const {
    if (type_ != Type::Number) throw std::runtime_error("JSON: очікувалось число");
    return number_;
}

int JsonValue::asInt() const {
    return static_cast<int>(std::lround(asNumber()));
}

const std::string& JsonValue::asString() const {
    if (type_ != Type::String) throw std::runtime_error("JSON: очікувався рядок");
    return string_;
}

const std::vector<JsonValue>& JsonValue::items() const {
    if (type_ != Type::Array) throw std::runtime_error("JSON: очікувався масив");
    return array_;
}

bool JsonValue::has(const std::string& key) const {
    if (type_ != Type::Object) return false;
    for (const auto& kv : object_)
        if (kv.first == key) return true;
    return false;
}

const JsonValue& JsonValue::at(const std::string& key) const {
    if (type_ != Type::Object) throw std::runtime_error("JSON: очікувався об'єкт");
    for (const auto& kv : object_)
        if (kv.first == key) return kv.second;
    throw std::runtime_error("JSON: немає поля \"" + key + "\"");
}

void JsonValue::set(const std::string& key, JsonValue value) {
    if (type_ == Type::Null) type_ = Type::Object;
    if (type_ != Type::Object) throw std::runtime_error("JSON: set() лише для об'єкта");
    for (auto& kv : object_) {
        if (kv.first == key) { kv.second = std::move(value); return; }
    }
    object_.emplace_back(key, std::move(value));
}

std::string JsonValue::getString(const std::string& key, const std::string& def) const {
    if (!has(key) || at(key).type_ != Type::String) return def;
    return at(key).string_;
}

double JsonValue::getNumber(const std::string& key, double def) const {
    if (!has(key) || at(key).type_ != Type::Number) return def;
    return at(key).number_;
}

bool JsonValue::getBool(const std::string& key, bool def) const {
    if (!has(key) || at(key).type_ != Type::Bool) return def;
    return at(key).bool_;
}

void JsonValue::push(JsonValue value) {
    if (type_ == Type::Null) type_ = Type::Array;
    if (type_ != Type::Array) throw std::runtime_error("JSON: push() лише для масиву");
    array_.push_back(std::move(value));
}

// ------------------------------------------------------------- серіалізація ---

namespace {

void writeString(std::string& out, const std::string& s) {
    out.push_back('"');
    for (char ch : s) {
        unsigned char c = static_cast<unsigned char>(ch);
        switch (c) {
            case '"':  out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (c < 0x20) {
                    char buf[8];
                    std::snprintf(buf, sizeof(buf), "\\u%04x", c);
                    out += buf;
                } else {
                    out.push_back(ch); // UTF-8 байти пишемо як є
                }
        }
    }
    out.push_back('"');
}

void writeNumber(std::string& out, double n) {
    char buf[32];
    if (std::floor(n) == n && std::fabs(n) < 1e15)
        std::snprintf(buf, sizeof(buf), "%.0f", n);
    else
        std::snprintf(buf, sizeof(buf), "%.10g", n);
    out += buf;
}

} // namespace

void JsonValue::dumpTo(std::string& out, int indent, int level) const {
    auto newline = [&](int lvl) {
        if (indent <= 0) return;
        out.push_back('\n');
        out.append(static_cast<std::size_t>(indent * lvl), ' ');
    };

    switch (type_) {
        case Type::Null:   out += "null"; break;
        case Type::Bool:   out += bool_ ? "true" : "false"; break;
        case Type::Number: writeNumber(out, number_); break;
        case Type::String: writeString(out, string_); break;
        case Type::Array:
            out.push_back('[');
            for (std::size_t i = 0; i < array_.size(); ++i) {
                if (i) out.push_back(',');
                newline(level + 1);
                array_[i].dumpTo(out, indent, level + 1);
            }
            if (!array_.empty()) newline(level);
            out.push_back(']');
            break;
        case Type::Object:
            out.push_back('{');
            for (std::size_t i = 0; i < object_.size(); ++i) {
                if (i) out.push_back(',');
                newline(level + 1);
                writeString(out, object_[i].first);
                out += indent > 0 ? ": " : ":";
                object_[i].second.dumpTo(out, indent, level + 1);
            }
            if (!object_.empty()) newline(level);
            out.push_back('}');
            break;
    }
}

std::string JsonValue::dump(int indent) const {
    std::string out;
    dumpTo(out, indent, 0);
    return out;
}

// ------------------------------------------------------------------ парсер ---

namespace {

class Parser {
public:
    explicit Parser(const std::string& t) : s_(t) {}

    JsonValue parseDocument() {
        // Пропускаємо BOM, якщо файл збережено «UTF-8 з BOM».
        if (s_.size() >= 3 && static_cast<unsigned char>(s_[0]) == 0xEF &&
            static_cast<unsigned char>(s_[1]) == 0xBB && static_cast<unsigned char>(s_[2]) == 0xBF)
            pos_ = 3;
        JsonValue v = parseValue();
        skipWs();
        if (pos_ != s_.size()) fail("зайві символи після кінця документа");
        return v;
    }

private:
    [[noreturn]] void fail(const std::string& msg) const {
        throw std::runtime_error("JSON (позиція " + std::to_string(pos_) + "): " + msg);
    }

    void skipWs() {
        while (pos_ < s_.size() && (s_[pos_] == ' ' || s_[pos_] == '\n' || s_[pos_] == '\r' || s_[pos_] == '\t'))
            ++pos_;
    }

    char peek() {
        skipWs();
        if (pos_ >= s_.size()) fail("несподіваний кінець файлу");
        return s_[pos_];
    }

    void expect(char c) {
        if (peek() != c) fail(std::string("очікувався символ '") + c + "'");
        ++pos_;
    }

    bool consumeWord(const char* w) {
        std::size_t len = std::char_traits<char>::length(w);
        if (s_.compare(pos_, len, w) == 0) { pos_ += len; return true; }
        return false;
    }

    JsonValue parseValue() {
        char c = peek();
        if (c == '{') return parseObject();
        if (c == '[') return parseArray();
        if (c == '"') return JsonValue(parseString());
        if (consumeWord("true")) return JsonValue(true);
        if (consumeWord("false")) return JsonValue(false);
        if (consumeWord("null")) return JsonValue();
        if (c == '-' || (c >= '0' && c <= '9')) return parseNumber();
        fail("невідоме значення");
    }

    JsonValue parseObject() {
        JsonValue obj = JsonValue::object();
        expect('{');
        if (peek() == '}') { ++pos_; return obj; }
        while (true) {
            if (peek() != '"') fail("очікувався ключ-рядок");
            std::string key = parseString();
            expect(':');
            obj.set(key, parseValue());
            char c = peek();
            ++pos_;
            if (c == '}') break;
            if (c != ',') fail("очікувалась ',' або '}'");
        }
        return obj;
    }

    JsonValue parseArray() {
        JsonValue arr = JsonValue::array();
        expect('[');
        if (peek() == ']') { ++pos_; return arr; }
        while (true) {
            arr.push(parseValue());
            char c = peek();
            ++pos_;
            if (c == ']') break;
            if (c != ',') fail("очікувалась ',' або ']'");
        }
        return arr;
    }

    unsigned readHex4() {
        if (pos_ + 4 > s_.size()) fail("обрізана \\u-послідовність");
        unsigned v = 0;
        for (int i = 0; i < 4; ++i) {
            char h = s_[pos_++];
            v <<= 4;
            if (h >= '0' && h <= '9') v |= static_cast<unsigned>(h - '0');
            else if (h >= 'a' && h <= 'f') v |= static_cast<unsigned>(h - 'a' + 10);
            else if (h >= 'A' && h <= 'F') v |= static_cast<unsigned>(h - 'A' + 10);
            else fail("некоректна hex-цифра");
        }
        return v;
    }

    std::string parseString() {
        expect('"');
        std::string out;
        while (true) {
            if (pos_ >= s_.size()) fail("незакритий рядок");
            char c = s_[pos_++];
            if (c == '"') break;
            if (c != '\\') { out.push_back(c); continue; }
            if (pos_ >= s_.size()) fail("обрізаний escape");
            char e = s_[pos_++];
            switch (e) {
                case '"': out.push_back('"'); break;
                case '\\': out.push_back('\\'); break;
                case '/': out.push_back('/'); break;
                case 'b': out.push_back('\b'); break;
                case 'f': out.push_back('\f'); break;
                case 'n': out.push_back('\n'); break;
                case 'r': out.push_back('\r'); break;
                case 't': out.push_back('\t'); break;
                case 'u': {
                    // C#-версія може записати кирилицю як і — декодуємо в UTF-8.
                    unsigned cp = readHex4();
                    if (cp >= 0xD800 && cp <= 0xDBFF && s_.compare(pos_, 2, "\\u") == 0) {
                        pos_ += 2;
                        unsigned low = readHex4();
                        cp = 0x10000 + ((cp - 0xD800) << 10) + (low - 0xDC00);
                    }
                    text::appendUtf8(out, static_cast<char32_t>(cp));
                    break;
                }
                default: fail("невідомий escape");
            }
        }
        return out;
    }

    JsonValue parseNumber() {
        const char* begin = s_.c_str() + pos_;
        char* end = nullptr;
        double v = std::strtod(begin, &end);
        if (end == begin) fail("некоректне число");
        pos_ += static_cast<std::size_t>(end - begin);
        return JsonValue(v);
    }

    const std::string& s_;
    std::size_t pos_ = 0;
};

} // namespace

JsonValue JsonValue::parse(const std::string& text) {
    return Parser(text).parseDocument();
}
