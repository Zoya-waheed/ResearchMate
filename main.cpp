#include <iostream>
#include <string>
#include <cstdlib>
#include "ResearchMate.h"
#include "Console.h"
#include "WebServer.h"
using namespace std;

int main(int argc, char* argv[]) {
    bool consoleMode = false;
    int port = 8080;
    for (int i = 1; i < argc; i++) {
        string arg = argv[i];
        if (arg == "--console") consoleMode = true;
        else if (arg == "--port" && i + 1 < argc) port = atoi(argv[++i]);
    }

    ResearchMate app;
    int loaded = app.loadFromFile("papers.txt");
    if (loaded > 0) cout << "Loaded " << loaded << " papers from papers.txt" << endl;
    else cout << "papers.txt not found, starting empty." << endl;

    if (consoleMode) runConsole(app);
    else runServer(app, port);
    return 0;
}