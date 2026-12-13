#ifndef JSON_HELPER_HPP
#define JSON_HELPER_HPP

#include <cctype>
#include <cstdio>
#include <map>
#include <sstream>
#include <string>

namespace JsonHelper {

inline std::string escape(const std::string& input) {
    std::ostringstream out;
    for (unsigned char c : input) {
        switch (c) {
            case '"':  out << "\\\""; break;
            case '\\': out << "\\\\"; break;
            case '\b': out << "\\b";  break;
            case '\f': out << "\\f";  break;
            case '\n': out << "\\n";  break;
            case '\r': out << "\\r";  break;
            case '\t': out << "\\t";  break;
            default:
                if (c < 0x20) {
                    char buf[8];
                    snprintf(buf, sizeof(buf), "\\u%04x", c);
                    out << buf;
                } else {
                    out << static_cast<char>(c);
                }
        }
    }
    return out.str();
}

inline std::string quote(const std::string& input) {
    return "\"" + escape(input) + "\"";
}

/**
 * Parses a flat JSON object body (e.g., {"bookID":101,"title":"Calculus"})
 * into a string key->value map, preserving escaped characters inside strings.
 */
inline std::map<std::string, std::string> parseObject(const std::string& json) {
    std::map<std::string, std::string> result;
    size_t i = 0;
    size_t n = json.size();

    auto skipWs = [&]() {
        while (i < n && std::isspace(static_cast<unsigned char>(json[i]))) {
            ++i;
        }
    };

    auto parseString = [&]() -> std::string {
        std::string s;
        if (i >= n || json[i] != '"') return s;
        ++i; // skip opening quote
        while (i < n) {
            char c = json[i++];
            if (c == '"') {
                return s;
            }
            if (c == '\\' && i < n) {
                char esc = json[i++];
                switch (esc) {
                    case '"':  s.push_back('"');  break;
                    case '\\': s.push_back('\\'); break;
                    case '/':  s.push_back('/');  break;
                    case 'b':  s.push_back('\b'); break;
                    case 'f':  s.push_back('\f'); break;
                    case 'n':  s.push_back('\n'); break;
                    case 'r':  s.push_back('\r'); break;
                    case 't':  s.push_back('\t'); break;
                    default:   s.push_back(esc);  break;
                }
            } else {
                s.push_back(c);
            }
        }
        return s;
    };

    skipWs();
    if (i < n && json[i] == '{') ++i;

    while (i < n) {
        skipWs();
        if (i >= n || json[i] == '}') break;
        if (json[i] == ',') {
            ++i;
            continue;
        }
        if (json[i] != '"') {
            ++i;
            continue;
        }

        std::string key = parseString();
        skipWs();
        if (i < n && json[i] == ':') ++i;
        skipWs();

        std::string val;
        if (i < n && json[i] == '"') {
            val = parseString();
        } else {
            size_t start = i;
            while (i < n && json[i] != ',' && json[i] != '}') {
                ++i;
            }
            val = json.substr(start, i - start);
            // Trim trailing whitespace
            while (!val.empty() && std::isspace(static_cast<unsigned char>(val.back()))) {
                val.pop_back();
            }
            if (val == "null") val.clear();
        }
        result[key] = val;
    }
    return result;
}

inline int toInt(const std::map<std::string, std::string>& m, const std::string& key, int fallback = 0) {
    auto it = m.find(key);
    if (it == m.end() || it->second.empty()) return fallback;
    try {
        return std::stoi(it->second);
    } catch (...) {
        return fallback;
    }
}

inline bool toBool(const std::map<std::string, std::string>& m, const std::string& key, bool fallback = true) {
    auto it = m.find(key);
    if (it == m.end() || it->second.empty()) return fallback;
    if (it->second == "true" || it->second == "1") return true;
    if (it->second == "false" || it->second == "0") return false;
    return fallback;
}

inline std::string toStr(const std::map<std::string, std::string>& m, const std::string& key, const std::string& fallback = "") {
    auto it = m.find(key);
    if (it == m.end()) return fallback;
    return it->second;
}

inline std::string urlDecode(const std::string& str) {
    std::string ret;
    for (size_t i = 0; i < str.length(); ++i) {
        if (str[i] == '%' && i + 2 < str.length()) {
            unsigned int val = 0;
            std::istringstream iss(str.substr(i + 1, 2));
            if (iss >> std::hex >> val) {
                ret.push_back(static_cast<char>(val));
                i += 2;
            } else {
                ret.push_back(str[i]);
            }
        } else if (str[i] == '+') {
            ret.push_back(' ');
        } else {
            ret.push_back(str[i]);
        }
    }
    return ret;
}

} // namespace JsonHelper

#endif // JSON_HELPER_HPP
