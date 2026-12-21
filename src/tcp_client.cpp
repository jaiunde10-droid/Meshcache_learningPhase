
#include "socket.hpp"
#include "network_utils.hpp"
#include "file_transfer.hpp"
#include "content_store.hpp"
#include "hash.hpp"

#include <iostream>
#include <stdexcept>
#include <string>
#include <filesystem>

#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/in.h>

#include <vector>
#include <unistd.h>

// a function to create unique filenames for the temporary file.
std::string createTemporaryFile(const std::string& directory) {

    std::string templatePath =
        (std::filesystem::path(directory) / ".incoming-XXXXXX").string();

    std::vector<char> tempName(
        templatePath.begin(),
        templatePath.end()
    );

    tempName.push_back('\0');

    int fd = mkstemp(tempName.data());

    if (fd == -1) {
        throw std::runtime_error("Could not create temporary file");
    }

    if (close(fd) == -1) {
        std::filesystem::remove(tempName.data());
        throw std::runtime_error("Could not close temporary file");
    }

    return std::string(tempName.data());
}

int main(int argc, char* argv[]) {

    if (argc != 3) {
        std::cout << "Usage: ./tcp_client <hash> <cache_directory>\n";
        return 1;
    }

    std::string expectedHash = argv[1];
    std::string cacheDirectory = argv[2];

    try {

        if (expectedHash.length() != 64) {
            throw std::runtime_error("Invalid SHA-256 hash length");
        }

        ContentStore store(cacheDirectory);

        // First check the local cache
        if (store.hasFile(expectedHash)) {
            std::cout << "File already exists in local cache.\n";
            return 0;
        }

        // Create client socket
        Socket clientSocket(socket(AF_INET, SOCK_STREAM, 0));

        if (clientSocket.get() == -1) {
            throw std::runtime_error("Socket creation failed");
        }

        // Set up server address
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

        // Connect to Peer A
        if (connect(
                clientSocket.get(),
                (struct sockaddr*)&serverAddress,
                sizeof(serverAddress)
            ) == -1) {

            throw std::runtime_error("Connection failed");
        }

        if (!setSocketTimeout(clientSocket.get(), 10)) {
            throw std::runtime_error("Could not set socket timeout");
        }

        std::cout << "Connected to Peer A.\n";

        // Send requested hash
        if (!sendAll(
                clientSocket.get(),
                expectedHash.data(),
                expectedHash.size()
            )) {

            throw std::runtime_error("Could not send requested hash");
        }

        // Receive server status
        char status = 0;

        if (!recvAll(
                clientSocket.get(),
                &status,
                sizeof(status)
            )) {

            throw std::runtime_error("Could not receive server status");
        }

        if (status == 0) {
            throw std::runtime_error("Requested file not found on Peer A");
        }

        if (status != 1) {
            throw std::runtime_error("Invalid server response");
        }

        std::cout << "File found on Peer A. Downloading...\n";

        // Receive into a temporary file
        std::string tempPath = createTemporaryFile(cacheDirectory);

        if (!receiveFile(
                clientSocket.get(),
                tempPath
            )) {

            throw std::runtime_error("File reception failed");
        }

        // Verify received content
        std::string actualHash =
            calculateFileHash(tempPath);

        std::cout << "Expected hash: " << expectedHash << "\n";
        std::cout << "Received hash: " << actualHash << "\n";

        if (actualHash != expectedHash) {
            std::filesystem::remove(tempPath);
            throw std::runtime_error("Hash verification failed");
        }

        std::cout << "File integrity verified!\n";

        // Store verified content in local cache
        std::string storedHash = store.storeFile(tempPath);

        std::filesystem::remove(tempPath);

        std::cout << "File stored in local cache.\n";
        std::cout << "Stored hash: " << storedHash << "\n";

    }
    catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }

    return 0;
}
