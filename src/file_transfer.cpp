
#include "file_transfer.hpp"
#include "network_utils.hpp"

#include <fstream>
#include <iostream>
#include <cstdint>
#include <algorithm>
#include <array>
#include <filesystem>

bool sendFile(int socketFd, const std::string& filePath) {

    std::ifstream file(filePath, std::ios::binary);

    if (!file.is_open()) {
        std::cerr << "Could not open file\n";
        return false;
    }

    // Get the file size
    std::uint64_t fileSize =
        std::filesystem::file_size(filePath);

    // Convert file size into 8 bytes in network byte order
    std::array<char, 8> sizeBuffer{};

    for (int i = 7; i >= 0; i--) {
        sizeBuffer[i] = static_cast<char>(fileSize & 0xFF);
        fileSize >>= 8;
    }

    // Send the file size first
    if (!sendAll(socketFd, sizeBuffer.data(), sizeBuffer.size())) {
        return false;
    }

    // Send file contents in chunks
    char buffer[8192];

    while (file.read(buffer, sizeof(buffer)) || file.gcount() > 0) {

        std::streamsize bytesRead = file.gcount();

        if (!sendAll(
                socketFd,
                buffer,
                static_cast<std::size_t>(bytesRead)
            )) {

            std::cerr << "File transfer failed\n";
            return false;
        }
    }

    if (!file.eof()) {
        std::cerr << "Error reading file\n";
        return false;
    }

    std::cout << "File sent successfully\n";

    return true;
}


bool receiveFile(int socketFd, const std::string& destinationPath) {

    // Receive the 8-byte file size
    std::array<char, 8> sizeBuffer{};

    if (!recvAll(socketFd, sizeBuffer.data(), sizeBuffer.size())) {
        std::cerr << "Could not receive file size\n";
        return false;
    }

    // Convert size from network byte order

    std::uint64_t fileSize = 0;

    for (int i = 0; i < 8; i++) {
        fileSize = (fileSize << 8) |
                static_cast<unsigned char>(sizeBuffer[i]);
    }

    // checking for the file size.
    const std::uint64_t MAX_FILE_SIZE = 1024ULL * 1024 * 1024;

    if (fileSize > MAX_FILE_SIZE) {
        std::cerr << "File size exceeds the allowed limit\n";
        return false;
    }

    std::ofstream file(destinationPath, std::ios::binary);

    if (!file.is_open()) {
        std::cerr << "Could not create destination file\n";
        return false;
    }

    // Receive file contents in chunks
    char buffer[8192];

    std::uint64_t totalReceived = 0;

    while (totalReceived < fileSize) {

        std::size_t bytesToReceive = static_cast<std::size_t>(
            std::min<std::uint64_t>(
                sizeof(buffer),
                fileSize - totalReceived
            )
        );

        if (!recvAll(socketFd, buffer, bytesToReceive)) {
            std::cerr << "File transfer interrupted\n";
            file.close();
            std::filesystem::remove(destinationPath);
            return false;
        }

        file.write(
            buffer,
            static_cast<std::streamsize>(bytesToReceive)
        );

        if (!file) {
            std::cerr << "Error writing received file\n";
            file.close();
            std::filesystem::remove(destinationPath);
            return false;
        }

        totalReceived += bytesToReceive;
    }

    file.close();

    if (!file) {
        std::cerr << "Could not finish writing file\n";
        std::filesystem::remove(destinationPath);
        return false;
    }

    std::cout << "File received successfully\n";

    return true;
}
