
#include "network_utils.hpp"

#include <sys/socket.h>
#include <cerrno>

#include <sys/time.h>

bool sendAll(int socketFd, const char* data, std::size_t length) {

    std::size_t totalSent = 0;

    while (totalSent < length) {

        ssize_t bytesSent = send(
            socketFd,
            data + totalSent,
            length - totalSent,
            MSG_NOSIGNAL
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


bool setSocketTimeout(int socketFd, int seconds) {

    if (seconds <= 0) {
        return false;
    }

    timeval timeout{};

    timeout.tv_sec = seconds;
    timeout.tv_usec = 0;

    // Set receive timeout
    if (setsockopt(
            socketFd,
            SOL_SOCKET,
            SO_RCVTIMEO,
            &timeout,
            sizeof(timeout)
        ) == -1) {

        return false;
    }

    // Set send timeout
    if (setsockopt(
            socketFd,
            SOL_SOCKET,
            SO_SNDTIMEO,
            &timeout,
            sizeof(timeout)
        ) == -1) {

        return false;
    }

    return true;
}

