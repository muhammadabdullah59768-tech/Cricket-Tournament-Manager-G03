CS 216L Data Structures Lab Project
Group G03 - P16: Cricket Tournament Manager (PSL Style)

Members:
1. Muhammad Abdullah (2501281) - Group Leader
2. Abdullah Saleem (2501344)
3. Javeria Latif (2501323)

GitHub repository: <your repo link>
Demo video: <link, add after you upload it>

Compile (run from the project root, one line):
g++ -std=c++17 -Iinclude src\main.cpp src\Team.cpp src\PlayerHashTable.cpp src\AVLPlayerTree.cpp src\TeamQueue.cpp src\TeamMatchHistory.cpp src\FixtureGenerator.cpp src\ScoringEngine.cpp src\UndoStack.cpp src\PointsTable.cpp src\PlayerMaxHeap.cpp -o cricket.exe

Generate dataset (1040 players):
g++ -std=c++17 data\generate_data.cpp -o data\generate_data.exe
data\generate_data.exe

Run:
cricket.exe

Data files are in data\ (teams.txt, players.txt, matches.txt).
Data is saved automatically and loaded at startup.
Screenshots are in docs\screenshots\.