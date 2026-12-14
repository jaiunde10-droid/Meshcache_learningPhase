
#include "hash.hpp"

#include <iostream>
#include <exception>

int main(int argc, char* argv[]) {

    if (argc != 2) {
        std::cout << "Usage: ./meshcache <file_path>\n";
        return 1;
    }

    try {
        std::string hash = calculateFileHash(argv[1]);

        std::cout << "File: " << argv[1] << "\n";
        std::cout << "SHA-256: " << hash << "\n";
    }
    catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }

    return 0;
}
