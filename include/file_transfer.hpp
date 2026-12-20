
#ifndef FILE_TRANSFER_HPP
#define FILE_TRANSFER_HPP

#include <string>

bool sendFile(int socketFd, const std::string& filePath);

bool receiveFile(
    int socketFd,
    const std::string& destinationPath
);

#endif
