# SmartRoute SE

SmartRoute SE is a desktop route planner for Islamabad and Rawalpindi. Choose two locations to see the shortest open route by distance, its estimated travel time and an alternative route when one exists. The app uses roads saved on your computer. It does not use live traffic.

**First time here?** Build the app, create an administrator account, then sign out and create a regular user. Try **Centaurus Mall → Blue Area**. The map comes with 20 locations and 40 roads.

## 1. Install the tools

Install [Qt](https://www.qt.io/development/download-qt-installer) with these components. If you already have Qt, use the Qt Maintenance Tool to add missing components.

- Qt Creator and a **Desktop Qt 6.5 or newer** kit with Qt Core, Widgets, SQL and the SQLite driver (QSQLITE).
- A C++17 compiler. On Windows, choose a Desktop MinGW kit and its matching MinGW compiler. On macOS, install the Xcode command line tools and choose a Desktop Clang kit.
- CMake 3.19 or newer and a build tool such as Ninja.

SQLite runs inside the app. You do not need to start a database server.

## 2. Open and run the project

1. On GitHub, select **Code → Download ZIP**. Extract the ZIP before opening the project.
2. Find the folder containing `CMakeLists.txt`, `main.cpp` and `mainwindow.ui`. Keep all the source files together.
3. In Qt Creator, select **File → Open File or Project** and open `CMakeLists.txt`.
4. Select the installed **Desktop Qt 6** kit and click **Configure Project** if prompted.
5. Wait for CMake to finish. Select **Build → Build Project**, then click the green **Run** triangle.

The SmartRoute SE window should open. On Windows, running from Qt Creator is the easiest way to use the correct Qt libraries.

## 3. Set up the administrator

When the app has no administrator, it asks you to create one. Enter your full name, email and a password of at least six characters. Repeat the password and confirm. Use a unique password for this demo.

Sign in with that email and password. On the **Administrator Dashboard**, check **Total Locations**, **Total Roads** and **Open Roads**. Click **Logout**. For the built-in map, go straight to section 5. Section 4 is optional.

## 4. Optional practice network

These are fictional practice locations. Sign in as administrator to add them as a separate practice network. Leave the existing roads unchanged. Map X and Map Y control where each point appears on the screen.

Open **Manage Locations**. Enter one row at a time and click **Add Location** after each row.

| Location Name | Area | Map X | Map Y |
|---|---|---:|---:|
| Campus | Demo | 100 | 250 |
| Library | Demo | 300 | 100 |
| Station | Demo | 500 | 250 |

Select **Back to Admin Dashboard → Manage Roads**. Choose the start and end locations, enter the distance and time, and set the status to **Open**. Click **Add Road** for each row.

| Start Location | End Location | Distance (km) | Est. Time (min) |
|---|---|---:|---:|
| Campus | Library | 2 | 5 |
| Library | Station | 3 | 7 |
| Campus | Station | 8 | 10 |

Return to the dashboard. Check that the open road count increased by three, then click **Logout**.

## 5. Find your first route

1. On the login screen, select **Create Account**. Use a different email from the administrator's email. Enter your full name and password, confirm it and click **Create Account**.
2. Sign in with the new user account. Select **Open Map & Route Search**.
3. Select **Centaurus Mall** under **From** and **Blue Area** under **To**. For the optional example use **Campus** and **Station** instead. Click **Find Route**.
4. Read the **Route Results** panel and follow the highlighted lines on the map.
5. Select **Back to Dashboard → View My Route History** to see your saved search.

### Expected results

The built-in direct road from Centaurus Mall to Blue Area is 3 km with an estimated time of 9 minutes. The table below applies only to the optional practice network in section 4.

| Result | Route | Distance | Estimated time |
|---|---|---:|---:|
| Shortest | Campus → Library → Station | 5 km | 12 min |
| Alternative | Campus → Station | 8 km | 10 min |

The route through Library is 3 km shorter. SmartRoute uses Dijkstra's algorithm to minimize distance, so it chooses that route even though the direct road takes two minutes less. The orange dashed line shows the alternative.

## 6. Test a road closure (requires section 4)

1. Log out and sign in as the administrator.
2. Open **Manage Roads** and select the **Library → Station** row.
3. Change **Status** to **Closed** and click **Update Road**.
4. Log in as the regular user and repeat the Campus to Station search. With only the three example roads, the direct 8 km road should be the only available route.
5. As administrator, change the road back to **Open** and click **Update Road** to restore the example.

Administrators can also select a row to update a location or road, inspect **Registered Users** and review **Route History**. Use **Closed** for temporary changes so you can reopen the road later.

## 7. Local data and backups

The app stores accounts, roads, locations and route history in a local SQLite file.

- Windows: paste `%USERPROFILE%\SmartRoute_SE` into File Explorer and look for `SmartRoute_SE.db`.
- macOS or Linux: open `~/SmartRoute_SE/SmartRoute_SE.db`.

Close the app before copying the database for backup. Keep the database private. Sharing the source code on GitHub does not share accounts or saved routes. On first launch, SmartRoute copies the bundled starter.sqlite into the local database folder. The starter contains no user accounts or history. Existing databases are kept unchanged during setup. Keep starter.sqlite beside CMakeLists.txt when uploading the project. Never upload your personal SmartRoute_SE.db.

## Troubleshooting

| Problem | What to try |
|---|---|
| Qt Creator shows no usable kit | Install Desktop Qt and its matching compiler. Reopen the project and select that kit. |
| CMake cannot find Qt6 | Check that the selected kit uses Qt 6.5 or later. Configure again in a fresh build folder. |
| QSQLITE driver not loaded | Check that the selected Qt installation includes the SQLite driver in its `plugins/sqldrivers` folder. Run from Qt Creator with the same kit. |
| No administrator setup window | An administrator may already exist in this computer's database. Use the existing account. |
| From and To are empty | Add locations as administrator, then log out and sign back in as a user. |
| No route found | Choose different locations and check that open roads connect them. |
| No alternative route | Only one usable path may exist. Check the direct road in section 4. |

## Project team

Software Engineering PBL · Semester 3 · National University of Technology (NUTECH)

- Zahra Bakhtyari
- Abrar Ahmad Haidari
- Abdul Mujib Faqiri
