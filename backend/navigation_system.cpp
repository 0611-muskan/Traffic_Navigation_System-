#include "navigation_system.h"

#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>

std::string NavigationSystem::trim(const std::string &value) {
    std::size_t start = value.find_first_not_of(" \t\r\n");
    std::size_t end = value.find_last_not_of(" \t\r\n");
    if (start == std::string::npos || end == std::string::npos) {
        return "";
    }
    return value.substr(start, end - start + 1);
}

std::vector<std::string> NavigationSystem::split(const std::string &value, char delimiter) {
    std::vector<std::string> pieces;
    std::stringstream stream(value);
    std::string part;
    while (std::getline(stream, part, delimiter)) {
        pieces.push_back(trim(part));
    }
    return pieces;
}

std::string NavigationSystem::joinPath(const std::vector<std::string> &path) {
    std::ostringstream stream;
    for (std::size_t index = 0; index < path.size(); ++index) {
        if (index > 0) {
            stream << " -> ";
        }
        stream << path[index];
    }
    return stream.str();
}

std::string NavigationSystem::jsonEscape(const std::string &value) {
    std::ostringstream stream;
    for (std::size_t index = 0; index < value.size(); ++index) {
        char current = value[index];
        switch (current) {
            case '\\': stream << "\\\\"; break;
            case '"': stream << "\\\""; break;
            case '\n': stream << "\\n"; break;
            case '\r': stream << "\\r"; break;
            case '\t': stream << "\\t"; break;
            default: stream << current; break;
        }
    }
    return stream.str();
}

std::string NavigationSystem::formatDouble(double value) {
    std::ostringstream stream;
    stream << std::fixed << std::setprecision(1) << value;
    return stream.str();
}

bool NavigationSystem::loadFromFile(const std::string &filePath, std::string &errorMessage) {
    std::ifstream input(filePath.c_str());
    if (!input.is_open()) {
        errorMessage = "Unable to open city data file: " + filePath;
        return false;
    }

    cityGraphs.clear();
    std::string line;
    std::string currentCity;

    while (std::getline(input, line)) {
        line = trim(line);
        if (line.empty() || line[0] == '#') {
            continue;
        }

        std::vector<std::string> tokens = split(line, ' ');
        if (tokens.empty()) {
            continue;
        }

        if (tokens[0] == "CITY" && tokens.size() >= 2) {
            currentCity = tokens[1];
            cityGraphs[currentCity] = Graph();
            continue;
        }

        if (tokens[0] == "ENDCITY") {
            currentCity.clear();
            continue;
        }

        if (currentCity.empty()) {
            errorMessage = "Malformed data file. Found entries before CITY declaration.";
            return false;
        }

        if (tokens[0] == "LOCATION" && tokens.size() >= 4) {
            double x = std::atof(tokens[2].c_str());
            double y = std::atof(tokens[3].c_str());
            cityGraphs[currentCity].addLocation(tokens[1], x, y);
            continue;
        }

        if (tokens[0] == "ROAD" && tokens.size() >= 5) {
            double distance = std::atof(tokens[3].c_str());
            double trafficDelay = std::atof(tokens[4].c_str());
            cityGraphs[currentCity].addRoad(tokens[1], tokens[2], distance, trafficDelay);
            continue;
        }
    }

    if (cityGraphs.empty()) {
        errorMessage = "No city data found in file.";
        return false;
    }

    return true;
}

bool NavigationSystem::hasCity(const std::string &city) const {
    return cityGraphs.find(city) != cityGraphs.end();
}

std::vector<std::string> NavigationSystem::getCityNames() const {
    std::vector<std::string> names;
    for (std::map<std::string, Graph>::const_iterator it = cityGraphs.begin(); it != cityGraphs.end(); ++it) {
        names.push_back(it->first);
    }
    return names;
}

std::vector<std::string> NavigationSystem::getLocationsForCity(const std::string &city) const {
    std::map<std::string, Graph>::const_iterator it = cityGraphs.find(city);
    if (it == cityGraphs.end()) {
        return std::vector<std::string>();
    }
    return it->second.getLocationNames();
}

