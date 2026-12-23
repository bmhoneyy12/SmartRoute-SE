#ifndef DIJKSTRA_H
#define DIJKSTRA_H

#include "graph.h"

struct RouteResult
{
    double distance[MAX_LOCATIONS];
    int parent[MAX_LOCATIONS];
    bool found;

    int path[MAX_LOCATIONS];
    int pathLength;
};

// ALGORITHM 1: Dijkstra's Algorithm
class Dijkstra
{
public:
    RouteResult findRoute(Graph& graph,
                          int source,
                          int destination,
                          bool fastest);
};

#endif