#include "ftp_client.h"
#include "utils.h"
#include <fstream>
#include <filesystem>
#include <stdexcept>
#include <system_error>

namespace fs = std::filesystem;

void FtpClient::send_command(const std::string& command) {
    std::string tmp = command + CRLF;
    asio::write(control_connection, asio::buffer(tmp));
}

bool FtpClient::recv_reply(const std::string& expectedCode) {
    size_t len = control_connection.read_some(asio::buffer(recv_buf));
    recv_buf[len] = '\0';

    return strncmp(recv_buf.data(), expectedCode.c_str(), expectedCode.length()) == 0;
}

asio::ip::tcp::endpoint 
FtpClient::parse_ipv4_endpoint() {
    char* start = recv_buf.data();
    size_t len = 0;

    while (*start != '(') {
        ++start;
    }

    ++start;

    char* end = start;
    while (*end != ')') {
        ++end;
        ++len;
    }

    std::string tmp{ start, len };

    // ftp reply contains ip and port, just concatenated with comma. 
    std::vector<std::string> vec = string_split_to_vec(tmp, ",");
    if (vec.size() != 6) {
        throw std::runtime_error{ "parse ipv4 endpoint failed, invalid endpoint format" };
    }

    std::string ip = vec[0] + "." + vec[1] + "." + vec[2] + "." + vec[3];
    int port = 256 * std::stoi(vec[4]) + std::stoi(vec[5]);

    asio::ip::tcp::endpoint ep;
    ep.address(asio::ip::make_address(ip));
    ep.port(port);

    return ep;
}

bool FtpClient::open(const asio::ip::tcp::endpoint& ep) {
    control_connection.connect(ep);
    return recv_reply("220");
}

bool FtpClient::send_command_user(const std::string& user) {
    send_command("USER " + user);
    return recv_reply("331");
}

bool FtpClient::send_command_pass(const std::string& password) {
    send_command("PASS " + password);
    return recv_reply("230");
}

bool FtpClient::send_command_quit() {
    send_command("QUIT");
    return recv_reply("221");
}

bool FtpClient::send_command_pwd() {
    send_command("PWD");
    return recv_reply("257");
}

bool FtpClient::send_command_cdup() {
    send_command("CDUP");
    return recv_reply("250");
}

bool FtpClient::send_command_cwd(const std::string& path) {
    send_command("CWD " + path);
    return recv_reply("250");
}

bool FtpClient::send_command_type(const std::string& type) {
    send_command("TYPE " + type);
    return recv_reply("220");
}

bool FtpClient::send_command_pasv(asio::ip::tcp::endpoint& ep) {
    send_command("PASV");

    if (!recv_reply("227")) {
        return false;
    }
    else {
        ep = parse_ipv4_endpoint();
        return true;
    }
}

bool FtpClient::send_command_mkd(const std::string& path) {
    send_command("MKD " + path);
    return recv_reply("257");
}

bool FtpClient::send_command_list(const std::string& path, const asio::ip::tcp::endpoint& ep, ftp_client_list_callback callback) {
    // the socket connection must be established before sending LIST command.
    asio::ip::tcp::socket data_connection{ ioc };
    data_connection.connect(ep);

    send_command("LIST " + path);
    if (!recv_reply("150")) {
        return false;
    }

    // receive data, until the connection closed.
    asio::error_code ec;
    while (true) {
        size_t len = data_connection.read_some(asio::buffer(recv_buf), ec);

        if (len > 0) {
            callback(recv_buf.data(), len);
        }

        if (ec) {
            if (ec == asio::error::eof) {
                break;
            }
            else {
                throw std::system_error{ ec, "command list failed, bad read" };
            }
        }
    }

    return recv_reply("226");
}

bool FtpClient::send_command_stor(const asio::ip::tcp::endpoint& ep, const std::string& path) {
    // first establish data connection.
    asio::ip::tcp::socket data_connection{ ioc };
    data_connection.connect(ep);
    
    send_command("STOR " + path);
    if (!recv_reply("150")) {
        return false;
    }
    
    // open local file to read the data.
    std::ifstream in{ path, std::ios::binary };
    if (!in.is_open()) {
        throw std::runtime_error{ "command stor failed, cannot open file: " + path };
    }

    // send the file data.
    size_t fileSize = fs::file_size(path);
    std::array<char, 65536> buf{};

    while (fileSize > 0) {
        size_t needLen = fileSize > buf.size() ? buf.size() : fileSize;
        in.read(buf.data(), needLen);

        if (!in) {
            throw std::runtime_error{ "command stor failed, bad read: " + path };
        }

        size_t readLen = in.gcount();
        asio::write(data_connection, asio::buffer(buf, readLen));

        fileSize -= readLen;
    }

    data_connection.close();
    return recv_reply("226");
}

bool FtpClient::send_command_retr(const asio::ip::tcp::endpoint& ep, const std::string& remote_path, const std::string& local_path) {
    // first establish connection.
    asio::ip::tcp::socket data_connection{ ioc };
    data_connection.connect(ep);

    send_command("RETR " + remote_path);
    if (!recv_reply("150")) {
        return false;
    }

    // open file to save the data.
    std::ofstream out{ local_path, std::ios::binary };
    if (!out.is_open()) {
        throw std::runtime_error{ "command retr failed, cannot open file to write: " + local_path };
    }

    std::array<char, 65536> buf{};
    asio::error_code ec;

    while (true) {
        size_t len = data_connection.read_some(asio::buffer(buf), ec);

        if (len > 0) {
            out.write(buf.data(), len);
        }

        if (ec) {
            if (ec == asio::error::eof) {
                break;
            }
            else {
                throw std::system_error{ ec, "command retr failed, bad read" };
            }
        }
    }

    out.close();
    data_connection.close();
    return recv_reply("226");
}