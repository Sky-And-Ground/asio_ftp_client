#include "utils.h"
#include <cctype>

std::vector<std::string> string_split_to_vec(const std::string& str, const std::string& pattern) {
    std::vector<std::string> vec;

    if (pattern.empty()) {
        vec.emplace_back(str);
        return vec;
    }

    size_t start = 0;
    size_t end = str.find(pattern);

    while (end != std::string::npos) {
        if (end > start) {
            vec.emplace_back(std::string{ str.data() + start, end - start });
        }

        start = end + pattern.length();
        end = str.find(pattern, start);
    }

    if (start < str.length()) {
        vec.emplace_back(std::string{ str.data() + start });
    }

    return vec;
}

int parse_port(const char* param) {
    int result = 0;

    while (*param) {
        if (result > 65535) {
            return -1;
        }

        if (isdigit(*param)) {
            result = 10 * result + (*param - '0');
        }
        else {
            return -1;
        }

        ++param;
    }

    if (result > 65535) {
        return -1;
    }

    return result;
}