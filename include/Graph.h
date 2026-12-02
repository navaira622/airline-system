#pragma once
#include <string>
using namespace std;

const int MAX_CITIES = 50;

// One flight leaving a city (a node in that city's linked list)
struct RouteEdge {
    int to;               // index of the destination city
    long long cost;       // ticket price = weight used by Dijkstra
    string flightId;      // which flight this edge represents
    RouteEdge* next;

    RouteEdge(int t, long long c, const string& id)
        : to(t), cost(c), flightId(id), next(nullptr) {}
};

// Airline network. Cities are vertices, flights are DIRECTED edges, price is the weight.
// Stored as an adjacency list. The graph is rebuilt from the flight tree whenever
// flights change, so it can never disagree with the flight catalog.
class Graph {
private:
    string cities[MAX_CITIES];
    RouteEdge* adj[MAX_CITIES];
    int cityCount;

    int findCity(const string& name) const;
    int addCity(const string& name);

public:
    Graph();
    ~Graph();
    Graph(const Graph&) = delete;
    Graph& operator=(const Graph&) = delete;

    void clear();
    // If a route between the two cities already exists, only the cheaper one is kept.
    bool addRoute(const string& from, const string& to, long long cost, const string& flightId);
    bool hasCity(const string& name) const;
    bool hasRoute(const string& from, const string& to) const;
    bool isReachable(const string& from, const string& to) const;   // BFS

    // Dijkstra (array version, O(V^2 + E)). On success fills:
    //   path[0..hops]  = city names from start to destination
    //   flightIds[0..hops-1] = flight used for each hop
    //   total = sum of ticket prices
    bool cheapestRoute(const string& from, const string& to,
                       string path[], string flightIds[], int& hops, long long& total) const;

    // Prim's algorithm (Week 16): cheapest set of links that connects every city
    // reachable from startCity, ignoring flight direction (a link can be flown either way).
    // For a link that has flights in both directions the cheaper one is used.
    // Fills the arrays (size MAX_CITIES is enough) with one entry per chosen link:
    //   cityA[i] - cityB[i], cost[i], flightIds[i]
    // citiesReached = cities in the tree; if it is less than getCityCount() the
    // network is not fully connected. Returns false if startCity is unknown.
    bool minimumSpanningTree(const string& startCity,
                             string cityA[], string cityB[], long long cost[], string flightIds[],
                             int& edgeCount, long long& total, int& citiesReached) const;

    void printNetwork() const;
    int getCityCount() const;
};
