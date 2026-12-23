#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QMessageBox>
#include <QGraphicsTextItem>
#include <QPen>
#include <QBrush>
#include <QTimer>
#include <QResizeEvent>
#include <QPainter>
#include <QFont>
#include <QDir>
#include <QFileInfo>
#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
#include <QCryptographicHash>
#include <QRegularExpression>
#include <QDateTime>
#include <QDialog>
#include <QFormLayout>
#include <QDialogButtonBox>
#include <QLineEdit>
#include <QHeaderView>
#include <QTableWidgetItem>
#include <QDebug>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , graph(new Graph())
    , seConnectionName("SmartRouteSEConnection")
    , seTotalLocations(0)
    , currentUserId(-1)
    , selectedLocationId(-1)
    , selectedRoadId(-1)
    , scene(new QGraphicsScene(this))
{
    ui->setupUi(this);

    for (int i = 0; i < MAX_LOCATIONS; ++i) {
        seLocationIds[i] = -1;
        seX[i] = 0.0;
        seY[i] = 0.0;
    }

    // Configure map view
    ui->graphView->setScene(scene);
    ui->graphView->setRenderHint(QPainter::Antialiasing);
    ui->graphView->setRenderHint(QPainter::TextAntialiasing);
    ui->graphView->setAlignment(Qt::AlignCenter);
    ui->graphView->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    ui->graphView->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    ui->graphView->setBackgroundBrush(QBrush(QColor("#FFFFFF")));

    // Connect to SmartRoute_SE.db (NEVER touch ~/SmartRoute/SmartRoute.db)
    if (!connectSeDatabase()) {
        QMessageBox::critical(
            this,
            "Database Error",
            "Could not connect to ~/SmartRoute_SE/SmartRoute_SE.db.\n"
            "Please ensure the database file exists at that location.");
    } else {
        reloadNetworkFromSeDb();
    }

    // Wire up Page 1 (Registration)
    connect(ui->regCreateButton, &QPushButton::clicked, this, &MainWindow::handleRegister);
    connect(ui->regBackToLoginButton, &QPushButton::clicked, this, [this]() {
        goToPage(PageLogin);
    });

    // Wire up Page 2 (Login)
    connect(ui->loginButton, &QPushButton::clicked, this, &MainWindow::handleLogin);
    connect(ui->loginCreateAccountButton, &QPushButton::clicked, this, [this]() {
        goToPage(PageRegister);
    });

    // Wire up Page 3 (User Dashboard)
    connect(ui->userSearchRoutesButton, &QPushButton::clicked, this, [this]() {
        if (currentUserId == -1) {
            goToPage(PageLogin);
            return;
        }
        reloadNetworkFromSeDb();
        goToPage(PageMap);
    });

    connect(ui->userHistoryButton, &QPushButton::clicked, this, [this]() {
        if (currentUserId == -1) {
            goToPage(PageLogin);
            return;
        }
        loadRouteHistoryTable();
        goToPage(PageHistory);
    });

    connect(ui->userLogoutButton, &QPushButton::clicked, this, &MainWindow::clearSessionAndLogout);

    // Wire up Page 4 (Map & Route Display)
    connect(ui->findRouteButton, &QPushButton::clicked, this, &MainWindow::findShortestPath);
    connect(ui->mapBackButton, &QPushButton::clicked, this, [this]() {
        if (currentUserRole == "Admin") {
            refreshAdminStats();
            goToPage(PageAdminDashboard);
        } else {
            goToPage(PageUserDashboard);
        }
    });

    // Wire up Page 5 (Admin Dashboard)
    connect(ui->adminManageLocationsButton, &QPushButton::clicked, this, [this]() {
        if (currentUserRole != "Admin") return;
        loadLocationsTable();
        goToPage(PageManageLocations);
    });

    connect(ui->adminManageRoadsButton, &QPushButton::clicked, this, [this]() {
        if (currentUserRole != "Admin") return;
        populateRoadLocationDropdowns();
        loadRoadsTable();
        goToPage(PageManageRoads);
    });

    connect(ui->adminRegisteredUsersButton, &QPushButton::clicked, this, [this]() {
        if (currentUserRole != "Admin") return;
        loadUsersTable();
        goToPage(PageUsers);
    });

    connect(ui->adminRouteHistoryButton, &QPushButton::clicked, this, [this]() {
        if (currentUserRole != "Admin") return;
        loadRouteHistoryTable();
        goToPage(PageHistory);
    });

    connect(ui->adminLogoutButton, &QPushButton::clicked, this, &MainWindow::clearSessionAndLogout);

    // Wire up Page 6 (Manage Locations)
    connect(ui->locBackButton, &QPushButton::clicked, this, [this]() {
        refreshAdminStats();
        goToPage(PageAdminDashboard);
    });

    connect(ui->locationsTable, &QTableWidget::itemSelectionChanged, this, &MainWindow::onLocationRowSelected);
    connect(ui->locAddButton, &QPushButton::clicked, this, &MainWindow::handleAddLocation);
    connect(ui->locUpdateButton, &QPushButton::clicked, this, &MainWindow::handleUpdateLocation);
    connect(ui->locDeleteButton, &QPushButton::clicked, this, &MainWindow::handleDeleteLocation);

    // Wire up Page 7 (Manage Roads)
    connect(ui->roadBackButton, &QPushButton::clicked, this, [this]() {
        refreshAdminStats();
        goToPage(PageAdminDashboard);
    });

    connect(ui->roadsTable, &QTableWidget::itemSelectionChanged, this, &MainWindow::onRoadRowSelected);
    connect(ui->roadAddButton, &QPushButton::clicked, this, &MainWindow::handleAddRoad);
    connect(ui->roadUpdateButton, &QPushButton::clicked, this, &MainWindow::handleUpdateRoad);
    connect(ui->roadDeleteButton, &QPushButton::clicked, this, &MainWindow::handleDeleteRoad);

    // Wire up Page 8 (Registered Users)
    connect(ui->usersBackButton, &QPushButton::clicked, this, [this]() {
        refreshAdminStats();
        goToPage(PageAdminDashboard);
    });

    // Wire up Page 9 (Route History)
    connect(ui->historyBackButton, &QPushButton::clicked, this, [this]() {
        if (currentUserRole == "Admin") {
            refreshAdminStats();
            goToPage(PageAdminDashboard);
        } else {
            goToPage(PageUserDashboard);
        }
    });

    // Start on Login page
    goToPage(PageLogin);

    // First-run Admin setup check (only if no Admin exists in Users table)
    if (seDb.isOpen()) {
        QTimer::singleShot(100, this, &MainWindow::ensureFirstRunAdminSetup);
    }
}

