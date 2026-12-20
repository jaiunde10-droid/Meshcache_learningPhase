
#include "socket.hpp"
#include "file_transfer.hpp"
#include "hash.hpp"

#include <iostream>
#include <exception>
#include <filesystem>

#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/in.h>

int main(int argc, char* argv[]) {

    if (argc != 3) {
        std::cout << "Usage: ./tcp_client <expected_hash> <destination>\n";
        return 1;
    }

    try {

        std::string expectedHash = argv[1];
        std::string destinationPath = argv[2];

        Socket clientSocket(socket(AF_INET, SOCK_STREAM, 0));

        if (clientSocket.get() == -1) {
            throw std::runtime_error("Socket creation failed");
        }

        sockaddr_in serverAddress{};

        serverAddress.sin_family = AF_INET;
        serverAddress.sin_port = htons(5001);

        if (inet_pton(
                AF_INET,
                "127.0.0.1",
                &serverAddress.sin_addr
            ) != 1) {

            throw std::runtime_error("Invalid server address");
        }

        if (connect(
                clientSocket.get(),
                (struct sockaddr*)&serverAddress,
                sizeof(serverAddress)
            ) == -1) {

            throw std::runtime_error("Connection failed");
        }

        std::cout << "Connected to server!\n";

        if (!receiveFile(
                clientSocket.get(),
                destinationPath
            )) {

            throw std::runtime_error("File reception failed");
        }

        // Verify the received file
        std::string actualHash =
            calculateFileHash(destinationPath);

        std::cout << "Expected hash: " << expectedHash << "\n";
        std::cout << "Received hash: " << actualHash << "\n";

        if (actualHash == expectedHash) {
            std::cout << "File integrity verified!\n";
        }
        else {
            std::filesystem::remove(destinationPath);
            throw std::runtime_error("Hash verification failed");
        }

    }
    catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }

    return 0;
}
