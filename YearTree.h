#pragma once
#include <cstddef>
#include <string>
using namespace std;

// Part 3: BST - Papers Sorted by Year
struct YearNode {
    int year;
    int id;
    YearNode* left;
    YearNode* right;
};

class YearTree {
private:
    YearNode* root;
    YearNode* insertNode(YearNode* node, int year, int id);
    YearNode* removeNode(YearNode* node, int year, int id);
    void collect(YearNode* node, int low, int high, int out[], int& n);
    void freeTree(YearNode* node);
    string nodeJson(YearNode* node);

public:
    YearTree();
    ~YearTree();

    void insertPaper(int year, int id);
    void removePaper(int year, int id);
    int getInRange(int low, int high, int out[]);
    string toJson();
};
