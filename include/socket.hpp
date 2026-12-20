
#ifndef SOCKET_HPP
#define SOCKET_HPP

class Socket {
private:
    int fd;

public:
    explicit Socket(int socketFd);

    ~Socket();

    Socket(const Socket&) = delete;
    Socket& operator=(const Socket&) = delete;

    Socket(Socket&& other) noexcept;
    Socket& operator=(Socket&& other) noexcept;

    int get() const;

    void closeSocket();
};

#endif
