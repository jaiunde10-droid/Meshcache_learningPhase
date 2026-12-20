
#include "socket.hpp"

#include <unistd.h>
#include <utility>

Socket::Socket(int socketFd) {
    fd = socketFd;
}

Socket::~Socket() {
    closeSocket();
}

Socket::Socket(Socket&& other) noexcept {
    fd = std::exchange(other.fd, -1);
}

Socket& Socket::operator=(Socket&& other) noexcept {

    if (this != &other) {
        closeSocket();
        fd = std::exchange(other.fd, -1);
    }

    return *this;
}

int Socket::get() const {
    return fd;
}

void Socket::closeSocket() {

    if (fd != -1) {
        close(fd);
        fd = -1;
    }
}
