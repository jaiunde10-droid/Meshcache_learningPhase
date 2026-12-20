
#include "socket.hpp"
#include "network_utils.hpp"

#include <iostream>
#include <cstring>
#include <cstdint>

#include <sys/socket.h>
#include <arpa/inet.h>

int main() {

    // Create client socket
    Socket clientSocket(socket(AF_INET, SOCK_STREAM, 0));

    if (clientSocket.get() == -1) {
        std::cerr << "Socket creation failed\n";
        return 1;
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

        std::cerr << "Invalid server address\n";
        return 1;
    }

    // Connect to server
    if (connect(
            clientSocket.get(),
            (struct sockaddr*)&serverAddress,
            sizeof(serverAddress)
        ) == -1) {

        std::cerr << "Connection failed\n";
        return 1;
    }

    std::cout << "Connected to server!\n";

    // Send message
    const char* message = "Hello from client!";

    std::uint32_t messageLength =
        static_cast<std::uint32_t>(std::strlen(message));

    std::uint32_t networkLength = htonl(messageLength);

    if (!sendAll(
            clientSocket.get(),
            reinterpret_cast<const char*>(&networkLength),
            sizeof(networkLength)
        )) {

        std::cerr << "Could not send message length\n";
        return 1;
    }

    if (!sendAll(
            clientSocket.get(),
            message,
            messageLength
        )) {

        std::cerr << "Could not send message\n";
        return 1;
    }

    // Receive response length
    std::uint32_t responseLength = 0;

    if (!recvAll(
            clientSocket.get(),
            reinterpret_cast<char*>(&responseLength),
            sizeof(responseLength)
        )) {

        std::cerr << "Could not receive response length\n";
        return 1;
    }

    responseLength = ntohl(responseLength);

    if (responseLength > 1024 * 1024) {
        std::cerr << "Response too large\n";
        return 1;
    }

    // Receive response
    char buffer[1024 * 1024];

    if (!recvAll(
            clientSocket.get(),
            buffer,
            responseLength
        )) {

        std::cerr << "Could not receive complete response\n";
        return 1;
    }

    std::cout << "Server says: ";
    std::cout.write(buffer, responseLength);
    std::cout << "\n";

    return 0;
}
