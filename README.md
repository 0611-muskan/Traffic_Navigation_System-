# Smart Traffic Navigation System

Smart Traffic Navigation System is a mini navigation project built with a C++ backend and an HTML/CSS frontend. It demonstrates graph algorithms, city-wise routing, traffic-aware navigation, and a browser interface without using Node.js.

## Project Structure

- `backend/` C++ source files for graph algorithms, CLI mode, and HTTP server mode
- `frontend/` Browser interface for selecting city, source, and destination
- `data/` City graph definitions with locations, roads, distances, and traffic delays
- `output/` Generated route results saved as JSON

## Features

- Multiple cities: Delhi, Mumbai, and Noida
- Graph-based road network using adjacency lists
- Dijkstra algorithm for shortest and fastest routes
- A* algorithm with heuristic coordinates
- Floyd Warshall structure for all-pairs shortest path support
- Traffic simulation using dynamic edge delay
- Route comparison with alternate traffic-aware options
- Interactive terminal mode with colors and ASCII maps
- File-based persistence to `output/result.json`
- Lightweight browser UI served directly by the C++ backend

## Build

Compile the project from the repository root:

```powershell
g++ -std=c++11 backend/main.cpp backend/graph.cpp backend/navigation_system.cpp backend/http_server.cpp -o backend/smart_traffic_navigation.exe -lws2_32
```

## Run Interactive Terminal Mode

```powershell
.\backend\smart_traffic_navigation.exe
```

## Run Browser Mode

```powershell
.\backend\smart_traffic_navigation.exe --server 8080
```

Then open:

```text
http://localhost:8080
```

## Run a Direct Route Query

```powershell
.\backend\smart_traffic_navigation.exe --route Delhi ConnaughtPlace Saket
```

This prints the route summary in the terminal and writes the latest result to `output/result.json`.
