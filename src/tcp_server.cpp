
#include "socket.hpp"
#include "network_utils.hpp"

#include <iostream>
#include <cstring>
#include <cstdint>

#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

int main() {

    // Create the listening socket
    Socket serverSocket(socket(AF_INET, SOCK_STREAM, 0));

    if (serverSocket.get() == -1) {
        std::cerr << "Socket creation failed\n";
        return 1;
    }

    int option = 1;

    setsockopt(
        serverSocket.get(),
        SOL_SOCKET,
        SO_REUSEADDR,
        &option,
        sizeof(option)
    );

    // Set up server address
    sockaddr_in serverAddress{};

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(5001);
    serverAddress.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    // Bind
    if (bind(
            serverSocket.get(),
            (struct sockaddr*)&serverAddress,
            sizeof(serverAddress)
        ) == -1) {

        std::cerr << "Bind failed\n";
        return 1;
    }

    // Listen
    if (listen(serverSocket.get(), 5) == -1) {
        std::cerr << "Listen failed\n";
        return 1;
    }

    std::cout << "Server listening on port 5001...\n";

    // Accept a client
    int acceptedFd = accept(serverSocket.get(), nullptr, nullptr);

    if (acceptedFd == -1) {
        std::cerr << "Accept failed\n";
        return 1;
    }

    Socket clientSocket(acceptedFd);

    std::cout << "Client connected!\n";

    // Receive message length
    std::uint32_t messageLength = 0;

    if (!recvAll(
            clientSocket.get(),
            reinterpret_cast<char*>(&messageLength),
            sizeof(messageLength)
        )) {

        std::cerr << "Could not receive message length\n";
        return 1;
    }

    messageLength = ntohl(messageLength);

    // Limit message size
    if (messageLength > 1024 * 1024) {
        std::cerr << "Message too large\n";
        return 1;
    }

    // Receive message content
    char buffer[1024 * 1024];

    if (!recvAll(
            clientSocket.get(),
            buffer,
            messageLength
        )) {

        std::cerr << "Could not receive complete message\n";
        return 1;
    }

    std::cout << "Client says: ";

    std::cout.write(buffer, messageLength);
    std::cout << "\n";

    // Send response
    const char* response = "Hello from server!";
    std::uint32_t responseLength =
        static_cast<std::uint32_t>(std::strlen(response));

    std::uint32_t networkLength = htonl(responseLength);

    if (!sendAll(
            clientSocket.get(),
            reinterpret_cast<const char*>(&networkLength),
            sizeof(networkLength)
        )) {

        std::cerr << "Could not send response length\n";
        return 1;
    }

    if (!sendAll(
            clientSocket.get(),
            response,
            responseLength
        )) {

        std::cerr << "Could not send response\n";
        return 1;
    }

    std::cout << "Response sent successfully\n";

    return 0;
}
