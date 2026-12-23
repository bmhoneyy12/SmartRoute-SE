
#include "database.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
#include <QDebug>
#include <QDir>
#include <QFileInfo>

// One-time migration from the original DSA database
static bool migrateLegacyData(QSqlDatabase &newDb)
{
    QString oldPath =
        QDir::homePath() + "/SmartRoute/SmartRoute.db";

    if (!QFileInfo::exists(oldPath))
    {
        qDebug() << "Original database not found. Migration skipped.";
        return true;
    }

    // Check whether the new database is empty
    QSqlQuery countQuery(newDb);

    if (!countQuery.exec(
            "SELECT "
            "(SELECT COUNT(*) FROM Locations), "
            "(SELECT COUNT(*) FROM Roads)"))
    {
        qDebug() << "Migration check failed:"
                 << countQuery.lastError().text();
        return false;
    }

    countQuery.next();

    int existingLocations = countQuery.value(0).toInt();
    int existingRoads = countQuery.value(1).toInt();

    if (existingLocations != 0 || existingRoads != 0)
    {
        qDebug() << "Migration skipped: SmartRoute SE already contains data.";
        return true;
    }

    qDebug() << "Starting one-time transport network migration...";

    const QString connectionName = "SmartRouteLegacyReadOnly";

    QSqlDatabase oldDb;

    if (QSqlDatabase::contains(connectionName))
        oldDb = QSqlDatabase::database(connectionName);
    else
        oldDb = QSqlDatabase::addDatabase("QSQLITE", connectionName);

    oldDb.setDatabaseName(oldPath);
    oldDb.setConnectOptions("QSQLITE_OPEN_READONLY");

    if (!oldDb.open())
    {
        qDebug() << "Could not open original database:"
                 << oldDb.lastError().text();
        return false;
    }

    bool migrationSuccessful = true;

    if (!newDb.transaction())
    {
        qDebug() << "Could not start migration transaction.";
        oldDb.close();
        return false;
    }

    {
        QSqlQuery oldLocations(oldDb);

        if (!oldLocations.exec(
                "SELECT location_id, name, x, y "
                "FROM Locations ORDER BY location_id"))
        {
            qDebug() << "Could not read original locations:"
                     << oldLocations.lastError().text();
            migrationSuccessful = false;
        }

        QSqlQuery insertLocation(newDb);

        insertLocation.prepare(
            "INSERT INTO Locations "
            "(location_id, location_name, area, map_x, map_y) "
            "VALUES (?, ?, ?, ?, ?)");

        while (migrationSuccessful && oldLocations.next())
        {
            insertLocation.bindValue(
                0, oldLocations.value(0));

            insertLocation.bindValue(
                1, oldLocations.value(1));

            insertLocation.bindValue(2, "");

            insertLocation.bindValue(
                3, oldLocations.value(2));

            insertLocation.bindValue(
                4, oldLocations.value(3));

            if (!insertLocation.exec())
            {
                qDebug() << "Location migration failed:"
                         << insertLocation.lastError().text();
                migrationSuccessful = false;
            }
        }
    }

    {
        QSqlQuery oldRoads(oldDb);

        if (migrationSuccessful &&
            !oldRoads.exec(
                "SELECT source_id, destination_id, "
                "distance, travel_time, is_open FROM Roads"))
        {
            qDebug() << "Could not read original roads:"
                     << oldRoads.lastError().text();
            migrationSuccessful = false;
        }

        QSqlQuery insertRoad(newDb);

        insertRoad.prepare(
            "INSERT INTO Roads "
            "(start_location_id, end_location_id, "
            "distance_km, estimated_time_min, status) "
            "VALUES (?, ?, ?, ?, ?)");

        while (migrationSuccessful && oldRoads.next())
        {
            insertRoad.bindValue(0, oldRoads.value(0));
            insertRoad.bindValue(1, oldRoads.value(1));
            insertRoad.bindValue(2, oldRoads.value(2));
            insertRoad.bindValue(3, oldRoads.value(3));

            QString status =
                oldRoads.value(4).toBool() ? "Open" : "Closed";

            insertRoad.bindValue(4, status);

            if (!insertRoad.exec())
            {
                qDebug() << "Road migration failed:"
                         << insertRoad.lastError().text();
                migrationSuccessful = false;
            }
        }
    }

    oldDb.close();

    if (migrationSuccessful)
    {
        if (!newDb.commit())
        {
            qDebug() << "Migration commit failed:"
                     << newDb.lastError().text();
            newDb.rollback();
            migrationSuccessful = false;
        }
    }
    else
    {
        newDb.rollback();
    }

    // Release the original database connection
    oldDb = QSqlDatabase();
    QSqlDatabase::removeDatabase(connectionName);

    if (migrationSuccessful)
    {
        QSqlQuery finalCount(newDb);
        finalCount.exec(
            "SELECT "
            "(SELECT COUNT(*) FROM Locations), "
            "(SELECT COUNT(*) FROM Roads)");

        if (finalCount.next())
        {
            qDebug() << "Migration completed successfully!";
            qDebug() << "Imported locations:"
                     << finalCount.value(0).toInt();
            qDebug() << "Imported roads:"
                     << finalCount.value(1).toInt();
        }
    }

    return migrationSuccessful;
}

