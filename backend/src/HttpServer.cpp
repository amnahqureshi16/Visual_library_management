#include "../include/HttpServer.hpp"
#include "../include/JsonHelper.hpp"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <mutex>
#include <cstdio>
#include <cerrno>
#include <sstream>
#include <thread>

#ifdef _WIN32
    #define WIN32_LEAN_AND_MEAN
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #ifdef _MSC_VER
        #pragma comment(lib, "ws2_32.lib")
    #endif
    typedef SOCKET SocketHandle;
    #define INVALID_SOCK INVALID_SOCKET
    #define CLOSE_SOCKET closesocket
#else
    #include <arpa/inet.h>
    #include <netinet/in.h>
    #include <sys/socket.h>
    #include <sys/time.h>
    #include <unistd.h>
    typedef int SocketHandle;
    #define INVALID_SOCK (-1)
    #define CLOSE_SOCKET close
#endif

// The DSA structures and the session map are not thread-safe, so connections are read
// concurrently (an idle browser pre-connect must never stall the server) but every request
// is executed one at a time under this lock.
static std::mutex g_requestMutex;

HttpServer::HttpServer(int listenPort, const std::string& webRoot, LibraryManager& libManager)
    : port(listenPort), frontendDir(webRoot), manager(libManager), running(false),
      sessionRng(std::random_device{}()) {}

std::string HttpServer::generateSessionToken() {
    const char hex[] = "0123456789abcdef";
    std::string token;
    token.reserve(32);
    do {
        token.clear();
        for (int i = 0; i < 32; ++i) {
            token.push_back(hex[sessionRng() & 0xf]);
        }
    } while (sessions.find(token) != sessions.end());
    return token;
}

void HttpServer::stop() {
    running = false;
}

std::string HttpServer::getMimeType(const std::string& filePath) {
    auto endsWith = [&](const std::string& ext) {
        if (filePath.size() < ext.size()) return false;
        return filePath.compare(filePath.size() - ext.size(), ext.size(), ext) == 0;
    };
    if (endsWith(".html")) return "text/html; charset=utf-8";
    if (endsWith(".css"))  return "text/css; charset=utf-8";
    if (endsWith(".js"))   return "application/javascript; charset=utf-8";
    if (endsWith(".json")) return "application/json; charset=utf-8";
    if (endsWith(".svg"))  return "image/svg+xml";
    if (endsWith(".png"))  return "image/png";
    if (endsWith(".ico"))  return "image/x-icon";
    return "application/octet-stream";
}

std::string HttpServer::getQueryParam(const std::string& queryString, const std::string& key) {
    if (queryString.empty()) return "";
    std::istringstream iss(queryString);
    std::string pair;
    while (std::getline(iss, pair, '&')) {
        size_t eq = pair.find('=');
        if (eq != std::string::npos) {
            std::string k = JsonHelper::urlDecode(pair.substr(0, eq));
            if (k == key) {
                return JsonHelper::urlDecode(pair.substr(eq + 1));
            }
        }
    }
    return "";
}

std::string HttpServer::buildHttpResponse(int statusCode,
                                          const std::string& contentType,
                                          const std::string& body) {
    std::string statusText = "OK";
    if (statusCode == 201) statusText = "Created";
    else if (statusCode == 204) statusText = "No Content";
    else if (statusCode == 400) statusText = "Bad Request";
    else if (statusCode == 401) statusText = "Unauthorized";
    else if (statusCode == 403) statusText = "Forbidden";
    else if (statusCode == 404) statusText = "Not Found";
    else if (statusCode == 405) statusText = "Method Not Allowed";
    else if (statusCode == 500) statusText = "Internal Server Error";

    std::ostringstream res;
    res << "HTTP/1.1 " << statusCode << " " << statusText << "\r\n";
    res << "Content-Type: " << contentType << "\r\n";
    res << "Content-Length: " << body.size() << "\r\n";
    res << "Access-Control-Allow-Origin: *\r\n";
    res << "Access-Control-Allow-Methods: GET, POST, PUT, DELETE, OPTIONS\r\n";
    res << "Access-Control-Allow-Headers: Content-Type\r\n";
    res << "Cache-Control: no-store\r\n";
    res << "Connection: close\r\n\r\n";
    res << body;
    return res.str();
}

