#include "graph.h"

#include <algorithm>
#include <cmath>
#include <queue>
#include <sstream>

namespace {
    const double INF = std::numeric_limits<double>::max() / 4.0;
}

void Graph::addLocation(const std::string &name, double x, double y) {
    Location location;
    location.name = name;
    location.x = x;
    location.y = y;
    locations[name] = location;
    if (adjacencyList.find(name) == adjacencyList.end()) {
        adjacencyList[name] = std::vector<Edge>();
    }
}

void Graph::addRoad(const std::string &from, const std::string &to, double distance, double trafficDelay) {
    Edge forward = {to, distance, trafficDelay};
    Edge backward = {from, distance, trafficDelay};
    adjacencyList[from].push_back(forward);
    adjacencyList[to].push_back(backward);
}

bool Graph::hasLocation(const std::string &name) const {
    return locations.find(name) != locations.end();
}

std::vector<std::string> Graph::getLocationNames() const {
    std::vector<std::string> names;
    for (std::map<std::string, Location>::const_iterator it = locations.begin(); it != locations.end(); ++it) {
        names.push_back(it->first);
    }
    return names;
}

const std::map<std::string, Location> &Graph::getLocations() const {
    return locations;
}

const std::map<std::string, std::vector<Edge> > &Graph::getAdjacencyList() const {
    return adjacencyList;
}

double Graph::heuristic(const std::string &from, const std::string &to) const {
    std::map<std::string, Location>::const_iterator fromIt = locations.find(from);
    std::map<std::string, Location>::const_iterator toIt = locations.find(to);
    if (fromIt == locations.end() || toIt == locations.end()) {
        return 0.0;
    }

    double dx = fromIt->second.x - toIt->second.x;
    double dy = fromIt->second.y - toIt->second.y;
    return std::sqrt(dx * dx + dy * dy);
}

double Graph::edgeDistance(const std::string &from, const std::string &to, bool useTraffic) const {
    std::map<std::string, std::vector<Edge> >::const_iterator it = adjacencyList.find(from);
    if (it == adjacencyList.end()) {
        return 0.0;
    }

    for (std::size_t index = 0; index < it->second.size(); ++index) {
        if (it->second[index].to == to) {
            return useTraffic ? it->second[index].distance + it->second[index].trafficDelay : it->second[index].distance;
        }
    }

    return 0.0;
}

PathResult Graph::buildPathResult(const std::string &city,
                                  const std::string &source,
                                  const std::string &destination,
                                  const std::string &algorithm,
                                  const std::map<std::string, std::string> &parent,
                                  const std::map<std::string, double> &distance,
                                  bool useTraffic) const {
    PathResult result;
    result.found = false;
    result.city = city;
    result.source = source;
    result.destination = destination;
    result.algorithm = algorithm;
    result.baseDistance = 0.0;
    result.trafficAdjustedDistance = 0.0;

    std::map<std::string, double>::const_iterator distanceIt = distance.find(destination);
    if (distanceIt == distance.end() || distanceIt->second >= INF) {
        return result;
    }

    std::vector<std::string> reversed;
    std::string current = destination;
    reversed.push_back(current);

    while (current != source) {
        std::map<std::string, std::string>::const_iterator parentIt = parent.find(current);
        if (parentIt == parent.end()) {
            return result;
        }
        current = parentIt->second;
        reversed.push_back(current);
    }

    std::reverse(reversed.begin(), reversed.end());
    result.path = reversed;
    result.found = true;

    for (std::size_t index = 0; index + 1 < result.path.size(); ++index) {
        result.baseDistance += edgeDistance(result.path[index], result.path[index + 1], false);
        result.trafficAdjustedDistance += edgeDistance(result.path[index], result.path[index + 1], true);
    }

    if (useTraffic) {
        result.trafficAdjustedDistance = distanceIt->second;
    } else {
        result.baseDistance = distanceIt->second;
        if (result.trafficAdjustedDistance == 0.0 && result.path.size() <= 1) {
            result.trafficAdjustedDistance = distanceIt->second;
        }
    }

    return result;
}

PathResult Graph::dijkstra(const std::string &city,
                           const std::string &source,
                           const std::string &destination,
                           bool useTraffic) const {
    PathResult result;
    result.found = false;
    result.city = city;
    result.source = source;
    result.destination = destination;
    result.algorithm = useTraffic ? "Dijkstra (Traffic-Aware)" : "Dijkstra (Distance)";
    result.baseDistance = 0.0;
    result.trafficAdjustedDistance = 0.0;

    if (!hasLocation(source) || !hasLocation(destination)) {
        return result;
    }

    typedef std::pair<double, std::string> QueueNode;
    std::priority_queue<QueueNode, std::vector<QueueNode>, std::greater<QueueNode> > priorityQueue;
    std::map<std::string, double> distance;
    std::map<std::string, std::string> parent;

    for (std::map<std::string, Location>::const_iterator it = locations.begin(); it != locations.end(); ++it) {
        distance[it->first] = INF;
    }

    distance[source] = 0.0;
    priorityQueue.push(std::make_pair(0.0, source));

    while (!priorityQueue.empty()) {
        QueueNode current = priorityQueue.top();
        priorityQueue.pop();

        if (current.first > distance[current.second]) {
            continue;
        }

        if (current.second == destination) {
            break;
        }

        std::map<std::string, std::vector<Edge> >::const_iterator adjacencyIt = adjacencyList.find(current.second);
        if (adjacencyIt == adjacencyList.end()) {
            continue;
        }

        for (std::size_t index = 0; index < adjacencyIt->second.size(); ++index) {
            const Edge &edge = adjacencyIt->second[index];
            double cost = useTraffic ? edge.distance + edge.trafficDelay : edge.distance;
            double candidate = current.first + cost;
            if (candidate < distance[edge.to]) {
                distance[edge.to] = candidate;
                parent[edge.to] = current.second;
                priorityQueue.push(std::make_pair(candidate, edge.to));
            }
        }
    }

    return buildPathResult(city, source, destination, result.algorithm, parent, distance, useTraffic);
}

