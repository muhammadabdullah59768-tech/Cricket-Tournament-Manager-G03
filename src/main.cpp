#include <iostream>
#include <string>
#include <limits>
#include "Player.h"
#include "Team.h"
#include "Match.h"
#include "PlayerHashTable.h"
#include "AVLPlayerTree.h"
#include "TeamQueue.h"
#include "TeamMatchHistory.h"
#include "Fixture.h"
#include "FixtureGenerator.h"
#include "ScoringEngine.h"
#include "PointsTable.h"
#include "PlayerStat.h"
#include "PlayerMaxHeap.h"
using namespace std;

const int MAX_TEAMS = 8;
const int MAX_MATCHES = 50;

Team* teams[MAX_TEAMS];
TeamMatchHistory* histories[MAX_TEAMS];   // one linked list per team
int teamCount = 0;

Match matches[MAX_MATCHES];
int matchCount = 0;

int regPlayerID[MAX_TEAMS * 20];          // every registered player
int regTeamIdx[MAX_TEAMS * 20];           // team index of each player
int regCount = 0;

PlayerHashTable players;                  // search by name
AVLPlayerTree playerTree;                 // search by ID, sorted listing
TeamQueue matchQueue(MAX_TEAMS);          // queue of teams
FixtureGenerator fixtureGen;
PointsTable points(MAX_TEAMS);

