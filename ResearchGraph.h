#pragma once
#include "Paper.h"
#include "IdList.h"

// Part 4: Graph - Research Connections
// Part 5: BFS and DFS - Explore Related Research
class ResearchGraph {
private:
    IdNode* adj[MAX_PAPERS + 1];
    bool exists[MAX_PAPERS + 1];
    void dfs(int node, bool visited[], int out[], int& n);

public:
    ResearchGraph();
    ~ResearchGraph();

    // Part 4
    void addNode(int id);
    void removeNode(int id);
    bool hasNode(int id);
    bool addEdge(int a, int b);
    bool hasEdge(int a, int b);
    IdNode* getNeighbors(int id);

    // Part 5
    int getNearby(int start, int maxLevel, int out[], int levels[]);
    int shortestPath(int from, int to, int path[]);
    int getCluster(int start, int out[]);
    int countClusters();
};