Database::Database()
{
    totalLocations = 0;
}

// Connect to SmartRoute SE database
bool Database::connectDatabase()
{
    QString folderPath =
        QDir::homePath() + "/SmartRoute_SE";

    QString databasePath =
        folderPath + "/SmartRoute_SE.db";

    if (!QDir().mkpath(folderPath))
    {
        qDebug() << "Could not create database folder.";
        return false;
    }

    const QString connectionName =
        "SmartRouteSEConnection";

    if (QSqlDatabase::contains(connectionName))
        db = QSqlDatabase::database(connectionName);
    else
        db = QSqlDatabase::addDatabase(
            "QSQLITE", connectionName);

    db.setDatabaseName(databasePath);

    if (!db.open())
    {
        qDebug() << "Database connection error:"
                 << db.lastError().text();
        return false;
    }

    QSqlQuery query(db);

    if (!query.exec("PRAGMA foreign_keys = ON"))
    {
        qDebug() << query.lastError().text();
        return false;
    }

    // Users table
    if (!query.exec(
            "CREATE TABLE IF NOT EXISTS Users ("
            "user_id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "full_name TEXT NOT NULL,"
            "email TEXT NOT NULL UNIQUE,"
            "password_hash TEXT NOT NULL,"
            "role TEXT NOT NULL DEFAULT 'User',"
            "created_at TEXT DEFAULT CURRENT_TIMESTAMP"
            ")"))
    {
        qDebug() << query.lastError().text();
        return false;
    }

    // Locations table
    if (!query.exec(
            "CREATE TABLE IF NOT EXISTS Locations ("
            "location_id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "location_name TEXT NOT NULL,"
            "area TEXT,"
            "map_x REAL DEFAULT 0,"
            "map_y REAL DEFAULT 0"
            ")"))
    {
        qDebug() << query.lastError().text();
        return false;
    }

    // Roads table
    if (!query.exec(
            "CREATE TABLE IF NOT EXISTS Roads ("
            "road_id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "start_location_id INTEGER NOT NULL,"
            "end_location_id INTEGER NOT NULL,"
            "distance_km REAL NOT NULL,"
            "estimated_time_min REAL NOT NULL,"
            "status TEXT NOT NULL DEFAULT 'Open',"
            "FOREIGN KEY(start_location_id) "
            "REFERENCES Locations(location_id),"
            "FOREIGN KEY(end_location_id) "
            "REFERENCES Locations(location_id),"
            "UNIQUE(start_location_id, end_location_id)"
            ")"))
    {
        qDebug() << query.lastError().text();
        return false;
    }

    // Route history table
    if (!query.exec(
            "CREATE TABLE IF NOT EXISTS RouteHistory ("
            "history_id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "user_id INTEGER NOT NULL,"
            "source_location_id INTEGER NOT NULL,"
            "destination_location_id INTEGER NOT NULL,"
            "searched_at TEXT DEFAULT CURRENT_TIMESTAMP,"
            "total_distance_km REAL,"
            "estimated_time_min REAL,"
            "route_details TEXT,"
            "FOREIGN KEY(user_id) REFERENCES Users(user_id),"
            "FOREIGN KEY(source_location_id) "
            "REFERENCES Locations(location_id),"
            "FOREIGN KEY(destination_location_id) "
            "REFERENCES Locations(location_id)"
            ")"))
    {
        qDebug() << query.lastError().text();
        return false;
    }

    qDebug() << "SmartRoute SE database connected successfully!";
    qDebug() << "DATABASE FILE:" << db.databaseName();

    // Import original network if the new database is empty
    if (!migrateLegacyData(db))
    {
        qDebug() << "WARNING: Transport network migration failed.";
    }

    return true;
}