RouteComparison NavigationSystem::findRoutes(const std::string &city,
                                             const std::string &source,
                                             const std::string &destination,
                                             std::string &errorMessage) const {
    RouteComparison comparison;
    std::map<std::string, Graph>::const_iterator it = cityGraphs.find(city);
    if (it == cityGraphs.end()) {
        errorMessage = "City '" + city + "' is not available.";
        return comparison;
    }

    if (!it->second.hasLocation(source)) {
        errorMessage = "Source location '" + source + "' does not exist in " + city + ".";
        return comparison;
    }

    if (!it->second.hasLocation(destination)) {
        errorMessage = "Destination location '" + destination + "' does not exist in " + city + ".";
        return comparison;
    }

    comparison = it->second.compareRoutes(city, source, destination);
    if (!comparison.shortestRoute.found) {
        errorMessage = "No route found between the selected locations.";
    }
    return comparison;
}

PathResult NavigationSystem::findAStarRoute(const std::string &city,
                                            const std::string &source,
                                            const std::string &destination,
                                            bool useTraffic,
                                            std::string &errorMessage) const {
    PathResult route;
    std::map<std::string, Graph>::const_iterator it = cityGraphs.find(city);
    if (it == cityGraphs.end()) {
        errorMessage = "City '" + city + "' is not available for A*.";
        return route;
    }

    route = it->second.aStar(city, source, destination, useTraffic);
    if (!route.found) {
        errorMessage = "A* could not find a route for the selected locations.";
    }
    return route;
}

bool NavigationSystem::writeResultToFile(const std::string &filePath,
                                         const RouteComparison &comparison,
                                         const PathResult &aStarRoute,
                                         std::string &errorMessage) const {
    std::ofstream output(filePath.c_str());
    if (!output.is_open()) {
        errorMessage = "Unable to write output file: " + filePath;
        return false;
    }

    output << buildRouteJson(comparison, aStarRoute);
    return true;
}

std::string NavigationSystem::buildCitiesJson() const {
    std::ostringstream stream;
    stream << "{";
    stream << "\"cities\":[";

    bool firstCity = true;
    for (std::map<std::string, Graph>::const_iterator cityIt = cityGraphs.begin(); cityIt != cityGraphs.end(); ++cityIt) {
        if (!firstCity) {
            stream << ",";
        }
        firstCity = false;

        stream << "{";
        stream << "\"name\":\"" << jsonEscape(cityIt->first) << "\",";
        stream << "\"locations\":[";

        std::vector<std::string> locationNames = cityIt->second.getLocationNames();
        for (std::size_t index = 0; index < locationNames.size(); ++index) {
            if (index > 0) {
                stream << ",";
            }
            stream << "\"" << jsonEscape(locationNames[index]) << "\"";
        }

        stream << "]";
        stream << "}";
    }

    stream << "]";
    stream << "}";
    return stream.str();
}

