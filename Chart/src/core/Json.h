// Minimal JSON value, writer and parser used by the native document format.
#pragma once

#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace ct::json {

class Value {
public:
    enum class Type { Null, Bool, Number, String, Array, Object };

    Value() = default;
    Value(std::nullptr_t) {}
    Value(bool b) : type_(Type::Bool), bool_(b) {}
    Value(int v) : type_(Type::Number), number_(v) {}
    Value(int64_t v) : type_(Type::Number), number_(double(v)) {}
    Value(double v) : type_(Type::Number), number_(v) {}
    Value(const char* s) : type_(Type::String), string_(s) {}
    Value(std::string s) : type_(Type::String), string_(std::move(s)) {}

    static Value array() { Value v; v.type_ = Type::Array; return v; }
    static Value object() { Value v; v.type_ = Type::Object; return v; }

    Type type() const { return type_; }
    bool isNull() const { return type_ == Type::Null; }
    bool isNumber() const { return type_ == Type::Number; }
    bool isString() const { return type_ == Type::String; }
    bool isArray() const { return type_ == Type::Array; }
    bool isObject() const { return type_ == Type::Object; }

    bool asBool(bool def = false) const { return type_ == Type::Bool ? bool_ : (type_ == Type::Number ? number_ != 0 : def); }
    double asNumber(double def = 0) const { return type_ == Type::Number ? number_ : (type_ == Type::Bool ? (bool_ ? 1 : 0) : def); }
    int32_t asInt(int32_t def = 0) const { return type_ == Type::Number ? int32_t(number_) : def; }
    const std::string& asString() const { static const std::string empty; return type_ == Type::String ? string_ : empty; }

    // Array access
    size_t size() const { return type_ == Type::Array ? array_.size() : (type_ == Type::Object ? object_.size() : 0); }
    const Value& operator[](size_t i) const { static const Value null; return (type_ == Type::Array && i < array_.size()) ? array_[i] : null; }
    void push(Value v) { if (type_ != Type::Array) { *this = array(); } array_.push_back(std::move(v)); }
    const std::vector<Value>& items() const { return array_; }

    // Object access
    const Value& operator[](const std::string& key) const {
        static const Value null;
        if (type_ != Type::Object) return null;
        auto it = object_.find(key);
        return it == object_.end() ? null : it->second;
    }
    bool has(const std::string& key) const { return type_ == Type::Object && object_.count(key) != 0; }
    void set(const std::string& key, Value v) { if (type_ != Type::Object) { *this = object(); } object_[key] = std::move(v); }
    const std::map<std::string, Value>& members() const { return object_; }

    std::string dump() const;
    static bool parse(const std::string& text, Value& out, std::string* error = nullptr);

private:
    void write(std::string& out) const;
    Type type_ = Type::Null;
    bool bool_ = false;
    double number_ = 0;
    std::string string_;
    std::vector<Value> array_;
    std::map<std::string, Value> object_;
};

std::string base64Encode(const std::vector<uint8_t>& data);
bool base64Decode(const std::string& text, std::vector<uint8_t>& out);

}  // namespace ct::json