MainWindow::~MainWindow()
{
    delete graph;
    graph = nullptr;
    delete ui;
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    fitGraphToView();
}

bool MainWindow::connectSeDatabase()
{
    const QString path = QDir::homePath() + "/SmartRoute_SE/SmartRoute_SE.db";

    if (!QFileInfo::exists(path)) {
        qDebug() << "SmartRoute SE database not found:" << path;
        return false;
    }

    if (QSqlDatabase::contains(seConnectionName)) {
        seDb = QSqlDatabase::database(seConnectionName);
    } else {
        seDb = QSqlDatabase::addDatabase("QSQLITE", seConnectionName);
        seDb.setDatabaseName(path);
    }

    if (!seDb.open()) {
        qDebug() << "SE DB open error:" << seDb.lastError().text();
        return false;
    }

    QSqlQuery pragma(seDb);
    if (!pragma.exec("PRAGMA foreign_keys = ON")) {
        qDebug() << "PRAGMA error:" << pragma.lastError().text();
    }

    return true;
}

bool MainWindow::reloadNetworkFromSeDb()
{
    if (!seDb.isOpen())
        return false;

    // Reset Graph cleanly using existing Graph API
    delete graph;
    graph = new Graph();
    seTotalLocations = 0;

    QSqlQuery locQuery(seDb);

    if (!locQuery.exec("SELECT location_id, location_name, map_x, map_y FROM Locations ORDER BY location_id")) {
        qDebug() << "Load locations error:" << locQuery.lastError().text();
        return false;
    }

    while (locQuery.next() && seTotalLocations < MAX_LOCATIONS) {
        int id = locQuery.value(0).toInt();
        QString name = locQuery.value(1).toString();
        double x = locQuery.value(2).toDouble();
        double y = locQuery.value(3).toDouble();

        int idx = graph->addLocation(name.toStdString());

        if (idx == -1)
            break;

        seLocationIds[idx] = id;
        seX[idx] = x;
        seY[idx] = y;
        seTotalLocations++;
    }

    QSqlQuery roadQuery(seDb);

    if (!roadQuery.exec("SELECT start_location_id, end_location_id, distance_km, estimated_time_min, status FROM Roads ORDER BY road_id")) {
        qDebug() << "Load roads error:" << roadQuery.lastError().text();
        return false;
    }

    while (roadQuery.next()) {
        int startId = roadQuery.value(0).toInt();
        int endId = roadQuery.value(1).toInt();
        double distanceKm = roadQuery.value(2).toDouble();
        double timeMin = roadQuery.value(3).toDouble();
        QString statusStr = roadQuery.value(4).toString().trimmed();

        int srcIdx = getSeGraphIndex(startId);
        int dstIdx = getSeGraphIndex(endId);

        if (srcIdx == -1 || dstIdx == -1)
            continue;

        graph->addRoad(srcIdx, dstIdx, distanceKm, timeMin);

        bool isOpen = (
            statusStr.compare("Open", Qt::CaseInsensitive) == 0 ||
            statusStr == "1" ||
            statusStr.compare("true", Qt::CaseInsensitive) == 0
            );

        graph->updateRoadStatus(srcIdx, dstIdx, isOpen);
    }

    populateRouteDropdowns();
    drawGraph();

    QTimer::singleShot(0, this, [this]() {
        fitGraphToView();
    });

    return true;
}

int MainWindow::getSeGraphIndex(int dbLocationId) const
{
    for (int i = 0; i < seTotalLocations; ++i) {
        if (seLocationIds[i] == dbLocationId)
            return i;
    }

    return -1;
}

int MainWindow::getSeDatabaseId(int graphIndex) const
{
    if (graphIndex < 0 || graphIndex >= seTotalLocations)
        return -1;

    return seLocationIds[graphIndex];
}

double MainWindow::rotatedX(int index) const
{
    double maxY = 0.0;

    for (int i = 0; i < graph->getTotalLocations(); ++i) {
        if (seY[i] > maxY)
            maxY = seY[i];
    }

    return (maxY - seY[index]) * 1.85;
}

double MainWindow::rotatedY(int index) const
{
    return seX[index] * 0.90;
}

