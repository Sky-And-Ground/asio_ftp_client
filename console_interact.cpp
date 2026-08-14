#include "console_interact.h"
#include "ftp_client.h"
#include <iostream>
#include <filesystem>
#include <string>

namespace fs = std::filesystem;

class CLI {
private:
    FtpClient client;
    asio::ip::tcp::endpoint ep;
    bool running = true;
private:
    void handle_list() {
        asio::ip::tcp::endpoint ep;

        if (!client.send_command_pasv(ep)) {
            std::cerr << "enter pasv mode failed, server reply: " << client.get_last_reply() << "\n\n";
            return;
        }

        bool success = client.send_command_list("", ep, [](const char* str, size_t len) {
            std::cout.write(str, len);
        });

        if (!success) {
            std::cerr << "send command list failed, server reply: " << client.get_last_reply() << "\n\n";
            return;
        }

        std::cout << "\n";
    }

    void handle_change_dir() {
        std::string input;

        std::cout << "dir: ";
        std::getline(std::cin, input);

        if (!client.send_command_cwd(input)) {
            std::cerr << "send command cwd failed, server reply: " << client.get_last_reply() << "\n\n";
            return;
        }

        std::cout << "success\n\n";
    }

    void handle_print_current_dir() {
        if (!client.send_command_pwd()) {
            std::cerr << "send command pwd failed, server reply: " << client.get_last_reply() << "\n\n";
            return;
        }

        const char* ptr = client.get_last_reply();

        while (*ptr != ' ') {
            ++ptr;
        }

        ++ptr;
        std::cout << ptr << "\n";
    }

    void handle_upload_file() {
        std::string input;

        std::cout << "file path: ";
        std::getline(std::cin, input);

        if (!fs::is_regular_file(input)) {
            std::cerr << "provided path is not a valid file, do nothing\n\n";
            return;
        }

        asio::ip::tcp::endpoint ep;
        if (!client.send_command_pasv(ep)) {
            std::cerr << "enter pasv mode failed, server reply: " << client.get_last_reply() << "\n\n";
            return;
        }

        if (!client.send_command_stor(ep, input)) {
            std::cerr << "send command stor failed, server reply: " << client.get_last_reply() << "\n\n";
            return;
        }

        std::cout << "success\n\n";
    }

    void handle_download_file() {
        std::string local_path;
        std::string remote_path;

        std::cout << "remote file name: ";
        std::getline(std::cin, remote_path);

        std::cout << "saved as: ";
        std::getline(std::cin, local_path);

        if (fs::exists(local_path)) {
            std::cerr << "local path: " << local_path << " is already exists, please change another name\n\n";
            return;
        }

        asio::ip::tcp::endpoint ep;
        if (!client.send_command_pasv(ep)) {
            std::cerr << "enter pasv mode failed, server reply: " << client.get_last_reply() << "\n\n";
            return;
        }

        if (!client.send_command_retr(ep, remote_path, local_path)) {
            std::cerr << "send command retr failed, server reply: " << client.get_last_reply() << "\n\n";
            return;
        }

        std::cout << "success\n\n";
    }

    void handle_quit() {
        client.send_command_quit();
    }

    void handle_command(const std::string& command) {
        if (command == "list") {
            handle_list();
        }
        else if (command == "cwd") {
            handle_change_dir();
        }
        else if (command == "pwd") {
            handle_print_current_dir();
        }
        else if (command == "put") {
            handle_upload_file();
        }
        else if (command == "get") {
            handle_download_file();
        }
        else if (command == "quit") {
            handle_quit();
            std::cout << "Bye.\n\n";

            running = false;
        }
        else {
            std::cerr << "unknown command!\n\n";
        }
    }
public:
    CLI(const char* ip, asio::ip::port_type port) 
        : ep{ asio::ip::make_address(ip), port } 
    {}

    void run() {
        if (!client.open(ep)) {
            std::cerr << client.get_last_reply() << "\n";
            return;
        }

        std::string input;

        std::cout << "username: ";
        std::getline(std::cin, input);

        if (!client.send_command_user(input)) {
            std::cerr << "send command user failed, server reply: " << client.get_last_reply() << "\n";
            return;
        }

        std::cout << "passwd: ";
        std::getline(std::cin, input);

        if (!client.send_command_pass(input)) {
            std::cerr << "send command pass failed, server reply: " << client.get_last_reply() << "\n";
            return;
        }

        std::cout << "\nlogin success\n\n";

        while (running) {
            std::cout << "> ";
            std::getline(std::cin, input);

            try {
                handle_command(input);
            }
            catch(const std::system_error& e) {
                std::cerr << "unexpected system error, " << e.code().value() << ", " << e.code().message() << "\n";
            }
            catch(const std::exception& e) {
                std::cerr << "unexpected error, " << e.what() << "\n";
            }
        }
    }
};

void ftp_client_run(const char* ip, asio::ip::port_type port) {
    CLI cli{ ip, port };
    cli.run();
}