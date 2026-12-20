
#include <iostream>
#include <cstring>

#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>

int main() {

    // Create a TCP socket
    int clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (clientSocket == -1) {
        std::cerr << "Socket creation failed\n";
        return 1;
    }

    // Set up server address
    sockaddr_in serverAddress{};

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(5001);

    inet_pton(AF_INET, "127.0.0.1", &serverAddress.sin_addr);

    // Connect to server
    if (connect(clientSocket,
                (struct sockaddr*)&serverAddress,
                sizeof(serverAddress)) == -1) {

        std::cerr << "Connection failed\n";
        close(clientSocket);
        return 1;
    }

    std::cout << "Connected to server!\n";

    // Send message
    const char* message = "Hello from client!";

    send(clientSocket, message, strlen(message), 0);

    // Receive response
    char buffer[1024] = {};

    ssize_t bytesReceived = recv(
        clientSocket,
        buffer,
        sizeof(buffer) - 1,
        0
    );

    if (bytesReceived > 0) {
        std::cout << "Server says: " << buffer << "\n";
    }

    else if (bytesReceived == 0) {
        std::cout << "Server disconnected\n";
    }

    else {
        std::cerr << "Receive failed\n";
    }

    close(clientSocket);

    return 0;
}