QString MainWindow::hashPassword(const QString &password) const
{
    const QString salt = "SmartRouteSE_Salt_v1::";

    QByteArray digest = QCryptographicHash::hash(
        (salt + password).toUtf8(),
        QCryptographicHash::Sha256
        );

    return QString::fromLatin1(digest.toHex());
}

bool MainWindow::verifyPassword(const QString &password, const QString &storedHash) const
{
    return hashPassword(password).compare(storedHash, Qt::CaseInsensitive) == 0;
}

bool MainWindow::isValidEmail(const QString &email) const
{
    static const QRegularExpression re(
        "^[A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\\.[A-Za-z]{2,}$"
        );

    return re.match(email.trimmed()).hasMatch();
}

bool MainWindow::hasAdminAccount() const
{
    if (!seDb.isOpen())
        return true; // Avoid prompting if DB isn't open

    QSqlQuery q(seDb);

    if (!q.exec("SELECT COUNT(*) FROM Users WHERE role = 'Admin'"))
        return true;

    if (q.next())
        return q.value(0).toInt() > 0;

    return false;
}

void MainWindow::ensureFirstRunAdminSetup()
{
    if (hasAdminAccount())
        return;

    QDialog dlg(this);
    dlg.setWindowTitle("First-Run Administrator Setup");
    dlg.setModal(true);
    dlg.setMinimumWidth(380);

    QFormLayout form(&dlg);

    QLineEdit *nameEdit = new QLineEdit(&dlg);
    QLineEdit *emailEdit = new QLineEdit(&dlg);
    QLineEdit *passEdit = new QLineEdit(&dlg);
    passEdit->setEchoMode(QLineEdit::Password);

    QLineEdit *confirmEdit = new QLineEdit(&dlg);
    confirmEdit->setEchoMode(QLineEdit::Password);

    form.addRow("Admin Full Name:", nameEdit);
    form.addRow("Admin Email:", emailEdit);
    form.addRow("Password (min 6 chars):", passEdit);
    form.addRow("Confirm Password:", confirmEdit);

    QDialogButtonBox buttons(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel,
        &dlg
        );

    form.addRow(&buttons);

    connect(&buttons, &QDialogButtonBox::accepted, &dlg, [&]() {
        const QString name = nameEdit->text().trimmed();
        const QString email = emailEdit->text().trimmed().toLower();
        const QString pass = passEdit->text();
        const QString confirm = confirmEdit->text();

        if (name.isEmpty() || email.isEmpty() || pass.isEmpty() || confirm.isEmpty()) {
            QMessageBox::warning(&dlg, "Validation Error", "All fields are required.");
            return;
        }

        if (!isValidEmail(email)) {
            QMessageBox::warning(&dlg, "Validation Error", "Please enter a valid email address.");
            return;
        }

        if (pass.length() < 6) {
            QMessageBox::warning(&dlg, "Validation Error", "Password must be at least 6 characters.");
            return;
        }

        if (pass != confirm) {
            QMessageBox::warning(&dlg, "Validation Error", "Passwords do not match.");
            return;
        }

        QSqlQuery ins(seDb);

        ins.prepare(
            "INSERT INTO Users (full_name, email, password_hash, role, created_at) "
            "VALUES (:name, :email, :hash, 'Admin', :created)"
            );

        ins.bindValue(":name", name);
        ins.bindValue(":email", email);
        ins.bindValue(":hash", hashPassword(pass));
        ins.bindValue(":created", QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"));

        if (!ins.exec()) {
            QMessageBox::critical(
                &dlg,
                "Database Error",
                "Could not create Admin account:\n" + ins.lastError().text()
                );
            return;
        }

        QMessageBox::information(
            &dlg,
            "Setup Complete",
            "Administrator account created successfully. Please log in."
            );

        dlg.accept();
    });

    connect(&buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);

    dlg.exec();
}

void MainWindow::goToPage(PageIndex page)
{
    ui->stackedWidget->setCurrentIndex(static_cast<int>(page));

    if (page == PageMap) {
        QTimer::singleShot(0, this, [this]() {
            fitGraphToView();
        });
    }
}

void MainWindow::clearSessionAndLogout()
{
    currentUserId = -1;
    currentUserName.clear();
    currentUserRole.clear();

    ui->loginPasswordEdit->clear();

    goToPage(PageLogin);
}

void MainWindow::handleRegister()
{
    if (!seDb.isOpen()) {
        QMessageBox::critical(this, "Database Error", "SmartRoute SE database is not connected.");
        return;
    }

    const QString fullName = ui->regNameEdit->text().trimmed();
    const QString email = ui->regEmailEdit->text().trimmed().toLower();
    const QString password = ui->regPasswordEdit->text();
    const QString confirm = ui->regConfirmPasswordEdit->text();

    if (fullName.isEmpty() || email.isEmpty() || password.isEmpty() || confirm.isEmpty()) {
        QMessageBox::warning(this, "Validation Error", "Please fill in all fields.");
        return;
    }

    if (!isValidEmail(email)) {
        QMessageBox::warning(this, "Validation Error", "Please enter a valid email address.");
        return;
    }

    if (password.length() < 6) {
        QMessageBox::warning(this, "Validation Error", "Password must be at least 6 characters long.");
        return;
    }

    if (password != confirm) {
        QMessageBox::warning(this, "Validation Error", "Passwords do not match.");
        return;
    }

    // Prevent duplicate email
    QSqlQuery check(seDb);

    check.prepare("SELECT COUNT(*) FROM Users WHERE LOWER(email) = :email");
    check.bindValue(":email", email);

    if (!check.exec() || !check.next()) {
        QMessageBox::critical(
            this,
            "Database Error",
            "Failed to verify email:\n" + check.lastError().text()
            );
        return;
    }

    if (check.value(0).toInt() > 0) {
        QMessageBox::warning(this, "Duplicate Email", "An account with this email already exists.");
        return;
    }

    QSqlQuery ins(seDb);

    ins.prepare(
        "INSERT INTO Users (full_name, email, password_hash, role, created_at) "
        "VALUES (:name, :email, :hash, 'User', :created)"
        );

    ins.bindValue(":name", fullName);
    ins.bindValue(":email", email);
    ins.bindValue(":hash", hashPassword(password));
    ins.bindValue(":created", QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"));

    if (!ins.exec()) {
        QMessageBox::critical(this, "Registration Failed", ins.lastError().text());
        return;
    }

    QMessageBox::information(this, "Registration Successful", "Account created! You can now log in.");

    ui->regNameEdit->clear();
    ui->regEmailEdit->clear();
    ui->regPasswordEdit->clear();
    ui->regConfirmPasswordEdit->clear();

    goToPage(PageLogin);
}

void MainWindow::handleLogin()
{
    if (!seDb.isOpen()) {
        QMessageBox::critical(this, "Database Error", "SmartRoute SE database is not connected.");
        return;
    }

    const QString email = ui->loginEmailEdit->text().trimmed().toLower();
    const QString password = ui->loginPasswordEdit->text();

    if (email.isEmpty() || password.isEmpty()) {
        QMessageBox::warning(this, "Login Error", "Please enter both email and password.");
        return;
    }

    QSqlQuery q(seDb);

    q.prepare("SELECT user_id, full_name, password_hash, role FROM Users WHERE LOWER(email) = :email");
    q.bindValue(":email", email);

    if (!q.exec()) {
        QMessageBox::critical(this, "Database Error", q.lastError().text());
        return;
    }

    if (!q.next()) {
        QMessageBox::warning(this, "Login Failed", "Invalid email or password.");
        return;
    }

    const int userId = q.value(0).toInt();
    const QString fullName = q.value(1).toString();
    const QString storedHash = q.value(2).toString();
    const QString role = q.value(3).toString();

    if (!verifyPassword(password, storedHash)) {
        QMessageBox::warning(this, "Login Failed", "Invalid email or password.");
        return;
    }

    currentUserId = userId;
    currentUserName = fullName;
    currentUserRole = role;

    ui->loginPasswordEdit->clear();

    if (role == "Admin") {
        refreshAdminStats();
        goToPage(PageAdminDashboard);
    } else {
        ui->userWelcomeLabel->setText("Welcome, " + currentUserName);
        goToPage(PageUserDashboard);
    }
}

void MainWindow::populateRouteDropdowns()
{
    ui->sourceComboBox->clear();
    ui->destinationComboBox->clear();

    ui->sourceComboBox->addItem("Select starting location", -1);
    ui->destinationComboBox->addItem("Select destination", -1);

    for (int i = 0; i < graph->getTotalLocations(); ++i) {
        QString name = QString::fromStdString(graph->getLocation(i));

        ui->sourceComboBox->addItem(name, i);
        ui->destinationComboBox->addItem(name, i);
    }
}

void MainWindow::fitGraphToView()
{
    if (!scene || scene->sceneRect().isEmpty())
        return;

    if (!ui || !ui->graphView)
        return;

    ui->graphView->fitInView(scene->sceneRect(), Qt::KeepAspectRatio);
}

void MainWindow::drawGraph()
{
    scene->clear();

    // Draw all roads (open in slate blue, closed in red dashed with red X marker)
    for (int i = 0; i < graph->getTotalLocations(); ++i) {
        Edge *road = graph->getNeighbors(i);

        while (road != nullptr) {
            if (i < road->destination) {
                double x1 = rotatedX(i);
                double y1 = rotatedY(i);
                double x2 = rotatedX(road->destination);
                double y2 = rotatedY(road->destination);

                if (road->isOpen) {
                    scene->addLine(x1, y1, x2, y2, QPen(QColor("#A8B7C7"), 2.2));
                } else {
                    QPen closedPen(QColor("#DC2626"), 2.8, Qt::DashLine);
                    scene->addLine(x1, y1, x2, y2, closedPen);

                    // Red X marker at midpoint
                    double mx = (x1 + x2) / 2.0;
                    double my = (y1 + y2) / 2.0;

                    QPen xPen(QColor("#B91C1C"), 3.2);

                    QGraphicsLineItem *l1 = scene->addLine(
                        mx - 8, my - 8, mx + 8, my + 8, xPen
                        );

                    QGraphicsLineItem *l2 = scene->addLine(
                        mx - 8, my + 8, mx + 8, my - 8, xPen
                        );

                    l1->setZValue(6);
                    l2->setZValue(6);
                }
            }

            road = road->next;
        }
    }

    // Draw location nodes & labels
    for (int i = 0; i < graph->getTotalLocations(); ++i) {
        double x = rotatedX(i);
        double y = rotatedY(i);

        QGraphicsEllipseItem *node = scene->addEllipse(
            x - 10, y - 10, 20, 20,
            QPen(QColor("#FFFFFF"), 2),
            QBrush(QColor("#1683C7"))
            );

        node->setZValue(4);

        QGraphicsTextItem *label = scene->addText(
            QString::fromStdString(graph->getLocation(i))
            );

        label->setDefaultTextColor(QColor("#24435F"));
        label->setFont(QFont("Arial", 13, QFont::Bold));
        label->setPos(x + 13, y - 18);
        label->setZValue(5);
    }

    scene->setSceneRect(scene->itemsBoundingRect().adjusted(-35, -35, 35, 35));
}

void MainWindow::findShortestPath()
{
    int source = ui->sourceComboBox->currentData().toInt();
    int destination = ui->destinationComboBox->currentData().toInt();

    if (source == -1 || destination == -1) {
        QMessageBox::warning(this, "Selection Required", "Please select both locations.");
        return;
    }

    if (source == destination) {
        QMessageBox::warning(this, "Invalid Selection", "Starting location and destination cannot be the same.");
        return;
    }

    RouteResult result = dijkstra.findRoute(*graph, source, destination, false);

    if (!result.found) {
        ui->resultBrowser->setHtml(
            "<h3 style='color:#B42318;'>No route available</h3>"
            "<p>There is no open route between the selected locations.</p>"
            );

        drawGraph();
        fitGraphToView();
        return;
    }

    // Find alternative route by temporarily blocking each edge on the shortest path and reliably restoring it
    RouteResult alternativeResult{};
    bool alternativeFound = false;
    double bestAlternativeDistance = 1e18;

    for (int i = 0; i < result.pathLength - 1; ++i) {
        int current = result.path[i];
        int next = result.path[i + 1];

        bool previousStatus = true;

        Edge *road = graph->getNeighbors(current);

        while (road != nullptr) {
            if (road->destination == next) {
                previousStatus = road->isOpen;
                break;
            }

            road = road->next;
        }

        graph->updateRoadStatus(current, next, false);

        RouteResult candidate = dijkstra.findRoute(*graph, source, destination, false);

        graph->updateRoadStatus(current, next, previousStatus);

        if (candidate.found && candidate.distance[destination] < bestAlternativeDistance) {
            bestAlternativeDistance = candidate.distance[destination];
            alternativeResult = candidate;
            alternativeFound = true;
        }
    }

    auto calculateTravelTime = [this](const RouteResult &route) {
        double totalTime = 0.0;

        for (int i = 0; i < route.pathLength - 1; ++i) {
            int current = route.path[i];
            int next = route.path[i + 1];

            Edge *road = graph->getNeighbors(current);

            while (road != nullptr) {
                if (road->destination == next) {
                    totalTime += road->travelTime;
                    break;
                }

                road = road->next;
            }
        }

        return totalTime;
    };

    auto makeRoutePlainText = [this](const RouteResult &route) {
        QString text;

        for (int i = 0; i < route.pathLength; ++i) {
            text += QString::fromStdString(graph->getLocation(route.path[i]));

            if (i < route.pathLength - 1)
                text += " -> ";
        }

        return text;
    };

    auto makeRouteHtml = [this](const RouteResult &route) {
        QString text;

        for (int i = 0; i < route.pathLength; ++i) {
            text += QString::fromStdString(graph->getLocation(route.path[i])).toHtmlEscaped();

            if (i < route.pathLength - 1)
                text += " <span style='color:#8A9BAD;'>&#8594;</span> ";
        }

        return text;
    };

    double shortestTime = calculateTravelTime(result);
    double shortestDist = result.distance[destination];

    // Save to RouteHistory
    saveRouteHistory(
        getSeDatabaseId(source),
        getSeDatabaseId(destination),
        shortestDist,
        shortestTime,
        makeRoutePlainText(result)
        );

    QString output;

    output += "<html><body style='font-family:Arial; color:#142D49; margin:3px;'>";

    output +=
        "<table width='100%' cellspacing='0' cellpadding='9' style='background:#FFF4F4; border:1px solid #F4B8BE; border-radius:10px; margin-bottom:10px;'>"
        "<tr><td style='background:#FFE5E8; color:#D71932; font-size:15px; font-weight:bold;'>Shortest Route</td></tr><tr><td>";

    output += "<p style='font-size:13px;'><b>Distance:</b> " +
              QString::number(shortestDist, 'f', 2) + " km</p>";

    output += "<p style='font-size:13px;'><b>Travel Time:</b> " +
              QString::number(shortestTime, 'f', 2) + " min</p>";

    output += "<p style='font-size:13px;'><b>Route:</b><br>" +
              makeRouteHtml(result) + "</p>";

    output += "</td></tr></table>";

    output +=
        "<table width='100%' cellspacing='0' cellpadding='9' style='background:#FFF8EF; border:1px solid #FFD39B; border-radius:10px;'>"
        "<tr><td style='background:#FFF0D9; color:#D97706; font-size:15px; font-weight:bold;'>Alternative Route</td></tr><tr><td>";

    if (alternativeFound) {
        double altTime = calculateTravelTime(alternativeResult);

        output += "<p style='font-size:13px;'><b>Distance:</b> " +
                  QString::number(alternativeResult.distance[destination], 'f', 2) + " km</p>";

        output += "<p style='font-size:13px;'><b>Travel Time:</b> " +
                  QString::number(altTime, 'f', 2) + " min</p>";

        output += "<p style='font-size:13px;'><b>Route:</b><br>" +
                  makeRouteHtml(alternativeResult) + "</p>";
    } else {
        output += "<p style='font-size:13px;'>No alternative route is available for these locations.</p>";
    }

    output += "</td></tr></table></body></html>";

    ui->resultBrowser->setHtml(output);

    drawGraph();

    // Alternative route in orange dashed
    if (alternativeFound) {
        for (int i = 0; i < alternativeResult.pathLength - 1; ++i) {
            int c = alternativeResult.path[i];
            int n = alternativeResult.path[i + 1];

            QGraphicsLineItem *line = scene->addLine(
                rotatedX(c), rotatedY(c),
                rotatedX(n), rotatedY(n),
                QPen(QColor("#F28C28"), 4, Qt::DashLine)
                );

            line->setZValue(2);
        }
    }

    // Shortest route in red solid
    for (int i = 0; i < result.pathLength - 1; ++i) {
        int c = result.path[i];
        int n = result.path[i + 1];

        QGraphicsLineItem *line = scene->addLine(
            rotatedX(c), rotatedY(c),
            rotatedX(n), rotatedY(n),
            QPen(QColor("#E53935"), 5)
            );

        line->setZValue(3);
    }

    // Highlight source (green) and destination (yellow)
    QGraphicsEllipseItem *srcMarker = scene->addEllipse(
        rotatedX(source) - 11,
        rotatedY(source) - 11,
        22, 22,
        QPen(Qt::white, 2),
        QBrush(QColor("#16A34A"))
        );

    srcMarker->setZValue(7);

    QGraphicsEllipseItem *dstMarker = scene->addEllipse(
        rotatedX(destination) - 11,
        rotatedY(destination) - 11,
        22, 22,
        QPen(Qt::white, 2),
        QBrush(QColor("#FACC15"))
        );

    dstMarker->setZValue(7);

    fitGraphToView();
}

void MainWindow::saveRouteHistory(
    int sourceDbId,
    int destDbId,
    double distKm,
    double timeMin,
    const QString &details
    )
{
    if (!seDb.isOpen() || currentUserId == -1 || sourceDbId == -1 || destDbId == -1)
        return;

    QSqlQuery ins(seDb);

    ins.prepare(
        "INSERT INTO RouteHistory "
        "(user_id, source_location_id, destination_location_id, searched_at, total_distance_km, estimated_time_min, route_details) "
        "VALUES (:uid, :src, :dst, :at, :dist, :time, :details)"
        );

    ins.bindValue(":uid", currentUserId);
    ins.bindValue(":src", sourceDbId);
    ins.bindValue(":dst", destDbId);
    ins.bindValue(":at", QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"));
    ins.bindValue(":dist", distKm);
    ins.bindValue(":time", timeMin);
    ins.bindValue(":details", details);

    if (!ins.exec()) {
        qDebug() << "Save route history error:" << ins.lastError().text();
    }
}

void MainWindow::refreshAdminStats()
{
    if (!seDb.isOpen())
        return;

    auto countQuery = [this](const QString &sql) -> int {
        QSqlQuery q(seDb);

        if (q.exec(sql) && q.next())
            return q.value(0).toInt();

        return 0;
    };

    ui->statUsersValue->setText(QString::number(countQuery("SELECT COUNT(*) FROM Users")));
    ui->statLocationsValue->setText(QString::number(countQuery("SELECT COUNT(*) FROM Locations")));
    ui->statRoadsValue->setText(QString::number(countQuery("SELECT COUNT(*) FROM Roads")));
    ui->statOpenRoadsValue->setText(QString::number(countQuery("SELECT COUNT(*) FROM Roads WHERE LOWER(status) = 'open'")));
    ui->statClosedRoadsValue->setText(QString::number(countQuery("SELECT COUNT(*) FROM Roads WHERE LOWER(status) = 'closed'")));
}

void MainWindow::loadLocationsTable()
{
    selectedLocationId = -1;

    ui->locationsTable->clear();
    ui->locationsTable->setColumnCount(5);

    ui->locationsTable->setHorizontalHeaderLabels({
        "ID", "Location Name", "Area", "Map X", "Map Y"
    });

    ui->locationsTable->setRowCount(0);

    QSqlQuery q(seDb);

    if (!q.exec("SELECT location_id, location_name, area, map_x, map_y FROM Locations ORDER BY location_id"))
        return;

    int row = 0;

    while (q.next()) {
        ui->locationsTable->insertRow(row);

        for (int col = 0; col < 5; ++col) {
            ui->locationsTable->setItem(
                row, col,
                new QTableWidgetItem(q.value(col).toString())
                );
        }

        row++;
    }

    ui->locationsTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
}

void MainWindow::onLocationRowSelected()
{
    auto items = ui->locationsTable->selectedItems();

    if (items.isEmpty())
        return;

    int row = items.first()->row();

    selectedLocationId = ui->locationsTable->item(row, 0)->text().toInt();

    ui->locNameEdit->setText(ui->locationsTable->item(row, 1)->text());
    ui->locAreaEdit->setText(ui->locationsTable->item(row, 2)->text());
    ui->locXSpin->setValue(ui->locationsTable->item(row, 3)->text().toDouble());
    ui->locYSpin->setValue(ui->locationsTable->item(row, 4)->text().toDouble());
}

void MainWindow::handleAddLocation()
{
    const QString name = ui->locNameEdit->text().trimmed();
    const QString area = ui->locAreaEdit->text().trimmed();

    if (name.isEmpty()) {
        QMessageBox::warning(this, "Validation Error", "Location name is required.");
        return;
    }

    QSqlQuery ins(seDb);

    ins.prepare(
        "INSERT INTO Locations (location_name, area, map_x, map_y) "
        "VALUES (:name, :area, :x, :y)"
        );

    ins.bindValue(":name", name);
    ins.bindValue(":area", area);
    ins.bindValue(":x", ui->locXSpin->value());
    ins.bindValue(":y", ui->locYSpin->value());

    if (!ins.exec()) {
        QMessageBox::critical(this, "Database Error", ins.lastError().text());
        return;
    }

    loadLocationsTable();
    reloadNetworkFromSeDb();

    QMessageBox::information(this, "Success", "Location added successfully.");
}

void MainWindow::handleUpdateLocation()
{
    if (selectedLocationId == -1) {
        QMessageBox::warning(this, "Selection Required", "Please select a location row to update.");
        return;
    }

    const QString name = ui->locNameEdit->text().trimmed();

    if (name.isEmpty()) {
        QMessageBox::warning(this, "Validation Error", "Location name is required.");
        return;
    }

    QSqlQuery upd(seDb);

    upd.prepare(
        "UPDATE Locations SET location_name = :name, area = :area, map_x = :x, map_y = :y "
        "WHERE location_id = :id"
        );

    upd.bindValue(":name", name);
    upd.bindValue(":area", ui->locAreaEdit->text().trimmed());
    upd.bindValue(":x", ui->locXSpin->value());
    upd.bindValue(":y", ui->locYSpin->value());
    upd.bindValue(":id", selectedLocationId);

    if (!upd.exec()) {
        QMessageBox::critical(this, "Database Error", upd.lastError().text());
        return;
    }

    loadLocationsTable();
    reloadNetworkFromSeDb();

    QMessageBox::information(this, "Success", "Location updated successfully.");
}

void MainWindow::handleDeleteLocation()
{
    if (selectedLocationId == -1) {
        QMessageBox::warning(this, "Selection Required", "Please select a location row to delete.");
        return;
    }

    QSqlQuery del(seDb);

    del.prepare("DELETE FROM Locations WHERE location_id = :id");
    del.bindValue(":id", selectedLocationId);

    if (!del.exec()) {
        QMessageBox::warning(
            this,
            "Cannot Delete Location",
            "This location may be referenced by existing roads or route history.\n\n"
                + del.lastError().text()
            );
        return;
    }

    ui->locNameEdit->clear();
    ui->locAreaEdit->clear();

    loadLocationsTable();
    reloadNetworkFromSeDb();

    QMessageBox::information(this, "Success", "Location deleted successfully.");
}

void MainWindow::populateRoadLocationDropdowns()
{
    ui->roadStartCombo->clear();
    ui->roadEndCombo->clear();

    QSqlQuery q(seDb);

    if (!q.exec("SELECT location_id, location_name FROM Locations ORDER BY location_name"))
        return;

    while (q.next()) {
        int id = q.value(0).toInt();
        QString name = q.value(1).toString();

        ui->roadStartCombo->addItem(name, id);
        ui->roadEndCombo->addItem(name, id);
    }
}

void MainWindow::loadRoadsTable()
{
    selectedRoadId = -1;

    ui->roadsTable->clear();
    ui->roadsTable->setColumnCount(6);

    ui->roadsTable->setHorizontalHeaderLabels({
        "ID", "Start Location", "End Location",
        "Distance (km)", "Est. Time (min)", "Status"
    });

    ui->roadsTable->setRowCount(0);

    QSqlQuery q(seDb);

    if (!q.exec(
            "SELECT r.road_id, l1.location_name, l2.location_name, r.distance_km, r.estimated_time_min, r.status "
            "FROM Roads r "
            "JOIN Locations l1 ON r.start_location_id = l1.location_id "
            "JOIN Locations l2 ON r.end_location_id = l2.location_id "
            "ORDER BY r.road_id"
            )) {
        return;
    }

    int row = 0;

    while (q.next()) {
        ui->roadsTable->insertRow(row);

        for (int col = 0; col < 6; ++col) {
            ui->roadsTable->setItem(
                row, col,
                new QTableWidgetItem(q.value(col).toString())
                );
        }

        row++;
    }

    ui->roadsTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
}

void MainWindow::onRoadRowSelected()
{
    auto items = ui->roadsTable->selectedItems();

    if (items.isEmpty())
        return;

    int row = items.first()->row();

    selectedRoadId = ui->roadsTable->item(row, 0)->text().toInt();

    ui->roadStartCombo->setCurrentText(ui->roadsTable->item(row, 1)->text());
    ui->roadEndCombo->setCurrentText(ui->roadsTable->item(row, 2)->text());
    ui->roadDistanceSpin->setValue(ui->roadsTable->item(row, 3)->text().toDouble());
    ui->roadTimeSpin->setValue(ui->roadsTable->item(row, 4)->text().toDouble());
    ui->roadStatusCombo->setCurrentText(ui->roadsTable->item(row, 5)->text());
}

void MainWindow::handleAddRoad()
{
    int startId = ui->roadStartCombo->currentData().toInt();
    int endId = ui->roadEndCombo->currentData().toInt();

    if (startId == endId) {
        QMessageBox::warning(this, "Validation Error", "Start and end locations must be different.");
        return;
    }

    QSqlQuery ins(seDb);

    ins.prepare(
        "INSERT INTO Roads (start_location_id, end_location_id, distance_km, estimated_time_min, status) "
        "VALUES (:s, :e, :d, :t, :st)"
        );

    ins.bindValue(":s", startId);
    ins.bindValue(":e", endId);
    ins.bindValue(":d", ui->roadDistanceSpin->value());
    ins.bindValue(":t", ui->roadTimeSpin->value());
    ins.bindValue(":st", ui->roadStatusCombo->currentText());

    if (!ins.exec()) {
        QMessageBox::critical(this, "Database Error", ins.lastError().text());
        return;
    }

    loadRoadsTable();
    reloadNetworkFromSeDb();

    QMessageBox::information(this, "Success", "Road added successfully.");
}

void MainWindow::handleUpdateRoad()
{
    if (selectedRoadId == -1) {
        QMessageBox::warning(this, "Selection Required", "Please select a road row to update.");
        return;
    }

    int startId = ui->roadStartCombo->currentData().toInt();
    int endId = ui->roadEndCombo->currentData().toInt();

    if (startId == endId) {
        QMessageBox::warning(this, "Validation Error", "Start and end locations must be different.");
        return;
    }

    QSqlQuery upd(seDb);

    upd.prepare(
        "UPDATE Roads SET start_location_id = :s, end_location_id = :e, distance_km = :d, "
        "estimated_time_min = :t, status = :st WHERE road_id = :id"
        );

    upd.bindValue(":s", startId);
    upd.bindValue(":e", endId);
    upd.bindValue(":d", ui->roadDistanceSpin->value());
    upd.bindValue(":t", ui->roadTimeSpin->value());
    upd.bindValue(":st", ui->roadStatusCombo->currentText());
    upd.bindValue(":id", selectedRoadId);

    if (!upd.exec()) {
        QMessageBox::critical(this, "Database Error", upd.lastError().text());
        return;
    }

    loadRoadsTable();
    reloadNetworkFromSeDb();

    QMessageBox::information(this, "Success", "Road updated successfully.");
}

void MainWindow::handleDeleteRoad()
{
    if (selectedRoadId == -1) {
        QMessageBox::warning(this, "Selection Required", "Please select a road row to delete.");
        return;
    }

    QSqlQuery del(seDb);

    del.prepare("DELETE FROM Roads WHERE road_id = :id");
    del.bindValue(":id", selectedRoadId);

    if (!del.exec()) {
        QMessageBox::critical(this, "Database Error", del.lastError().text());
        return;
    }

    loadRoadsTable();
    reloadNetworkFromSeDb();

    QMessageBox::information(this, "Success", "Road deleted successfully.");
}

void MainWindow::loadUsersTable()
{
    ui->usersTable->clear();
    ui->usersTable->setColumnCount(5);

    ui->usersTable->setHorizontalHeaderLabels({
        "User ID", "Full Name", "Email", "Role", "Registration Date"
    });

    ui->usersTable->setRowCount(0);

    QSqlQuery q(seDb);

    if (!q.exec("SELECT user_id, full_name, email, role, created_at FROM Users ORDER BY user_id"))
        return;

    int row = 0;

    while (q.next()) {
        ui->usersTable->insertRow(row);

        for (int col = 0; col < 5; ++col) {
            ui->usersTable->setItem(
                row, col,
                new QTableWidgetItem(q.value(col).toString())
                );
        }

        row++;
    }

    ui->usersTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
}

void MainWindow::loadRouteHistoryTable()
{
    ui->historyTable->clear();
    ui->historyTable->setColumnCount(6);

    ui->historyTable->setHorizontalHeaderLabels({
        "User", "Source", "Destination",
        "Distance (km)", "Est. Time (min)", "Search Date & Time"
    });

    ui->historyTable->setRowCount(0);

    QSqlQuery q(seDb);

    if (currentUserRole == "Admin") {
        q.prepare(
            "SELECT u.full_name, l1.location_name, l2.location_name, h.total_distance_km, h.estimated_time_min, h.searched_at "
            "FROM RouteHistory h "
            "JOIN Users u ON h.user_id = u.user_id "
            "JOIN Locations l1 ON h.source_location_id = l1.location_id "
            "JOIN Locations l2 ON h.destination_location_id = l2.location_id "
            "ORDER BY h.searched_at DESC, h.history_id DESC"
            );
    } else {
        q.prepare(
            "SELECT u.full_name, l1.location_name, l2.location_name, h.total_distance_km, h.estimated_time_min, h.searched_at "
            "FROM RouteHistory h "
            "JOIN Users u ON h.user_id = u.user_id "
            "JOIN Locations l1 ON h.source_location_id = l1.location_id "
            "JOIN Locations l2 ON h.destination_location_id = l2.location_id "
            "WHERE h.user_id = :uid "
            "ORDER BY h.searched_at DESC, h.history_id DESC"
            );

        q.bindValue(":uid", currentUserId);
    }

    if (!q.exec())
        return;

    int row = 0;

    while (q.next()) {
        ui->historyTable->insertRow(row);

        for (int col = 0; col < 6; ++col) {
            ui->historyTable->setItem(
                row, col,
                new QTableWidgetItem(q.value(col).toString())
                );
        }

        row++;
    }

    ui->historyTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
}