// Generates 8 teams and 1040 players into data/teams.txt and data/players.txt
#include <iostream>
#include <fstream>
#include <string>
#include <cstdlib>
#include <ctime>
using namespace std;

int main() {
    const string first[25] = {"Ali","Ahmed","Hassan","Usman","Bilal","Hamza","Zain","Faisal","Imran","Kamran",
        "Asad","Saad","Talha","Omar","Junaid","Shahid","Waqar","Naseem","Fakhar","Rizwan",
        "Babar","Shadab","Iftikhar","Haris","Azam"};
    const string last[45] = {"Khan","Malik","Butt","Raza","Shah","Iqbal","Ahmed","Sheikh","Qureshi","Mirza",
        "Chaudhry","Siddiqui","Abbasi","Rana","Gill","Awan","Baig","Dar","Lodhi","Niazi",
        "Yousaf","Afridi","Mehmood","Hashmi","Javed","Aslam","Farooq","Hussain","Latif","Nawaz",
        "Anwar","Bashir","Tariq","Zafar","Rauf","Saleem","Younis","Akram","Shafiq","Rehman",
        "Zaman","Ghani","Haider","Jamil","Karim"};
    const string teamNames[8] = {"Peshawar Zalmi","Lahore Qalandars","Karachi Kings","Islamabad United",
        "Multan Sultans","Quetta Gladiators","Rawalpindi Raiders","Hyderabad Hawks"};
    const string roles[4] = {"Batsman","Bowler","All-rounder","Keeper"};

    srand((unsigned)time(0));
    ofstream tf("data/teams.txt");
    ofstream pf("data/players.txt");
    if (!tf || !pf) { cout << "Cannot write to data/ folder. Create it first.\n"; return 1; }

    int n = 0;
    for (int t = 1; t <= 8; t++) {
        tf << t << "|" << teamNames[t - 1] << "\n";
        for (int k = 1; k <= 130; k++, n++) {
            string name = first[n % 25] + " " + last[(n / 25) % 45];
            string role = roles[rand() % 4];
            int runs = (role == "Bowler") ? rand() % 100 : rand() % 3000;
            int wickets = (role == "Batsman" || role == "Keeper") ? rand() % 10 : rand() % 150;
            pf << t << "|" << (t * 1000 + k) << "|" << name << "|" << role
               << "|" << runs << "|" << wickets << "\n";
        }
    }
    cout << "Generated 8 teams and " << n << " players.\n";
    return 0;
}