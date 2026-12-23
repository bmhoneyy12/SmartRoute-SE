#ifndef GRAPH_H
#define GRAPH_H

#include <string>
using namespace std;

const int MAX_LOCATIONS = 100;

struct Edge
{
    int destination;
    double distance;
    double travelTime;
    bool isOpen;
    Edge* next;
};

class Graph
{
private:
    Edge* adjList[MAX_LOCATIONS];
    string locations[MAX_LOCATIONS];
    int totalLocations;

public:
    Graph();
    ~Graph();

    Graph(const Graph&) = delete;
    Graph& operator=(const Graph&) = delete;

    int addLocation(string name);

    void addRoad(int source, int destination,
                 double distance, double travelTime);

    void updateRoadStatus(int source, int destination,
                          bool status);

    void updateTravelTime(int source, int destination,
                          double newTime);

    string getLocation(int id);
    int getTotalLocations();
    Edge* getNeighbors(int id);
};

#endif