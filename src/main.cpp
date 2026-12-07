#include <iostream>
#include <fstream>
#include <string>
#include <cstdlib>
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
const int MAX_MATCHES = 100;
const int TEAM_CAPACITY = 150;
const int MAX_PLAYERS = MAX_TEAMS * TEAM_CAPACITY;

const string TEAMS_FILE = "data/teams.txt";
const string PLAYERS_FILE = "data/players.txt";
const string MATCHES_FILE = "data/matches.txt";

Team* teams[MAX_TEAMS];
TeamMatchHistory* histories[MAX_TEAMS];
int teamCount = 0;

Match matches[MAX_MATCHES];
int matchCount = 0;

int regPlayerID[MAX_PLAYERS];   // every registered player
int regTeamIdx[MAX_PLAYERS];    // index of the team he belongs to
int regCount = 0;

PlayerHashTable players(1009);  // search by name (prime size)
AVLPlayerTree playerTree;       // search by ID
TeamQueue matchQueue(MAX_TEAMS);
FixtureGenerator fixtureGen;
PointsTable points(MAX_TEAMS);

// ---------- Safe input ----------
void clearInput() {
    cin.clear();
    cin.ignore(10000, '\n');
}

int readInt(const string& prompt) {
    int v;
    while (true) {
        cout << prompt;
        if (cin >> v) { clearInput(); return v; }
        clearInput();
        cout << "Invalid number, try again.\n";
    }
}

string readLine(const string& prompt) {
    string s;
    while (true) {
        cout << prompt;
        getline(cin, s);
        if (!cin) { cin.clear(); }
        if (!s.empty()) return s;
        cout << "Input cannot be empty.\n";
    }
}

// ---------- Lookup helpers ----------
int findTeamIndex(int id) {
    for (int i = 0; i < teamCount; i++)
        if (teams[i]->getID() == id) return i;
    return -1;
}

Team* findTeam(int id) {
    int i = findTeamIndex(id);
    return i == -1 ? nullptr : teams[i];
}

// ---------- Core operations (used by menu AND file loading) ----------
bool createTeam(int id, const string& name) {
    if (teamCount >= MAX_TEAMS || id <= 0 || findTeam(id)) return false;
    teams[teamCount] = new Team(id, name, TEAM_CAPACITY);
    histories[teamCount] = new TeamMatchHistory(id);
    points.addTeam(id, name);
    teamCount++;
    return true;
}

bool registerPlayer(int teamId, const Player& p) {
    Team* t = findTeam(teamId);
    if (!t || regCount >= MAX_PLAYERS) return false;
    if (playerTree.searchByID(p.getID()) != nullptr) return false;  // duplicate ID anywhere
    if (!t->addPlayer(p)) return false;
    players.insert(p);
    playerTree.insert(p);
    regPlayerID[regCount] = p.getID();
    regTeamIdx[regCount] = findTeamIndex(teamId);
    regCount++;
    return true;
}

bool storeMatch(const Match& m) {
    if (matchCount >= MAX_MATCHES) return false;
    int ia = findTeamIndex(m.getTeamAID());
    int ib = findTeamIndex(m.getTeamBID());
    if (ia == -1 || ib == -1) return false;
    matches[matchCount++] = m;
    points.recordMatch(m);
    histories[ia]->addMatch(m);
    histories[ib]->addMatch(m);
    return true;
}

// ---------- File persistence ----------
int splitFields(const string& line, string out[], int n) {
    int count = 0;
    size_t start = 0;
    while (count < n) {
        size_t pos = line.find('|', start);
        if (pos == string::npos) { out[count++] = line.substr(start); break; }
        out[count++] = line.substr(start, pos - start);
        start = pos + 1;
    }
    return count;
}

void saveAll() {
    ofstream tf(TEAMS_FILE.c_str());
    for (int i = 0; i < teamCount; i++)
        tf << teams[i]->getID() << "|" << teams[i]->getName() << "\n";
    tf.close();

    ofstream pf(PLAYERS_FILE.c_str());
    for (int i = 0; i < regCount; i++) {
        Team* t = teams[regTeamIdx[i]];
        Player* p = t->findPlayer(regPlayerID[i]);
        if (!p) continue;
        pf << t->getID() << "|" << p->getID() << "|" << p->getName() << "|"
           << p->getRole() << "|" << p->getRuns() << "|" << p->getWickets() << "\n";
    }
    pf.close();

    ofstream mf(MATCHES_FILE.c_str());
    for (int i = 0; i < matchCount; i++) {
        Match& m = matches[i];
        mf << m.getMatchID() << "|" << m.getTeamAID() << "|" << m.getTeamBID() << "|"
           << m.getRunsA() << "|" << m.getWicketsA() << "|" << m.getBallsA() << "|"
           << m.getRunsB() << "|" << m.getWicketsB() << "|" << m.getBallsB() << "\n";
    }
    mf.close();
}

