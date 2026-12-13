#ifndef HTTP_SERVER_HPP
#define HTTP_SERVER_HPP

#include "LibraryManager.hpp"
#include <random>
#include <string>
#include <unordered_map>

/**
 * Lightweight, cross-platform C++17 HTTP/1.1 Server (Winsock2 on Windows, POSIX on Linux/macOS).
 * Serves static frontend assets (HTML, CSS, JS) and routes JSON REST API requests
 * directly to the in-memory C++ LibraryManager data structures.
 */
class HttpServer {
private:
    int port;
    std::string frontendDir;
    LibraryManager& manager;
    bool running;
    struct SessionData {
        std::string role;
        std::string studentID;
        std::string studentName;
    };
    std::unordered_map<std::string, SessionData> sessions;
    std::mt19937 sessionRng;
    std::string pendingSetCookie;
    std::string currentCookieHeader;
    std::string generateSessionToken();

    std::string handleRequest(const std::string& method,
                              const std::string& fullPath,
                              const std::string& body,
                              const std::string& cookieHeader);

    std::string routeApi(const std::string& method,
                         const std::string& path,
                         const std::string& queryString,
                         const std::string& body,
                         int& statusCode);

    std::string serveStaticFile(const std::string& path,
                                int& statusCode,
                                std::string& contentType) const;

    static std::string getMimeType(const std::string& filePath);
    static std::string getQueryParam(const std::string& queryString, const std::string& key);
    static std::string buildHttpResponse(int statusCode,
                                         const std::string& contentType,
                                         const std::string& body);

public:
    HttpServer(int listenPort, const std::string& webRoot, LibraryManager& libManager);
    bool start();
    void stop();
};

#endif // HTTP_SERVER_HPP