// Convert database ID to Graph index
int Database::getGraphIndex(int databaseId)
{
    for (int i = 0; i < totalLocations; i++)
    {
        if (locationIds[i] == databaseId)
            return i;
    }

    return -1;
}

// Convert Graph index to database ID
int Database::getDatabaseId(int graphIndex)
{
    if (graphIndex < 0 ||
        graphIndex >= totalLocations)
        return -1;

    return locationIds[graphIndex];
}

// Load locations and roads into Graph
bool Database::loadGraph(Graph& graph)
{
    if (!db.isOpen())
        return false;

    if (graph.getTotalLocations() != 0)
        return false;

    totalLocations = 0;

    qDebug() << "LOADING LOCATIONS FROM:"
             << db.databaseName();

    QSqlQuery query(db);

    if (!query.exec(
            "SELECT location_id, location_name, map_x, map_y "
            "FROM Locations ORDER BY location_id"))
    {
        qDebug() << "Location loading error:"
                 << query.lastError().text();
        return false;
    }

    while (query.next())
    {
        if (totalLocations >= MAX_LOCATIONS)
        {
            qDebug() << "Maximum location capacity reached.";
            return false;
        }

        int id = query.value(0).toInt();

        QString name = query.value(1).toString();

        double x = query.value(2).toDouble();
        double y = query.value(3).toDouble();

        int index =
            graph.addLocation(name.toStdString());

        if (index < 0 || index >= MAX_LOCATIONS)
            return false;

        locationIds[index] = id;
        xCoordinates[index] = x;
        yCoordinates[index] = y;

        totalLocations++;
    }

    if (!query.exec(
            "SELECT start_location_id, end_location_id, "
            "distance_km, estimated_time_min, status "
            "FROM Roads"))
    {
        qDebug() << "Road loading error:"
                 << query.lastError().text();
        return false;
    }

    while (query.next())
    {
        int sourceId = query.value(0).toInt();
        int destinationId = query.value(1).toInt();

        double distance = query.value(2).toDouble();
        double travelTime = query.value(3).toDouble();

        QString status = query.value(4).toString();

        int source = getGraphIndex(sourceId);
        int destination = getGraphIndex(destinationId);

        if (source == -1 || destination == -1)
        {
            qDebug() << "Invalid road location ID.";
            return false;
        }

        graph.addRoad(
            source, destination, distance, travelTime);

        bool isOpen =
            status.compare("Open", Qt::CaseInsensitive) == 0;

        graph.updateRoadStatus(
            source, destination, isOpen);
    }

    qDebug() << "Transport network loaded!";
    qDebug() << "Total locations:" << totalLocations;

    return true;
}

// Get X coordinate
double Database::getX(int graphIndex)
{
    if (graphIndex < 0 ||
        graphIndex >= totalLocations)
        return 0;

    return xCoordinates[graphIndex];
}

// Get Y coordinate
double Database::getY(int graphIndex)
{
    if (graphIndex < 0 ||
        graphIndex >= totalLocations)
        return 0;

    return yCoordinates[graphIndex];
}