void loadAll() {
    string line, f[9];

    ifstream tf(TEAMS_FILE.c_str());
    while (tf && getline(tf, line)) {
        if (splitFields(line, f, 2) < 2) continue;
        createTeam(atoi(f[0].c_str()), f[1]);
    }
    tf.close();

    ifstream pf(PLAYERS_FILE.c_str());
    while (pf && getline(pf, line)) {
        if (splitFields(line, f, 6) < 6) continue;
        Player p(atoi(f[1].c_str()), f[2], f[3]);
        p.updateRuns(atoi(f[4].c_str()));
        p.updateWickets(atoi(f[5].c_str()));
        registerPlayer(atoi(f[0].c_str()), p);
    }
    pf.close();

    ifstream mf(MATCHES_FILE.c_str());
    while (mf && getline(mf, line)) {
        if (splitFields(line, f, 9) < 9) continue;
        Match m(atoi(f[0].c_str()), atoi(f[1].c_str()), atoi(f[2].c_str()));
        m.setInningsA(atoi(f[3].c_str()), atoi(f[4].c_str()), atoi(f[5].c_str()));
        m.setInningsB(atoi(f[6].c_str()), atoi(f[7].c_str()), atoi(f[8].c_str()));
        m.finishMatch();
        storeMatch(m);
    }
    mf.close();

    cout << "Loaded " << teamCount << " teams, " << regCount
         << " players, " << matchCount << " matches from files.\n";
}

// ---------- Menu actions ----------
void addTeam() {
    if (teamCount >= MAX_TEAMS) { cout << "Team limit reached.\n"; return; }
    int id = readInt("Team ID (above 0): ");
    if (id <= 0 || findTeam(id)) { cout << "Invalid or duplicate team ID.\n"; return; }
    string name = readLine("Team name: ");
    createTeam(id, name);
    cout << "Team added.\n";
}

void addPlayer() {
    int teamId = readInt("Team ID: ");
    if (!findTeam(teamId)) { cout << "Team not found.\n"; return; }
    int id = readInt("Player ID: ");
    if (id <= 0) { cout << "Player ID must be above 0.\n"; return; }
    string name = readLine("Name: ");
    string role = readLine("Role (Batsman/Bowler/All-rounder/Keeper): ");
    Player p(id, name, role);
    if (registerPlayer(teamId, p)) cout << "Player added.\n";
    else cout << "Could not add (duplicate ID, or squad full).\n";
}

void searchByName() {
    string name = readLine("Player name: ");
    Player* p = players.search(name);
    if (p) p->displayDetails(); else cout << "Player not found.\n";
}

void searchByID() {
    int id = readInt("Player ID: ");
    Player* p = playerTree.searchByID(id);
    if (p) p->displayDetails(); else cout << "Player not found.\n";
}

void showSquad() {
    int id = readInt("Team ID: ");
    Team* t = findTeam(id);
    if (t) t->displaySquad(); else cout << "Team not found.\n";
}

