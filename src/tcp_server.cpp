
#include "socket.hpp"
#include "network_utils.hpp"
#include "file_transfer.hpp"
#include "content_store.hpp"

#include <iostream>
#include <stdexcept>
#include <string>
#include <thread>
#include <functional>

#include <sys/socket.h>
#include <netinet/in.h>
#include "thread_pool.hpp"

#include <csignal>
#include <cerrno>
#include <cstring>

void handleClient(int clientFd, ContentStore& store) {

    Socket clientSocket(clientFd);

    // this ensures every accepted client connection gets a 10-second send and receive timeout.
    if (!setSocketTimeout(clientSocket.get(), 10)) {
    std::cerr << "Could not set socket timeout\n";
    return;
    }   

    try {

        std::cout << "Peer connected!\n";

        // Receive the requested hash
        char hashBuffer[64];

        if (!recvAll(
                clientSocket.get(),
                hashBuffer,
                sizeof(hashBuffer)
            )) {

            throw std::runtime_error("Could not receive requested hash");
        }

        std::string requestedHash(hashBuffer, sizeof(hashBuffer));

        std::cout << "Requested hash: " << requestedHash << "\n";

        // Check whether the file exists
        char status = store.hasFile(requestedHash) ? 1 : 0;

        if (!sendAll(clientSocket.get(), &status, sizeof(status))) {
            throw std::runtime_error("Could not send response status");
        }

        if (status == 0) {
            std::cout << "Requested file not found.\n";
            return;
        }

        std::cout << "File found. Sending content...\n";

        std::string filePath = store.getObjectPath(requestedHash);

        if (!sendFile(clientSocket.get(), filePath)) {
            throw std::runtime_error("File transfer failed");
        }

        std::cout << "File sent successfully.\n";

    }
    catch (const std::exception& e) {
        std::cerr << "Client error: " << e.what() << "\n";
    }
}

volatile std::sig_atomic_t serverRunning = 1;

void handleSignal(int signal) {
    serverRunning = 0;
}

int main(int argc, char* argv[]) {

    if (argc != 2) {
        std::cout << "Usage: ./tcp_server <cache_directory>\n";
        return 1;
    }

    try {

        ContentStore store(argv[1]);

        ThreadPool pool(4, 20);

        struct sigaction signalAction{};

        signalAction.sa_handler = handleSignal;
        sigemptyset(&signalAction.sa_mask);
        signalAction.sa_flags = 0;

        if (sigaction(SIGINT, &signalAction, nullptr) == -1) {
            throw std::runtime_error("Could not register signal handler");
        }

        Socket serverSocket(socket(AF_INET, SOCK_STREAM, 0));

        if (serverSocket.get() == -1) {
            throw std::runtime_error("Socket creation failed");
        }

        int option = 1;

        if (setsockopt(
                serverSocket.get(),
                SOL_SOCKET,
                SO_REUSEADDR,
                &option,
                sizeof(option)
            ) == -1) {

            throw std::runtime_error("setsockopt failed");
        }

        sockaddr_in serverAddress{};

        serverAddress.sin_family = AF_INET;
        serverAddress.sin_port = htons(5001);
        serverAddress.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

        if (bind(
                serverSocket.get(),
                (struct sockaddr*)&serverAddress,
                sizeof(serverAddress)
            ) == -1) {

            throw std::runtime_error("Bind failed");
        }

        if (listen(serverSocket.get(), 10) == -1) {
            throw std::runtime_error("Listen failed");
        }

        std::cout << "Peer A listening on port 5001...\n";

       while (serverRunning) {

            int clientFd = accept(
                serverSocket.get(),
                nullptr,
                nullptr
            );

            if (clientFd == -1) {

                if (errno == EINTR) {
                    continue;
                }

                std::cerr << "Accept failed: "
                        << strerror(errno) << "\n";

                break;
            }

            try {

                bool queued = pool.enqueue([clientFd, &store]() {
                    handleClient(clientFd, store);
                });

                if (!queued) {

                    std::cerr << "Server busy. Rejecting client.\n";

                    Socket clientSocket(clientFd);
                }

            }
            catch (const std::exception& e) {

                // If the task could not be queued, close the socket
                Socket clientSocket(clientFd);

                std::cerr << "Could not queue client: "
                        << e.what() << "\n";
            }
        }

std::cout << "\nServer shutting down...\n";
    }
    catch (const std::exception& e) {
        std::cerr << "Server error: " << e.what() << "\n";
        return 1;
    }

    return 0;
}
