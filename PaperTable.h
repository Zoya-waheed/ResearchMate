#pragma once
#include "Paper.h"

// Part 1: Hash Table - Paper Storage and Lookup
const int TABLE_SIZE = 31;

struct PaperNode {
    Paper data;
    PaperNode* next;
};

class PaperTable {
private:
    PaperNode* buckets[TABLE_SIZE];
    int count;
    int hashFn(int id);

public:
    PaperTable();
    ~PaperTable();

    bool addPaper(const Paper& p);
    bool removePaper(int id);
    Paper* findById(int id);
    int searchTitle(string word, int out[]);
    int getAllIds(int out[]);
    int getCount();
    int bucketOf(int id);
    int getBucketIds(int bucket, int out[]);
};