std::string HttpServer::serveStaticFile(const std::string& path,
                                        int& statusCode,
                                        std::string& contentType) const {
    std::string rel = path;
    if (rel.empty() || rel == "/") rel = "/index.html";
    if (rel.find("..") != std::string::npos) {
        statusCode = 403;
        contentType = "text/plain";
        return "Forbidden";
    }

    std::string fullPath = frontendDir + rel;
    std::ifstream file(fullPath, std::ios::binary);
    if (!file.is_open()) {
        // Fallback to index.html for clean SPA navigation if not an asset
        if (rel.find('.') == std::string::npos) {
            fullPath = frontendDir + "/index.html";
            file.open(fullPath, std::ios::binary);
        }
        if (!file.is_open()) {
            statusCode = 404;
            contentType = "text/plain";
            return "File not found: " + rel;
        }
    }

    std::ostringstream buf;
    buf << file.rdbuf();
    statusCode = 200;
    contentType = getMimeType(fullPath);
    return buf.str();
}

std::string HttpServer::routeApi(const std::string& method,
                                 const std::string& path,
                                 const std::string& queryString,
                                 const std::string& body,
                                 int& statusCode) {
    statusCode = 200;

    auto sessionForRequest = [&]() -> const SessionData* {
        const std::string cookieName = "smart_library_session=";
        const std::string& cookie = currentCookieHeader;
        size_t pos = cookie.find(cookieName);
        if (pos == std::string::npos) return nullptr;
        pos += cookieName.size();
        size_t end = cookie.find(';', pos);
        std::string token = cookie.substr(pos, end == std::string::npos ? std::string::npos : end - pos);
        while (!token.empty() && std::isspace(static_cast<unsigned char>(token.back()))) token.pop_back();
        auto it = sessions.find(token);
        return it == sessions.end() ? nullptr : &it->second;
    };

    auto requireAdmin = [&](bool& allowed) -> std::string {
        allowed = false;
        const SessionData* session = sessionForRequest();
        if (!session) {
            statusCode = 401;
            return "{\"error\":\"Authentication required\"}";
        }
        if (session->role != "admin") {
            statusCode = 403;
            return "{\"error\":\"Admin access required\"}";
        }
        allowed = true;
        return "";
    };

    auto requireStudent = [&](bool& allowed) -> std::string {
        allowed = false;
        const SessionData* session = sessionForRequest();
        if (!session) {
            statusCode = 401;
            return "{\"error\":\"Authentication required\"}";
        }
        if (session->role != "student") {
            statusCode = 403;
            return "{\"error\":\"Student access required\"}";
        }
        allowed = true;
        return "";
    };

    if (method == "POST" && path == "/api/login/student") {
        auto obj = JsonHelper::parseObject(body);
        std::string studentID = JsonHelper::toStr(obj, "studentID");
        std::string name = JsonHelper::toStr(obj, "name");
        std::string resolvedName;
        if (!manager.loginStudent(studentID, name, resolvedName)) {
            statusCode = 401;
            return "{\"authenticated\":false,\"error\":\"Invalid or unregistered student ID/name, or student login could not be persisted\"}";
        }
        std::string token = generateSessionToken();
        sessions[token] = {"student", studentID, resolvedName};
        pendingSetCookie = "smart_library_session=" + token + "; Path=/; HttpOnly; SameSite=Lax";
        return "{\"authenticated\":true,\"role\":\"student\",\"studentID\":" +
               JsonHelper::quote(studentID) + ",\"studentName\":" + JsonHelper::quote(resolvedName) + "}";
    }

    if (method == "POST" && path == "/api/signup/student") {
        auto obj = JsonHelper::parseObject(body);
        std::string studentID = JsonHelper::toStr(obj, "studentID");
        std::string name = JsonHelper::toStr(obj, "name");
        std::string error;
        if (!manager.registerStudent(studentID, name, error)) {
            statusCode = 400;
            return "{\"error\":" + JsonHelper::quote(error) + "}";
        }
        std::string resolvedName;
        if (!manager.loginStudent(studentID, name, resolvedName)) {
            statusCode = 500;
            return "{\"error\":\"Account created but sign-in failed. Please sign in manually.\"}";
        }
        std::string token = generateSessionToken();
        sessions[token] = {"student", studentID, resolvedName};
        pendingSetCookie = "smart_library_session=" + token + "; Path=/; HttpOnly; SameSite=Lax";
        return "{\"authenticated\":true,\"role\":\"student\",\"studentID\":" +
               JsonHelper::quote(studentID) + ",\"studentName\":" + JsonHelper::quote(resolvedName) + "}";
    }

    if (method == "POST" && path == "/api/login/admin") {
        auto obj = JsonHelper::parseObject(body);
        std::string password = JsonHelper::toStr(obj, "password");
        const char* configured = std::getenv("SMART_LIBRARY_ADMIN_PASSWORD");
        std::string expected = configured && *configured ? configured : "admin123";
        if (password != expected) {
            statusCode = 401;
            return "{\"authenticated\":false,\"error\":\"Invalid admin password\"}";
        }
        std::string token = generateSessionToken();
        sessions[token] = {"admin", "", ""};
        pendingSetCookie = "smart_library_session=" + token + "; Path=/; HttpOnly; SameSite=Lax";
        return "{\"authenticated\":true,\"role\":\"admin\"}";
    }

    if (method == "POST" && path == "/api/logout") {
        const std::string cookieName = "smart_library_session=";
        const std::string& cookie = currentCookieHeader;
        size_t pos = cookie.find(cookieName);
        if (pos != std::string::npos) {
            pos += cookieName.size();
            size_t end = cookie.find(';', pos);
            std::string token = cookie.substr(pos, end == std::string::npos ? std::string::npos : end - pos);
            sessions.erase(token);
        }
        pendingSetCookie = "smart_library_session=; Path=/; HttpOnly; SameSite=Lax; Max-Age=0";
        return "{\"authenticated\":false}";
    }

    if (method == "GET" && path == "/api/me") {
        const SessionData* session = sessionForRequest();
        if (!session) return "{\"authenticated\":false,\"role\":\"\",\"studentID\":\"\",\"studentName\":\"\"}";
        return "{\"authenticated\":true,\"role\":" + JsonHelper::quote(session->role) +
               ",\"studentID\":" + JsonHelper::quote(session->studentID) +
               ",\"studentName\":" + JsonHelper::quote(session->studentName) + "}";
    }

    if (path.rfind("/api/student/", 0) == 0) {
        bool allowed = false;
        std::string authError = requireStudent(allowed);
        if (!allowed) return authError;
        const SessionData* session = sessionForRequest();
        if (method == "GET" && path == "/api/student/dashboard")
            return manager.getStudentDashboardJson(session->studentID);
        if (method == "GET" && path == "/api/student/loans")
            return manager.getStudentLoansJson(session->studentID);
        if (method == "GET" && path == "/api/student/history")
            return manager.getStudentHistoryJson(session->studentID);
        if (method == "GET" && path == "/api/student/requests")
            return manager.getStudentRequestsJson(session->studentID);
        if ((method == "POST" && (path == "/api/student/request" || path == "/api/student/requests"))) {
            auto obj = JsonHelper::parseObject(body);
            int bookID = JsonHelper::toInt(obj, "bookID", 0);
            std::string msg;
            int reqId = manager.requestIssueForStudent(bookID, session->studentID, session->studentName, msg);
            if (reqId < 0) statusCode = 400;
            return "{\"success\":" + std::string(reqId > 0 ? "true" : "false") +
                   ",\"requestID\":" + std::to_string(reqId) +
                   ",\"message\":" + JsonHelper::quote(msg) + "}";
        }
        if (method == "POST" && (path == "/api/student/return" ||
                                  path == "/api/student/loans/return" ||
                                  path.rfind("/api/student/return/", 0) == 0 ||
                                  path.rfind("/api/student/loans/", 0) == 0)) {
            auto obj = JsonHelper::parseObject(body);
            int bookID = JsonHelper::toInt(obj, "bookID", 0);
            if (bookID <= 0) {
                std::istringstream parts(path);
                std::string segment;
                while (std::getline(parts, segment, '/')) {
                    if (!segment.empty() && segment != "api" && segment != "student" &&
                        segment != "loans" && segment != "return") {
                        try { bookID = std::stoi(segment); break; } catch (...) {}
                    }
                }
            }
            std::string msg;
            bool ok = manager.returnBookForStudent(bookID, session->studentID, msg);
            if (!ok) statusCode = (msg.find("another borrower") != std::string::npos) ? 403 : 400;
            return "{\"success\":" + std::string(ok ? "true" : "false") +
                   ",\"message\":" + JsonHelper::quote(msg) + "}";
        }
    }

    if (method == "GET" && path == "/api/health") {
        return "{\"status\":\"ok\",\"backend\":\"C++17 Smart Library Engine\"}";
    }

    if (method == "GET" && path == "/api/admin/requests") {
        bool allowed = false;
        std::string authError = requireAdmin(allowed);
        if (!allowed) return authError;
        return manager.getAdminRequestsJson();
    }

    if (method == "GET" && path == "/api/admin/students") {
        bool allowed = false;
        std::string authError = requireAdmin(allowed);
        if (!allowed) return authError;
        return manager.getStudentsJson();
    }

    if (method == "POST" && path.rfind("/api/admin/requests/", 0) == 0) {
        bool allowed = false;
        std::string authError = requireAdmin(allowed);
        if (!allowed) return authError;
        const std::string prefix = "/api/admin/requests/";
        std::string rest = path.substr(prefix.size());
        size_t slash = rest.find('/');
        int requestID = 0;
        try { requestID = std::stoi(rest.substr(0, slash)); } catch (...) { requestID = 0; }
        std::string action = slash == std::string::npos ? "" : rest.substr(slash + 1);
        if (requestID <= 0 || (action != "accept" && action != "reject")) {
            statusCode = 400;
            return "{\"success\":false,\"message\":\"Use /api/admin/requests/{id}/accept or /reject.\"}";
        }
        std::string msg;
        bool ok = manager.resolveIssueRequest(requestID, action == "accept", msg);
        if (!ok) statusCode = 400;
        return "{\"success\":" + std::string(ok ? "true" : "false") +
               ",\"message\":" + JsonHelper::quote(msg) + "}";
    }

    if (method == "GET" && (path == "/api/circulation" ||
                            path == "/api/dsa" ||
                            path == "/api/statistics" ||
                            path == "/api/settings")) {
        bool allowed = false;
        std::string authError = requireAdmin(allowed);
        if (!allowed) return authError;
    }

    if (method != "GET" && path.rfind("/api/student/", 0) != 0 &&
        path != "/api/login/student" && path != "/api/login/admin" && path != "/api/logout") {
        bool allowed = false;
        std::string authError = requireAdmin(allowed);
        if (!allowed) return authError;
    }

    if (method == "GET" && path == "/api/dashboard") {
        bool allowed = false;
        std::string authError = requireAdmin(allowed);
        if (!allowed) return authError;
        return manager.getDashboardJson();
    }

    if (method == "GET" && path == "/api/racks") {
        std::string inc = getQueryParam(queryString, "includeNodes");
        bool includeNodes = (inc != "false" && inc != "0");
        const SessionData* session = sessionForRequest();
        bool includeBorrowerInfo = session && session->role == "admin";
        return manager.getAllRacksJson(includeNodes, includeBorrowerInfo);
    }

    if (method == "GET" && path == "/api/rack") {
        std::string id = getQueryParam(queryString, "id");
        std::string sortBy = getQueryParam(queryString, "sortBy");
        std::string sortOrder = getQueryParam(queryString, "sortOrder");
        const SessionData* session = sessionForRequest();
        bool includeBorrowerInfo = session && session->role == "admin";
        return manager.getSingleRackJson(id, sortBy, sortOrder, includeBorrowerInfo);
    }

    if (method == "GET" && path == "/api/books") {
        std::string subject = getQueryParam(queryString, "subject");
        std::string sortBy = getQueryParam(queryString, "sortBy");
        std::string sortOrder = getQueryParam(queryString, "sortOrder");
        const SessionData* session = sessionForRequest();
        bool includeBorrowerInfo = session && session->role == "admin";
        return manager.getBooksJson(subject, sortBy, sortOrder, includeBorrowerInfo);
    }

    if (method == "POST" && path == "/api/books") {
        auto obj = JsonHelper::parseObject(body);
        int bookID = JsonHelper::toInt(obj, "bookID", 0);
        std::string title = JsonHelper::toStr(obj, "title");
        std::string author = JsonHelper::toStr(obj, "author");
        std::string subject = JsonHelper::toStr(obj, "subject");
        if (subject.empty()) subject = JsonHelper::toStr(obj, "rack");
        std::string shelf = JsonHelper::toStr(obj, "shelfNumber", "Shelf 01");
        std::string color = JsonHelper::toStr(obj, "spineColor");

        std::string msg;
        bool ok = manager.addBook(bookID, title, author, subject, shelf, color, msg, true);
        if (!ok) statusCode = 400;
        return "{\"success\":" + std::string(ok ? "true" : "false") +
               ",\"message\":" + JsonHelper::quote(msg) + "}";
    }

    if (method == "PUT" && path == "/api/books") {
        auto obj = JsonHelper::parseObject(body);
        int bookID = JsonHelper::toInt(obj, "bookID", 0);
        std::string title = JsonHelper::toStr(obj, "title");
        std::string author = JsonHelper::toStr(obj, "author");
        std::string subject = JsonHelper::toStr(obj, "subject");
        std::string shelf = JsonHelper::toStr(obj, "shelfNumber");
        std::string color = JsonHelper::toStr(obj, "spineColor");

        std::string msg;
        bool ok = manager.updateBook(bookID, title, author, subject, shelf, color, msg);
        if (!ok) statusCode = 400;
        return "{\"success\":" + std::string(ok ? "true" : "false") +
               ",\"message\":" + JsonHelper::quote(msg) + "}";
    }

    if (method == "DELETE" && path == "/api/books") {
        int bookID = 0;
        std::string idParam = getQueryParam(queryString, "id");
        if (!idParam.empty()) {
            try { bookID = std::stoi(idParam); } catch (...) { bookID = 0; }
        }
        if (bookID <= 0 && !body.empty()) {
            auto obj = JsonHelper::parseObject(body);
            bookID = JsonHelper::toInt(obj, "bookID", 0);
        }

        std::string msg;
        bool ok = manager.deleteBook(bookID, msg, true);
        if (!ok) statusCode = 400;
        return "{\"success\":" + std::string(ok ? "true" : "false") +
               ",\"message\":" + JsonHelper::quote(msg) + "}";
    }

    if (method == "GET" && path == "/api/search") {
        std::string q = getQueryParam(queryString, "q");
        std::string mode = getQueryParam(queryString, "mode");
        std::string subject = getQueryParam(queryString, "subject");
        std::string sortBy = getQueryParam(queryString, "sortBy");
        std::string sortOrder = getQueryParam(queryString, "sortOrder");
        const SessionData* session = sessionForRequest();
        bool includeBorrowerInfo = session && session->role == "admin";
        return manager.getSearchJson(q, mode, subject, sortBy, sortOrder, includeBorrowerInfo);
    }

    if (method == "GET" && path == "/api/circulation") {
        return manager.getCirculationJson();
    }

    if (method == "POST" && path == "/api/issue") {
        auto obj = JsonHelper::parseObject(body);
        int bookID = JsonHelper::toInt(obj, "bookID", 0);
        std::string borrower = JsonHelper::toStr(obj, "borrowerName");
        if (borrower.empty()) borrower = JsonHelper::toStr(obj, "studentName");
        std::string studentID = JsonHelper::toStr(obj, "studentID");
        if (!studentID.empty() && borrower.find("(" + studentID + ")") == std::string::npos) {
            borrower += " (" + studentID + ")";
        }

        std::string msg;
        bool ok = manager.issueBook(bookID, borrower, msg, true);
        if (!ok) statusCode = 400;
        return "{\"success\":" + std::string(ok ? "true" : "false") +
               ",\"message\":" + JsonHelper::quote(msg) + "}";
    }

    if (method == "POST" && path == "/api/return") {
        auto obj = JsonHelper::parseObject(body);
        int bookID = JsonHelper::toInt(obj, "bookID", 0);
        std::string msg;
        bool ok = manager.returnBook(bookID, msg, true);
        if (!ok) statusCode = 400;
        return "{\"success\":" + std::string(ok ? "true" : "false") +
               ",\"message\":" + JsonHelper::quote(msg) + "}";
    }

    if (method == "POST" && path == "/api/queue/enqueue") {
        auto obj = JsonHelper::parseObject(body);
        int bookID = JsonHelper::toInt(obj, "bookID", 0);
        std::string sName = JsonHelper::toStr(obj, "studentName");
        std::string sId = JsonHelper::toStr(obj, "studentID");

        std::string msg;
        int reqId = manager.enqueueIssueRequest(bookID, sName, sId, msg);
        bool ok = (reqId > 0);
        if (!ok) statusCode = 400;
        return "{\"success\":" + std::string(ok ? "true" : "false") +
               ",\"requestID\":" + std::to_string(reqId) +
               ",\"message\":" + JsonHelper::quote(msg) + "}";
    }

    if (method == "POST" && path == "/api/queue/process") {
        std::string msg;
        bool ok = manager.processNextIssueRequest(msg);
        if (!ok) statusCode = 400;
        return "{\"success\":" + std::string(ok ? "true" : "false") +
               ",\"message\":" + JsonHelper::quote(msg) + "}";
    }

    if (method == "POST" && path == "/api/stack/undo") {
        std::string msg;
        bool ok = manager.undoLastOperation(msg);
        if (!ok) statusCode = 400;
        return "{\"success\":" + std::string(ok ? "true" : "false") +
               ",\"message\":" + JsonHelper::quote(msg) + "}";
    }

    if (method == "GET" && path == "/api/dsa") {
        std::string rack = getQueryParam(queryString, "rack");
        std::string traceStr = getQueryParam(queryString, "traceId");
        int traceId = 0;
        if (!traceStr.empty()) {
            try { traceId = std::stoi(traceStr); } catch (...) { traceId = 0; }
        }
        return manager.getDsaSnapshotJson(rack, traceId);
    }

    if (method == "GET" && path == "/api/statistics") {
        return manager.getStatisticsJson();
    }

    if (method == "GET" && path == "/api/settings") {
        return manager.getSettingsJson();
    }

    if (method == "POST" && path == "/api/settings") {
        auto obj = JsonHelper::parseObject(body);
        int shelves = JsonHelper::toInt(obj, "shelvesPerRack", 5);
        int cap = JsonHelper::toInt(obj, "shelfCapacity", 10);
        std::string msg;
        bool ok = manager.updateSettings(shelves, cap, msg);
        if (!ok) statusCode = 400;
        return "{\"success\":" + std::string(ok ? "true" : "false") +
               ",\"message\":" + JsonHelper::quote(msg) + "}";
    }

    if (method == "POST" && path == "/api/reset-sample") {
        std::string msg;
        bool ok = manager.resetToSampleData(msg);
        return "{\"success\":" + std::string(ok ? "true" : "false") +
               ",\"message\":" + JsonHelper::quote(msg) + "}";
    }

    statusCode = 404;
    return "{\"error\":\"Unknown API endpoint\"}";
}

