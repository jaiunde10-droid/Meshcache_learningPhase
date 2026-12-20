
#ifndef CONTENT_STORE_HPP
#define CONTENT_STORE_HPP

#include <string>

class ContentStore {
private:
    std::string storagePath;

public:
    ContentStore(const std::string& path);

    std::string storeFile(const std::string& filePath);

    bool hasFile(const std::string& hash) const;

    std::string getObjectPath(const std::string& hash) const;

    void retrieveFile(
        const std::string& hash,
        const std::string& destinationPath
    ) const;
};

#endif
