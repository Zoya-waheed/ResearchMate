#pragma once
#include "Paper.h"

// Part 6: Heap - Top Papers and Recommendations
struct HeapItem {
    int id;
    int score;
};

class MaxHeap {
private:
    HeapItem items[MAX_PAPERS];
    int count;
    void moveUp(int i);
    void moveDown(int i);

public:
    MaxHeap();

    bool push(int id, int score);
    bool pop(HeapItem& result);
    bool isEmpty();
    int getCount();
    int getItems(HeapItem out[]);
};
