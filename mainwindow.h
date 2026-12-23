#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QGraphicsScene>
#include <QSqlDatabase>
#include <QString>

#include "database.h"
#include "graph.h"
#include "dijkstra.h"

class QResizeEvent;

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    enum PageIndex {
        PageRegister = 0,
        PageLogin = 1,
        PageUserDashboard = 2,
        PageMap = 3,
        PageAdminDashboard = 4,
        PageManageLocations = 5,
        PageManageRoads = 6,
        PageUsers = 7,
        PageHistory = 8
    };

    Ui::MainWindow *ui;

    // Preserved existing project classes
    Database database;
    Graph *graph;
    Dijkstra dijkstra;

    // Dedicated SE database connection (~/SmartRoute_SE/SmartRoute_SE.db)
    QSqlDatabase seDb;
    QString seConnectionName;

    // Mapping between Graph indices and SE database Locations
    int seLocationIds[MAX_LOCATIONS];
    double seX[MAX_LOCATIONS];
    double seY[MAX_LOCATIONS];
    int seTotalLocations;

    // Current session
    int currentUserId;
    QString currentUserName;
    QString currentUserRole;
    int selectedLocationId;
    int selectedRoadId;

    QGraphicsScene *scene;

    // Database & graph helpers
    bool connectSeDatabase();
    bool reloadNetworkFromSeDb();
    int getSeGraphIndex(int dbLocationId) const;
    int getSeDatabaseId(int graphIndex) const;
    double rotatedX(int index) const;
    double rotatedY(int index) const;

    // Security helpers
    QString hashPassword(const QString &password) const;
    bool verifyPassword(const QString &password, const QString &storedHash) const;
    bool isValidEmail(const QString &email) const;
    bool hasAdminAccount() const;
    void ensureFirstRunAdminSetup();

    // Navigation
    void goToPage(PageIndex page);
    void clearSessionAndLogout();

    // Auth actions
    void handleRegister();
    void handleLogin();

    // Map & route search
    void populateRouteDropdowns();
    void drawGraph();
    void fitGraphToView();
    void findShortestPath();
    void saveRouteHistory(int sourceDbId, int destDbId, double distKm, double timeMin, const QString &details);

    // Admin Dashboard
    void refreshAdminStats();

    // Manage Locations
    void loadLocationsTable();
    void onLocationRowSelected();
    void handleAddLocation();
    void handleUpdateLocation();
    void handleDeleteLocation();

    // Manage Roads
    void loadRoadsTable();
    void populateRoadLocationDropdowns();
    void onRoadRowSelected();
    void handleAddRoad();
    void handleUpdateRoad();
    void handleDeleteRoad();

    // Registered Users
    void loadUsersTable();

    // Route History
    void loadRouteHistoryTable();
};

#endif // MAINWINDOW_H