void clearInput() {
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

int findTeamIndex(int id) {
    for (int i = 0; i < teamCount; i++)
        if (teams[i]->getID() == id) return i;
    return -1;
}

Team* findTeam(int id) {
    int i = findTeamIndex(id);
    return i == -1 ? nullptr : teams[i];
}

// ---------- Teams and players ----------
void addTeam() {
    if (teamCount >= MAX_TEAMS) { cout << "Team limit reached.\n"; return; }
    int id; string name;
    cout << "Team ID (must be above 0): "; cin >> id; clearInput();
    if (id <= 0 || findTeam(id)) { cout << "Invalid or duplicate team ID.\n"; return; }
    cout << "Team name: "; getline(cin, name);

    teams[teamCount] = new Team(id, name);
    histories[teamCount] = new TeamMatchHistory(id);
    points.addTeam(id, name);
    teamCount++;
    cout << "Team added.\n";
}

void addPlayer() {
    int teamId, id; string name, role;
    cout << "Team ID: "; cin >> teamId; clearInput();
    Team* t = findTeam(teamId);
    if (!t) { cout << "Team not found.\n"; return; }
    cout << "Player ID: "; cin >> id; clearInput();
    cout << "Name: "; getline(cin, name);
    cout << "Role (Batsman/Bowler/All-rounder/Keeper): "; getline(cin, role);

    Player p(id, name, role);
    if (!t->addPlayer(p)) { cout << "Squad full or ID already exists.\n"; return; }
    players.insert(p);
    playerTree.insert(p);
    regPlayerID[regCount] = id;
    regTeamIdx[regCount] = findTeamIndex(teamId);
    regCount++;
    cout << "Player added.\n";
}

void searchByName() {
    string name;
    cout << "Player name: "; getline(cin, name);
    Player* p = players.search(name);
    if (p) p->displayDetails(); else cout << "Player not found.\n";
}

void searchByID() {
    int id;
    cout << "Player ID: "; cin >> id; clearInput();
    Player* p = playerTree.searchByID(id);
    if (p) p->displayDetails(); else cout << "Player not found.\n";
}

void showSquad() {
    int id;
    cout << "Team ID: "; cin >> id; clearInput();
    Team* t = findTeam(id);
    if (t) t->displaySquad(); else cout << "Team not found.\n";
}

// ---------- Scoring (uses ScoringEngine + UndoStack) ----------
void playInnings(Match& m, Player& batsman, bool teamA) {
    ScoringEngine engine(m, batsman, teamA);
    int choice = -1;
    while (!engine.isInningsOver() && choice != 0) {
        cout << "\n-- Innings menu --\n"
             << "1. Record ball\n2. Undo last ball\n3. Show score\n"
             << "4. Show undo history\n0. End innings\nChoice: ";
        if (!(cin >> choice)) { clearInput(); continue; }
        clearInput();
        if (choice == 1) {
            int runs, wk;
            cout << "Runs on this ball: "; cin >> runs;
            cout << "Wickets on this ball (0 or 1): "; cin >> wk; clearInput();
            engine.recordBall(runs, wk);
            engine.displayScore();
        } else if (choice == 2) engine.undoLastBall();
        else if (choice == 3) engine.displayScore();
        else if (choice == 4) engine.displayUndoHistory();
    }
    cout << "Innings finished.\n";
    engine.displayScore();
}

void playMatch() {
    if (matchCount >= MAX_MATCHES) { cout << "Match limit reached.\n"; return; }
    int a, b;
    cout << "Team A ID: "; cin >> a;
    cout << "Team B ID: "; cin >> b; clearInput();
    int ia = findTeamIndex(a), ib = findTeamIndex(b);
    if (ia == -1 || ib == -1 || a == b) { cout << "Invalid teams.\n"; return; }

    int pidA, pidB;
    cout << "Team A batsman ID: "; cin >> pidA;
    cout << "Team B batsman ID: "; cin >> pidB; clearInput();
    Player* pa = teams[ia]->findPlayer(pidA);
    Player* pb = teams[ib]->findPlayer(pidB);
    if (!pa || !pb) { cout << "Player not found in that team.\n"; return; }

    matches[matchCount] = Match(matchCount + 1, a, b);
    Match& m = matches[matchCount];

    cout << "\n=== Team " << a << " batting ===\n";
    playInnings(m, *pa, true);
    cout << "\n=== Team " << b << " batting ===\n";
    playInnings(m, *pb, false);

    m.finishMatch();
    matchCount++;
    points.recordMatch(m);
    histories[ia]->addMatch(m);
    histories[ib]->addMatch(m);
    cout << "\nResult:\n";
    m.displayScorecard();
}

void showMatches() {
    if (matchCount == 0) { cout << "No matches yet.\n"; return; }
    for (int i = 0; i < matchCount; i++) matches[i].displayScorecard();
}

// ---------- Fixtures, table, history, queue, heap ----------
void generateFixtures() {
    if (teamCount < 2) { cout << "Need at least 2 teams.\n"; return; }
    int ids[MAX_TEAMS];
    for (int i = 0; i < teamCount; i++) ids[i] = teams[i]->getID();
    fixtureGen.clear();
    fixtureGen.generate(ids, teamCount);
    fixtureGen.display();
}

void showPoints() {
    points.sortTable();
    points.display();
}

void showHistory() {
    int id;
    cout << "Team ID: "; cin >> id; clearInput();
    int i = findTeamIndex(id);
    if (i == -1) { cout << "Team not found.\n"; return; }
    histories[i]->display();
    cout << "Wins: " << histories[i]->getWins()
         << " Losses: " << histories[i]->getLosses()
         << " Ties: " << histories[i]->getTies()
         << " Total runs: " << histories[i]->getTotalRuns() << endl;
}

void queueMenu() {
    int c = -1;
    while (c != 0) {
        cout << "\n-- Team queue --\n1. Enqueue team\n2. Dequeue team\n"
             << "3. Rotate\n4. Display\n0. Back\nChoice: ";
        if (!(cin >> c)) { clearInput(); continue; }
        clearInput();
        if (c == 1) {
            int id; cout << "Team ID: "; cin >> id; clearInput();
            if (!findTeam(id)) cout << "Team not found.\n";
            else if (!matchQueue.enqueue(id)) cout << "Queue full.\n";
        } else if (c == 2) {
            int id;
            if (matchQueue.dequeue(id)) cout << "Next team: " << id << endl;
            else cout << "Queue empty.\n";
        } else if (c == 3) {
            if (!matchQueue.rotate()) cout << "Cannot rotate.\n";
        } else if (c == 4) matchQueue.display();
    }
}

void showLeaderboard() {
    PlayerMaxHeap heap;
    for (int i = 0; i < regCount; i++) {
        Player* p = teams[regTeamIdx[i]]->findPlayer(regPlayerID[i]);
        if (p && !heap.isFull())
            heap.insert(PlayerStat(p->getID(), p->getName(), p->getRuns(), p->getWickets()));
    }
    if (heap.isEmpty()) { cout << "No players yet.\n"; return; }

    cout << "\n--- Top player (heap peek) ---\n";
    heap.peek().displayDetails();

    cout << "\n--- Full ranking (extractMax repeatedly) ---\n";
    int rank = 1;
    while (!heap.isEmpty()) {
        cout << rank++ << ". ";
        heap.extractMax().displayDetails();
    }
}

void showMenu() {
    cout << "\n===== Cricket Tournament Manager =====\n"
         << " 1. Add team\n 2. Add player\n 3. Search player by name (hash table)\n"
         << " 4. Search player by ID (AVL tree)\n 5. Show all players sorted by ID\n"
         << " 6. Show team squad\n 7. Play match (ball by ball + undo)\n"
         << " 8. Show all matches\n 9. Generate fixtures\n10. Points table\n"
         << "11. Team match history\n12. Team queue\n13. Top players (heap)\n"
         << " 0. Exit\nChoice: ";
}

int main() {
    int choice;
    do {
        showMenu();
        if (!(cin >> choice)) { clearInput(); cout << "Invalid input.\n"; choice = -1; continue; }
        clearInput();
        switch (choice) {
            case 1: addTeam(); break;
            case 2: addPlayer(); break;
            case 3: searchByName(); break;
            case 4: searchByID(); break;
            case 5: playerTree.displayInOrder(); break;
            case 6: showSquad(); break;
            case 7: playMatch(); break;
            case 8: showMatches(); break;
            case 9: generateFixtures(); break;
            case 10: showPoints(); break;
            case 11: showHistory(); break;
            case 12: queueMenu(); break;
            case 13: showLeaderboard(); break;
            case 0: cout << "Goodbye!\n"; break;
            default: cout << "Invalid choice.\n";
        }
    } while (choice != 0);

    for (int i = 0; i < teamCount; i++) { delete teams[i]; delete histories[i]; }
    return 0;
}