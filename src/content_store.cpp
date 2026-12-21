
#include "content_store.hpp"
#include "hash.hpp"

#include <filesystem>
#include <stdexcept>
#include <mutex>

#include <vector>
#include <unistd.h>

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

    fs::path destination = fs::path(storagePath) / hash;

    std::lock_guard<std::mutex> lock(storeMutex);

    if (hasFile(hash)) {
        return hash;
    }

    // Create a unique temporary filename inside the cache directory
    std::string tempTemplate =
        (fs::path(storagePath) / ".meshcache-XXXXXX").string();

    std::vector<char> tempName(
        tempTemplate.begin(),
        tempTemplate.end()
    );

    tempName.push_back('\0');

    int tempFd = mkstemp(tempName.data());

    if (tempFd == -1) {
        throw std::runtime_error("Could not create temporary file");
    }

    // Close the temporary file descriptor
    if (close(tempFd) == -1) {
        fs::remove(tempName.data());
        throw std::runtime_error("Could not close temporary file");
    }

    std::string tempPath = tempName.data();

    try {

        // Copy content into the temporary file
        fs::copy_file(
            filePath,
            tempPath,
            fs::copy_options::overwrite_existing
        );

        // Verify the copied content before installing it
        if (calculateFileHash(tempPath) != hash) {
            throw std::runtime_error("File changed during storage");
        }

        // Atomically install the completed file
        fs::rename(tempPath, destination);

    }
    catch (...) {

        // Remove temporary file if something failed
        std::error_code error;
        fs::remove(tempPath, error);

        throw;
    }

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
