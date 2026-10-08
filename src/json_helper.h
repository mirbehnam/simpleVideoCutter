#pragma once
#include <string>
#include <vector>
#include <sstream>
#include <iomanip>

namespace JsonHelper {
    inline std::string escape(const std::string& s) {
        std::ostringstream o;
        for (auto c = s.cbegin(); c != s.cend(); ++c) {
            switch (*c) {
            case '"': o << "\\\""; break;
            case '\\': o << "\\\\"; break;
            case '\b': o << "\\b"; break;
            case '\f': o << "\\f"; break;
            case '\n': o << "\\n"; break;
            case '\r': o << "\\r"; break;
            case '\t': o << "\\t"; break;
            default:
                if ('\x00' <= *c && *c <= '\x1f') {
                    o << "\\u" << std::hex << std::setw(4) << std::setfill('0') << static_cast<int>(*c);
                } else {
                    o << *c;
                }
            }
        }
        return o.str();
    }

    // Basic extraction of string property: "key":"value"
    inline std::string getString(const std::string& json, const std::string& key) {
        std::string search = "\"" + key + "\"";
        size_t pos = json.find(search);
        if (pos == std::string::npos) return "";
        pos = json.find(':', pos);
        if (pos == std::string::npos) return "";
        pos = json.find('"', pos);
        if (pos == std::string::npos) return "";
        size_t end = json.find('"', pos + 1);
        if (end == std::string::npos) return "";
        return json.substr(pos + 1, end - pos - 1);
    }

    // Basic extraction of double property: "key":123.45
    inline double getDouble(const std::string& json, const std::string& key, double defaultVal = 0.0) {
        std::string search = "\"" + key + "\"";
        size_t pos = json.find(search);
        if (pos == std::string::npos) return defaultVal;
        pos = json.find(':', pos);
        if (pos == std::string::npos) return defaultVal;
        size_t start = json.find_first_of("0123456789.-", pos);
        if (start == std::string::npos) return defaultVal;
        size_t end = json.find_first_not_of("0123456789.-", start);
        std::string valStr = (end == std::string::npos) ? json.substr(start) : json.substr(start, end - start);
        try {
            return std::stod(valStr);
        } catch (...) {
            return defaultVal;
        }
    }
}
