#ifndef GRAPH_H
#define GRAPH_H

#include <limits>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

struct Location {
    std::string name;
    double x;
    double y;
};

struct Edge {
    std::string to;
    double distance;
    double trafficDelay;
};

struct PathResult {
    bool found;
    std::string city;
    std::string source;
    std::string destination;
    std::string algorithm;
    std::vector<std::string> path;
    double baseDistance;
    double trafficAdjustedDistance;
};

struct RouteComparison {
    PathResult shortestRoute;
    PathResult fastestRoute;
    std::vector<PathResult> alternatives;
};

class Graph {
public:
    void addLocation(const std::string &name, double x, double y);
    void addRoad(const std::string &from, const std::string &to, double distance, double trafficDelay);
    bool hasLocation(const std::string &name) const;
    std::vector<std::string> getLocationNames() const;
    const std::map<std::string, Location> &getLocations() const;
    const std::map<std::string, std::vector<Edge> > &getAdjacencyList() const;

    PathResult dijkstra(const std::string &city,
                        const std::string &source,
                        const std::string &destination,
                        bool useTraffic) const;

    PathResult aStar(const std::string &city,
                     const std::string &source,
                     const std::string &destination,
                     bool useTraffic) const;

    std::vector<std::vector<double> > floydWarshall() const;
    RouteComparison compareRoutes(const std::string &city,
                                  const std::string &source,
                                  const std::string &destination) const;

private:
    std::map<std::string, Location> locations;
    std::map<std::string, std::vector<Edge> > adjacencyList;

    double heuristic(const std::string &from, const std::string &to) const;
    PathResult buildPathResult(const std::string &city,
                               const std::string &source,
                               const std::string &destination,
                               const std::string &algorithm,
                               const std::map<std::string, std::string> &parent,
                               const std::map<std::string, double> &distance,
                               bool useTraffic) const;
    std::vector<PathResult> buildAlternativeRoutes(const std::string &city,
                                                   const std::string &source,
                                                   const std::string &destination,
                                                   const PathResult &seed) const;
    PathResult dijkstraWithBlockedEdge(const std::string &city,
                                       const std::string &source,
                                       const std::string &destination,
                                       const std::pair<std::string, std::string> &blockedEdge,
                                       bool useTraffic) const;
    double edgeDistance(const std::string &from, const std::string &to, bool useTraffic) const;
};

#endif
