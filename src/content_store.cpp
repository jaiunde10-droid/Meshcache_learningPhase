
#include "content_store.hpp"
#include "hash.hpp"

#include <filesystem>
#include <stdexcept>

namespace fs = std::filesystem;

ContentStore::ContentStore(const std::string& path) {

    storagePath = path;

    if (!fs::exists(storagePath)) {
        fs::create_directories(storagePath);
    }

    if (!fs::is_directory(storagePath)) {
        throw std::runtime_error("Storage path is not a directory");
    }
}

std::string ContentStore::storeFile(const std::string& filePath) {

    // Calculate the hash of the original file
    std::string hash = calculateFileHash(filePath);

    // Use the hash as the filename
    fs::path destination = fs::path(storagePath) / hash;

    // Avoid storing duplicate content
    if (fs::exists(destination)) {
        return hash;
    }

    // Copy the file into the cache
    fs::copy_file(filePath, destination);

    return hash;
}

bool ContentStore::hasFile(const std::string& hash) const {

    // A SHA-256 hash must contain 64 hexadecimal characters
    if (hash.length() != 64) {
        return false;
    }

    for (char ch : hash) {
        if (!((ch >= '0' && ch <= '9') ||
              (ch >= 'a' && ch <= 'f') ||
              (ch >= 'A' && ch <= 'F'))) {
            return false;
        }
    }

    fs::path filePath = fs::path(storagePath) / hash;

    return fs::exists(filePath) && fs::is_regular_file(filePath);
}

std::string ContentStore::getObjectPath(const std::string& hash) const {

    if (!hasFile(hash)) {
        throw std::runtime_error("File not found in cache");
    }

    fs::path filePath = fs::path(storagePath) / hash;

    return filePath.string();
}

void ContentStore::retrieveFile(
    const std::string& hash,
    const std::string& destinationPath
) const {

    if (!hasFile(hash)) {
        throw std::runtime_error("File not found in cache");
    }

    fs::path source = fs::path(storagePath) / hash;

    fs::copy_file(
        source,
        destinationPath,
        fs::copy_options::overwrite_existing
    );
}
