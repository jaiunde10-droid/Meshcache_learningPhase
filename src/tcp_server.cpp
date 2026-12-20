
#include <iostream>
#include <cstring>

#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>

int main() {

    // Create a TCP socket
    int serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (serverSocket == -1) {
        std::cerr << "Socket creation failed\n";
        return 1;
    }

    // Allow reuse of the server port after restarting
    int option = 1;
    setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR,
               &option, sizeof(option));

    // Set up server address
    sockaddr_in serverAddress{};

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(5001);
    serverAddress.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    // Bind socket to address and port
    if (bind(serverSocket,
             (struct sockaddr*)&serverAddress,
             sizeof(serverAddress)) == -1) {

        std::cerr << "Bind failed\n";
        close(serverSocket);
        return 1;
    }

    // Start listening
    if (listen(serverSocket, 5) == -1) {
        std::cerr << "Listen failed\n";
        close(serverSocket);
        return 1;
    }

    std::cout << "Server listening on port 5001...\n";

    // Accept a client connection
    int clientSocket = accept(serverSocket, nullptr, nullptr);

    if (clientSocket == -1) {
        std::cerr << "Accept failed\n";
        close(serverSocket);
        return 1;
    }

    std::cout << "Client connected!\n";

    // Receive message
    char buffer[1024] = {};

    ssize_t bytesReceived = recv(
        clientSocket,
        buffer,
        sizeof(buffer) - 1,
        0
    );

    if (bytesReceived > 0) {
        std::cout << "Client says: " << buffer << "\n";

        const char* response = "Hello from server!";

        send(clientSocket, response, strlen(response), 0);
    }

    else if (bytesReceived == 0) {
        std::cout << "Client disconnected\n";
    }

    else {
        std::cerr << "Receive failed\n";
    }

    // Close sockets
    close(clientSocket);
    close(serverSocket);

    return 0;
}
