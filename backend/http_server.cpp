#include "http_server.h"

#include <fstream>
#include <iostream>
#include <map>
#include <sstream>

#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "ws2_32.lib")

namespace {
    std::map<std::string, std::string> parseQueryString(const std::string &query) {
        std::map<std::string, std::string> pairs;
        std::stringstream stream(query);
        std::string part;
        while (std::getline(stream, part, '&')) {
            std::size_t delimiter = part.find('=');
            if (delimiter == std::string::npos) {
                continue;
            }
            pairs[part.substr(0, delimiter)] = part.substr(delimiter + 1);
        }
        return pairs;
    }
}

HttpServer::HttpServer(NavigationSystem &navigationSystem,
                       const std::string &frontendRootPath,
                       const std::string &outputResultFile)
    : system(navigationSystem),
      frontendRoot(frontendRootPath),
      outputFilePath(outputResultFile) {
}

std::string HttpServer::buildHttpResponse(const std::string &status,
                                          const std::string &contentType,
                                          const std::string &body) const {
    std::ostringstream stream;
    stream << "HTTP/1.1 " << status << "\r\n";
    stream << "Content-Type: " << contentType << "\r\n";
    stream << "Content-Length: " << body.size() << "\r\n";
    stream << "Connection: close\r\n";
    stream << "Access-Control-Allow-Origin: *\r\n";
    stream << "\r\n";
    stream << body;
    return stream.str();
}

std::string HttpServer::readFile(const std::string &filePath) const {
    std::ifstream input(filePath.c_str(), std::ios::binary);
    if (!input.is_open()) {
        return "";
    }

    std::ostringstream stream;
    stream << input.rdbuf();
    return stream.str();
}

std::string HttpServer::getMimeType(const std::string &requestPath) const {
    if (requestPath.find(".css") != std::string::npos) {
        return "text/css";
    }
    if (requestPath.find(".js") != std::string::npos) {
        return "application/javascript";
    }
    if (requestPath.find(".json") != std::string::npos) {
        return "application/json";
    }
    return "text/html";
}

std::string HttpServer::serveStaticFile(const std::string &requestPath) const {
    std::string localPath = requestPath == "/" ? "/index.html" : requestPath;
    std::string fileContents = readFile(frontendRoot + localPath);
    if (fileContents.empty()) {
        return buildHttpResponse("404 Not Found", "text/plain", "Requested file not found.");
    }
    return buildHttpResponse("200 OK", getMimeType(localPath), fileContents);
}

std::string HttpServer::urlDecode(const std::string &value) const {
    std::ostringstream stream;
    for (std::size_t index = 0; index < value.size(); ++index) {
        if (value[index] == '+') {
            stream << ' ';
        } else if (value[index] == '%' && index + 2 < value.size()) {
            std::string hex = value.substr(index + 1, 2);
            char decoded = static_cast<char>(std::strtol(hex.c_str(), NULL, 16));
            stream << decoded;
            index += 2;
        } else {
            stream << value[index];
        }
    }
    return stream.str();
}

std::string HttpServer::routeApiRequest(const std::string &pathWithQuery) const {
    if (pathWithQuery == "/api/cities") {
        return buildHttpResponse("200 OK", "application/json", system.buildCitiesJson());
    }

    if (pathWithQuery.find("/api/route") == 0) {
        std::size_t queryIndex = pathWithQuery.find('?');
        if (queryIndex == std::string::npos) {
            return buildHttpResponse("400 Bad Request", "application/json", "{\"error\":\"Missing query string.\"}");
        }

        std::map<std::string, std::string> query = parseQueryString(pathWithQuery.substr(queryIndex + 1));
        std::string city = urlDecode(query["city"]);
        std::string source = urlDecode(query["source"]);
        std::string destination = urlDecode(query["destination"]);

        std::string errorMessage;
        RouteComparison comparison = system.findRoutes(city, source, destination, errorMessage);
        if (!errorMessage.empty()) {
            return buildHttpResponse("400 Bad Request",
                                     "application/json",
                                     std::string("{\"error\":\"") + errorMessage + "\"}");
        }

        PathResult aStarRoute = system.findAStarRoute(city, source, destination, true, errorMessage);
        std::string writeError;
        system.writeResultToFile(outputFilePath, comparison, aStarRoute, writeError);

        return buildHttpResponse("200 OK", "application/json", system.buildRouteJson(comparison, aStarRoute));
    }

    if (pathWithQuery == "/api/last-result") {
        std::string fileContents = readFile(outputFilePath);
        if (fileContents.empty()) {
            fileContents = "{\"error\":\"No route result generated yet.\"}";
        }
        return buildHttpResponse("200 OK", "application/json", fileContents);
    }

    return buildHttpResponse("404 Not Found", "application/json", "{\"error\":\"Unknown API endpoint.\"}");
}

bool HttpServer::start(int port, std::string &errorMessage) {
    WSADATA winsockData;
    if (WSAStartup(MAKEWORD(2, 2), &winsockData) != 0) {
        errorMessage = "Winsock initialization failed.";
        return false;
    }

    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (serverSocket == INVALID_SOCKET) {
        errorMessage = "Unable to create HTTP server socket.";
        WSACleanup();
        return false;
    }

    sockaddr_in address;
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(static_cast<u_short>(port));

    if (bind(serverSocket, reinterpret_cast<sockaddr *>(&address), sizeof(address)) == SOCKET_ERROR) {
        errorMessage = "Port bind failed. Another process may already be using the port.";
        closesocket(serverSocket);
        WSACleanup();
        return false;
    }

    if (listen(serverSocket, SOMAXCONN) == SOCKET_ERROR) {
        errorMessage = "Unable to listen for incoming HTTP connections.";
        closesocket(serverSocket);
        WSACleanup();
        return false;
    }

    std::cout << "HTTP server is running on http://localhost:" << port << "\n";
    std::cout << "Open the URL in your browser to use the Smart Traffic Navigation System.\n";

    while (true) {
        SOCKET clientSocket = accept(serverSocket, NULL, NULL);
        if (clientSocket == INVALID_SOCKET) {
            continue;
        }

        char buffer[8192];
        int bytesReceived = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);
        if (bytesReceived <= 0) {
            closesocket(clientSocket);
            continue;
        }

        buffer[bytesReceived] = '\0';
        std::string request(buffer);

        std::size_t lineEnd = request.find("\r\n");
        std::string requestLine = lineEnd == std::string::npos ? request : request.substr(0, lineEnd);

        std::stringstream lineStream(requestLine);
        std::string method;
        std::string path;
        lineStream >> method >> path;

        std::string response;
        if (method != "GET") {
            response = buildHttpResponse("405 Method Not Allowed", "text/plain", "Only GET requests are supported.");
        } else if (path.find("/api/") == 0) {
            response = routeApiRequest(path);
        } else {
            response = serveStaticFile(path);
        }

        send(clientSocket, response.c_str(), static_cast<int>(response.size()), 0);
        closesocket(clientSocket);
    }

    closesocket(serverSocket);
    WSACleanup();
    return true;
}
