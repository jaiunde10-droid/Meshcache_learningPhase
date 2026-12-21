
cmake_minimum_required(VERSION 3.16)

project(MeshCache LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(OpenSSL REQUIRED)
find_package(Threads REQUIRED)

# Main MeshCache CLI
add_executable(meshcache
    src/main.cpp
    src/hash.cpp
    src/content_store.cpp
)

target_include_directories(meshcache PRIVATE include)

target_link_libraries(meshcache PRIVATE
    OpenSSL::Crypto
)

# TCP Server
add_executable(tcp_server
    src/tcp_server.cpp
    src/socket.cpp
    src/network_utils.cpp
    src/file_transfer.cpp
    src/content_store.cpp
    src/hash.cpp
    src/thread_pool.cpp
)

target_include_directories(tcp_server PRIVATE include)

target_link_libraries(tcp_server PRIVATE
    OpenSSL::Crypto
    Threads::Threads
)

# TCP Client
add_executable(tcp_client
    src/tcp_client.cpp
    src/socket.cpp
    src/network_utils.cpp
    src/file_transfer.cpp
    src/content_store.cpp
    src/hash.cpp
)

target_include_directories(tcp_client PRIVATE include)

target_link_libraries(tcp_client PRIVATE
    OpenSSL::Crypto
    Threads::Threads
)
