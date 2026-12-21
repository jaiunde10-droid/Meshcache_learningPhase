#ifndef NETWORK_UTILS_HPP
#define NETWORK_UTILS_HPP

#include <cstddef>
#include <sys/types.h>

bool sendAll(int socketFd, const char* data, std::size_t length);

bool recvAll(int socketFd, char* buffer, std::size_t length);

bool setSocketTimeout(int socketFd, int seconds);

#endif