PathResult Graph::aStar(const std::string &city,
                        const std::string &source,
                        const std::string &destination,
                        bool useTraffic) const {
    PathResult result;
    result.found = false;
    result.city = city;
    result.source = source;
    result.destination = destination;
    result.algorithm = useTraffic ? "A* (Traffic-Aware)" : "A* (Distance)";
    result.baseDistance = 0.0;
    result.trafficAdjustedDistance = 0.0;

    if (!hasLocation(source) || !hasLocation(destination)) {
        return result;
    }

    typedef std::pair<double, std::string> QueueNode;
    std::priority_queue<QueueNode, std::vector<QueueNode>, std::greater<QueueNode> > openSet;
    std::map<std::string, double> gScore;
    std::map<std::string, double> fScore;
    std::map<std::string, std::string> parent;

    for (std::map<std::string, Location>::const_iterator it = locations.begin(); it != locations.end(); ++it) {
        gScore[it->first] = INF;
        fScore[it->first] = INF;
    }

    gScore[source] = 0.0;
    fScore[source] = heuristic(source, destination);
    openSet.push(std::make_pair(fScore[source], source));

    while (!openSet.empty()) {
        QueueNode current = openSet.top();
        openSet.pop();

        if (current.second == destination) {
            break;
        }

        std::map<std::string, std::vector<Edge> >::const_iterator adjacencyIt = adjacencyList.find(current.second);
        if (adjacencyIt == adjacencyList.end()) {
            continue;
        }

        for (std::size_t index = 0; index < adjacencyIt->second.size(); ++index) {
            const Edge &edge = adjacencyIt->second[index];
            double cost = useTraffic ? edge.distance + edge.trafficDelay : edge.distance;
            double tentativeScore = gScore[current.second] + cost;
            if (tentativeScore < gScore[edge.to]) {
                parent[edge.to] = current.second;
                gScore[edge.to] = tentativeScore;
                fScore[edge.to] = tentativeScore + heuristic(edge.to, destination);
                openSet.push(std::make_pair(fScore[edge.to], edge.to));
            }
        }
    }

    return buildPathResult(city, source, destination, result.algorithm, parent, gScore, useTraffic);
}

std::vector<std::vector<double> > Graph::floydWarshall() const {
    std::vector<std::string> nodes = getLocationNames();
    std::map<std::string, std::size_t> indexOf;
    for (std::size_t index = 0; index < nodes.size(); ++index) {
        indexOf[nodes[index]] = index;
    }

    std::vector<std::vector<double> > distance(nodes.size(), std::vector<double>(nodes.size(), INF));
    for (std::size_t index = 0; index < nodes.size(); ++index) {
        distance[index][index] = 0.0;
    }

    for (std::map<std::string, std::vector<Edge> >::const_iterator it = adjacencyList.begin(); it != adjacencyList.end(); ++it) {
        for (std::size_t edgeIndex = 0; edgeIndex < it->second.size(); ++edgeIndex) {
            const Edge &edge = it->second[edgeIndex];
            std::size_t fromIndex = indexOf[it->first];
            std::size_t toIndex = indexOf[edge.to];
            distance[fromIndex][toIndex] = std::min(distance[fromIndex][toIndex], edge.distance);
        }
    }

    for (std::size_t via = 0; via < nodes.size(); ++via) {
        for (std::size_t from = 0; from < nodes.size(); ++from) {
            for (std::size_t to = 0; to < nodes.size(); ++to) {
                if (distance[from][via] + distance[via][to] < distance[from][to]) {
                    distance[from][to] = distance[from][via] + distance[via][to];
                }
            }
        }
    }

    return distance;
}


std::vector<PathResult> Graph::buildAlternativeRoutes(const std::string &city,
                                                      const std::string &source,
                                                      const std::string &destination,
                                                      const PathResult &seed) const {
    std::vector<PathResult> alternatives;
    std::set<std::string> seen;

    for (std::size_t index = 0; index + 1 < seed.path.size(); ++index) {
        PathResult candidate = dijkstraWithBlockedEdge(city,
                                                       source,
                                                       destination,
                                                       std::make_pair(seed.path[index], seed.path[index + 1]),
                                                       true);
        if (!candidate.found) {
            continue;
        }

        std::ostringstream keyBuilder;
        for (std::size_t routeIndex = 0; routeIndex < candidate.path.size(); ++routeIndex) {
            keyBuilder << candidate.path[routeIndex] << ">";
        }
        std::string key = keyBuilder.str();

        if (seen.find(key) == seen.end()) {
            seen.insert(key);
            alternatives.push_back(candidate);
        }
    }

    std::sort(alternatives.begin(), alternatives.end(),
        [](const PathResult &left, const PathResult &right) {
            return left.trafficAdjustedDistance < right.trafficAdjustedDistance;
        });

    if (alternatives.size() > 3) {
        alternatives.resize(3);
    }

    return alternatives;
}

RouteComparison Graph::compareRoutes(const std::string &city,
                                     const std::string &source,
                                     const std::string &destination) const {
    RouteComparison comparison;
    comparison.shortestRoute = dijkstra(city, source, destination, false);
    comparison.fastestRoute = dijkstra(city, source, destination, true);
    if (comparison.fastestRoute.found) {
        comparison.alternatives = buildAlternativeRoutes(city, source, destination, comparison.fastestRoute);
    }
    return comparison;
}
