#include "http_server.h"
#include "navigation_system.h"

#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

namespace {
    const std::string RESET = "\033[0m";
    const std::string CYAN = "\033[36m";
    const std::string GREEN = "\033[32m";
    const std::string YELLOW = "\033[33m";
    const std::string RED = "\033[31m";
    const std::string BOLD = "\033[1m";

    void printBanner() {
        std::cout << CYAN;
        std::cout << "=============================================\n";
        std::cout << "   SMART TRAFFIC NAVIGATION SYSTEM (C++)\n";
        std::cout << "=============================================\n";
        std::cout << RESET;
        std::cout << "Graph algorithms powering mini city navigation.\n";
        std::cout << "Modes: interactive terminal and browser server.\n";
    }

    void printCities(const std::vector<std::string> &cities) {
        std::cout << "\nAvailable Cities:\n";
        for (std::size_t index = 0; index < cities.size(); ++index) {
            std::cout << "  " << index + 1 << ". " << cities[index] << "\n";
        }
    }
}

int main(int argc, char *argv[]) {
    NavigationSystem system;
    std::string errorMessage;
    if (!system.loadFromFile("data/cities.txt", errorMessage)) {
        std::cerr << RED << "Error: " << errorMessage << RESET << "\n";
        return 1;
    }

    if (argc >= 2 && std::string(argv[1]) == "--server") {
        int port = 8080;
        if (argc >= 3) {
            port = std::atoi(argv[2]);
        }

        HttpServer server(system, "frontend", "output/result.json");
        if (!server.start(port, errorMessage)) {
            std::cerr << RED << "Server error: " << errorMessage << RESET << "\n";
            return 1;
        }
        return 0;
    }

    if (argc >= 5 && std::string(argv[1]) == "--route") {
        std::string city = argv[2];
        std::string source = argv[3];
        std::string destination = argv[4];

        RouteComparison comparison = system.findRoutes(city, source, destination, errorMessage);
        if (!errorMessage.empty()) {
            std::cerr << RED << errorMessage << RESET << "\n";
            return 1;
        }

        std::string aStarError;
        PathResult aStarRoute = system.findAStarRoute(city, source, destination, true, aStarError);
        std::string writeError;
        system.writeResultToFile("output/result.json", comparison, aStarRoute, writeError);

        std::cout << system.buildTerminalReport(comparison, aStarRoute);
        return 0;
    }

    printBanner();
    printCities(system.getCityNames());

    std::string selectedCity;
    std::string source;
    std::string destination;

    std::cout << "\nEnter city name: ";
    std::getline(std::cin, selectedCity);
    if (!system.hasCity(selectedCity)) {
        std::cerr << RED << "Invalid city selection." << RESET << "\n";
        return 1;
    }

    std::cout << "\n" << BOLD << "ASCII Network Map for " << selectedCity << RESET << "\n";
    std::cout << GREEN << system.buildAsciiMap(selectedCity) << RESET << "\n";

    std::vector<std::string> locations = system.getLocationsForCity(selectedCity);
    std::cout << "Locations: ";
    for (std::size_t index = 0; index < locations.size(); ++index) {
        if (index > 0) {
            std::cout << ", ";
        }
        std::cout << locations[index];
    }
    std::cout << "\n\nEnter source location: ";
    std::getline(std::cin, source);
    std::cout << "Enter destination location: ";
    std::getline(std::cin, destination);

    RouteComparison comparison = system.findRoutes(selectedCity, source, destination, errorMessage);
    if (!errorMessage.empty()) {
        std::cerr << RED << errorMessage << RESET << "\n";
        return 1;
    }

    std::string aStarError;
    PathResult aStarRoute = system.findAStarRoute(selectedCity, source, destination, true, aStarError);
    std::string writeError;
    system.writeResultToFile("output/result.json", comparison, aStarRoute, writeError);

    std::cout << YELLOW << system.buildTerminalReport(comparison, aStarRoute) << RESET;
    if (!writeError.empty()) {
        std::cout << RED << "\nWarning: " << writeError << RESET << "\n";
    } else {
        std::cout << GREEN << "\nResult saved to output/result.json\n" << RESET;
    }

    return 0;
}
