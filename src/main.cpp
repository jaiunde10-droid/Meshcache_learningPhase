
#include "content_store.hpp"

#include <iostream>
#include <exception>

int main(int argc, char* argv[]) {

    try {
        ContentStore store("cache");

        if (argc < 3) {
            std::cout << "Usage:\n";
            std::cout << "./meshcache store <file>\n";
            std::cout << "./meshcache check <hash>\n";
            std::cout << "./meshcache get <hash> <destination>\n";
            return 1;
        }

        std::string command = argv[1];

        if (command == "store") {
            std::string hash = store.storeFile(argv[2]);

            std::cout << "File stored successfully.\n";
            std::cout << "SHA-256: " << hash << "\n";
        }

        else if (command == "check") {
            std::string hash = argv[2];

            if (store.hasFile(hash)) {
                std::cout << "File exists in cache.\n";
            } else {
                std::cout << "File not found in cache.\n";
            }
        }

        else if (command == "get") {

            if (argc != 4) {
                std::cout << "Usage: ./meshcache get <hash> <destination>\n";
                return 1;
            }

            store.retrieveFile(argv[2], argv[3]);

            std::cout << "File retrieved successfully.\n";
        }

        else {
            std::cout << "Unknown command.\n";
            return 1;
        }
    }

    catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }

    return 0;
}
