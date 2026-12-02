#include "Graph.h"
#include <iostream>
#include <iomanip>
using namespace std;

static const long long INF = 1000000000000000LL;

Graph::Graph() : cityCount(0) {
    for (int i = 0; i < MAX_CITIES; i++) adj[i] = nullptr;
}

Graph::~Graph() { clear(); }

void Graph::clear() {
    for (int i = 0; i < cityCount; i++) {
        RouteEdge* cur = adj[i];
        while (cur) {
            RouteEdge* next = cur->next;
            delete cur;
            cur = next;
        }
        adj[i] = nullptr;
        cities[i] = "";
    }
    cityCount = 0;
}

int Graph::findCity(const string& name) const {
    for (int i = 0; i < cityCount; i++)
        if (cities[i] == name) return i;
    return -1;
}

int Graph::addCity(const string& name) {
    if (cityCount >= MAX_CITIES) return -1;
    cities[cityCount] = name;
    adj[cityCount] = nullptr;
    return cityCount++;
}

bool Graph::addRoute(const string& from, const string& to, long long cost, const string& flightId) {
    if (from == to || cost <= 0) return false;
    int a = findCity(from);
    if (a == -1) a = addCity(from);
    int b = findCity(to);
    if (b == -1) b = addCity(to);
    if (a == -1 || b == -1) return false;          // city table is full

    for (RouteEdge* e = adj[a]; e; e = e->next) {
        if (e->to == b) {                          // already a flight on this leg: keep cheaper
            if (cost < e->cost) { e->cost = cost; e->flightId = flightId; }
            return true;
        }
    }
    RouteEdge* e = new RouteEdge(b, cost, flightId);
    e->next = adj[a];
    adj[a] = e;
    return true;
}

bool Graph::hasCity(const string& name) const { return findCity(name) != -1; }

bool Graph::hasRoute(const string& from, const string& to) const {
    int a = findCity(from), b = findCity(to);
    if (a == -1 || b == -1) return false;
    for (RouteEdge* e = adj[a]; e; e = e->next)
        if (e->to == b) return true;
    return false;
}

// BFS with a plain array as the queue
bool Graph::isReachable(const string& from, const string& to) const {
    int start = findCity(from), target = findCity(to);
    if (start == -1 || target == -1) return false;
    if (start == target) return true;

    bool visited[MAX_CITIES];
    int queue[MAX_CITIES];
    for (int i = 0; i < MAX_CITIES; i++) visited[i] = false;
    int front = 0, rear = 0;
    queue[rear++] = start;
    visited[start] = true;

    while (front < rear) {
        int cur = queue[front++];
        for (RouteEdge* e = adj[cur]; e; e = e->next) {
            if (e->to == target) return true;
            if (!visited[e->to]) {
                visited[e->to] = true;
                queue[rear++] = e->to;
            }
        }
    }
    return false;
}

bool Graph::cheapestRoute(const string& from, const string& to,
                          string path[], string flightIds[], int& hops, long long& total) const {
    int start = findCity(from), target = findCity(to);
    if (start == -1 || target == -1 || start == target) return false;

    long long dist[MAX_CITIES];
    bool done[MAX_CITIES];
    int prevCity[MAX_CITIES];
    string prevFlight[MAX_CITIES];
    for (int i = 0; i < cityCount; i++) { dist[i] = INF; done[i] = false; prevCity[i] = -1; }
    dist[start] = 0;

    for (int step = 0; step < cityCount; step++) {
        // pick the unvisited city with the smallest known cost
        int u = -1;
        for (int i = 0; i < cityCount; i++)
            if (!done[i] && dist[i] < INF && (u == -1 || dist[i] < dist[u])) u = i;
        if (u == -1) break;                 // the rest are unreachable
        done[u] = true;
        if (u == target) break;

        for (RouteEdge* e = adj[u]; e; e = e->next) {
            if (!done[e->to] && dist[u] + e->cost < dist[e->to]) {
                dist[e->to] = dist[u] + e->cost;
                prevCity[e->to] = u;
                prevFlight[e->to] = e->flightId;
            }
        }
    }
    if (dist[target] >= INF) return false;

    // walk back from the destination, then reverse into path[]
    int count = 0;
    for (int c = target; c != -1; c = prevCity[c]) count++;
    hops = count - 1;
    int idx = hops;
    for (int c = target; c != -1; c = prevCity[c]) {
        path[idx] = cities[c];
        if (idx > 0) flightIds[idx - 1] = prevFlight[c];
        idx--;
    }
    total = dist[target];
    return true;
}

