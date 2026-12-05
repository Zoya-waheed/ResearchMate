#include <iostream>
#include <cstdlib>
#include "ResearchMate.h"
#include "Console.h"
using namespace std;

string readLine(string prompt) {
    cout << prompt;
    string s;
    getline(cin, s);
    return trim(s);
}

int readInt(string prompt) {
    return atoi(readLine(prompt).c_str());
}

Paper readPaper() {
    Paper p;
    p.id = readInt("ID (1-100): ");
    p.title = readLine("Title: ");
    p.author = readLine("Author: ");
    p.year = readInt("Year: ");
    p.citations = readInt("Citations: ");
    parseTags(p, readLine("Tags (comma separated, max 5): "));
    return p;
}

void printMenu() {
    cout << endl;
    cout << "===== ResearchMate =====" << endl;
    cout << " 1. Add paper" << endl;
    cout << " 2. Remove paper" << endl;
    cout << " 3. Show paper by ID" << endl;
    cout << " 4. Search by title" << endl;
    cout << " 5. Show all papers" << endl;
    cout << " 6. Papers by tag" << endl;
    cout << " 7. List all tags" << endl;
    cout << " 8. Papers by year range" << endl;
    cout << " 9. Timeline (oldest to newest)" << endl;
    cout << "10. Add connection" << endl;
    cout << "11. Show connections" << endl;
    cout << "12. Nearby papers (BFS)" << endl;
    cout << "13. Shortest path (BFS)" << endl;
    cout << "14. Explore research area (DFS)" << endl;
    cout << "15. Count research groups (DFS)" << endl;
    cout << "16. Top cited papers" << endl;
    cout << "17. Recommend papers" << endl;
    cout << " 0. Exit" << endl;
}

void runConsole(ResearchMate& app) {
    int choice = -1;
    while (choice != 0) {
        printMenu();
        choice = readInt("Choice: ");

        if (choice == 1) {
            Paper p = readPaper();
            if (app.addPaper(p)) cout << "Paper added." << endl;
            else cout << "Could not add paper (bad ID, duplicate ID, or empty title)." << endl;
        } else if (choice == 2) {
            if (app.removePaper(readInt("ID: "))) cout << "Paper removed." << endl;
            else cout << "Paper not found." << endl;
        } else if (choice == 3) {
            app.showPaper(readInt("ID: "));
        } else if (choice == 4) {
            app.searchTitle(readLine("Word in title: "));
        } else if (choice == 5) {
            app.showAll();
        } else if (choice == 6) {
            app.showByTag(readLine("Tag: "));
        } else if (choice == 7) {
            app.showAllTags();
        } else if (choice == 8) {
            int low = readInt("From year: ");
            int high = readInt("To year: ");
            app.showYearRange(low, high);
        } else if (choice == 9) {
            app.showTimeline();
        } else if (choice == 10) {
            int a = readInt("First paper ID: ");
            int b = readInt("Second paper ID: ");
            int result = app.addConnection(a, b);
            if (result == 0) cout << "Connection added." << endl;
            else if (result == 1) cout << "One of the papers does not exist." << endl;
            else cout << "Already connected (or same paper)." << endl;
        } else if (choice == 11) {
            app.showConnections(readInt("Paper ID: "));
        } else if (choice == 12) {
            int id = readInt("Paper ID: ");
            int levels = readInt("How many links away (1-3): ");
            app.showNearby(id, levels);
        } else if (choice == 13) {
            int a = readInt("From paper ID: ");
            int b = readInt("To paper ID: ");
            app.showPath(a, b);
        } else if (choice == 14) {
            app.showCluster(readInt("Start paper ID: "));
        } else if (choice == 15) {
            app.showClusterCount();
        } else if (choice == 16) {
            app.showTopCited(readInt("How many: "));
        } else if (choice == 17) {
            app.recommend(readInt("Paper ID: "));
        } else if (choice == 0) {
            cout << "Bye!" << endl;
        } else {
            cout << "Invalid choice." << endl;
        }
    }
}
