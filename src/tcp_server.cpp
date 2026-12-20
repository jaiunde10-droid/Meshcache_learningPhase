
#include "socket.hpp"
#include "file_transfer.hpp"

#include <iostream>
#include <exception>

#include <sys/socket.h>
#include <netinet/in.h>

int main(int argc, char* argv[]) {

    if (argc != 2) {
        std::cout << "Usage: ./tcp_server <file_path>\n";
        return 1;
    }

    try {

        Socket serverSocket(socket(AF_INET, SOCK_STREAM, 0));

        if (serverSocket.get() == -1) {
            throw std::runtime_error("Socket creation failed");
        }

        int option = 1;

        setsockopt(
            serverSocket.get(),
            SOL_SOCKET,
            SO_REUSEADDR,
            &option,
            sizeof(option)
        );

        sockaddr_in serverAddress{};

        serverAddress.sin_family = AF_INET;
        serverAddress.sin_port = htons(5001);
        serverAddress.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

        if (bind(
                serverSocket.get(),
                (struct sockaddr*)&serverAddress,
                sizeof(serverAddress)
            ) == -1) {

            throw std::runtime_error("Bind failed");
        }

        if (listen(serverSocket.get(), 5) == -1) {
            throw std::runtime_error("Listen failed");
        }

        std::cout << "Server listening on port 5001...\n";

        int acceptedFd = accept(
            serverSocket.get(),
            nullptr,
            nullptr
        );

        if (acceptedFd == -1) {
            throw std::runtime_error("Accept failed");
        }

        Socket clientSocket(acceptedFd);

        std::cout << "Client connected!\n";

        if (!sendFile(clientSocket.get(), argv[1])) {
            throw std::runtime_error("File transfer failed");
        }

    }
    catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }

    return 0;
}