std::string NavigationSystem::buildRouteJson(const RouteComparison &comparison, const PathResult &aStarRoute) const {
    std::ostringstream stream;
    stream << "{";
    stream << "\"city\":\"" << jsonEscape(comparison.shortestRoute.city) << "\",";
    stream << "\"source\":\"" << jsonEscape(comparison.shortestRoute.source) << "\",";
    stream << "\"destination\":\"" << jsonEscape(comparison.shortestRoute.destination) << "\",";

    const PathResult *routes[3];
    routes[0] = &comparison.shortestRoute;
    routes[1] = &comparison.fastestRoute;
    routes[2] = &aStarRoute;
    const char *routeKeys[3] = {"shortestRoute", "fastestRoute", "aStarRoute"};

    for (int routeIndex = 0; routeIndex < 3; ++routeIndex) {
        if (routeIndex > 0) {
            stream << ",";
        }

        const PathResult &route = *routes[routeIndex];
        stream << "\"" << routeKeys[routeIndex] << "\":{";
        stream << "\"found\":" << (route.found ? "true" : "false") << ",";
        stream << "\"algorithm\":\"" << jsonEscape(route.algorithm) << "\",";
        stream << "\"baseDistance\":" << formatDouble(route.baseDistance) << ",";
        stream << "\"trafficAdjustedDistance\":" << formatDouble(route.trafficAdjustedDistance) << ",";
        stream << "\"path\":[";
        for (std::size_t pathIndex = 0; pathIndex < route.path.size(); ++pathIndex) {
            if (pathIndex > 0) {
                stream << ",";
            }
            stream << "\"" << jsonEscape(route.path[pathIndex]) << "\"";
        }
        stream << "]";
        stream << "}";
    }

    stream << ",\"alternatives\":[";
    for (std::size_t index = 0; index < comparison.alternatives.size(); ++index) {
        if (index > 0) {
            stream << ",";
        }
        const PathResult &route = comparison.alternatives[index];
        stream << "{";
        stream << "\"algorithm\":\"" << jsonEscape(route.algorithm) << "\",";
        stream << "\"baseDistance\":" << formatDouble(route.baseDistance) << ",";
        stream << "\"trafficAdjustedDistance\":" << formatDouble(route.trafficAdjustedDistance) << ",";
        stream << "\"path\":[";
        for (std::size_t pathIndex = 0; pathIndex < route.path.size(); ++pathIndex) {
            if (pathIndex > 0) {
                stream << ",";
            }
            stream << "\"" << jsonEscape(route.path[pathIndex]) << "\"";
        }
        stream << "]";
        stream << "}";
    }
    stream << "]";
    stream << "}";
    return stream.str();
}

std::string NavigationSystem::buildTerminalReport(const RouteComparison &comparison, const PathResult &aStarRoute) const {
    std::ostringstream stream;
    stream << "\n";
    stream << "City: " << comparison.shortestRoute.city << "\n";
    stream << "Source: " << comparison.shortestRoute.source << "\n";
    stream << "Destination: " << comparison.shortestRoute.destination << "\n\n";

    stream << "Shortest Path:\n";
    stream << joinPath(comparison.shortestRoute.path) << "\n";
    stream << "Total Distance: " << formatDouble(comparison.shortestRoute.baseDistance) << " km\n\n";

    stream << "Fastest Path (Traffic-Aware):\n";
    stream << joinPath(comparison.fastestRoute.path) << "\n";
    stream << "Effective Distance: " << formatDouble(comparison.fastestRoute.trafficAdjustedDistance) << " km\n\n";

    stream << "A* Suggested Route:\n";
    if (aStarRoute.found) {
        stream << joinPath(aStarRoute.path) << "\n";
        stream << "Estimated Cost: " << formatDouble(aStarRoute.trafficAdjustedDistance) << " km\n";
    } else {
        stream << "Unavailable for the chosen route.\n";
    }

    if (!comparison.alternatives.empty()) {
        stream << "\nAlternative Routes:\n";
        for (std::size_t index = 0; index < comparison.alternatives.size(); ++index) {
            stream << index + 1 << ". "
                   << joinPath(comparison.alternatives[index].path)
                   << " | effective distance: "
                   << formatDouble(comparison.alternatives[index].trafficAdjustedDistance)
                   << " km\n";
        }
    }

    return stream.str();
}

std::string NavigationSystem::buildAsciiMap(const std::string &city) const {
    if (city == "Delhi") {
        return
            "  Rohini ---- KarolBagh ---- ConnaughtPlace ---- Akshardham\n"
            "     |             |                |                |\n"
            "  Pitampura      AIIMS ----------- IndiaGate ------ LajpatNagar\n"
            "                                      \\\n"
            "                                       Saket\n";
    }

    if (city == "Mumbai") {
        return
            "  Andheri ---- Bandra ---- Dadar ---- CST\n"
            "     |            |          |         |\n"
            "  Goregaon     BKC       LowerParel  Colaba\n"
            "                  \\\n"
            "                 Powai\n";
    }

    if (city == "Noida") {
        return
            "  Sector18 ---- BotanicalGarden ---- Sector62\n"
            "      |                |                |\n"
            "  FilmCity        CityCentre        KnowledgePark\n"
            "      |                \\\n"
            "   PariChowk ---- Sector137 ---- JewarLink\n";
    }

    return "ASCII map not available for the selected city.\n";
}