std::string HttpServer::handleRequest(const std::string& method,
                                      const std::string& fullPath,
                                      const std::string& body,
                                      const std::string& cookieHeader) {
    currentCookieHeader = cookieHeader;
    pendingSetCookie.clear();
    if (method == "OPTIONS") {
        return buildHttpResponse(204, "text/plain", "");
    }

    std::string path = fullPath;
    std::string query;
    size_t qPos = fullPath.find('?');
    if (qPos != std::string::npos) {
        path = fullPath.substr(0, qPos);
        query = fullPath.substr(qPos + 1);
    }

    if (path.rfind("/api/", 0) == 0) {
        int statusCode = 200;
        std::string json = routeApi(method, path, query, body, statusCode);
        std::string response = buildHttpResponse(statusCode, "application/json; charset=utf-8", json);
        if (!pendingSetCookie.empty()) {
            size_t insertPos = response.find("\r\n");
            if (insertPos != std::string::npos)
                response.insert(insertPos, "\r\nSet-Cookie: " + pendingSetCookie);
        }
        return response;
    }

    int statusCode = 200;
    std::string contentType = "text/html; charset=utf-8";
    std::string content = serveStaticFile(path, statusCode, contentType);
    return buildHttpResponse(statusCode, contentType, content);
}

bool HttpServer::start() {
#ifdef _WIN32
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cerr << "WSAStartup failed.\n";
        return false;
    }
