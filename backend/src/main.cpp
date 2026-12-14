#include "../include/HttpServer.hpp"
#include "../include/LibraryManager.hpp"
#include <iostream>
#include <string>

int main(int argc, char* argv[]) {
    int port = 8080;
    std::string dataDir = "data";
    std::string frontendDir = "frontend";

    if (argc >= 2) {
        try {
            port = std::stoi(argv[1]);
        } catch (...) {
            port = 8080;
        }
    }
    if (argc >= 3) dataDir = argv[2];
    if (argc >= 4) frontendDir = argv[3];

    LibraryManager manager(dataDir);
    manager.initialize();

    HttpServer server(port, frontendDir, manager);
    if (!server.start()) {
        std::cerr << "Unable to start C++ Library HTTP Server.\n";
        return 1;
    }
    return 0;
}