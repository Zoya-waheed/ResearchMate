#pragma once
#include "Paper.h"
#include "IdList.h"

// Part 2: Hash Table - Tag Index
const int TAG_TABLE_SIZE = 23;
const int MAX_ALL_TAGS = 200;

struct TagNode {
    string tag;
    IdNode* ids;
    TagNode* next;
};

class TagIndex {
private:
    TagNode* buckets[TAG_TABLE_SIZE];
    int hashFn(string tag);
    TagNode* findTag(string tag);

public:
    TagIndex();
    ~TagIndex();

    void addPaper(const Paper& p);
    void removePaper(const Paper& p);
    IdNode* getIds(string tag);
    int getAllTags(string out[]);
    int bucketOf(string tag);
};
