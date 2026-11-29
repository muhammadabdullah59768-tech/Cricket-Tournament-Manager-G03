
#include <iostream>
#include "../include/PlayerMaxHeap.h"
using namespace std;

int main() {

    cout << "Name: Javeria Latif" << endl;
    cout << "Roll No: 2501323" << endl;
    cout << "Class: BSCS III B" << endl;

    PlayerMaxHeap heap;

    cout << "\n--- Max Heap Test ---" << endl;

    // Insert players
    heap.insert(PlayerStat(1, "Ali", 50, 2));
    heap.insert(PlayerStat(2, "Ahmed", 80, 1));
    heap.insert(PlayerStat(3, "Usman", 60, 3));

    // Check heap size
    cout << "\nHeap size: " << heap.getSize() << endl;

    // Display all players
    heap.display();

    // Check maximum player
    cout << "\nPlayer with maximum runs:" << endl;
    heap.peek().displayDetails();

    // Extract maximum player
    cout << "\nExtract maximum player:" << endl;
    PlayerStat maxPlayer = heap.extractMax();
    maxPlayer.displayDetails();

    // Display heap after extraction
    cout << "\nHeap after extraction:" << endl;
    heap.display();

    // Check updated size
    cout << "\nHeap size after extraction: "
         << heap.getSize() << endl;

    // Check empty condition
    cout << "\nIs heap empty? ";
    cout << (heap.isEmpty() ? "Yes" : "No") << endl;

    return 0;
}
