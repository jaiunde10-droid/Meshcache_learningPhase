
#include "socket.hpp"
#include "network_utils.hpp"
#include "file_transfer.hpp"
#include "content_store.hpp"

#include <iostream>
#include <stdexcept>
#include <string>

#include <sys/socket.h>
#include <netinet/in.h>

int main(int argc, char* argv[]) {

    if (argc != 2) {
        std::cout << "Usage: ./tcp_server <cache_directory>\n";
        return 1;
    }

    try {

        ContentStore store(argv[1]);

        // Create server socket
        Socket serverSocket(socket(AF_INET, SOCK_STREAM, 0));

        if (serverSocket.get() == -1) {
            throw std::runtime_error("Socket creation failed");
        }

        int option = 1;

        if (setsockopt(
                serverSocket.get(),
                SOL_SOCKET,
                SO_REUSEADDR,
                &option,
                sizeof(option)
            ) == -1) {

            throw std::runtime_error("setsockopt failed");
        }

        // Set up server address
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

        std::cout << "Peer A listening on port 5001...\n";

        // Accept one client
        int acceptedFd = accept(
            serverSocket.get(),
            nullptr,
            nullptr
        );

        if (acceptedFd == -1) {
            throw std::runtime_error("Accept failed");
        }

        Socket clientSocket(acceptedFd);

        std::cout << "Peer connected!\n";

        // Receive the requested hash
        char hashBuffer[64];

        if (!recvAll(
                clientSocket.get(),
                hashBuffer,
                sizeof(hashBuffer)
            )) {

            throw std::runtime_error("Could not receive requested hash");
        }

        std::string requestedHash(hashBuffer, sizeof(hashBuffer));

        std::cout << "Requested hash: " << requestedHash << "\n";

        // Check whether the file exists
        char status = store.hasFile(requestedHash) ? 1 : 0;

        if (!sendAll(clientSocket.get(), &status, sizeof(status))) {
            throw std::runtime_error("Could not send response status");
        }

        if (status == 0) {
            std::cout << "Requested file not found.\n";
        }
        else {

            std::cout << "File found. Sending content...\n";

            std::string filePath = store.getObjectPath(requestedHash);

            if (!sendFile(clientSocket.get(), filePath)) {
                throw std::runtime_error("File transfer failed");
            }

            std::cout << "File sent successfully.\n";
        }

    }
    catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }

    return 0;
}