void playInnings(Match& m, Player& batsman, bool teamA) {
    ScoringEngine engine(m, batsman, teamA);
    int choice = -1;
    while (!engine.isInningsOver() && choice != 0) {
        cout << "\n-- Innings menu --\n"
             << "1. Record ball\n2. Undo last ball\n3. Show score\n"
             << "4. Show undo history\n0. End innings\n";
        choice = readInt("Choice: ");
        if (choice == 1) {
            int runs = readInt("Runs on this ball: ");
            int wk = readInt("Wickets on this ball (0 or 1): ");
            if (runs < 0 || runs > 6 || (wk != 0 && wk != 1)) {
                cout << "Invalid ball (runs 0-6, wicket 0 or 1).\n";
                continue;
            }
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
    int a = readInt("Team A ID: ");
    int b = readInt("Team B ID: ");
    int ia = findTeamIndex(a), ib = findTeamIndex(b);
    if (ia == -1 || ib == -1 || a == b) { cout << "Invalid teams.\n"; return; }

    int pidA = readInt("Team A batsman ID: ");
    int pidB = readInt("Team B batsman ID: ");
    Player* pa = teams[ia]->findPlayer(pidA);
    Player* pb = teams[ib]->findPlayer(pidB);
    if (!pa || !pb) { cout << "Player not found in that team.\n"; return; }

    Match m(matchCount + 1, a, b);
    cout << "\n=== Team " << a << " batting ===\n";
    playInnings(m, *pa, true);
    cout << "\n=== Team " << b << " batting ===\n";
    playInnings(m, *pb, false);

    m.finishMatch();
    storeMatch(m);
    cout << "\nResult:\n";
    m.displayScorecard();
}

void showMatches() {
    if (matchCount == 0) { cout << "No matches yet.\n"; return; }
    for (int i = 0; i < matchCount; i++) matches[i].displayScorecard();
}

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
    int id = readInt("Team ID: ");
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
             << "3. Rotate\n4. Display\n0. Back\n";
        c = readInt("Choice: ");
        if (c == 1) {
            int id = readInt("Team ID: ");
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

// Two max-heaps: one ranked by runs, one ranked by wickets.
void showLeaderboard() {
    PlayerMaxHeap runHeap, wicketHeap;
    for (int i = 0; i < regCount; i++) {
        Player* p = teams[regTeamIdx[i]]->findPlayer(regPlayerID[i]);
        if (!p) continue;
        if (!runHeap.isFull())
            runHeap.insert(PlayerStat(p->getID(), p->getName(), p->getRuns(), p->getWickets()));
        // trick: put wickets in the "runs" slot so the same heap ranks by wickets
        if (!wicketHeap.isFull())
            wicketHeap.insert(PlayerStat(p->getID(), p->getName(), p->getWickets(), 0));
    }
    if (runHeap.isEmpty()) { cout << "No players yet.\n"; return; }

    cout << "\n--- Top 10 run scorers ---\n";
    for (int rank = 1; rank <= 10 && !runHeap.isEmpty(); rank++) {
        PlayerStat s = runHeap.extractMax();
        cout << rank << ". " << s.getName() << " (ID " << s.getID()
             << ") - " << s.getRuns() << " runs\n";
    }
    cout << "\n--- Top 10 wicket takers ---\n";
    for (int rank = 1; rank <= 10 && !wicketHeap.isEmpty(); rank++) {
        PlayerStat s = wicketHeap.extractMax();
        cout << rank << ". " << s.getName() << " (ID " << s.getID()
             << ") - " << s.getRuns() << " wickets\n";
    }
}

void showMenu() {
    cout << "\n===== Cricket Tournament Manager =====\n"
         << " 1. Add team\n 2. Add player\n 3. Search player by name (hash table)\n"
         << " 4. Search player by ID (AVL tree)\n 5. Show all players sorted by ID\n"
         << " 6. Show team squad\n 7. Play match (ball by ball + undo)\n"
         << " 8. Show all matches\n 9. Generate fixtures\n10. Points table\n"
         << "11. Team match history\n12. Team queue\n13. Leaderboards (heaps)\n"
         << " 0. Exit\n";
}

int main() {
    loadAll();
    int choice = -1;
    do {
        showMenu();
        choice = readInt("Choice: ");
        switch (choice) {
            case 1: addTeam(); saveAll(); break;
            case 2: addPlayer(); saveAll(); break;
            case 3: searchByName(); break;
            case 4: searchByID(); break;
            case 5: playerTree.displayInOrder(); break;
            case 6: showSquad(); break;
            case 7: playMatch(); saveAll(); break;
            case 8: showMatches(); break;
            case 9: generateFixtures(); break;
            case 10: showPoints(); break;
            case 11: showHistory(); break;
            case 12: queueMenu(); break;
            case 13: showLeaderboard(); break;
            case 0: saveAll(); cout << "Data saved. Goodbye!\n"; break;
            default: cout << "Invalid choice.\n";
        }
    } while (choice != 0);

    for (int i = 0; i < teamCount; i++) { delete teams[i]; delete histories[i]; }
    return 0;
}