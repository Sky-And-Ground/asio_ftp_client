#include <iostream>
#include "console_interact.h"
#include "utils.h"
#include "asio.hpp"

int main(int argc, char* argv[]) {
    if (argc != 3) {
        std::cerr << "ftp client usage: " << argv[0] << " <ip> <port>\n";
        return -1;
    }

    int port = parse_port(argv[2]);
    if (port < 0) {
        std::cerr << "invalid port\n";
        return -1;
    }

    try {
        ftp_client_run(argv[1], (asio::ip::port_type)port);
    }
    catch(const std::system_error& e) {
        std::cerr << "unexpected system error, " << e.code().value() << ", " << e.code().message() << "\n";
    }
    catch(const std::exception& e) {
        std::cerr << "unexpected error, " << e.what() << "\n";
    }

    return 0;
}