// Of two possible flights between the same pair of cities, return the cheaper one
// (either pointer may be nullptr).
static const RouteEdge* cheaperOf(const RouteEdge* a, const RouteEdge* b) {
    if (!a) return b;
    if (!b) return a;
    return (b->cost < a->cost) ? b : a;
}

bool Graph::minimumSpanningTree(const string& startCity,
                                string cityA[], string cityB[], long long cost[], string flightIds[],
                                int& edgeCount, long long& total, int& citiesReached) const {
    int start = findCity(startCity);
    edgeCount = 0;
    total = 0;
    citiesReached = 0;
    if (start == -1) return false;

    // best[u][v] = cheapest flight u -> v (nullptr if there is none)
    const RouteEdge* best[MAX_CITIES][MAX_CITIES];
    for (int u = 0; u < MAX_CITIES; u++)
        for (int v = 0; v < MAX_CITIES; v++) best[u][v] = nullptr;
    for (int u = 0; u < cityCount; u++)
        for (RouteEdge* e = adj[u]; e; e = e->next)
            best[u][e->to] = cheaperOf(best[u][e->to], e);

    long long key[MAX_CITIES];              // cheapest link that connects each city to the tree
    bool inTree[MAX_CITIES];
    int parent[MAX_CITIES];
    const RouteEdge* parentEdge[MAX_CITIES];
    for (int i = 0; i < cityCount; i++) {
        key[i] = INF; inTree[i] = false; parent[i] = -1; parentEdge[i] = nullptr;
    }
    key[start] = 0;

    for (int step = 0; step < cityCount; step++) {
        // pick the city outside the tree that is cheapest to connect
        int u = -1;
        for (int i = 0; i < cityCount; i++)
            if (!inTree[i] && key[i] < INF && (u == -1 || key[i] < key[u])) u = i;
        if (u == -1) break;                 // the remaining cities cannot be reached at all
        inTree[u] = true;
        citiesReached++;

        if (parent[u] != -1) {              // record the link that brought u into the tree
            cityA[edgeCount] = cities[parent[u]];
            cityB[edgeCount] = cities[u];
            cost[edgeCount] = parentEdge[u]->cost;
            flightIds[edgeCount] = parentEdge[u]->flightId;
            total += parentEdge[u]->cost;
            edgeCount++;
        }

        // maybe u offers a cheaper link to the cities that are still outside
        for (int v = 0; v < cityCount; v++) {
            if (inTree[v]) continue;
            const RouteEdge* e = cheaperOf(best[u][v], best[v][u]);   // direction ignored
            if (e && e->cost < key[v]) {
                key[v] = e->cost;
                parent[v] = u;
                parentEdge[v] = e;
            }
        }
    }
    return true;
}

void Graph::printNetwork() const {
    if (cityCount == 0) { cout << "No routes.\n"; return; }
    for (int i = 0; i < cityCount; i++) {
        cout << "  " << left << setw(12) << cities[i] << "-> ";
        RouteEdge* e = adj[i];
        if (!e) cout << "(no outgoing flights)";
        while (e) {
            cout << cities[e->to] << " [Rs " << e->cost << ", " << e->flightId << "]";
            if (e->next) cout << ", ";
            e = e->next;
        }
        cout << "\n";
    }
}

int Graph::getCityCount() const { return cityCount; }
