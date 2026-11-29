
#include <iostream>
#include "../include/ScoringEngine.h"
using namespace std;

int main() {

    cout << "Name: Javeria Latif" << endl;
    cout << "Roll No: 2501323" << endl;
    cout << "Class: BSCS III B" << endl;

    Match match(1, 1, 2);
    Player player(1, "Ali", "Batsman");

    ScoringEngine engine(match, player, true);

    cout << "\n--- Scoring Engine Test ---" << endl;

    // Record two balls
    engine.recordBall(4);
    engine.recordBall(6);

    // Display score
    engine.displayScore();

    // Undo last ball
    cout << "\n--- Undo Last Ball ---" << endl;
    engine.undoLastBall();

    // Display score after undo
    engine.displayScore();

    // Display player's updated details
    cout << "\n--- Player Details ---" << endl;
    player.displayDetails();

    return 0;
}
