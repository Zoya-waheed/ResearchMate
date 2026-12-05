#pragma once
#include "Paper.h"
#include "PaperTable.h"
#include "TagIndex.h"
#include "YearTree.h"
#include "ResearchGraph.h"
#include "MaxHeap.h"

class ResearchMate {
private:
    PaperTable table;
    TagIndex tags;
    YearTree years;
    ResearchGraph graph;

    void printList(int ids[], int n);

public:
    PaperTable& getTable() { return table; }
    TagIndex& getTags() { return tags; }
    YearTree& getYears() { return years; }
    ResearchGraph& getGraph() { return graph; }

    int topCited(int n, int ids[]);
    int recommendIds(int id, int ids[], int shared[], int levels[], int scores[], int maxCount);

    // papers and search
    bool addPaper(Paper p);
    bool removePaper(int id);
    void showPaper(int id);
    void showAll();
    void searchTitle(string word);
    int loadFromFile(string fileName);

    // tags and years
    void showByTag(string tag);
    void showAllTags();
    void showYearRange(int low, int high);
    void showTimeline();

    // connections
    int addConnection(int a, int b);
    void showConnections(int id);
    void showNearby(int id, int maxLevel);
    void showPath(int from, int to);
    void showCluster(int id);
    void showClusterCount();

    // heap features
    void showTopCited(int n);
    void recommend(int id);
};
