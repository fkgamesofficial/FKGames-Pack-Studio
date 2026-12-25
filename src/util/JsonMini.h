#pragma once

#include <cctype>
#include <stdexcept>
#include <string>
#include <string_view>

namespace fkgames {

/**
 * Minimal JSON validator/parser (no external deps).
 * Validates structure: objects, arrays, strings (escapes), numbers, true/false/null.
 * Does not build a DOM — only validates and can extract top-level string values by key.
 */
class JsonMini {
public:
    explicit JsonMini(std::string_view text) : s_(text), i_(0) {}

    /// Throws std::runtime_error if invalid.
    void parseValue() {
        skipWs();
        if (i_ >= s_.size()) throw std::runtime_error("unexpected end");
        const char c = s_[i_];
        if (c == '{') parseObject();
        else if (c == '[') parseArray();
        else if (c == '"') parseString();
        else if (c == '-' || std::isdigit(static_cast<unsigned char>(c))) parseNumber();
        else if (match("true") || match("false") || match("null")) { /* ok */ }
        else throw std::runtime_error(std::string("unexpected '") + c + "'");
        skipWs();
    }

    void parseDocument() {
        parseValue();
        skipWs();
        if (i_ != s_.size()) throw std::runtime_error("trailing data after JSON value");
    }

    static bool isValid(std::string_view text) {
        try {
            JsonMini(text).parseDocument();
            return true;
        } catch (...) {
            return false;
        }
    }

private:
    std::string_view s_;
    std::size_t i_{0};

    void skipWs() {
        while (i_ < s_.size() &&
               std::isspace(static_cast<unsigned char>(s_[i_])))
            ++i_;
    }

    bool match(std::string_view lit) {
        if (s_.substr(i_, lit.size()) == lit) {
            i_ += lit.size();
            return true;
        }
        return false;
    }

    void parseString() {
        if (s_[i_] != '"') throw std::runtime_error("string expected");
        ++i_;
        while (i_ < s_.size()) {
            char c = s_[i_++];
            if (c == '"') return;
            if (c == '\\') {
                if (i_ >= s_.size()) throw std::runtime_error("bad escape");
                char e = s_[i_++];
                if (e == '"' || e == '\\' || e == '/' || e == 'b' || e == 'f' ||
                    e == 'n' || e == 'r' || e == 't') {
                    continue;
                }
                if (e == 'u') {
                    for (int k = 0; k < 4; ++k) {
                        if (i_ >= s_.size() ||
                            !std::isxdigit(static_cast<unsigned char>(s_[i_++])))
                            throw std::runtime_error("bad unicode escape");
                    }
                    continue;
                }
                throw std::runtime_error("invalid escape");
            }
            if (static_cast<unsigned char>(c) < 0x20)
                throw std::runtime_error("unescaped control in string");
            // UTF-8 multi-byte sequences pass through (bytes >= 0x80)
        }
        throw std::runtime_error("unterminated string");
    }

    void parseNumber() {
        if (s_[i_] == '-') ++i_;
        if (i_ >= s_.size()) throw std::runtime_error("bad number");
        if (s_[i_] == '0') {
            ++i_;
        } else {
            if (!std::isdigit(static_cast<unsigned char>(s_[i_])))
                throw std::runtime_error("bad number");
            while (i_ < s_.size() && std::isdigit(static_cast<unsigned char>(s_[i_])))
                ++i_;
        }
        if (i_ < s_.size() && s_[i_] == '.') {
            ++i_;
            if (i_ >= s_.size() || !std::isdigit(static_cast<unsigned char>(s_[i_])))
                throw std::runtime_error("bad fraction");
            while (i_ < s_.size() && std::isdigit(static_cast<unsigned char>(s_[i_])))
                ++i_;
        }
        if (i_ < s_.size() && (s_[i_] == 'e' || s_[i_] == 'E')) {
            ++i_;
            if (i_ < s_.size() && (s_[i_] == '+' || s_[i_] == '-')) ++i_;
            if (i_ >= s_.size() || !std::isdigit(static_cast<unsigned char>(s_[i_])))
                throw std::runtime_error("bad exponent");
            while (i_ < s_.size() && std::isdigit(static_cast<unsigned char>(s_[i_])))
                ++i_;
        }
    }

    void parseArray() {
        if (s_[i_] != '[') throw std::runtime_error("array expected");
        ++i_;
        skipWs();
        if (i_ < s_.size() && s_[i_] == ']') {
            ++i_;
            return;
        }
        while (true) {
            parseValue();
            skipWs();
            if (i_ >= s_.size()) throw std::runtime_error("unterminated array");
            if (s_[i_] == ']') {
                ++i_;
                return;
            }
            if (s_[i_] != ',') throw std::runtime_error("array comma expected");
            ++i_;
            skipWs();
        }
    }

    void parseObject() {
        if (s_[i_] != '{') throw std::runtime_error("object expected");
        ++i_;
        skipWs();
        if (i_ < s_.size() && s_[i_] == '}') {
            ++i_;
            return;
        }
        while (true) {
            skipWs();
            if (i_ >= s_.size() || s_[i_] != '"')
                throw std::runtime_error("object key expected");
            parseString();
            skipWs();
            if (i_ >= s_.size() || s_[i_] != ':')
                throw std::runtime_error("colon expected");
            ++i_;
            parseValue();
            skipWs();
            if (i_ >= s_.size()) throw std::runtime_error("unterminated object");
            if (s_[i_] == '}') {
                ++i_;
                return;
            }
            if (s_[i_] != ',') throw std::runtime_error("object comma expected");
            ++i_;
        }
    }
};

} // namespace fkgames
