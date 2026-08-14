#ifndef __FTP_CLIENT_H__
#define __FTP_CLIENT_H__

#include "asio.hpp"
#include <array>
#include <string>
#include <functional>

using ftp_client_list_callback = std::function<void(char* str, size_t len)>;

class FtpClient {
private:
    static constexpr const char* CRLF = "\r\n";

    asio::io_context ioc;
    asio::ip::tcp::socket control_connection;
    std::array<char, 1024> recv_buf;

    // send command to the control connection.
    void send_command(const std::string& command);
    bool recv_reply(const std::string& expectedCode);
    asio::ip::tcp::endpoint parse_ipv4_endpoint();
public:
    FtpClient() 
        : ioc{}, control_connection{ ioc }, recv_buf{} 
    {}

    bool open(const asio::ip::tcp::endpoint& ep);

    // login with user.
    bool send_command_user(const std::string& user);

    // login with password.
    bool send_command_pass(const std::string& password);

    // quit.
    bool send_command_quit();

    // current dir.
    bool send_command_pwd();

    // change dir to the parent.
    bool send_command_cdup();

    // change dir.
    bool send_command_cwd(const std::string& path);

    // I or A, which means binary mode or ascii mode respectively.
    bool send_command_type(const std::string& type);

    // pasv mode.
    // if success, the ip address in the reply string will be parsed and set into the ep.
    bool send_command_pasv(asio::ip::tcp::endpoint& ep);

    // make dir.
    bool send_command_mkd(const std::string& path);

    // list.
    bool send_command_list(const std::string& path, const asio::ip::tcp::endpoint& ep, ftp_client_list_callback callback);

    // stor.
    bool send_command_stor(const asio::ip::tcp::endpoint& ep, const std::string& path);

    // retr.
    bool send_command_retr(const asio::ip::tcp::endpoint& ep, const std::string& remote_path, const std::string& local_path);

    const char* get_last_reply() {
        return recv_buf.data();
    }
};

#endif