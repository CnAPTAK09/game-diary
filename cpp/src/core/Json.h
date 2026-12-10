#pragma once
// Мінімальна JSON-бібліотека без сторонніх залежностей.
// Підтримує все, що потрібно щоденнику: об'єкти, масиви, рядки (UTF-8, \uXXXX),
// числа, true/false/null. Порядок ключів в об'єкті зберігається.
#include <string>
#include <utility>
#include <vector>

class JsonValue {
public:
    enum class Type { Null, Bool, Number, String, Array, Object };

    JsonValue() = default;
    JsonValue(bool b) : type_(Type::Bool), bool_(b) {}
    JsonValue(int n) : type_(Type::Number), number_(n) {}
    JsonValue(double n) : type_(Type::Number), number_(n) {}
    JsonValue(const char* s) : type_(Type::String), string_(s) {}
    JsonValue(std::string s) : type_(Type::String), string_(std::move(s)) {}

    static JsonValue array();
    static JsonValue object();

    Type type() const { return type_; }
    bool isObject() const { return type_ == Type::Object; }
    bool isArray() const { return type_ == Type::Array; }

    // Читання з перевіркою типу (кидають std::runtime_error).
    bool asBool() const;
    double asNumber() const;
    int asInt() const;
    const std::string& asString() const;
    const std::vector<JsonValue>& items() const;

    // Робота з об'єктом.
    bool has(const std::string& key) const;
    const JsonValue& at(const std::string& key) const;          // кидає, якщо немає
    void set(const std::string& key, JsonValue value);          // додає/замінює

    // Зручні "м'які" геттери зі значенням за замовчуванням.
    std::string getString(const std::string& key, const std::string& def = "") const;
    double getNumber(const std::string& key, double def = 0) const;
    bool getBool(const std::string& key, bool def = false) const;

    // Робота з масивом.
    void push(JsonValue value);

    std::string dump(int indent = 2) const;
    static JsonValue parse(const std::string& text); // кидає std::runtime_error

private:
    void dumpTo(std::string& out, int indent, int level) const;

    Type type_ = Type::Null;
    bool bool_ = false;
    double number_ = 0;
    std::string string_;
    std::vector<JsonValue> array_;
    std::vector<std::pair<std::string, JsonValue>> object_;
};