#endif

    SocketHandle serverSock = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSock == INVALID_SOCK) {
        std::cerr << "Failed to create socket.\n";
#ifdef _WIN32
        WSACleanup();
#endif
        return false;
    }

    int opt = 1;
    setsockopt(serverSock, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&opt), sizeof(opt));

    sockaddr_in addr;
    std::memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(static_cast<uint16_t>(port));

    if (bind(serverSock, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        std::cerr << "Failed to bind port " << port << ". Is another server already running?\n";
        CLOSE_SOCKET(serverSock);
#ifdef _WIN32
        WSACleanup();
#endif
        return false;
    }

    if (listen(serverSock, 32) < 0) {
        std::cerr << "Failed to listen on port " << port << ".\n";
        CLOSE_SOCKET(serverSock);
#ifdef _WIN32
        WSACleanup();
#endif
        return false;
    }

    running = true;
    std::cout << "=================================================================\n";
    std::cout << "  Aurelia University - Smart Visual Library Management System\n";
    std::cout << "  C++17 DSA Backend Server running at: http://localhost:" << port << "\n";
    std::cout << "  Serving Frontend from: " << frontendDir << "\n";
    std::cout << "  Press Ctrl+C to stop the server.\n";
    std::cout << "=================================================================\n";

    while (running) {
        sockaddr_in clientAddr;
#ifdef _WIN32
        int clientLen = sizeof(clientAddr);
#else
        socklen_t clientLen = sizeof(clientAddr);
#endif
        SocketHandle clientSock = accept(serverSock, reinterpret_cast<sockaddr*>(&clientAddr), &clientLen);
        if (clientSock == INVALID_SOCK) continue;

        std::thread([this, clientSock]() {
        // Idle connections (browser pre-connects) must not hold a worker forever.
#ifdef _WIN32
        DWORD recvTimeoutMs = 1500;
        setsockopt(clientSock, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&recvTimeoutMs), sizeof(recvTimeoutMs));
#else
        timeval recvTimeout;
        recvTimeout.tv_sec = 1;
        recvTimeout.tv_usec = 500000;
        setsockopt(clientSock, SOL_SOCKET, SO_RCVTIMEO, &recvTimeout, sizeof(recvTimeout));
#endif

        // Read HTTP headers and body safely
        std::string rawRequest;
        char buffer[4096];
        size_t headerEndPos = std::string::npos;
        size_t contentLength = 0;

        while (true) {
            int bytesRead = recv(clientSock, buffer, sizeof(buffer), 0);
            if (bytesRead <= 0) break;
            rawRequest.append(buffer, static_cast<size_t>(bytesRead));

            if (headerEndPos == std::string::npos) {
                headerEndPos = rawRequest.find("\r\n\r\n");
                if (headerEndPos != std::string::npos) {
                    std::string headers = rawRequest.substr(0, headerEndPos);
                    std::string lowerHeaders = headers;
                    std::transform(lowerHeaders.begin(), lowerHeaders.end(), lowerHeaders.begin(),
                                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
                    size_t clPos = lowerHeaders.find("content-length:");
                    if (clPos != std::string::npos) {
                        size_t lineEnd = lowerHeaders.find("\r\n", clPos);
                        std::string lenStr = lowerHeaders.substr(clPos + 15, lineEnd - (clPos + 15));
                        try { contentLength = static_cast<size_t>(std::stoul(lenStr)); } catch (...) { contentLength = 0; }
                    }
                }
            }

            if (headerEndPos != std::string::npos) {
                size_t totalNeeded = headerEndPos + 4 + contentLength;
                if (rawRequest.size() >= totalNeeded) break;
            }
        }

        if (!rawRequest.empty() && headerEndPos != std::string::npos) {
            size_t firstLineEnd = rawRequest.find("\r\n");
            std::string requestLine = rawRequest.substr(0, firstLineEnd);
            std::istringstream rl(requestLine);
            std::string method, fullPath;
            rl >> method >> fullPath;

            std::string cookieHeader;
            std::string headers = rawRequest.substr(0, headerEndPos);
            std::istringstream headerLines(headers);
            std::string headerLine;
            while (std::getline(headerLines, headerLine)) {
                if (!headerLine.empty() && headerLine.back() == '\r') headerLine.pop_back();
                size_t colon = headerLine.find(':');
                if (colon == std::string::npos) continue;
                std::string headerName = headerLine.substr(0, colon);
                std::transform(headerName.begin(), headerName.end(), headerName.begin(),
                               [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
                if (headerName == "cookie") {
                    cookieHeader = headerLine.substr(colon + 1);
                    size_t first = cookieHeader.find_first_not_of(" \t");
                    cookieHeader = first == std::string::npos ? "" : cookieHeader.substr(first);
                    break;
                }
            }

            std::string body;
            if (contentLength > 0 && rawRequest.size() >= headerEndPos + 4) {
                size_t available = rawRequest.size() - (headerEndPos + 4);
                size_t toTake = std::min(contentLength, available);
                body = rawRequest.substr(headerEndPos + 4, toTake);
            }

            std::string response;
            {
                std::lock_guard<std::mutex> lock(g_requestMutex);
                response = handleRequest(method, fullPath, body, cookieHeader);
            }
            size_t totalSent = 0;
            while (totalSent < response.size()) {
                int sent = send(clientSock,
                                response.data() + totalSent,
                                static_cast<int>(response.size() - totalSent),
                                0);
                if (sent <= 0) {
#ifndef _WIN32
                    std::fprintf(stderr, "send failed errno=%d after %zu of %zu bytes\n", errno, totalSent, response.size());
#endif
                    break;
                }
                totalSent += static_cast<size_t>(sent);
            }
        }

        // Wait for the client to finish reading and close first (Content-Length tells it when the body ends).
        // Closing immediately with data in flight can truncate large files behind port-forwarding proxies.
        {
            char drain[1024];
            int guard = 0;
            while (guard++ < 64 && recv(clientSock, drain, sizeof(drain), 0) > 0) {}
        }
        CLOSE_SOCKET(clientSock);
        }).detach();
    }

    CLOSE_SOCKET(serverSock);
#ifdef _WIN32
    WSACleanup();
#endif
    return true;
}
