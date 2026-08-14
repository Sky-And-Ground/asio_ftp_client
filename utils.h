#ifndef __FTP_CLIENT_UTILS_H__
#define __FTP_CLIENT_UTILS_H__

#include <vector>
#include <string>

// split a string.
std::vector<std::string> string_split_to_vec(const std::string& str, const std::string& pattern);

// return the parsed port.
// if this is not a valid port, then return -1.
int parse_port(const char* param);

#endif