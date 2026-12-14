
#include "hash.hpp"

#include <openssl/evp.h>

#include <fstream>
#include <iomanip>
#include <memory>
#include <sstream>
#include <stdexcept>

std::string calculateFileHash(const std::string& filePath) {

    // Open the file in binary mode
    std::ifstream file(filePath, std::ios::binary);

    if (!file.is_open()) {
        throw std::runtime_error("Could not open file: " + filePath);
    }

    // Create a context for the hashing operation
    std::unique_ptr<EVP_MD_CTX, decltype(&EVP_MD_CTX_free)>
        context(EVP_MD_CTX_new(), EVP_MD_CTX_free);

    if (!context) {
        throw std::runtime_error("Could not create hash context");
    }

    // Initialize SHA-256
    if (EVP_DigestInit_ex(context.get(), EVP_sha256(), nullptr) != 1) {
        throw std::runtime_error("Hash initialization failed");
    }

    // Read the file in chunks
    char buffer[8192];

    while (file.read(buffer, sizeof(buffer)) || file.gcount() > 0) {

        if (EVP_DigestUpdate(
                context.get(),
                buffer,
                static_cast<size_t>(file.gcount())) != 1) {

            throw std::runtime_error("Hash update failed");
        }
    }

    if (!file.eof()) {
        throw std::runtime_error("Error while reading file");
    }

    // Finalize the hash
    unsigned char hash[EVP_MAX_MD_SIZE];
    unsigned int hashLength = 0;

    if (EVP_DigestFinal_ex(context.get(), hash, &hashLength) != 1) {
        throw std::runtime_error("Hash finalization failed");
    }

    // Convert the hash into a hexadecimal string
    std::ostringstream result;

    for (unsigned int i = 0; i < hashLength; i++) {
        result << std::hex
               << std::setw(2)
               << std::setfill('0')
               << static_cast<int>(hash[i]);
    }

    return result.str();
}
