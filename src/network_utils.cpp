
#include "network_utils.hpp"

#include <sys/socket.h>
#include <cerrno>

bool sendAll(int socketFd, const char* data, std::size_t length) {

    std::size_t totalSent = 0;

    while (totalSent < length) {

        ssize_t bytesSent = send(
            socketFd,
            data + totalSent,
            length - totalSent,
            0
        );

        if (bytesSent == -1) {

            if (errno == EINTR) {
                continue;
            }

            return false;
        }

        if (bytesSent == 0) {
            return false;
        }

        totalSent += static_cast<std::size_t>(bytesSent);
    }

    return true;
}

bool recvAll(int socketFd, char* buffer, std::size_t length) {

    std::size_t totalReceived = 0;

    while (totalReceived < length) {

        ssize_t bytesReceived = recv(
            socketFd,
            buffer + totalReceived,
            length - totalReceived,
            0
        );

        if (bytesReceived == -1) {

            if (errno == EINTR) {
                continue;
            }

            return false;
        }

        if (bytesReceived == 0) {
            return false;
        }

        totalReceived += static_cast<std::size_t>(bytesReceived);
    }

    return true;
}
