#include "dijkstra.h"
#include "minheap.h"
#include "stack.h"
#include <limits>

RouteResult Dijkstra::findRoute(Graph& graph,
                                int source,
                                int destination,
                                bool fastest)
{
    RouteResult result{};

    bool visited[MAX_LOCATIONS];

    double INF = std::numeric_limits<double>::infinity();

    int n = graph.getTotalLocations();

    result.found = false;
    result.pathLength = 0;

    // DIJKSTRA STEP 1: Initialization
    for (int i = 0; i < MAX_LOCATIONS; i++)
    {
        result.distance[i] = INF;
        result.parent[i] = -1;
        visited[i] = false;
    }

    if (source < 0 || source >= n ||
        destination < 0 || destination >= n)
    {
        return result;
    }

    // DATA STRUCTURE 2: Min Heap
    MinHeap pq;

    // DIJKSTRA STEP 2: Initialize source
    result.distance[source] = 0;
    pq.insert(source, 0);

    while (!pq.isEmpty())
    {
        // DIJKSTRA STEP 3: Select minimum cost
        HeapNode current = pq.extractMin();

        int u = current.vertex;

        if (visited[u])
            continue;

        visited[u] = true;

        // DIJKSTRA STEP 4: Check destination
        if (u == destination)
        {
            result.found = true;
            break;
        }

        // DATA STRUCTURE 1: Graph adjacency list
        Edge* road = graph.getNeighbors(u);

        // DIJKSTRA STEP 5: Explore neighbors
        while (road != nullptr)
        {
            int v = road->destination;

            // Ignore closed roads
            if (road->isOpen && !visited[v])
            {
                double weight;

                if (fastest)
                    weight = road->travelTime;
                else
                    weight = road->distance;

                double newCost =
                    result.distance[u] + weight;

                // DIJKSTRA STEP 6: Relaxation
                if (newCost < result.distance[v])
                {
                    result.distance[v] = newCost;
                    result.parent[v] = u;

                    pq.insert(v, newCost);
                }
            }

            road = road->next;
        }
    }

    // DATA STRUCTURE 4: Stack
    // Reconstruct the complete route

    if (result.found)
    {
        Stack routeStack;

        int current = destination;

        // Store the backward route
        while (current != -1)
        {
            routeStack.push(current);
            current = result.parent[current];
        }

        // Reverse the route using Stack
        while (!routeStack.isEmpty())
        {
            result.path[result.pathLength] =
                routeStack.pop();

            result.pathLength++;
        }
    }

    return result;
}