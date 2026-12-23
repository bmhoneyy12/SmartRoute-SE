#ifndef DATABASE_H
#define DATABASE_H

#include <QSqlDatabase>
#include <QString>
#include "graph.h"

class Database
{
private:
    QSqlDatabase db;

    int locationIds[MAX_LOCATIONS];
    double xCoordinates[MAX_LOCATIONS];
    double yCoordinates[MAX_LOCATIONS];

    int totalLocations;

public:
    Database();

    bool connectDatabase();
    bool loadGraph(Graph& graph);

    int getGraphIndex(int databaseId);
    int getDatabaseId(int graphIndex);

    double getX(int graphIndex);
    double getY(int graphIndex);
};

#endif