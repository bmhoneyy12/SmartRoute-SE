#include "graph.h"

Graph::Graph()
{
    totalLocations = 0;

    for (int i = 0; i < MAX_LOCATIONS; i++)
    {
        adjList[i] = nullptr;
    }
}

Graph::~Graph()
{
    for (int i = 0; i < totalLocations; i++)
    {
        Edge* temp = adjList[i];

        while (temp != nullptr)
        {
            Edge* next = temp->next;
            delete temp;
            temp = next;
        }
    }
}

int Graph::addLocation(string name)
{
    if (totalLocations >= MAX_LOCATIONS)
        return -1;

    locations[totalLocations] = name;

    totalLocations++;

    return totalLocations - 1;
}

void Graph::addRoad(int source, int destination,
                    double distance, double travelTime)
{
    if (source < 0 || source >= totalLocations ||
        destination < 0 || destination >= totalLocations ||
        source == destination ||
        distance <= 0 || travelTime <= 0)
    {
        return;
    }

    Edge* road1 = new Edge{
        destination, distance, travelTime,
        true, adjList[source]
    };

    adjList[source] = road1;

    Edge* road2 = new Edge{
        source, distance, travelTime,
        true, adjList[destination]
    };

    adjList[destination] = road2;
}

void Graph::updateRoadStatus(int source,
                             int destination,
                             bool status)
{
    if (source < 0 || source >= totalLocations ||
        destination < 0 || destination >= totalLocations)
        return;

    Edge* temp = adjList[source];

    while (temp != nullptr)
    {
        if (temp->destination == destination)
            temp->isOpen = status;

        temp = temp->next;
    }

    temp = adjList[destination];

    while (temp != nullptr)
    {
        if (temp->destination == source)
            temp->isOpen = status;

        temp = temp->next;
    }
}

void Graph::updateTravelTime(int source,
                             int destination,
                             double newTime)
{
    if (source < 0 || source >= totalLocations ||
        destination < 0 || destination >= totalLocations ||
        newTime <= 0)
        return;

    Edge* temp = adjList[source];

    while (temp != nullptr)
    {
        if (temp->destination == destination)
            temp->travelTime = newTime;

        temp = temp->next;
    }

    temp = adjList[destination];

    while (temp != nullptr)
    {
        if (temp->destination == source)
            temp->travelTime = newTime;

        temp = temp->next;
    }
}

string Graph::getLocation(int id)
{
    if (id < 0 || id >= totalLocations)
        return "";

    return locations[id];
}

int Graph::getTotalLocations()
{
    return totalLocations;
}

Edge* Graph::getNeighbors(int id)
{
    if (id < 0 || id >= totalLocations)
        return nullptr;

    return adjList[id];
}