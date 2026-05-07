#ifndef HTTP_SERVER_H
#define HTTP_SERVER_H

#include "navigation_system.h"

#include <string>

class HttpServer {
public:
    HttpServer(NavigationSystem &navigationSystem,
               const std::string &frontendRoot,
               const std::string &outputFilePath);
    bool start(int port, std::string &errorMessage);

private:
    NavigationSystem &system;
    std::string frontendRoot;
    std::string outputFilePath;

    std::string buildHttpResponse(const std::string &status,
                                  const std::string &contentType,
                                  const std::string &body) const;
    std::string serveStaticFile(const std::string &requestPath) const;
    std::string routeApiRequest(const std::string &pathWithQuery) const;
    std::string readFile(const std::string &filePath) const;
    std::string getMimeType(const std::string &requestPath) const;
    std::string urlDecode(const std::string &value) const;
};

#endif
