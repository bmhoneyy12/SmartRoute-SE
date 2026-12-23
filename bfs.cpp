#include "bfs.h"
#include "queue.h"

void BFS::findReachable(Graph& graph,
                        int source,
                        bool visited[])
{
    int n = graph.getTotalLocations();

    // BFS STEP 1: Initialize visited array
    for (int i = 0; i < MAX_LOCATIONS; i++)
        visited[i] = false;

    if (source < 0 || source >= n)
        return;

    // DATA STRUCTURE 3: Queue
    Queue q;

    // BFS STEP 2: Visit starting location
    visited[source] = true;
    q.enqueue(source);

    while (!q.isEmpty())
    {
        // BFS STEP 3: Remove front vertex
        int current = q.dequeue();

        // DATA STRUCTURE 1: Graph
        Edge* road = graph.getNeighbors(current);

        // BFS STEP 4: Explore neighbors
        while (road != nullptr)
        {
            int neighbor = road->destination;

            // Ignore closed roads
            if (road->isOpen && !visited[neighbor])
            {
                // BFS STEP 5: Visit and enqueue
                visited[neighbor] = true;
                q.enqueue(neighbor);
            }

            road = road->next;
        }
    }
}

bool BFS::isReachable(Graph& graph,
                      int source,
                      int destination)
{
    if (destination < 0 ||
        destination >= graph.getTotalLocations())
        return false;

    bool visited[MAX_LOCATIONS];

    findReachable(graph, source, visited);

    return visited[destination];
}