#ifndef BFS_H
#define BFS_H

#include "graph.h"

// ALGORITHM 2: Breadth-First Search
class BFS
{
public:
    void findReachable(Graph& graph,
                       int source,
                       bool visited[]);

    bool isReachable(Graph& graph,
                     int source,
                     int destination);
};

#endif