#ifndef NAVIGATION_SYSTEM_H
#define NAVIGATION_SYSTEM_H

#include "graph.h"

#include <map>
#include <string>
#include <vector>

class NavigationSystem {
public:
    bool loadFromFile(const std::string &filePath, std::string &errorMessage);
    bool hasCity(const std::string &city) const;
    std::vector<std::string> getCityNames() const;
    std::vector<std::string> getLocationsForCity(const std::string &city) const;
    RouteComparison findRoutes(const std::string &city,
                               const std::string &source,
                               const std::string &destination,
                               std::string &errorMessage) const;
    PathResult findAStarRoute(const std::string &city,
                              const std::string &source,
                              const std::string &destination,
                              bool useTraffic,
                              std::string &errorMessage) const;
    bool writeResultToFile(const std::string &filePath,
                           const RouteComparison &comparison,
                           const PathResult &aStarRoute,
                           std::string &errorMessage) const;
    std::string buildCitiesJson() const;
    std::string buildRouteJson(const RouteComparison &comparison, const PathResult &aStarRoute) const;
    std::string buildTerminalReport(const RouteComparison &comparison, const PathResult &aStarRoute) const;
    std::string buildAsciiMap(const std::string &city) const;

private:
    std::map<std::string, Graph> cityGraphs;

    static std::string trim(const std::string &value);
    static std::vector<std::string> split(const std::string &value, char delimiter);
    static std::string joinPath(const std::vector<std::string> &path);
    static std::string jsonEscape(const std::string &value);
    static std::string formatDouble(double value);
};

#endif
